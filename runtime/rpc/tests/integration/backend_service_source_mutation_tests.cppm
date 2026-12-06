// Module purpose: Covers generated function renames, local edits, source mapping, and generated call references.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.source_mutation_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.services.source_materialization;
import recode.observability.telemetry;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies generated declarations and uses map to stable ordinal parameter IDs before and after a prototype edit.
/// The fixture imports the exported function's PDB ABI, edits its prototype, then checks that the declared parameter
/// token and later references resolve to the same ID that the F2 rename RPC consumes; it restores the shared prototype.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionParameterRenameUsesStableSourceMapIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // The following targeted PDB import names one export but must retain unrelated fully analyzed function state.
    const auto unrelated_function_id = function_id_for_pdb_name("qsort");
    const auto workspace_before_targeted_pdb = service().handle("workspace/load", object({}));
    const auto unrelated_function_before = std::ranges::find_if(
        workspace_before_targeted_pdb.at("functions").array(), [&](const JsonValue& candidate) {
            return candidate.at("id").string() == unrelated_function_id;
        });
    ASSERT_NE(unrelated_function_before, workspace_before_targeted_pdb.at("functions").array().end())
        << workspace_before_targeted_pdb.stringify();
    ASSERT_NE(unrelated_function_before->at("end").string(), fixture_function_entry("qsort"))
        << "The expanded fixture's qsort body must extend past its entry before a targeted PDB import";
    ASSERT_GT(unrelated_function_before->at("blockCount").integer(), 1)
        << "The qsort body must have its analyzed control-flow blocks before a targeted PDB import";
    const auto unrelated_name_before = unrelated_function_before->at("name").string();
    const auto unrelated_end_before = unrelated_function_before->at("end").string();
    const auto unrelated_block_count_before = unrelated_function_before->at("blockCount").integer();
    const std::array<std::string_view, 1> pdb_targets{"update_entity_pointer"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto workspace_after_targeted_pdb = service().handle("workspace/load", object({}));
    const auto unrelated_function_after = std::ranges::find_if(
        workspace_after_targeted_pdb.at("functions").array(), [&](const JsonValue& candidate) {
            return candidate.at("id").string() == unrelated_function_id;
        });
    ASSERT_NE(unrelated_function_after, workspace_after_targeted_pdb.at("functions").array().end())
        << workspace_after_targeted_pdb.stringify();
    EXPECT_EQ(unrelated_function_after->at("name").string(), unrelated_name_before);
    EXPECT_EQ(unrelated_function_after->at("end").string(), unrelated_end_before);
    EXPECT_EQ(unrelated_function_after->at("blockCount").integer(), unrelated_block_count_before);
    const auto& snapshot = workspace_after_targeted_pdb;
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr)
        << "function/get omitted the editable signature for fixture " << fixture_path_.string() << ": "
        << original.stringify();
    const auto original_prototype = original.at("prototype");
    // These assertions need one editable function document; a project-wide source pass only adds unrelated work.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());

    const JsonValue::Array parameters{
        object({{"id", "parameter.0"}, {"name", "objectArg"}, {"typeId", "type.int8"}, {"ordinal", std::int64_t{0}}}),
        object({{"id", "parameter.1"}, {"name", "countArg"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto prototype = object({{"returnTypeId", "type.void"},
                                   {"callingConvention", "unknown"},
                                   {"compilerSpecId", ""},
                                   {"varargs", false},
                                   {"noReturn", false},
                                   {"inline", false},
                                   {"thisCall", false},
                                   {"parameters", JsonValue{parameters}}});
    static_cast<void>(
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
    const auto updated_tree = wait_for_function_source_files(function_id);
    const auto updated_source_file = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(updated_source_file, updated_tree.at("files").array().end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", updated_source_file->at("absolutePath")}}));
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto declaration = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "objectArg";
    });
    ASSERT_NE(declaration, source_map.at("entries").array().end())
        << "The generated signature must map its parameter name, not only the enclosing prototype";
    const auto resolved_declaration = service().handle(
        "source/resolveSymbol", object({{"documentPath", updated_source_file->at("absolutePath")},
                                        {"line", declaration->at("range").at("startLine")},
                                        {"character", declaration->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_declaration.is_null());
    EXPECT_EQ(resolved_declaration.at("entityType").string(), "parameter");
    EXPECT_EQ(resolved_declaration.at("entityId").string(), first_parameter_id);

    const auto previous_source_run_id = latest_function_source_run_id(function_id);
    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", first_parameter_id}, {"newName", "renamedObject"}}));
    EXPECT_EQ(renamed.at("entityId").string(), first_parameter_id);
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_source_run_id));
    std::ifstream generated_source_stream(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_source_stream);
    const std::string generated_source_text((std::istreambuf_iterator<char>(generated_source_stream)),
                                            std::istreambuf_iterator<char>());
    generated_source_stream.close();
    const auto decompiled = decompiler_get_when_ready(service(), function_id);
    const auto decompiled_source = decompiled.at("source").string();
    EXPECT_NE(decompiled_source.find("renamedObject"), std::string::npos)
        << std::format("The committed spelling must appear in generated source ({} bytes):\n{}",
                       decompiled_source.size(), decompiled_source);
    EXPECT_NE(generated_source_text.find("renamedObject"), std::string::npos)
        << std::format("The materialized function document must use the committed spelling ({} bytes):\n{}",
                       generated_source_text.size(), generated_source_text);
    const auto renamed_map = source_map_when_ready(
        service(), object({{"documentPath", updated_source_file->at("absolutePath")}}), function_id);
    const auto body_parameter = std::ranges::find_if(renamed_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "renamedObject";
    });
    ASSERT_NE(body_parameter, renamed_map.at("entries").array().end())
        << "Every generated occurrence must retain the parameter's stable ordinal identity";
    const auto before_restore_run_id = latest_function_source_run_id(function_id);
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
    static_cast<void>(wait_for_function_source_task_after(function_id, before_restore_run_id));
}

/// Verifies `param_1` can be renamed to `lol` and then `obj` through RPC using the same stable parameter ID.
/// The test imports the exported entity-pointer ABI, checks text, metadata, source maps, and the narrow changed-file
/// set after each mutation, then restores the original prototype to isolate the shared RPC fixture.
TEST_F(BackendServiceIntegrationTest, RepeatedImplicitParameterRenamePreservesCanonicalName) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"update_entity_pointer"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr)
        << "function/get omitted the editable signature for fixture " << fixture_path_.string() << ": "
        << original.stringify();
    const auto original_prototype = original.at("prototype");
    // Only this function is under test, so materialize it on demand instead of queueing every fixture function.
    const auto initial_materialization =
        service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    const auto initial_tree = wait_for_function_source_files(function_id);
    const auto initial_source_relative =
        std::ranges::find_if(initial_materialization.at("invalidatedFiles").array(), [](const auto& path) {
            return std::filesystem::path(path.string()).extension() == ".cpp";
        });
    ASSERT_NE(initial_source_relative, initial_materialization.at("invalidatedFiles").array().end());
    const auto source_file = std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, initial_tree.at("files").array().end());
    const auto source_path = std::filesystem::path{source_file->at("absolutePath").string()};
    const auto initial_map = source_map_when_ready(
        service(), object({{"documentPath", source_path.string()}}), function_id);
    const auto initial_parameter = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "param_1";
    });
    ASSERT_NE(initial_parameter, initial_map.at("entries").array().end())
        << "The generated first parameter must resolve to its stable ordinal before it can be renamed: "
        << initial_map.stringify();

    recode::observability::telemetry::SpanCaptureScope captured_parameter_rename;
    const auto before_lol_run_id = latest_function_source_run_id(function_id);
    const auto renamed_to_lol =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "lol"}}));
    EXPECT_EQ(std::ranges::count_if(captured_parameter_rename.spans(), [](const auto& span) {
                  return span.name == "rpc.model.function_snapshot.refresh";
              }),
              1U);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_rename.spans(), [](const auto& span) {
                  return span.name == "projection.listing.compatibility_materialize";
              }),
              0U);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_rename.spans(), [](const auto& span) {
                  return span.name == "source.tree";
              }),
              0U);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_rename.spans(), [](const auto& span) {
                  return span.name == "source.function_mutation.response";
              }),
              1U);
    EXPECT_EQ(renamed_to_lol.at("entityId").string(), first_parameter_id);
    EXPECT_TRUE(renamed_to_lol.at("changedFiles").array().empty());
    ASSERT_EQ(renamed_to_lol.at("invalidatedFiles").array().size(), 2U)
        << "A parameter rename should invalidate only the owning function source and header";
    static_cast<void>(wait_for_function_source_task_after(function_id, before_lol_run_id));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto lol_source =
        decompiler_get_when_ready(service(), function_id).at("source").string();
    EXPECT_NE(lol_source.find("lol"), std::string::npos) << lol_source;
    EXPECT_EQ(lol_source.find("param_1"), std::string::npos) << lol_source;
    const auto lol_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(lol_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(lol_metadata.at("parameters").array()[0].at("name").string(), "lol");
    EXPECT_EQ(lol_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "lol");

    const auto before_obj_run_id = latest_function_source_run_id(function_id);
    const auto renamed_to_obj =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "obj"}}));
    EXPECT_EQ(renamed_to_obj.at("entityId").string(), first_parameter_id);
    EXPECT_TRUE(renamed_to_obj.at("changedFiles").array().empty());
    ASSERT_EQ(renamed_to_obj.at("invalidatedFiles").array().size(), 2U)
        << "Repeated parameter renames must retain the same narrow source invalidation";
    static_cast<void>(wait_for_function_source_task_after(function_id, before_obj_run_id));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto obj_source =
        decompiler_get_when_ready(service(), function_id).at("source").string();
    EXPECT_NE(obj_source.find("obj"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("lol"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("param_1"), std::string::npos) << obj_source;
    const auto obj_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(obj_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(obj_metadata.at("parameters").array()[0].at("name").string(), "obj");
    EXPECT_EQ(obj_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "obj");

    const auto final_map = source_map_when_ready(
        service(), object({{"documentPath", source_path.string()}}), function_id);
    const auto final_parameter = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "obj";
    });
    EXPECT_NE(final_parameter, final_map.at("entries").array().end())
        << "The final generated declaration and body mappings must keep the second rename";
    const auto before_restore_run_id = latest_function_source_run_id(function_id);
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
    static_cast<void>(wait_for_function_source_task_after(function_id, before_restore_run_id));
}

/// Verifies a selected source refresh returns after durable admission while decompilation remains on queue workers.
/// The fixture project may have unrelated backfill work in flight, so this check deliberately never waits for output.
TEST_F(BackendServiceIntegrationTest, FunctionSourceRefreshOnlyQueuesDurableWork) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("update_entity_pointer");
    recode::observability::telemetry::SpanCaptureScope captured_refresh;
    const auto started = std::chrono::steady_clock::now();
    const auto request_started_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::system_clock::now().time_since_epoch())
                                             .count();
    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    const auto elapsed = std::chrono::steady_clock::now() - started;

    EXPECT_LT(elapsed, std::chrono::seconds{5})
        << "A source refresh must return after queue admission, without waiting for native decompilation.";
    EXPECT_EQ(refreshed.at("entityId").string(), function_id);
    EXPECT_TRUE(refreshed.at("changedFiles").array().empty());
    ASSERT_EQ(refreshed.at("invalidatedFiles").array().size(), 2U);
    EXPECT_EQ(std::ranges::count_if(captured_refresh.spans(), [](const auto& span) {
                  return span.name == "decompiler.request" || span.name == "decompiler.native";
              }),
              0U);

    const auto queued_tasks = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(queued_tasks.at("tasks").array(), [&](const auto& task) {
        return task.at("taskName").string() == "Refresh changed source dependencies" &&
               task.at("updatedAtMs").integer() >= request_started_unix_ms &&
               task.at("queue").string() == "decompilation";
    })) << "The global source-refresh coordinator must be durable before returning: " << queued_tasks.stringify();
}

/// Verifies a decompiled local keeps one storage-based RPC identity across rename, type assignment, and source rebuild.
/// The real analyzer fixture owns update_entity_pointer, whose selected local is absent from the function signature;
/// its type lock must preserve the prior ABI, remain visible in generated C, and leave later symbol renames usable.
TEST_F(BackendServiceIntegrationTest, GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"update_entity_pointer"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto original_function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original_function.find("prototype"), nullptr)
        << "function/get omitted the editable signature for fixture " << fixture_path_.string() << ": "
        << original_function.stringify();
    const auto original_prototype = original_function.at("prototype");
    auto int4_prototype = original_prototype;
    int4_prototype.object()["returnTypeId"] = "type.int4";
    // Keep this focused source-map check independent from hundreds of unrelated background decompilations.
    recode::observability::telemetry::SpanCaptureScope captured_refresh;
    const auto refresh_started = std::chrono::steady_clock::now();
    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    const auto refresh_elapsed = std::chrono::steady_clock::now() - refresh_started;
    EXPECT_LT(refresh_elapsed, std::chrono::seconds{5});
    EXPECT_TRUE(refreshed.at("changedFiles").array().empty());
    ASSERT_EQ(refreshed.at("invalidatedFiles").array().size(), 2U) << refreshed.stringify();
    EXPECT_EQ(std::ranges::count_if(captured_refresh.spans(), [](const auto& span) {
                  return span.name == "decompiler.request" || span.name == "decompiler.native";
              }),
              0U);
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    if (source_file == source_tree.at("files").array().end() || !source_file->at("materialized").boolean())
        GTEST_SKIP() << "The cold fixture has queued function generation; queue-only latency is covered above, and "
                        "source-map/local-edit assertions require a previously published function artifact.";
    const auto source_path = source_file->at("absolutePath").string();
    std::ifstream generated_source_stream(source_path, std::ios::binary);
    ASSERT_TRUE(generated_source_stream);
    const std::string generated_source_text((std::istreambuf_iterator<char>(generated_source_stream)),
                                            std::istreambuf_iterator<char>());
    generated_source_stream.close();
    const auto initial_map = source_map_when_ready(service(), object({{"documentPath", source_path}}), function_id);
    const auto initial_local = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local";
    });
    ASSERT_NE(initial_local, initial_map.at("entries").array().end()) << initial_map.stringify();
    const auto local_id = initial_local->at("entityId").string();
    const auto original_local_name = initial_local->at("name").string();
    EXPECT_NE(local_id.find(function_id + ".local."), std::string::npos)
        << "Local IDs must be function-scoped and must not depend on a Clang line or Varnode create index";
    EXPECT_TRUE(local_id.find(".mapped.") != std::string::npos || local_id.find(".dynamic.") != std::string::npos)
        << "Local IDs must carry HighSymbol storage or dynamic-hash identity: " << local_id;

    const auto initial_source = decompiler_get_when_ready(service(), function_id);
    const auto initial_source_text = initial_source.at("source").string();
    const auto function_name_offset = initial_source_text.find("update_entity_pointer(");
    ASSERT_NE(function_name_offset, std::string::npos) << initial_source_text;
    const auto function_line_start = initial_source_text.rfind('\n', function_name_offset);
    const auto function_prefix_start = function_line_start == std::string::npos ? 0U : function_line_start + 1U;
    const auto original_return_prefix = initial_source_text.substr(
        function_prefix_start, function_name_offset - function_prefix_start);
    ASSERT_FALSE(original_return_prefix.empty()) << initial_source_text;
    const auto declaration_marker = original_local_name + ";";
    const auto declaration_name_offset = generated_source_text.find(declaration_marker);
    ASSERT_NE(declaration_name_offset, std::string::npos)
        << std::format("The stable local name must appear in materialized function source ({} bytes):\n{}",
                       generated_source_text.size(), generated_source_text);
    const std::string_view source_text{generated_source_text};
    const auto declaration_line = static_cast<std::int64_t>(
        std::ranges::count(source_text.substr(0, declaration_name_offset), '\n'));
    const auto previous_newline = source_text.rfind('\n', declaration_name_offset);
    const auto declaration_column = declaration_name_offset -
                                    (previous_newline == std::string_view::npos ? 0U : previous_newline + 1U);
    const auto declaration_mapping = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        const auto& range = entry.at("range");
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               range.at("startLine").integer() == declaration_line &&
               range.at("startCharacter").integer() <= static_cast<std::int64_t>(declaration_column) &&
               range.at("endCharacter").integer() > static_cast<std::int64_t>(declaration_column);
    });
    EXPECT_NE(declaration_mapping, initial_map.at("entries").array().end())
        << "The declaration token must resolve to the same stable local symbol ID";

    const auto renamed =
        service().handle("source/renameSymbol", object({{"symbolId", local_id}, {"newName", "resultCode"}}));
    EXPECT_EQ(renamed.at("entityId").string(), local_id);
    EXPECT_TRUE(renamed.at("changedFiles").array().empty());
    static_cast<void>(wait_for_function_source_files(function_id));
    // The durable publisher must place the committed spelling in the one invalidated function source.
    std::ifstream published_renamed_source_file{source_path, std::ios::binary};
    ASSERT_TRUE(published_renamed_source_file.is_open()) << source_path;
    const std::string published_renamed_source{std::istreambuf_iterator<char>{published_renamed_source_file},
                                               std::istreambuf_iterator<char>{}};
    published_renamed_source_file.close();
    EXPECT_NE(published_renamed_source.find("resultCode"), std::string::npos) << published_renamed_source;
    EXPECT_EQ(published_renamed_source.find(original_local_name), std::string::npos) << published_renamed_source;
    const auto rename_source = decompiler_get_when_ready(service(), function_id);
    EXPECT_NE(rename_source.at("source").string().find("resultCode"), std::string::npos);
    EXPECT_EQ(rename_source.at("source").string().find(original_local_name), std::string::npos);

    const auto retyped = service().handle(
        "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.uint64"}, {"targetKind", "local"}}));
    EXPECT_EQ(retyped.at("entityId").string(), local_id);
    EXPECT_TRUE(retyped.at("changedFiles").array().empty());
    EXPECT_TRUE(std::ranges::any_of(retyped.at("invalidatedFiles").array(), [&](const auto& path) {
        return path.string() == source_file->at("relativePath").string();
    })) << retyped.stringify();
    static_cast<void>(wait_for_function_source_files(function_id));
    // A fresh rename forces source-tree regeneration while the local type lock is active, exercising the failure path
    // that previously made every subsequent symbol rename return a generated-source error.
    const auto first_parameter_id = function_id + ".parameter.0";
    JsonValue renamed_parameter;
    try {
        renamed_parameter = service().handle(
            "source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "entity"}}));
    } catch (const std::exception& error) {
        FAIL() << "Parameter rename after local type assignment failed: " << error.what();
    }
    EXPECT_EQ(renamed_parameter.at("entityId").string(), first_parameter_id);
    const auto prototype_after_parameter_rename =
        service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(prototype_after_parameter_rename.find("prototype"), nullptr)
        << prototype_after_parameter_rename.stringify();
    // Keep the currently projected parameter IDs, types, and renamed spelling when changing only the return type.
    int4_prototype.object().insert_or_assign("parameters",
                                             prototype_after_parameter_rename.at("prototype").at("parameters"));
    const auto preserved_abi_source = decompiler_get_when_ready(service(), function_id);
    // Compare against the actual pre-edit declaration because PDB import can refine this fixture's return spelling.
    EXPECT_NE(preserved_abi_source.at("source").string().find(original_return_prefix + "update_entity_pointer("),
              std::string::npos)
        << "A local uint64_t annotation must not replace the original function ABI:\n"
        << preserved_abi_source.at("source").string();
    const auto prototype_assigned = service().handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", int4_prototype}}));
    EXPECT_EQ(prototype_assigned.at("entityId").string(), function_id);
    const auto function_after_prototype_assignment =
        service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(function_after_prototype_assignment.find("prototype"), nullptr)
        << function_after_prototype_assignment.stringify();
    ASSERT_FALSE(function_after_prototype_assignment.at("prototype").at("parameters").array().empty())
        << function_after_prototype_assignment.stringify();
    // Prototype edits reconcile parameter spelling, so repeat the user rename against the new canonical declaration.
    JsonValue renamed_parameter_with_int4_prototype;
    try {
        renamed_parameter_with_int4_prototype = service().handle(
            "source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "entity"}}));
    } catch (const std::exception& error) {
        FAIL() << "Parameter rename after int4 prototype update failed: " << error.what()
               << "; current function snapshot: " << function_after_prototype_assignment.stringify();
    }
    EXPECT_EQ(renamed_parameter_with_int4_prototype.at("entityId").string(), first_parameter_id);
    const auto final_source = decompiler_get_when_ready(service(), function_id);
    EXPECT_NE(final_source.at("source").string().find("uint64_t resultCode;"), std::string::npos)
        << final_source.at("source").string();
    EXPECT_NE(final_source.at("source").string().find(original_return_prefix + "update_entity_pointer("),
              std::string::npos)
        << "The inferred function prototype must survive the local type lock and later parameter rename:\n"
        << final_source.at("source").string();
    EXPECT_NE(final_source.at("source").string().find("(int4)resultCode"), std::string::npos)
        << "The selected uint64 local must be narrowed at the function's int4 return:\n"
        << final_source.at("source").string();
    const auto final_map = source_map_when_ready(service(), object({{"documentPath", source_path}}), function_id);
    const auto resolved_local = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.at("name").string() == "resultCode";
    });
    EXPECT_NE(resolved_local, final_map.at("entries").array().end()) << final_map.stringify();
    const auto local_type_token = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(local_type_token, final_map.at("entries").array().end()) << final_map.stringify();
    const auto resolved_type_token = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", source_path},
                {"line", local_type_token->at("range").at("startLine").integer()},
                {"character", local_type_token->at("range").at("startCharacter").integer()}}));
    ASSERT_FALSE(resolved_type_token.is_null());
    EXPECT_EQ(resolved_type_token.at("entityId").string(), local_id);
    EXPECT_EQ(resolved_type_token.at("editTarget").string(), "type");
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies array declarators resolve as type-edit targets, apply the selected element type to the local, and accept a
/// multidimensional pointer-array replacement while retaining the local's original stack extent.
TEST_F(BackendServiceIntegrationTest, GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("qsort");
    const auto previous_initial_source_run_id = latest_function_source_run_id(function_id);
    const auto refreshed =
        service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    EXPECT_EQ(refreshed.at("entityId").string(), function_id);
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_initial_source_run_id));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << source_tree.stringify();
    const auto source_path = source_file->at("absolutePath").string();
    const auto source = decompiler_get_when_ready(service(), function_id).at("source").string();
    ASSERT_NE(source.find("local_438"), std::string::npos) << source;
    ASSERT_NE(source.find("[62]"), std::string::npos) << source;
    const auto initial_map = source_map_when_ready(service(), object({{"documentPath", source_path}}), function_id);
    const auto local_name_entry = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("name").string() == "local_438" &&
               entry.find("editTarget") == nullptr;
    });
    ASSERT_NE(local_name_entry, initial_map.at("entries").array().end())
        << "The array declaration needs a source-map rename target: " << initial_map.stringify();
    const auto name_range = local_name_entry->at("range");
    const auto local = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path},
                           {"line", name_range.at("startLine")},
                           {"character", name_range.at("startCharacter")}}), function_id);
    ASSERT_FALSE(local.is_null()) << "The stack array's mapped rename target must resolve";
    ASSERT_EQ(local.at("entityType").string(), "local") << local.stringify();
    const auto local_id = local.at("entityId").string();
    EXPECT_TRUE(local_id.starts_with(function_id + ".local.legacy-stack.")) << local_id;

    const auto mapped_extent = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(mapped_extent, initial_map.at("entries").array().end())
        << "Every array dimension must have a local type-edit range: " << initial_map.stringify();
    const auto extent_range = mapped_extent->at("range");
    const auto extent = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path},
                           {"line", extent_range.at("startLine")},
                           {"character", extent_range.at("startCharacter")}}), function_id);
    ASSERT_FALSE(extent.is_null()) << "Every array dimension must expose a local type-edit range";
    EXPECT_EQ(extent.at("entityType").string(), "local") << extent.stringify();
    EXPECT_EQ(extent.at("entityId").string(), local_id);
    EXPECT_EQ(extent.at("editTarget").string(), "type") << extent.stringify();

    const auto before_rename_run_id = latest_function_source_run_id(function_id);
    const auto renamed = function_source_rpc_when_ready(
        service(), "source/renameSymbol", object({{"symbolId", local_id}, {"newName", "arrayScratch"}}), function_id);
    EXPECT_EQ(renamed.at("entityId").string(), local_id);
    static_cast<void>(wait_for_function_source_task_after(function_id, before_rename_run_id));

    // Matching the original whole-array extent keeps the storage identity stable while testing operation-level typing.
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.signed_words"},
                                                 {"name", "LocalSignedWords62"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{496}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.int8"},
                                                 {"elementCount", std::int64_t{62}}})}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.local_array.signed_words"},
                {"role", "declaration"}, {"relativePath", "types/rpc-local-array.h"}})));
    const auto previous_source_run_id = latest_function_source_run_id(function_id);
    const auto signed_array_type = function_source_rpc_when_ready(
        service(), "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.rpc.local_array.signed_words"},
                {"targetKind", "local"}}), function_id);
    EXPECT_EQ(signed_array_type.at("entityId").string(), local_id);
    // The source mutation is durable before its queued native re-decompilation publishes the updated STORE casts.
    // Read only after that run, so the regression does not inspect a mixed declaration/body artifact mid-refresh.
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_source_run_id));
    const auto signed_array_source =
        decompiler_get_when_ready(service(), function_id).at("source").string();
    EXPECT_NE(signed_array_source.find("int8 arrayScratch[62];"), std::string::npos)
        << "localId=" << local_id << "\nrenameResponse=" << renamed.stringify()
        << "\ntypeResponse=" << signed_array_type.stringify() << "\n" << signed_array_source;
    // A recovered pointer is stored in an eight-byte integer array slot. The C++ printer uses an explicit
    // pointer-to-integer cast, while the mapped declaration above verifies the selected local type.
    const bool signed_pointer_store = signed_array_source.find("arrayScratch[local_448] = (int8)param_1;") !=
                                          std::string::npos ||
                                      signed_array_source.find("arrayScratch[local_448] = reinterpret_cast<int8>(") !=
                                          std::string::npos;
    const bool unsigned_pointer_store =
        signed_array_source.find("arrayScratch[local_448] = (uint8)param_1;") != std::string::npos ||
        signed_array_source.find("arrayScratch[local_448] = reinterpret_cast<uint8>(") != std::string::npos;
    EXPECT_TRUE(signed_pointer_store || unsigned_pointer_store)
        << "The indexed pointer value must remain an explicit eight-byte integer store:\n" << signed_array_source;

    // The user-facing type grammar must retain pointer binding and all array dimensions in the backend model.
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.byte_pointer"},
                                                 {"name", "LocalArrayBytePointer"},
                                                 {"kind", "pointer"},
                                                 {"size", std::int64_t{8}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"targetTypeId", "type.uint1"}})}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_row"},
                                                 {"name", "LocalArrayPointerRow"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{8}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.byte_pointer"},
                                                 {"elementCount", std::int64_t{1}}})}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_plane"},
                                                 {"name", "LocalArrayPointerPlane"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{16}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.pointer_row"},
                                                 {"elementCount", std::int64_t{2}}})}})));
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.local_array.pointer_grid"},
                                                 {"name", "LocalArrayPointerGrid"},
                                                 {"kind", "array"},
                                                 {"size", std::int64_t{496}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"elementTypeId", "type.rpc.local_array.pointer_plane"},
                                                 {"elementCount", std::int64_t{31}}})}})));
    for (const auto type_id : {std::string_view{"type.rpc.local_array.byte_pointer"},
                               std::string_view{"type.rpc.local_array.pointer_row"},
                               std::string_view{"type.rpc.local_array.pointer_plane"},
                               std::string_view{"type.rpc.local_array.pointer_grid"}})
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", std::string{type_id}},
                    {"role", "declaration"}, {"relativePath", "types/rpc-local-array.h"}})));
    const auto retyped = function_source_rpc_when_ready(
        service(), "source/setSymbolType",
        object({{"symbolId", local_id}, {"newTypeId", "type.rpc.local_array.pointer_grid"},
                {"targetKind", "local"}}), function_id);
    EXPECT_EQ(retyped.at("entityId").string(), local_id);

    const auto typed_source =
        decompiler_get_when_ready(service(), function_id).at("source").string();
    EXPECT_NE(typed_source.find("uint1 *arrayScratch[31][2][1];"), std::string::npos) << typed_source;
    // The coordinator publishes the changed declaration after its decompilation phase; inspect the file only after
    // the one owning source-file task has completed.
    static_cast<void>(wait_for_function_source_files(function_id));
    std::ifstream published_source_file{source_path, std::ios::binary};
    ASSERT_TRUE(published_source_file.is_open()) << source_path;
    const std::string published_source{std::istreambuf_iterator<char>{published_source_file},
                                       std::istreambuf_iterator<char>{}};
    EXPECT_NE(published_source.find("uint1 *arrayScratch[31][2][1];"), std::string::npos) << published_source;
    EXPECT_NE(published_source.find("#include \"types/rpc-local-array.h\""), std::string::npos)
        << "The generated materialized-array wrapper declarations are owned by this type header:\n"
        << published_source;
    const auto final_map = source_map_when_ready(service(), object({{"documentPath", source_path}}), function_id);
    const auto final_type_range = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("entityId").string() == local_id &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(final_type_range, final_map.at("entries").array().end()) << final_map.stringify();
    const auto grid_range = final_type_range->at("range");
    const auto resolved_grid_type = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path},
                           {"line", grid_range.at("startLine")},
                           {"character", grid_range.at("startCharacter")}}), function_id);
    ASSERT_FALSE(resolved_grid_type.is_null()) << final_map.stringify();
    EXPECT_EQ(resolved_grid_type.at("entityId").string(), local_id);
    EXPECT_EQ(resolved_grid_type.at("editTarget").string(), "type") << resolved_grid_type.stringify();
}

/// Verifies a widened mapped type does not leak into another local that reuses part of its stack range.
/// The synthetic artifact changes the selected HighSymbol's storage size while retaining its first-use address;
/// the overlapping local has a distinct first-use scope and must keep its original scalar declaration.
TEST(GeneratedFunctionArtifactBuilderTests, MappedLocalTypeOverrideRespectsFirstUseScope) {
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"function.typed_stack_locals"},
                                     core::Address{core::AddressSpaceId{"ram"}, 0x1000U}};
    function.name = "typed_stack_locals";

    core::Decompilation decompilation;
    decompilation.c_source = "int4 typed_stack_locals() {\n  int4 ped;\n  int4 other;\n  return other;\n}\n";
    decompilation.varnode_provenance = {
        core::DecompilationVarnodeProvenance{.create_index = 1U,
                                             .space = "stack",
                                             .offset = 0x10U,
                                             .size = 8U,
                                             .high_variable_name = "ped",
                                             .stable_symbol_identity = "mapped.stack.16.8.ram.4096",
                                             .symbol_first_use_address = 0x1000U},
        core::DecompilationVarnodeProvenance{.create_index = 2U,
                                             .space = "stack",
                                             .offset = 0x14U,
                                             .size = 4U,
                                             .high_variable_name = "other",
                                             .stable_symbol_identity = "mapped.stack.20.4.ram.4112",
                                             .symbol_first_use_address = 0x1010U},
    };

    std::vector<core::DataTypeDescriptor> data_types{
        core::DataTypeDescriptor{.id = "type.Ped",
                                 .name = "Ped",
                                 .kind = core::DataTypeKind::structure,
                                 .size = 8U,
                                 .alignment = 4U},
    };
    std::vector<core::DataObject> data_objects;
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::pair<std::string, std::string>> global_renames;
    std::map<std::string, std::pair<std::string, std::string>> function_renames;
    std::map<std::string, std::string> global_type_overrides;
    const auto selected_id = function.key.entity.value() + ".local.mapped.stack.16.4.ram.4096";
    std::map<std::string, std::string> local_type_overrides{{selected_id, "type.Ped"}};
    core::VariableDescription selected_binding;
    selected_binding.id = core::EntityId{selected_id};
    selected_binding.name = "ped";
    selected_binding.type = core::DataTypeId{"type.Ped"};
    selected_binding.storage.pieces.emplace_back("stack", 0x10U, 8U);
    selected_binding.first_use_address = 0x1000U;
    std::map<std::string, core::VariableDescription> local_variable_type_bindings{{selected_id, selected_binding}};
    std::map<std::string, std::string> global_symbol_names;
    std::map<std::string, std::string> parameter_symbol_names;
    std::map<std::string, std::string> local_symbol_names{{selected_id, "ped"}};

    const recode::services::source_materialization::SourceMaterializationService materialization_service;
    const recode::runtime::rpc::service::source::GeneratedFunctionArtifactBuildContext context{
        .materialization_service = std::addressof(materialization_service),
        .data_types = data_types,
        .data_objects = data_objects,
        .variable_renames = variable_renames,
        .global_renames = global_renames,
        .function_renames = function_renames,
        .global_type_overrides = global_type_overrides,
        .local_type_overrides = local_type_overrides,
        .local_variable_type_bindings = local_variable_type_bindings,
        .global_symbol_names = global_symbol_names,
        .parameter_symbol_names = parameter_symbol_names,
        .local_symbol_names = local_symbol_names,
        .signature_for_source = [](const auto&, std::string_view, bool)
            -> std::optional<core::SourceMaterializationFunctionSignatureRecovery> {
            return std::nullopt;
        },
        .render_function_declaration = {},
        .type_name = [](std::string_view type_id) { return std::string{type_id}; },
        .called_functions = [](const auto&) { return std::vector<core::FunctionSnapshot>{}; },
        .function_source_relative_path =
            [](const auto& target, std::string_view extension) {
                return std::filesystem::path{target.name + std::string{extension}};
            },
        .function_source_name = [](const auto& target) { return target.name; },
        .append_declaration_entries = [](auto&, const auto&, const auto&, std::string_view, std::size_t) {},
    };
    const auto artifact =
        recode::runtime::rpc::service::source::GeneratedFunctionArtifactBuilder::build(function, decompilation,
                                                                                       context);

    EXPECT_NE(artifact.source.find("Ped ped;"), std::string::npos) << artifact.source;
    EXPECT_NE(artifact.source.find("int4 other;"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("Ped other;"), std::string::npos)
        << "A widened type's byte range must not claim a local from another first-use scope:\n"
        << artifact.source;
}

/// Verifies prototype search finds signature types and functions while bounding the returned page.
TEST_F(BackendServiceIntegrationTest, FunctionPrototypeSearchIsBackendFilteredAndBounded) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", signature_descriptor("type.rpc.search", "RpcSearchCallback")}}));
    ASSERT_EQ(created.at("entityId").string(), "type.rpc.search");

    const auto initial_options =
        service().handle("function/prototype/search", object({{"query", ""}, {"limit", std::int64_t{2}}}));
    ASSERT_EQ(initial_options.at("results").array().size(), 2U);
    EXPECT_TRUE(initial_options.at("hasMore").boolean());

    const auto type_matches =
        service().handle("function/prototype/search", object({{"query", "rpcsearch"}, {"limit", std::int64_t{25}}}));
    ASSERT_EQ(type_matches.at("results").array().size(), 1U);
    EXPECT_EQ(type_matches.at("results").array().front().at("kind").string(), "type");
    EXPECT_EQ(type_matches.at("results").array().front().at("id").string(), "type.rpc.search");

    const auto function_matches =
        service().handle("function/prototype/search", object({{"query", "fun_"}, {"limit", std::int64_t{1}}}));
    ASSERT_EQ(function_matches.at("results").array().size(), 1U);
    EXPECT_EQ(function_matches.at("results").array().front().at("kind").string(), "function");
    EXPECT_TRUE(function_matches.at("hasMore").boolean());

    const auto short_query = service().handle("function/prototype/search", object({{"query", "r"}}));
    EXPECT_TRUE(short_query.at("results").array().empty());
    EXPECT_FALSE(short_query.at("hasMore").boolean());
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/search",
                                    object({{"query", "function"}, {"limit", std::int64_t{0}}}));
        },
        -32602, "positive integer");
}

/// Verifies that a direct CALL maps to its rendered call expression and its local callee header is included.
/// The shared fixture keeps the call target inside the project so this protects agreement between lazy listing rows,
/// generated C dependencies, and the source map without treating the caller's own declaration as the call range.
TEST_F(BackendServiceIntegrationTest, GeneratedCallInstructionMapsToCallExpression) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto target_entry = fixture_function_entry("mutual_alpha");
    const auto function_id = function_id_for_pdb_name("mutual_beta");
    const auto target_function_id = function_id_for_pdb_name("mutual_alpha");
    telemetry::SpanCaptureScope captured_callee_resolution{"rpc.backend.source.called_functions"};
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", target_function_id}})));
    static_cast<void>(wait_for_function_source_files(target_function_id));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());
    const auto target_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", target_function_id, "declaration");
    });
    ASSERT_NE(target_header, source_tree.at("files").array().end());

    std::ifstream generated_file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto& functions = snapshot.at("functions").array();
    const auto function = std::ranges::find_if(
        functions, [&](const auto& candidate) { return candidate.at("id").string() == function_id; });
    ASSERT_NE(function, functions.end());
    // This suite shares one project between cases; wait for older source refreshes to release their listing scopes.
    wait_for_background_decompilation_to_drain();
    const auto instructions = service().handle("instructions/get", object({{"imageId", image_id()},
                                                                           {"startAddress", function->at("entry")},
                                                                           {"endAddress", function->at("end")},
                                                                           {"maxInstructions", std::int64_t{512}}}));

    const auto call_instruction = std::ranges::find_if(instructions.at("instructions").array(), [&](const auto& entry) {
        return entry.at("mnemonic").string() == "CALL" &&
               entry.at("operands").string().find(target_entry) != std::string::npos;
    });
    ASSERT_NE(call_instruction, instructions.at("instructions").array().end())
        << "fixture caller no longer contains the expected direct CALL; function=" << function->stringify()
        << "; listing=" << instructions.stringify();
    std::string callee_resolution_diagnostics;
    for (const auto& span : captured_callee_resolution.spans()) {
        callee_resolution_diagnostics += "\ncalled_functions outcome=" + span.outcome;
        for (const auto& attribute : span.attributes) {
            if (attribute.key != "recode.function.id" && attribute.key != "recode.function.instruction_source" &&
                attribute.key != "recode.function.body_instruction_count" &&
                attribute.key != "recode.function.called_function_count")
                continue;
            callee_resolution_diagnostics += " " + attribute.key + "=";
            std::visit(
                [&](const auto& value) {
                    using Value = std::remove_cvref_t<decltype(value)>;
                    if constexpr (std::is_same_v<Value, std::string>)
                        callee_resolution_diagnostics += value;
                    else if constexpr (std::is_same_v<Value, bool>)
                        callee_resolution_diagnostics += value ? "true" : "false";
                    else
                        callee_resolution_diagnostics += std::to_string(value);
                },
                attribute.value);
        }
    }
    EXPECT_NE(source.find("#include \"" + target_header->at("relativePath").string() + "\""), std::string::npos)
        << "Expected callee header: " << target_header->stringify() << "\n"
        << "Direct call listing row: " << call_instruction->stringify() << callee_resolution_diagnostics << "\n"
        << source;
    const auto instruction_mapping =
        std::ranges::find_if(source_map.at("instructionMappings").array(), [&](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& address) {
                return address.string() == call_instruction->at("address").string();
            });
        });
    ASSERT_NE(instruction_mapping, source_map.at("instructionMappings").array().end())
        << "direct CALL instruction has no generated source range";

    const auto mapped_source = source_text_for_range(source, instruction_mapping->at("range"));
    const auto target_function =
        service().handle("function/get", object({{"functionId", function_id_for_pdb_name("mutual_alpha")}}));
    EXPECT_NE(mapped_source.find(target_function.at("name").string() + "("), std::string::npos) << mapped_source;
    EXPECT_EQ(mapped_source.find("#include"), std::string::npos) << mapped_source;
}

/// Verifies the generated eight-argument fixture function and header omit the unknown ABI marker.
TEST_F(BackendServiceIntegrationTest, GeneratedRuntimePatchFunctionHasNoDefaultConventionToken) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("snapshot_eight_argument_caller");
    const auto source_tree = wait_for_generated_source_tree();
    const auto& files = source_tree.at("files").array();
    const auto source_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    const auto header_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
    });
    ASSERT_NE(source_file, files.end());
    ASSERT_NE(header_file, files.end());

    /// Reads one generated artifact so the assertion covers the persisted source consumed by Edit Function.
    const auto read_artifact = [](const std::string& path) {
        std::ifstream generated_file(path, std::ios::binary);
        if (!generated_file)
            throw std::runtime_error("Unable to read generated runtime-patch artifact: " + path);
        return std::string{std::istreambuf_iterator<char>(generated_file), std::istreambuf_iterator<char>()};
    };
    const auto source = read_artifact(source_file->at("absolutePath").string());
    const auto header = read_artifact(header_file->at("absolutePath").string());
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_name = function.at("name").string();
    const auto declaration_position = [&](std::string_view text) {
        for (auto position = text.find(function_name); position != std::string_view::npos;
             position = text.find(function_name, position + 1U)) {
            const auto after_name = text.find_first_not_of(" \t\r\n", position + function_name.size());
            if (after_name != std::string_view::npos && text[after_name] == '(')
                return position;
        }
        return std::string_view::npos;
    };
    const auto source_signature_position = declaration_position(source);
    const auto header_signature_position = declaration_position(header);
    ASSERT_NE(source_signature_position, std::string::npos) << source;
    ASSERT_NE(header_signature_position, std::string::npos) << header;
    const auto source_signature_line_start = source.rfind('\n', source_signature_position);
    const auto source_signature_start = source_signature_line_start == std::string::npos
                                            ? 0U
                                            : source_signature_line_start + 1U;
    const auto source_signature_end = source.find_first_of(";{", source_signature_position);
    const auto header_signature_line_start = header.rfind('\n', header_signature_position);
    const auto header_signature_start = header_signature_line_start == std::string::npos
                                            ? 0U
                                            : header_signature_line_start + 1U;
    const auto header_signature_end = header.find_first_of(";{", header_signature_position);
    const auto source_signature = source.substr(
        source_signature_start,
        source_signature_end == std::string::npos ? std::string::npos : source_signature_end - source_signature_start);
    const auto header_signature = header.substr(
        header_signature_start,
        header_signature_end == std::string::npos ? std::string::npos : header_signature_end - header_signature_start);

    EXPECT_EQ(source_signature.find("default"), std::string::npos) << source_signature;
    EXPECT_EQ(header_signature.find("default"), std::string::npos) << header_signature;
    const auto callee_name = source.find("snapshot_eight_argument_callee");
    ASSERT_NE(callee_name, std::string::npos) << source;
    const auto callee_call_start = source.find_first_not_of(" \t\r\n", callee_name +
                                                                      std::string_view{"snapshot_eight_argument_callee"}.size());
    ASSERT_NE(callee_call_start, std::string::npos) << source;
    EXPECT_EQ(source[callee_call_start], '(') << source;
}

/// Verifies a global type overlay leaves the canonical Listing model intact without materializing all instructions.
TEST_F(BackendServiceIntegrationTest, GlobalTypeOverlaySkipsFullListingMaterialization) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto& files = source_tree.at("files").array();
    const auto global_id = global_id_for_export("engine_state");
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(function_file, files.end());
    const auto global_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "global", global_id, "declaration");
    });
    ASSERT_NE(global_file, files.end());
    const auto source_map = service().handle(
        "source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    const auto global = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id;
    });
    ASSERT_NE(global, source_map.at("entries").array().end());
    const auto image = image_id();

    // A selected global type should resolve through its one generic file membership.
    const auto typed_global_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                    std::chrono::system_clock::now().time_since_epoch())
                                                    .count();
    const auto typed_global = service().handle(
        "source/setSymbolType",
        object({{"symbolId", global_id}, {"typeId", "type.player_kind"}, {"targetKind", "global"}}));
    ASSERT_EQ(typed_global.at("entityId").string(), global_id);
    const auto global_file_layout =
        service().handle("source/file/get", object({{"relativePath", global_file->at("relativePath")}}));
    static_cast<void>(wait_for_source_file_regeneration(service(), global_file_layout.at("fileId").string(),
                                                        typed_global_requested_unix_ms));
    const auto marker = "// <recode-global id=\"" + global_id + "\">";
    std::optional<std::pair<std::int64_t, std::string>> selected_declaration;
    {
        std::ifstream global_header(global_file->at("absolutePath").string(), std::ios::binary);
        ASSERT_TRUE(global_header);
        std::int64_t line_number{};
        std::string line;
        while (std::getline(global_header, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line == marker) {
                if (!std::getline(global_header, line))
                    break;
                ++line_number;
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                selected_declaration.emplace(line_number, line);
                break;
            }
            ++line_number;
        }
    }
    ASSERT_TRUE(selected_declaration);
    JsonValue selected_global_map{nullptr};
    {
        telemetry::SpanCaptureScope captured_selected_map;
        selected_global_map = service().handle(
            "source/map",
            object({{"documentPath", global_file->at("absolutePath")},
                    {"globalId", global_id},
                    {"globalLine", selected_declaration->first},
                    {"globalDeclarationText", selected_declaration->second}}));
        const auto selected_span = std::ranges::find(captured_selected_map.spans(), "rpc.source.map",
                                                     &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(selected_span, captured_selected_map.spans().end());
        const auto lookup = std::ranges::find_if(selected_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.rpc.source.map.global_declaration_lookup";
        });
        ASSERT_NE(lookup, selected_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::string>(lookup->value));
        EXPECT_EQ(std::get<std::string>(lookup->value), "cursor_line_hint");
    }
    const auto selected_type = std::ranges::find_if(selected_global_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(selected_type, selected_global_map.at("entries").array().end());
    EXPECT_EQ(selected_type->at("typeId").string(), "type.player_kind");
    EXPECT_EQ(selected_type->at("definitionTypeId").string(), "type.player_kind");
    ASSERT_TRUE(selected_type->find("definitionTypePath"));
    EXPECT_EQ(selected_type->at("definitionTypePath").string(), "types/player.h");
    const auto selected_type_range = selected_type->at("range");
    const auto resolved_selected_type = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", global_file->at("absolutePath")},
                {"line", selected_type_range.at("startLine").integer()},
                {"character", selected_type_range.at("startCharacter")},
                {"globalId", global_id},
                {"globalDeclarationText", selected_declaration->second}}));
    ASSERT_FALSE(resolved_selected_type.is_null());
    EXPECT_EQ(resolved_selected_type.at("definitionTypeId").string(), "type.player_kind");
    EXPECT_EQ(resolved_selected_type.at("definitionTypePath").string(), "types/player.h");
    const auto restore_selected_global = service().handle(
        "source/setSymbolType",
        object({{"symbolId", global_id}, {"typeId", "type.uint4"}, {"targetKind", "global"}}));
    EXPECT_EQ(restore_selected_global.at("entityId").string(), global_id);

    const auto before = service().handle("listing/info", object({{"imageId", image}}));
    const auto changed_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                               std::chrono::system_clock::now().time_since_epoch())
                                               .count();
    const auto changed = [&] {
        recode::observability::telemetry::SpanCaptureScope captured_assignment;
        const auto result = service().handle(
            "source/setSymbolType",
            object({{"symbolId", global_id}, {"typeId", "type.uint8"}, {"targetKind", "global"}}));
        // A source-only overlay must not reconstruct the address-sorted model used by Listing RPCs.
        EXPECT_EQ(std::ranges::count_if(captured_assignment.spans(), [](const auto& span) {
                      return span.name == "projection.listing.compatibility_materialize";
                  }),
                  0U);
        EXPECT_EQ(std::ranges::count_if(captured_assignment.spans(), [](const auto& span) {
                      return span.name == "source.tree" || span.name == "source.type_dependents.invalidate";
                  }),
                  0U);
        return result;
    }();
    EXPECT_EQ(changed.at("entityId").string(), global_id);
    EXPECT_TRUE(changed.at("changedFiles").array().empty());
    EXPECT_TRUE(std::ranges::any_of(changed.at("invalidatedFiles").array(),
                                    [&](const auto& path) {
                                        return path.string() == global_file->at("relativePath").string();
                                    }));
    EXPECT_TRUE(changed.at("publicationPending").boolean());
    static_cast<void>(wait_for_source_file_regeneration(service(), global_file->at("fileId").string(),
                                                        changed_requested_unix_ms));
    recode::observability::telemetry::SpanCaptureScope captured_background_refresh;
    const auto refreshed_tree = service().handle("source/tree", object({{"backgroundGeneration", true}}));
    // The extension reloads metadata after source/changed; a stale generation revision must not decompile the
    // whole project while that follow-up RPC owns the serialized backend dispatcher.
    EXPECT_EQ(std::ranges::count_if(captured_background_refresh.spans(), [](const auto& span) {
                  return span.name == "decompiler.request";
              }),
              0U);
    EXPECT_EQ(refreshed_tree.at("sourceVersion").integer(), changed.at("sourceVersion").integer());
    const auto updated_global_map =
        service().handle("source/map", object({{"documentPath", global_file->at("absolutePath")}}));
    const auto updated_global_type = std::ranges::find_if(updated_global_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(updated_global_type, updated_global_map.at("entries").array().end());
    EXPECT_EQ(updated_global_type->at("typeId").string(), "type.uint8");
    const auto updated_function_map = source_map_when_ready(
        service(), object({{"documentPath", function_file->at("absolutePath")}}), function_id);
    const auto updated_function_global_type =
        std::ranges::find_if(updated_function_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id;
        });
    ASSERT_NE(updated_function_global_type, updated_function_map.at("entries").array().end());
    EXPECT_EQ(updated_function_global_type->at("typeId").string(), "type.uint8");
    const auto after = service().handle("listing/info", object({{"imageId", image}}));
    EXPECT_EQ(after.at("version").integer(), before.at("version").integer());

    // The suite reuses its project, so restore the fixture's original global type after this regression.
    const auto restored = service().handle(
        "source/setSymbolType",
        object({{"symbolId", global_id}, {"typeId", "type.uint4"}, {"targetKind", "global"}}));
    EXPECT_EQ(restored.at("entityId").string(), global_id);
    static_cast<void>(wait_for_source_file_regeneration(service(), global_file->at("fileId").string()));
    const auto restored_global_map =
        service().handle("source/map", object({{"documentPath", global_file->at("absolutePath")}}));
    const auto restored_global_type = std::ranges::find_if(restored_global_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(restored_global_type, restored_global_map.at("entries").array().end());
    EXPECT_EQ(restored_global_type->at("typeId").string(), "type.uint4");

}

/// Verifies moving a global republishes only its indexed function users with the new include path.
TEST_F(BackendServiceIntegrationTest, GlobalLocationMoveRegeneratesDependentImplementationIncludes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/tree", object({})));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto materialized_tree = wait_for_function_source_files(function_id);
    const auto function_file = std::ranges::find_if(materialized_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(function_file, materialized_tree.at("files").array().end());

    const auto global_id = global_id_for_export("engine_state");
    const auto dependency_id = global_dependency_id_for_export("engine_state");
    const auto global_dependents = service().handle(
        "function/dependents",
        object({{"entityKind", "globalSymbol"}, {"entityId", dependency_id}, {"limit", std::int64_t{500}}}));
    EXPECT_TRUE(std::ranges::any_of(global_dependents.at("functions").array(), [&](const auto& id) {
        return id.string() == function_id;
    })) << global_dependents.stringify();
    const auto global_before = service().handle("global/get", object({{"globalId", global_id}}));
    const auto original_path = global_before.at("relativePath").string();
    const auto original_definition_path = global_before.at("definitionPath").string();
    ASSERT_FALSE(original_path.empty());
    ASSERT_FALSE(original_definition_path.empty());
    const std::string moved_path{"shared/globals/engine_state.h"};
    const auto location_params = [&](std::string_view path) {
        return object({{"entityKind", "global"}, {"entityId", global_id}, {"role", "declaration"},
                       {"relativePath", std::string{path}}});
    };
    struct GlobalLocationRestore final {
        std::function<void()> restore;
        ~GlobalLocationRestore() {
            restore();
        }
    } restore_global_location{[&] {
        try {
            static_cast<void>(service().handle(
                "source/entity/location/set",
                object({{"entityKind", "global"}, {"entityId", global_id}, {"role", "definition"},
                        {"relativePath", original_definition_path}})));
            static_cast<void>(service().handle("source/entity/location/set", location_params(original_path)));
        } catch (...) {
        }
    }};

    JsonValue moved{nullptr};
    {
        telemetry::SpanCaptureScope captured_reference_lookup{std::initializer_list<std::string_view>{
            "source.provider.reference_target_function_users"}};
        moved = service().handle("source/entity/location/set", location_params(moved_path));
        const auto provider_span = std::ranges::find(
            captured_reference_lookup.spans(), "source.provider.reference_target_function_users",
            &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(provider_span, captured_reference_lookup.spans().end());
        const auto reference_count = std::ranges::find_if(provider_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.source.provider.reference_targets.reference_count";
        });
        ASSERT_NE(reference_count, provider_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(reference_count->value));
        EXPECT_LE(std::get<std::int64_t>(reference_count->value), 50'000);
    }
    EXPECT_EQ(service().handle("global/get", object({{"globalId", global_id}})).at("relativePath").string(),
              moved_path) << moved.stringify();
    static_cast<void>(service().handle("source/tree", object({})));
    EXPECT_EQ(service().handle("global/get", object({{"globalId", global_id}})).at("relativePath").string(),
              moved_path) << "Source-tree regeneration must keep a user-moved global in its current owner file";
    const auto new_global_file = project_root_ / "recode" / std::filesystem::path{moved_path};
    const auto old_global_file = project_root_ / "recode" / std::filesystem::path{original_path};
    std::ifstream new_global_input{new_global_file, std::ios::binary};
    ASSERT_TRUE(new_global_input) << new_global_file.string();
    const std::string new_global_text{std::istreambuf_iterator<char>{new_global_input},
                                      std::istreambuf_iterator<char>{}};
    const auto global_marker = "// <recode-global id=\"" + global_id + "\">";
    const auto marker_position = new_global_text.find(global_marker);
    EXPECT_NE(marker_position, std::string::npos);
    const auto declaration_start = new_global_text.find('\n', marker_position);
    ASSERT_NE(declaration_start, std::string::npos);
    const auto declaration_end = new_global_text.find('\n', declaration_start + 1U);
    ASSERT_NE(declaration_end, std::string::npos);
    const auto declaration_text = new_global_text.substr(declaration_start + 1U,
                                                         declaration_end - declaration_start - 1U);
    const auto global_name_position = declaration_text.find(global_before.at("name").string());
    ASSERT_NE(global_name_position, std::string::npos) << declaration_text;
    const auto moved_global_line = static_cast<std::int64_t>(
        std::ranges::count(new_global_text.begin(), new_global_text.begin() + declaration_start + 1U, '\n'));
    const auto resolved_moved_global = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", new_global_file.string()}, {"line", moved_global_line},
                {"character", static_cast<std::int64_t>(global_name_position)}, {"globalId", global_id},
                {"globalDeclarationText", declaration_text}}));
    ASSERT_FALSE(resolved_moved_global.is_null());
    EXPECT_EQ(resolved_moved_global.at("entityId").string(), global_id);
    EXPECT_EQ(resolved_moved_global.at("entityType").string(), "global");
    EXPECT_EQ(resolved_moved_global.at("editTarget").string(), "name");
    new_global_input.close();
    std::ifstream old_global_input{old_global_file, std::ios::binary};
    ASSERT_TRUE(old_global_input) << old_global_file.string();
    const std::string old_global_text{std::istreambuf_iterator<char>{old_global_input},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_EQ(old_global_text.find("// <recode-global id=\"" + global_id + "\">"), std::string::npos);
    old_global_input.close();

    std::ifstream function_source{function_file->at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(function_source);
    const std::string function_text{std::istreambuf_iterator<char>{function_source},
                                    std::istreambuf_iterator<char>{}};
    function_source.close();
    EXPECT_NE(function_text.find("#include \"" + moved_path + "\""), std::string::npos) << function_text;
    const auto& changed_files = moved.at("changedFiles").array();
    EXPECT_TRUE(std::ranges::any_of(changed_files, [&](const auto& file) {
        return file.is_string() && file.string() == function_file->at("relativePath").string();
    })) << moved.stringify();

    const auto restored = service().handle("source/entity/location/set", location_params(original_path));
    EXPECT_EQ(service().handle("global/get", object({{"globalId", global_id}})).at("relativePath").string(),
              original_path);
    EXPECT_TRUE(std::ranges::any_of(restored.at("changedFiles").array(), [&](const auto& file) {
        return file.is_string() && file.string() == function_file->at("relativePath").string();
    })) << restored.stringify();
}

/// Verifies an optional declaration binding remains absent after a targeted source refresh is queued.
TEST_F(BackendServiceIntegrationTest, FunctionDeclarationCanBeDisabled) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto clear_declaration = [&] {
        return service().handle("source/entity/location/set",
                                object({{"entityKind", "function"}, {"entityId", function_id},
                                        {"role", "declaration"}, {"relativePath", ""}}));
    };

    expect_rpc_error(
        [&] {
            static_cast<void>(service().handle(
                "source/entity/location/set",
                object({{"entityKind", "function"}, {"entityId", function_id},
                        {"role", "definition"}, {"relativePath", ""}})));
        },
        -32602, "definition path must not be empty");

    const auto before = service().handle("function/get", object({{"functionId", function_id}}));
    const auto previous_header = before.at("sourceFiles").at("declarationPath").string();
    const auto removed = clear_declaration();
    EXPECT_TRUE(removed.at("fileId").string().empty());
    const auto definition_only = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_TRUE(definition_only.at("sourceFiles").at("declarationPath").string().empty());
    const auto definition_path = definition_only.at("sourceFiles").at("definitionPath").string();
    ASSERT_FALSE(definition_path.empty());
    const auto definition_file = project_root_ / "recode" / definition_path;
    const auto read_definition = [&] {
        std::ifstream input{definition_file, std::ios::binary};
        EXPECT_TRUE(input) << definition_file.string();
        return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    };
    const auto no_declaration_include = [&](const std::string& source) {
        return previous_header.empty() ||
               source.find("#include \"" + previous_header + "\"") == std::string::npos;
    };
    EXPECT_TRUE(no_declaration_include(read_definition()));

    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto refreshed = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_TRUE(refreshed.at("sourceFiles").at("declarationPath").string().empty());
    EXPECT_EQ(refreshed.at("sourceFiles").at("definitionPath").string(), definition_path);
    EXPECT_TRUE(no_declaration_include(read_definition()));

    // The integration fixture is shared by the remaining tests; restore a usable declaration owner so later source
    // inventory and navigation cases do not inherit this test's intentional header-disabled state.
    auto header_to_restore = previous_header;
    if (header_to_restore.empty()) {
        auto fallback_header = std::filesystem::path{definition_path};
        fallback_header.replace_extension(".h");
        header_to_restore = fallback_header.generic_string();
    }
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "function"}, {"entityId", function_id}, {"role", "declaration"},
                {"relativePath", header_to_restore}})));
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto restored = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(restored.at("sourceFiles").at("declarationPath").string(), header_to_restore);
}

/// Verifies a function move updates both role owners and refresh republishes only at those assigned paths.
TEST_F(BackendServiceIntegrationTest, FunctionLocationMoveRefreshesAtAssignedFiles) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    // The location move must rebuild the existing source from its durable native input. Source-tree membership
    // alone can outlive an index artifact after background publication, so establish the artifact precondition first.
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(service().handle("source/tree", object({})));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto tree = wait_for_function_source_files(function_id);
    const auto find_role_path = [&](std::string_view role) {
        const auto found = std::ranges::find_if(tree.at("files").array(), [&](const auto& file) {
            const auto definition = role == "definition";
            return file.at("kind").string() == (definition ? "implementation" : "header") &&
                   source_file_has_member(file, "function", function_id, role);
        });
        return found == tree.at("files").array().end() ? std::string{} : found->at("relativePath").string();
    };
    const auto original_source = find_role_path("definition");
    const auto original_header = find_role_path("declaration");
    ASSERT_FALSE(original_source.empty());
    ASSERT_FALSE(original_header.empty());

    constexpr std::string_view moved_source{"functions/custom/filler_engine_a.cpp"};
    constexpr std::string_view moved_header{"functions/custom/filler_engine_a.h"};
    const auto set_location = [&](std::string_view role, std::string_view path) {
        return service().handle("source/entity/location/set",
                                object({{"entityKind", "function"}, {"entityId", function_id},
                                        {"role", std::string{role}}, {"relativePath", std::string{path}}}));
    };
    struct FunctionLocationRestore final {
        std::function<void()> restore;
        ~FunctionLocationRestore() {
            restore();
        }
    } restore_function_locations{[&] {
        try {
            static_cast<void>(set_location("definition", original_source));
            static_cast<void>(set_location("declaration", original_header));
        } catch (...) {
        }
    }};

    const auto generated_stem = std::filesystem::path{original_source}.stem().string();
    ASSERT_TRUE(generated_stem.starts_with("FUN_"));
    const auto assigned_source_path = "functions/manual/" + generated_stem + ".cpp";
    const auto assigned_header_path = "functions/manual/" + generated_stem + ".h";
    static_cast<void>(set_location("definition", assigned_source_path));
    static_cast<void>(set_location("declaration", assigned_header_path));
    const auto explicitly_assigned_tree = wait_for_function_source_files(function_id);
    const auto assigned_source = std::ranges::find_if(
        explicitly_assigned_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    const auto assigned_header = std::ranges::find_if(
        explicitly_assigned_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
    });
    ASSERT_NE(assigned_source, explicitly_assigned_tree.at("files").array().end());
    ASSERT_NE(assigned_header, explicitly_assigned_tree.at("files").array().end());
    EXPECT_EQ(assigned_source->at("relativePath").string(), assigned_source_path);
    EXPECT_EQ(assigned_header->at("relativePath").string(), assigned_header_path);
    EXPECT_TRUE(std::filesystem::is_regular_file(project_root_ / "recode" / assigned_source_path));
    EXPECT_TRUE(std::filesystem::is_regular_file(project_root_ / "recode" / assigned_header_path));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / original_source));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / original_header));

    static_cast<void>(set_location("definition", moved_source));
    static_cast<void>(set_location("declaration", moved_header));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto moved_source_path = project_root_ / "recode" / moved_source;
    const auto moved_header_path = project_root_ / "recode" / moved_header;
    ASSERT_TRUE(std::filesystem::is_regular_file(moved_source_path));
    ASSERT_TRUE(std::filesystem::is_regular_file(moved_header_path));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / original_source));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / original_header));

    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto refreshed_tree = wait_for_function_source_files(function_id);
    const auto moved_file = std::ranges::find_if(refreshed_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(moved_file, refreshed_tree.at("files").array().end());
    EXPECT_EQ(moved_file->at("relativePath").string(), moved_source);
    EXPECT_TRUE(std::filesystem::is_regular_file(moved_source_path));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / original_source));

    const auto declaration_removed = set_location("declaration", "");
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto definition_only_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_TRUE(definition_only_metadata.at("sourceFiles").at("declarationPath").string().empty());
    EXPECT_FALSE(std::filesystem::exists(moved_header_path));
    EXPECT_TRUE(std::ranges::any_of(declaration_removed.at("removedFiles").array(), [&](const auto& path) {
        return path.is_string() && path.string() == moved_header;
    })) << declaration_removed.stringify();
    const auto read_definition_only_source = [&] {
        std::ifstream input{moved_source_path, std::ios::binary};
        EXPECT_TRUE(input) << moved_source_path.string();
        return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    };
    EXPECT_EQ(read_definition_only_source().find("#include \"" + std::string{moved_header} + "\""),
              std::string::npos);

    // A durable re-decompilation publication must retain the explicit absence of a declaration header.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto definition_only_tree = service().handle("source/tree", object({}));
    EXPECT_FALSE(std::ranges::any_of(definition_only_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
    })) << definition_only_tree.stringify();
    EXPECT_TRUE(service().handle("function/get", object({{"functionId", function_id}}))
                    .at("sourceFiles").at("declarationPath").string().empty());
    EXPECT_EQ(read_definition_only_source().find("#include \"" + std::string{moved_header} + "\""),
              std::string::npos);
}

/// Verifies global declarations, per-function imports, and rename propagation across every use.
TEST_F(BackendServiceIntegrationTest, GeneratedGlobalRenamePropagatesAcrossFunctions) {
    // Other integration cases share this service and can leave generated-source overlays or queued tasks behind.
    // Start from a fresh project root so reference discovery is validated against this scenario's own artifacts.
    const auto closed = service().handle("project/close", object({}));
    ASSERT_EQ(closed.at("state").string(), "closed");
    reopen_after_close();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    static_cast<void>(service().handle("source/tree", object({})));
    // Publish shared headers first, then request only the three fixture functions whose global uses this case checks.
    const std::array<std::string_view, 3> dependent_function_names{
        "filler_engine_a", "filler_engine_c", "filler_engine_d"};
    for (const auto function_name : dependent_function_names) {
        const auto dependent_function_id = function_id_for_export(function_name);
        static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", dependent_function_id}})));
        const auto materialized_tree = wait_for_function_source_files(dependent_function_id);
        const auto materialized_source = std::ranges::find_if(
            materialized_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", dependent_function_id, "definition");
            });
        ASSERT_NE(materialized_source, materialized_tree.at("files").array().end());
        ASSERT_TRUE(materialized_source->at("materialized").boolean()) << materialized_source->stringify();
    }
    auto indexing_status = service().handle("taskQueue/status", object({}));
    const auto indexing_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    while ((!indexing_status.at("backfill").at("enumerationComplete").boolean() ||
            !indexing_status.at("decompilationWork").at("ready").boolean()) &&
           std::chrono::steady_clock::now() < indexing_deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
        indexing_status = service().handle("taskQueue/status", object({}));
    }
    ASSERT_TRUE(indexing_status.at("backfill").at("enumerationComplete").boolean())
        << "The indexed function inventory must be ready before full MASM regeneration";
    ASSERT_TRUE(indexing_status.at("decompilationWork").at("ready").boolean())
        << "Function coverage must be reconciled before full MASM regeneration";
    const auto assembly_generation =
        service().handle("taskQueue/regenerateAllSources", object({{"masmOnly", true}}));
    const auto assembly_task_id = assembly_generation.at("taskId").integer();
    ASSERT_GT(assembly_task_id, 0);
    JsonValue assembly_runs{nullptr};
    std::string assembly_run_status;
    const auto assembly_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{180};
    while (std::chrono::steady_clock::now() < assembly_deadline) {
        assembly_runs = service().handle(
            "taskQueue/runs", object({{"taskId", assembly_task_id}, {"limit", std::int64_t{20}}}));
        if (!assembly_runs.at("runs").array().empty()) {
            const auto& run = assembly_runs.at("runs").array().front();
            assembly_run_status = run.at("status").string();
            if (assembly_run_status == "completed")
                break;
            if (assembly_run_status == "failed" || assembly_run_status == "cancelled" ||
                assembly_run_status == "superseded") {
                FAIL() << "Full MASM regeneration ended as " << assembly_run_status << ": " << run.stringify();
                return;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    }
    ASSERT_EQ(assembly_run_status, "completed")
        << "Full MASM regeneration did not finish: " << assembly_runs.stringify();
    const auto function_id = function_id_for_export("filler_engine_a");
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto source_tree = service().handle("source/tree", object({}));
    const auto& files = source_tree.at("files").array();
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(function_file, files.end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    const auto global_symbol =
        std::ranges::find_if(source_map.at("entries").array(), [&engine_state_symbol_id](const auto& entry) {
            return entry.at("entityType").string() == "global" &&
                   entry.at("entityId").string() == engine_state_symbol_id;
        });
    ASSERT_NE(global_symbol, source_map.at("entries").array().end());
    const auto global_id = global_symbol->at("entityId").string();
    const auto original_name = global_symbol->at("name").string();
    std::string original_type_id;
    EXPECT_FALSE(original_name.empty());
    EXPECT_EQ(global_id, engine_state_symbol_id);
    const auto type_catalog = service().handle("types/get", object({}));
    JsonValue symbol_references{nullptr};
    std::size_t type_declaration_event_read_count{};
    std::size_t type_catalog_page_count{};
    std::size_t type_header_map_count{};
    std::size_t global_function_header_map_count{};
    {
        telemetry::SpanCaptureScope captured_references{std::initializer_list<std::string_view>{
            "event_store.read_event", "rpc.source.map", "rpc.symbol.references",
            "rpc.symbol.references.function_documents", "storage.sqlite_entity_query.page"}};
        symbol_references = service().handle("symbol/references", object({{"symbolId", global_id}}));
        const auto first_source_map = std::ranges::find(captured_references.spans(), "rpc.source.map",
                                                        &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(first_source_map, captured_references.spans().end());
        for (auto span = captured_references.spans().begin(); span != first_source_map; ++span)
            type_declaration_event_read_count += span->name == "event_store.read_event" ? 1U : 0U;
        type_header_map_count = static_cast<std::size_t>(std::ranges::count_if(
            captured_references.spans(), [](const auto& span) { return span.name == "rpc.source.map"; }));
        type_catalog_page_count = static_cast<std::size_t>(std::ranges::count_if(
            captured_references.spans(), [](const auto& span) {
                if (span.name != "storage.sqlite_entity_query.page")
                    return false;
                return std::ranges::any_of(span.attributes, [](const auto& attribute) {
                    return attribute.key == "recode.project.model_enumeration.kind" &&
                           std::holds_alternative<std::int64_t>(attribute.value) &&
                           std::get<std::int64_t>(attribute.value) == 5;
                });
            }));
        const auto reference_span = std::ranges::find(captured_references.spans(), "rpc.symbol.references",
                                                      &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(reference_span, captured_references.spans().end());
        const auto reference_type_count = std::ranges::find_if(reference_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.rpc.symbol_references.type_count";
        });
        ASSERT_NE(reference_type_count, reference_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(reference_type_count->value));
        EXPECT_EQ(std::get<std::int64_t>(reference_type_count->value), 0);
        const auto function_documents = std::ranges::find(
            captured_references.spans(), "rpc.symbol.references.function_documents",
            &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(function_documents, captured_references.spans().end());
        const auto header_map_count = std::ranges::find_if(function_documents->attributes, [](const auto& attribute) {
            return attribute.key == "recode.rpc.symbol_references.function_header_map_count";
        });
        ASSERT_NE(header_map_count, function_documents->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(header_map_count->value));
        global_function_header_map_count =
            static_cast<std::size_t>(std::get<std::int64_t>(header_map_count->value));
    }
    // Descriptor inventory work is bounded by a few identity checks, not one point read per catalog type.
    EXPECT_LT(type_declaration_event_read_count, type_catalog.array().size())
        << type_declaration_event_read_count << " point reads for " << type_catalog.array().size() << " types";
    EXPECT_EQ(type_catalog_page_count, 0U)
        << "A global reference lookup must not enumerate unrelated data types";
    EXPECT_EQ(type_header_map_count, 1U)
        << "A global-symbol lookup should map the global header without rebuilding unrelated type headers";
    bool has_global_declaration = false;
    bool has_function_use = false;
    for (const auto& reference : symbol_references.array()) {
        ASSERT_TRUE(reference.find("isDeclaration"));
        if (reference.at("isDeclaration").boolean())
            has_global_declaration = true;
        if (reference.at("documentPath").string().ends_with(".cpp") && !reference.at("isDeclaration").boolean())
            has_function_use = true;
    }
    EXPECT_TRUE(has_global_declaration);
    EXPECT_TRUE(has_function_use) << symbol_references.stringify();
    EXPECT_EQ(global_function_header_map_count, 0U)
        << "A global variable cannot appear in a function declaration header";

    const auto player_type_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "type", "type.player_kind", "declaration") &&
               file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(player_type_file, files.end());
    JsonValue player_kind_references{nullptr};
    std::size_t player_kind_type_map_count{};
    std::size_t player_kind_function_artifact_count{};
    std::size_t player_kind_function_header_map_count{};
    {
        telemetry::SpanCaptureScope captured_type_references{std::initializer_list<std::string_view>{
            "rpc.source.map", "rpc.symbol.references.function_documents"}};
        player_kind_references = service().handle("symbol/references", object({{"symbolId", "type.player_kind"}}));
        player_kind_type_map_count = std::ranges::count_if(captured_type_references.spans(), [](const auto& span) {
            return span.name == "rpc.source.map";
        });
        const auto function_documents = std::ranges::find(
            captured_type_references.spans(), "rpc.symbol.references.function_documents",
            &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(function_documents, captured_type_references.spans().end());
        for (const auto& attribute : function_documents->attributes) {
            if (attribute.key == "recode.rpc.symbol_references.function_artifact_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                player_kind_function_artifact_count =
                    static_cast<std::size_t>(std::get<std::int64_t>(attribute.value));
            if (attribute.key == "recode.rpc.symbol_references.function_header_map_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                player_kind_function_header_map_count =
                    static_cast<std::size_t>(std::get<std::int64_t>(attribute.value));
        }
    }
    const auto player_kind_declaration = std::ranges::find_if(
        player_kind_references.array(), [](const auto& reference) {
            return reference.at("documentPath").string().ends_with("types/player.h") &&
                   reference.at("entityType").string() == "type" &&
                   reference.at("entityId").string() == "type.player_kind" &&
                   reference.at("isDeclaration").boolean();
        });
    EXPECT_NE(player_kind_declaration, player_kind_references.array().end()) << player_kind_references.stringify();
    const auto type_member_file_count = static_cast<std::size_t>(std::ranges::count_if(
        files, [](const auto& file) {
            return file.at("kind").string() == "header" && source_file_has_member(file, "type", "declaration");
        }));
    EXPECT_LT(player_kind_type_map_count, type_member_file_count + 1U)
        << "One type lookup should map only its declaration and shared headers that reference it";
    EXPECT_GT(player_kind_function_artifact_count, 0U);
    EXPECT_LT(player_kind_function_header_map_count, player_kind_function_artifact_count)
        << "Function headers that cannot reference the selected type should not be mapped";
    /// Selects the canonical shared header so this regression can inspect its declaration and rename update.
    const auto global_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "global", global_id, "declaration");
    });
    ASSERT_NE(global_file, files.end());
    const auto source_dependents = service().handle(
        "source/dependents",
        object({{"entityKind", "globalSymbol"},
                {"entityId", global_dependency_id_for_export("engine_state")},
                {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(source_dependents.at("sourceFiles").array(), [&](const auto& file) {
        return file.at("relativePath").string() == global_file->at("relativePath").string();
    })) << source_dependents.stringify();
    EXPECT_TRUE(std::ranges::any_of(source_dependents.at("sourceFiles").array(), [](const auto& file) {
        return file.at("relativePath").string().starts_with("asm/");
    })) << "The address-backed global dependency identity must include its MASM section part: "
        << source_dependents.stringify();
    EXPECT_EQ(source_dependents.at("pendingSourceFiles").integer(), 0);
    const auto section_function_dependents = service().handle(
        "source/dependents",
        object({{"entityKind", "function"}, {"entityId", function_id_for_export("callback_add")},
                {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(section_function_dependents.at("sourceFiles").array(), [](const auto& file) {
        return file.at("relativePath").string().starts_with("asm/");
    })) << "Function entities used by a section must resolve to its indexed part: "
        << section_function_dependents.stringify() << "; full MASM regeneration runs: " << assembly_runs.stringify();
    std::ifstream initial_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(initial_global_header);
    const std::string initial_global_contents((std::istreambuf_iterator<char>(initial_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(initial_global_contents.find("#include \"types/builtins.h\""), std::string::npos)
        << initial_global_contents;
    EXPECT_NE(initial_global_contents.find(original_name), std::string::npos) << initial_global_contents;
    initial_global_header.close();

    const auto global_header_path = global_file->at("absolutePath").string();
    const auto global_header_map = service().handle("source/map", object({{"documentPath", global_header_path}}));
    const auto& global_entries = global_header_map.at("entries").array();
    /// Finds the editable global identifier range that should activate rename/F2.
    const auto global_name_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "name";
    });
    /// Finds the editable declared-type range that should activate type assignment/context actions.
    const auto global_type_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(global_name_entry, global_entries.end());
    ASSERT_NE(global_type_entry, global_entries.end());
    original_type_id = global_type_entry->at("typeId").string();
    ASSERT_FALSE(original_type_id.empty()) << global_type_entry->stringify() << "\n" << initial_global_contents;
    const auto section_type_dependents = service().handle(
        "source/dependents",
        object({{"entityKind", "dataType"}, {"entityId", original_type_id}, {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(section_type_dependents.at("sourceFiles").array(), [](const auto& file) {
        return file.at("relativePath").string().starts_with("asm/");
    })) << "Data types used by a section must resolve to its indexed part: " << section_type_dependents.stringify()
        << "; full MASM regeneration runs: " << assembly_runs.stringify();
    const auto name_range = global_name_entry->at("range");
    const auto resolved_global_name =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", name_range.at("startLine")},
                                                         {"character", name_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_name.is_null());
    EXPECT_EQ(resolved_global_name.at("editTarget").string(), "name");
    const auto type_range = global_type_entry->at("range");
    const auto resolved_global_type =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", type_range.at("startLine")},
                                                         {"character", type_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_type.is_null());
    EXPECT_EQ(resolved_global_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_global_type.at("entityType").string(), "global");

    const auto type_mutation_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::system_clock::now().time_since_epoch())
                                                     .count();
    const auto type_mutation_started_at = std::chrono::steady_clock::now();
    const auto type_changed = service().handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", "type.uint8"}, {"targetKind", "global"}}));
    const auto type_mutation_elapsed = std::chrono::steady_clock::now() - type_mutation_started_at;
    EXPECT_EQ(type_changed.at("entityId").string(), global_id);
    EXPECT_LT(type_mutation_elapsed, std::chrono::seconds{5})
        << "Changing a global type must return after bounded mutation and queue admission";
    EXPECT_TRUE(type_changed.at("changedFiles").array().empty());
    EXPECT_TRUE(std::ranges::any_of(type_changed.at("invalidatedFiles").array(),
                                    [&](const auto& path) {
                                        return path.string() == global_file->at("relativePath").string();
                                    }));
    EXPECT_TRUE(type_changed.at("publicationPending").boolean());
    static_cast<void>(wait_for_source_file_regeneration(
        service(), global_file->at("fileId").string(), type_mutation_requested_unix_ms));
    const auto fanout_tasks = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(fanout_tasks.at("tasks").array(), [&](const auto& task) {
        return task.at("kind").string() == "source_refresh" && task.at("functionId").string().empty() &&
               task.at("updatedAtMs").integer() >= type_mutation_requested_unix_ms;
    })) << "A global edit should queue dependency fan-out work instead of enumerating its function users inline: "
       << fanout_tasks.stringify();
    std::ifstream typed_global_header(global_header_path, std::ios::binary);
    ASSERT_TRUE(typed_global_header);
    const std::string typed_global_contents((std::istreambuf_iterator<char>(typed_global_header)),
                                            std::istreambuf_iterator<char>());
    EXPECT_NE(typed_global_contents.find("extern uint8 " + original_name + ";"), std::string::npos)
        << typed_global_contents;
    typed_global_header.close();

    std::vector<std::pair<std::string, std::int64_t>> previous_source_runs;
    previous_source_runs.reserve(dependent_function_names.size());
    for (const auto function_name : dependent_function_names) {
        const auto dependent_function_id = function_id_for_export(function_name);
        previous_source_runs.emplace_back(dependent_function_id,
                                          latest_function_source_run_id(dependent_function_id));
    }
    const auto rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                              std::chrono::system_clock::now().time_since_epoch())
                                              .count();
    const auto rename_started_at = std::chrono::steady_clock::now();
    const std::string raw_renamed_global_name{"lo<l>"};
    const std::string cleaned_renamed_global_name{"lo_l"};
    telemetry::SpanCaptureScope captured_global_rename;
    const auto renamed = service().handle(
        "source/renameSymbol", object({{"symbolId", global_id}, {"newName", raw_renamed_global_name}}));
    const auto rename_elapsed = std::chrono::steady_clock::now() - rename_started_at;
    EXPECT_EQ(renamed.at("entityId").string(), global_id);
    EXPECT_LT(rename_elapsed, std::chrono::seconds{3})
        << "Renaming a global must return after bounded mutation and queue admission";
    EXPECT_EQ(std::ranges::count_if(captured_global_rename.spans(), [](const auto& span) {
                  return span.name == "source.project_metadata.snapshot";
              }),
              0U) << "A one-shard global rename must not reload project-wide type and symbol catalogs";
    EXPECT_EQ(std::ranges::count_if(captured_global_rename.spans(), [](const auto& span) {
                  if (span.name != "storage.sqlite_entity_query.page")
                      return false;
                  const auto kind = std::ranges::find_if(span.attributes, [](const auto& attribute) {
                      return attribute.key == "recode.project.model_enumeration.kind";
                  });
                  return kind != span.attributes.end() && std::holds_alternative<std::int64_t>(kind->value) &&
                         std::get<std::int64_t>(kind->value) ==
                             static_cast<std::int64_t>(core::contracts::ProjectModelEnumerationKind::data_types);
              }),
              0U) << "A global rename must resolve its indexed identity before enumerating data types";
    EXPECT_TRUE(renamed.at("changedFiles").array().empty());
    EXPECT_TRUE(std::ranges::any_of(renamed.at("invalidatedFiles").array(),
                                    [&](const auto& path) {
                                        return path.string() == global_file->at("relativePath").string();
                                    }));
    EXPECT_TRUE(renamed.at("publicationPending").boolean());
    const auto renamed_global_search = service().handle(
        "search/global", object({{"query", cleaned_renamed_global_name}, {"filter", "globals"},
                                  {"requestId", "global-rename-search"}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_global_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id &&
               result.at("name").string().ends_with(cleaned_renamed_global_name);
    })) << "Global rename must update the durable project symbol used by Global Search: "
        << renamed_global_search.stringify();
    EXPECT_EQ(renamed_global_search.stringify().find(raw_renamed_global_name), std::string::npos)
        << "Ordinary search results must not expose the original source spelling";
    static_cast<void>(wait_for_source_file_regeneration(
        service(), global_file->at("fileId").string(), rename_requested_unix_ms));
    const auto other_global_name = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("editTarget").string() == "name" &&
               entry.at("entityId").string() != global_id;
    });
    ASSERT_NE(other_global_name, global_entries.end()) << "The fixture must contain another generated global";
    expect_rpc_error(
        [&] {
            return service().handle("source/renameSymbol",
                                    object({{"symbolId", other_global_name->at("entityId").string()},
                                            {"newName", raw_renamed_global_name}}));
        },
        -32602, "already exists");
    std::ifstream renamed_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(renamed_global_header);
    const std::string renamed_global_contents((std::istreambuf_iterator<char>(renamed_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(renamed_global_contents.find("extern uint8 " + cleaned_renamed_global_name + ";"), std::string::npos)
        << renamed_global_contents;
    const auto renamed_global_marker = "// <recode-global id=\"" + global_id + "\">";
    const auto renamed_global_begin = renamed_global_contents.find(renamed_global_marker);
    ASSERT_NE(renamed_global_begin, std::string::npos) << renamed_global_contents;
    const auto renamed_global_end = renamed_global_contents.find("// </recode-global>", renamed_global_begin);
    ASSERT_NE(renamed_global_end, std::string::npos) << renamed_global_contents;
    const auto selected_global_declaration = std::string_view{renamed_global_contents}.substr(
        renamed_global_begin, renamed_global_end - renamed_global_begin);
    EXPECT_EQ(selected_global_declaration.find(original_name), std::string_view::npos)
        << selected_global_declaration;
    EXPECT_EQ(renamed_global_contents.find(raw_renamed_global_name), std::string::npos) << renamed_global_contents;
    renamed_global_header.close();
    for (const auto& [dependent_function_id, previous_run_id] : previous_source_runs)
        static_cast<void>(wait_for_function_source_task_after(dependent_function_id, previous_run_id));

    // Dependency coverage can still be building when the rename is accepted. Wait for the coordinator to publish
    // bounded progress, but do not make this integration case wait for every dependent function in the project.
    bool fanout_progress_observed{};
    JsonValue latest_fanout_diagnostics{JsonValue::Array{}};
    const auto fanout_progress_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    while (!fanout_progress_observed && std::chrono::steady_clock::now() < fanout_progress_deadline) {
        const auto current_fanout_tasks = service().handle(
            "taskQueue/list", object({{"taskKind", "source_refresh"}, {"limit", std::int64_t{100}}}));
        JsonValue::Array recent_fanout_tasks;
        for (const auto& task : current_fanout_tasks.at("tasks").array()) {
            if (task.at("kind").string() != "source_refresh" ||
                task.at("updatedAtMs").integer() < rename_requested_unix_ms)
                continue;
            if (recent_fanout_tasks.size() < 5U)
                recent_fanout_tasks.push_back(object({{"taskId", task.at("taskId")},
                                                      {"status", task.at("status")},
                                                      {"progressCompleted", task.at("progressCompleted")},
                                                      {"progressTotal", task.at("progressTotal")},
                                                      {"attemptCount", task.at("attemptCount")},
                                                      {"resultKey", task.at("resultKey")}}));
            const auto status = task.at("status").string();
            if (status == "failed" || status == "cancelled" || status == "superseded")
                FAIL() << "Global rename dependency fan-out ended as " << status << ": " << task.stringify();
            const auto progress_total = task.at("progressTotal").integer();
            const auto progress_completed = task.at("progressCompleted").integer();
            if (status == "completed" && progress_total > 0) {
                EXPECT_EQ(progress_completed, progress_total)
                    << "Terminal fan-out progress must count successful and failed child generations";
                fanout_progress_observed = true;
                break;
            }
            if (progress_total > 0) {
                EXPECT_LE(progress_completed, progress_total)
                    << "A running fan-out coordinator cannot report completion beyond its discovered work";
                fanout_progress_observed = true;
                break;
            }
        }
        latest_fanout_diagnostics = JsonValue{std::move(recent_fanout_tasks)};
        if (!fanout_progress_observed)
            std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
    ASSERT_TRUE(fanout_progress_observed)
        << "The dependency coordinator must publish bounded progress after dependency coverage is available; latest "
           "coordinators="
        << latest_fanout_diagnostics.stringify();

    // Every dependent function row is global work, so task history must not expose a coordinator owner link.
    for (const auto function_name : dependent_function_names) {
        const auto dependent_function_id = function_id_for_export(function_name);
        const auto function_tasks = service().handle(
            "taskQueue/list", object({{"functionIdPrefix", dependent_function_id}, {"limit", std::int64_t{100}}}));
        const auto function_task = std::ranges::find_if(function_tasks.at("tasks").array(), [&](const auto& task) {
            return task.at("kind").string() == "decompile_function" &&
                   task.at("functionId").string() == dependent_function_id;
        });
        ASSERT_NE(function_task, function_tasks.at("tasks").array().end()) << dependent_function_id;
        EXPECT_FALSE(function_task->find("parentTaskId"))
            << "A fan-out coordinator must not own shared function work: " << function_task->stringify();
    }
    const auto renamed_tree = service().handle("source/tree", object({}));
    for (const auto function_name : dependent_function_names) {
        const auto referenced_function = function_id_for_export(function_name);
        const auto referenced_file = std::ranges::find_if(renamed_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", referenced_function, "definition");
        });
        ASSERT_NE(referenced_file, renamed_tree.at("files").array().end()) << function_name;
        std::ifstream generated_source(referenced_file->at("absolutePath").string(), std::ios::binary);
        ASSERT_TRUE(generated_source) << "Unable to read generated source for " << function_name;
        const std::string source((std::istreambuf_iterator<char>(generated_source)), std::istreambuf_iterator<char>());
        EXPECT_NE(source.find("#include \"" + global_file->at("relativePath").string() + "\""), std::string::npos)
            << source;
        EXPECT_NE(source.find(cleaned_renamed_global_name), std::string::npos) << source;
        EXPECT_EQ(source.find(original_name), std::string::npos) << source;
        const auto updated_map =
            service().handle("source/map", object({{"documentPath", referenced_file->at("absolutePath")}}));
        EXPECT_TRUE(std::ranges::any_of(updated_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
                   entry.at("name").string() == cleaned_renamed_global_name;
        }));
    }

    // This suite shares one analyzed project, so restore the deliberately edited symbol before later source tests run.
    previous_source_runs.clear();
    for (const auto function_name : dependent_function_names) {
        const auto dependent_function_id = function_id_for_export(function_name);
        previous_source_runs.emplace_back(dependent_function_id,
                                          latest_function_source_run_id(dependent_function_id));
    }
    const auto restored_name =
        service().handle("source/renameSymbol", object({{"symbolId", global_id}, {"newName", original_name}}));
    EXPECT_EQ(restored_name.at("entityId").string(), global_id);
    const auto restored_type = service().handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", original_type_id}, {"targetKind", "global"}}));
    EXPECT_EQ(restored_type.at("entityId").string(), global_id);
    static_cast<void>(wait_for_source_file_regeneration(service(), global_file->at("fileId").string()));
    for (const auto& [dependent_function_id, previous_run_id] : previous_source_runs)
        static_cast<void>(wait_for_function_source_task_after(dependent_function_id, previous_run_id));

    // Regenerate shared headers after restoration: the bounded symbol cache may have evicted an older
    // artifact-only global that still has a durable file membership. Source-tree publication must repair that
    // membership and collapse declaration aliases before materialization.
    const auto restored_tree = service().handle("source/tree", object({}));
    const auto restored_global_file = std::ranges::find_if(
        restored_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" &&
                   source_file_has_member(file, "global", global_id, "declaration");
        });
    ASSERT_NE(restored_global_file, restored_tree.at("files").array().end());
    const auto restored_global_layout = service().handle(
        "source/file/get", object({{"relativePath", restored_global_file->at("relativePath")}}));
    std::set<std::pair<std::string, std::string>> global_member_roles;
    for (const auto& member : restored_global_layout.at("members").array()) {
        if (member.at("entityKind").string() != "global")
            continue;
        EXPECT_TRUE(global_member_roles.emplace(member.at("entityId").string(), member.at("role").string()).second)
            << member.stringify();
        EXPECT_NE(member.at("entityId").string(), "global.ram.0x140002130")
            << "An artifact-only declaration without a project symbol or current owner artifact must be pruned";
    }
}

/// Verifies complete-name renames update namespace ownership and simple function renames preserve the current path.
TEST_F(BackendServiceIntegrationTest, QualifiedEntityRenameAndSimpleRenamePreserveFunctionNamespace) {
    const auto closed = service().handle("project/close", object({}));
    ASSERT_EQ(closed.at("state").string(), "closed");
    reopen_after_close();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    static_cast<void>(service().handle("source/tree", object({})));

    const auto function_id = function_id_for_export("filler_engine_a");
    const auto function_rename = service().handle(
        "source/renameSymbol",
        object({{"symbolId", function_id}, {"newName", "qualified_edit_test::functions::filler_engine_a"}}));
    EXPECT_EQ(function_rename.at("entityId").string(), function_id);
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function.at("name").string(), "filler_engine_a");
    EXPECT_EQ(function.at("namespace").string(), "qualified_edit_test::functions");
    const auto simple_function_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", function_id}, {"newName", "renamed_filler_engine_a"}}));
    EXPECT_EQ(simple_function_rename.at("entityId").string(), function_id);
    const auto function_after_simple_rename = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function_after_simple_rename.at("name").string(), "renamed_filler_engine_a");
    EXPECT_EQ(function_after_simple_rename.at("namespace").string(), "qualified_edit_test::functions");

    const auto global_id = global_id_for_export("engine_state");
    const auto global_rename = service().handle(
        "source/renameSymbol",
        object({{"symbolId", global_id}, {"newName", "qualified_edit_test::globals::engine_state"}}));
    EXPECT_EQ(global_rename.at("entityId").string(), global_id);
    const auto global = service().handle("global/get", object({{"globalId", global_id}}));
    EXPECT_EQ(global.at("name").string(), "engine_state");
    EXPECT_EQ(global.at("namespaceName").string(), "qualified_edit_test::globals");

    const auto renamed_tree = service().handle("source/tree", object({}));
    const auto renamed_global_file = std::ranges::find_if(
        renamed_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" &&
                   source_file_has_member(file, "global", global_id, "declaration");
        });
    ASSERT_NE(renamed_global_file, renamed_tree.at("files").array().end());
    const auto global_header_layout = service().handle(
        "source/file/get", object({{"relativePath", renamed_global_file->at("relativePath")}}));
    const auto global_header_map = service().handle(
        "source/map", object({{"documentPath", global_header_layout.at("absolutePath").string()}}));
    const auto global_namespace = std::ranges::find_if(
        global_header_map.at("entries").array(), [](const auto& entry) {
            const auto* path = entry.find("namespacePath");
            return entry.at("entityType").string() == "namespace" && path != nullptr && path->is_string() &&
                   path->string() == "qualified_edit_test::globals" && entry.at("editTarget").string() == "name";
        });
    ASSERT_NE(global_namespace, global_header_map.at("entries").array().end())
        << global_header_map.stringify();
    const auto namespace_range = global_namespace->at("range");
    const auto resolved_global_namespace = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", global_header_layout.at("absolutePath")},
                {"line", namespace_range.at("startLine")},
                {"character", namespace_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_namespace.is_null()) << global_namespace->stringify();
    EXPECT_EQ(resolved_global_namespace.at("entityType").string(), "namespace");
    EXPECT_EQ(resolved_global_namespace.at("namespaceId").string(), global_namespace->at("namespaceId").string());
    const auto renamed_namespace = service().handle(
        "source/renameNamespace",
        object({{"namespaceId", global_namespace->at("namespaceId")},
                {"newName", "renamed_globals"},
                {"documentPath", global_header_layout.at("absolutePath")}}));
    EXPECT_EQ(renamed_namespace.at("entityId").string(), global_namespace->at("namespaceId").string());
    EXPECT_TRUE(std::ranges::any_of(renamed_namespace.at("invalidatedFiles").array(), [&](const auto& path) {
        return path.string() == renamed_global_file->at("relativePath").string();
    })) << renamed_namespace.stringify();
    const auto moved_global = service().handle("global/get", object({{"globalId", global_id}}));
    EXPECT_EQ(moved_global.at("namespaceName").string(), "qualified_edit_test::renamed_globals");

    const auto types = service().handle(
        "search/global",
        object({{"query", ""}, {"filter", "types"}, {"categoryFilter", "struct"},
                {"requestId", "type-rename-fixture"}}));
    const auto selected_type = std::ranges::find_if(types.at("results").array(), [](const auto& type) {
        return type.at("kind").string() == "types" && type.at("category").string() == "struct";
    });
    ASSERT_NE(selected_type, types.at("results").array().end()) << "The analyzed fixture must expose a structure type";
    const auto type_id = selected_type->at("id").string();
    const auto type_rename = service().handle(
        "source/renameSymbol",
        object({{"symbolId", type_id}, {"newName", "qualified_edit_test::types::MovedType"}}));
    EXPECT_EQ(type_rename.at("entityId").string(), type_id);
    const auto type = service().handle("type/get", object({{"typeId", type_id}}));
    EXPECT_EQ(type.at("name").string(), "MovedType");
    EXPECT_EQ(type.at("namespaceName").string(), "qualified_edit_test::types");
}

/// Verifies commit-time scoped uniqueness keeps namespace children canonical and stores allocated entity suffixes.
TEST_F(BackendServiceIntegrationTest, ScopedEntityNamesAreNormalizedAtCreationWithNamespacePriority) {
    const auto reset_project = [this](int*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
            reopen_after_close();
        } catch (...) {
        }
    };
    int reset_project_token{};
    const std::unique_ptr<int, decltype(reset_project)> project_reset{&reset_project_token, reset_project};
    if (service().handle("project/status", object({})).at("state").string() == "open")
        static_cast<void>(service().handle("project/close", object({})));
    reopen_after_close();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto create_structure = [this](std::string id, std::string name, std::string namespace_name) {
        return service().handle(
            "type/create",
            object({{"type", object({{"id", id},
                                     {"name", name},
                                     {"namespaceName", namespace_name},
                                     {"kind", "struct"},
                                     {"size", std::int64_t{1}},
                                     {"alignment", std::int64_t{1}}})}}));
    };

    // A later child namespace keeps its path and moves a pre-existing same-scope type to Name_.
    const auto namespace_owner_name = std::string{"ScopedNamespaceOwner"};
    const auto namespace_owner_parent = std::string{"rpc_name_uniqueness_namespace_priority_scope"};
    const auto namespace_owner_id = "type.rpc.name_unique_namespace_owner";
    const auto namespace_collision_type_id = "type.rpc.name_unique_namespace_child";
    static_cast<void>(create_structure(namespace_owner_id, namespace_owner_name, namespace_owner_parent));
    const auto child_namespace = namespace_owner_parent + "::" + namespace_owner_name;
    static_cast<void>(create_structure(namespace_collision_type_id, "NamespaceChildType", child_namespace));
    const auto namespace_owner_after = service().handle("type/get", object({{"typeId", namespace_owner_id}}));
    EXPECT_EQ(namespace_owner_after.at("name").string(), namespace_owner_name + "_");
    EXPECT_EQ(namespace_owner_after.at("namespaceName").string(), namespace_owner_parent);
    const auto namespace_child_type =
        service().handle("type/get", object({{"typeId", namespace_collision_type_id}}));
    EXPECT_EQ(namespace_child_type.at("namespaceName").string(), child_namespace);

    // A type colliding with an existing function is normalized before SQLite projects the new snapshot.
    const auto function_owner_id = function_id_for_export("update_entity_pointer");
    const auto function_owner = service().handle("function/get", object({{"functionId", function_owner_id}}));
    const auto function_name = function_owner.at("name").string();
    const auto function_namespace = function_owner.at("namespace").string();
    const auto function_collision_type_id = "type.rpc.name_unique_function_collision";
    static_cast<void>(create_structure(function_collision_type_id, function_name, function_namespace));
    const auto function_collision_type =
        service().handle("type/get", object({{"typeId", function_collision_type_id}}));
    EXPECT_EQ(function_collision_type.at("name").string(), function_name + "_");
    EXPECT_EQ(function_collision_type.at("namespaceName").string(), function_namespace);
    EXPECT_EQ(service().handle("function/get", object({{"functionId", function_owner_id}})).at("name").string(),
              function_name);

    // Give the existing function a unique test name, then create a child namespace with that exact spelling.
    // This exercises the corrective FunctionStateChanged path with a guaranteed new namespace path.
    const std::string namespace_priority_function_name{"ScopedFunctionNamespacePriorityOwner"};
    const auto namespace_priority_function_path = function_namespace.empty()
                                                      ? namespace_priority_function_name
                                                      : function_namespace + "::" + namespace_priority_function_name;
    static_cast<void>(service().handle("source/renameSymbol",
                                       object({{"symbolId", function_owner_id},
                                               {"newName", namespace_priority_function_path}})));
    EXPECT_EQ(service().handle("function/get", object({{"functionId", function_owner_id}})).at("name").string(),
              namespace_priority_function_name);
    static_cast<void>(wait_for_function_source_files(function_owner_id));
    const auto function_child_namespace = namespace_priority_function_path;
    const auto function_namespace_child_type_id = "type.rpc.name_unique_function_namespace_child";
    static_cast<void>(create_structure(function_namespace_child_type_id, "FunctionNamespaceChildType",
                                       function_child_namespace));
    const auto function_after_namespace = service().handle("function/get", object({{"functionId", function_owner_id}}));
    const auto function_namespace_child_type =
        service().handle("type/get", object({{"typeId", function_namespace_child_type_id}}));
    EXPECT_EQ(function_after_namespace.at("name").string(), namespace_priority_function_name + "_")
        << "parent namespace=" << function_namespace << ", child namespace=" << function_child_namespace
        << ", function=" << function_after_namespace.stringify()
        << ", namespace child type=" << function_namespace_child_type.stringify();
    EXPECT_EQ(function_after_namespace.at("namespace").string(), function_namespace);
    EXPECT_EQ(function_namespace_child_type.at("namespaceName").string(), function_child_namespace);

    // A global variable keeps its spelling owner slot; the incoming rename is recorded with the next suffix.
    const auto global_id = global_id_for_export("engine_state");
    const auto global_before = service().handle("global/get", object({{"globalId", global_id}}));
    const auto global_namespace = global_before.at("namespaceName").string();
    const auto global_collision_type_id = "type.rpc.name_unique_global_collision";
    static_cast<void>(create_structure(global_collision_type_id, "ScopedGlobalCollision", global_namespace));
    const auto qualified_global_name =
        global_namespace.empty() ? std::string{"ScopedGlobalCollision"}
                                : global_namespace + "::ScopedGlobalCollision";
    const auto global_rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::system_clock::now().time_since_epoch())
                                                     .count();
    static_cast<void>(service().handle("source/renameSymbol",
                                       object({{"symbolId", global_id}, {"newName", qualified_global_name}})));
    const auto global_after = service().handle("global/get", object({{"globalId", global_id}}));
    EXPECT_EQ(global_after.at("name").string(), "ScopedGlobalCollision_");
    EXPECT_EQ(global_after.at("namespaceName").string(), global_namespace);
    const auto global_header_relative_path = global_after.at("relativePath").string();
    const auto global_header_before_namespace =
        service().handle("source/file/get", object({{"relativePath", global_header_relative_path}}));
    static_cast<void>(wait_for_source_file_regeneration(
        service(), global_header_before_namespace.at("fileId").string(), global_rename_requested_unix_ms));
    const auto nested_namespace_name = global_namespace.empty()
                                           ? std::string{"ScopedGlobalCollision_"}
                                           : global_namespace + "::ScopedGlobalCollision_";
    const auto namespace_global_collision_type_id = "type.rpc.name_unique_namespace_global_collision";
    const auto namespace_collision_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                           std::chrono::system_clock::now().time_since_epoch())
                                                           .count();
    static_cast<void>(create_structure(namespace_global_collision_type_id, "NestedNamespaceType",
                                       nested_namespace_name));
    const auto global_after_namespace = service().handle("global/get", object({{"globalId", global_id}}));
    EXPECT_EQ(global_after_namespace.at("name").string(), "ScopedGlobalCollision_2")
        << "global=" << global_after_namespace.stringify() << ", parent namespace=" << global_namespace
        << ", created child namespace=" << nested_namespace_name;
    const auto projection = recode::runtime::storage::SqliteConnection::open_readonly(
        project_root_ / ".recode" / "runtime" / "projection.sqlite");
    ASSERT_TRUE(projection.has_value()) << (projection ? "" : projection.error().message);
    const std::array<std::string, 1U> global_key{global_id};
    const auto projected_global = (*projection)->query_text_rows(
        "SELECT name,namespace_id,source_name_base,source_name_suffix FROM symbols WHERE entity_id=?;", global_key);
    ASSERT_TRUE(projected_global.has_value()) << (projected_global ? "" : projected_global.error().message);
    ASSERT_EQ(projected_global->size(), 1U);
    EXPECT_EQ(projected_global->front()[0], "ScopedGlobalCollision_2")
        << "projected name=" << projected_global->front()[0]
        << ", namespace_id=" << projected_global->front()[1]
        << ", source base=" << projected_global->front()[2]
        << ", source suffix=" << projected_global->front()[3];
    EXPECT_EQ(projected_global->front()[2], "ScopedGlobalCollision");
    EXPECT_EQ(projected_global->front()[3], "2");
    EXPECT_EQ(service().handle("type/get", object({{"typeId", namespace_global_collision_type_id}}))
                  .at("namespaceName")
                  .string(),
              nested_namespace_name);
    const auto global_header_layout =
        service().handle("source/file/get", object({{"relativePath", global_after_namespace.at("relativePath")}}));
    static_cast<void>(wait_for_source_file_regeneration(service(), global_header_layout.at("fileId").string(),
                                                        namespace_collision_requested_unix_ms));
    EXPECT_TRUE(std::ranges::any_of(global_header_layout.at("members").array(), [&](const auto& member) {
        return member.at("entityKind").string() == "global" && member.at("entityId").string() == global_id;
    })) << global_header_layout.stringify();
    std::ifstream global_header(project_root_ / "recode" / global_after_namespace.at("relativePath").string(),
                                std::ios::binary);
    ASSERT_TRUE(global_header);
    const std::string global_header_text((std::istreambuf_iterator<char>(global_header)),
                                         std::istreambuf_iterator<char>());
    EXPECT_NE(global_header_text.find("ScopedGlobalCollision_2"), std::string::npos) << global_header_text;

    // Suffix allocation reserves natural spellings, so repeated base names use _, _2, and then continue.
    const auto repeated_namespace = "rpc_name_uniqueness_scope";
    const std::string repeated_base = "RepeatedEntityName";
    const auto first_id = "type.rpc.name_unique_repeat_1";
    const auto second_id = "type.rpc.name_unique_repeat_2";
    const auto third_id = "type.rpc.name_unique_repeat_3";
    static_cast<void>(create_structure(first_id, repeated_base, repeated_namespace));
    static_cast<void>(create_structure(second_id, repeated_base, repeated_namespace));
    static_cast<void>(create_structure(third_id, repeated_base, repeated_namespace));
    EXPECT_EQ(service().handle("type/get", object({{"typeId", first_id}})).at("name").string(), repeated_base);
    EXPECT_EQ(service().handle("type/get", object({{"typeId", second_id}})).at("name").string(), repeated_base + "_");
    EXPECT_EQ(service().handle("type/get", object({{"typeId", third_id}})).at("name").string(), repeated_base + "_2");

    const auto natural_suffix_namespace = "rpc_name_uniqueness_natural_suffix_scope";
    const auto natural_suffix_id = "type.rpc.name_unique_natural_suffix";
    const auto natural_base_first_id = "type.rpc.name_unique_natural_base_first";
    const auto natural_base_second_id = "type.rpc.name_unique_natural_base_second";
    static_cast<void>(create_structure(natural_suffix_id, "NaturalSuffixName_", natural_suffix_namespace));
    static_cast<void>(create_structure(natural_base_first_id, "NaturalSuffixName", natural_suffix_namespace));
    static_cast<void>(create_structure(natural_base_second_id, "NaturalSuffixName", natural_suffix_namespace));
    EXPECT_EQ(service().handle("type/get", object({{"typeId", natural_suffix_id}})).at("name").string(),
              "NaturalSuffixName_");
    EXPECT_EQ(service().handle("type/get", object({{"typeId", natural_base_first_id}})).at("name").string(),
              "NaturalSuffixName");
    EXPECT_EQ(service().handle("type/get", object({{"typeId", natural_base_second_id}})).at("name").string(),
              "NaturalSuffixName_2");
}

/// Function reference navigation must inspect only the selected function and owners in its indexed reverse references.
TEST_F(BackendServiceIntegrationTest, FunctionReferencesUseIndexedOwnersInsteadOfWalkingAllFunctions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
    });
    ASSERT_NE(function_header, source_tree.at("files").array().end());

    const auto workspace = service().handle("workspace/load", object({}));
    const auto project_function_count = static_cast<std::size_t>(workspace.at("functionCount").integer());
    JsonValue references{nullptr};
    std::size_t inspected_function_count{};
    std::size_t loaded_function_artifact_count{};
    {
        telemetry::SpanCaptureScope captured{"rpc.symbol.references.function_documents"};
        references = service().handle("symbol/references", object({{"symbolId", function_id}}));
        const auto function_documents = std::ranges::find(
            captured.spans(), "rpc.symbol.references.function_documents", &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(function_documents, captured.spans().end());
        for (const auto& attribute : function_documents->attributes) {
            if (attribute.key == "recode.rpc.symbol_references.function_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                inspected_function_count = static_cast<std::size_t>(std::get<std::int64_t>(attribute.value));
            if (attribute.key == "recode.rpc.symbol_references.function_artifact_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                loaded_function_artifact_count = static_cast<std::size_t>(std::get<std::int64_t>(attribute.value));
        }
    }

    EXPECT_LT(inspected_function_count, project_function_count)
        << "A function reference query must inspect only the target and indexed caller functions";
    EXPECT_LT(loaded_function_artifact_count, project_function_count)
        << "A function reference query must not load every materialized function artifact";
    EXPECT_TRUE(std::ranges::any_of(references.array(), [&](const auto& reference) {
        return reference.at("documentPath").string() == function_header->at("absolutePath").string() &&
               reference.at("isDeclaration").boolean();
    })) << references.stringify();
}

/// Verifies generated type and bit-field width tokens resolve to exact editable identities.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeCursorResolutionUsesIdentifierBoundaries) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // This test only inspects generated headers; do not explicitly queue every function's decompilation.
    const auto tree = service().handle("source/tree", object({}));
    const auto player_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(player_file, tree.at("files").array().end());
    const auto path = player_file->at("absolutePath").string();
    std::ifstream source_file(path);
    ASSERT_TRUE(source_file) << "Unable to read generated player header: " << path;
    std::ostringstream source;
    source << source_file.rdbuf();
    const auto source_text = source.str();
    const auto forward_declaration = source_text.find("struct Player;");
    ASSERT_NE(forward_declaration, std::string::npos) << source_text;
    const auto forward_line = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(forward_declaration), '\n'));
    const auto forward_line_start = source_text.rfind('\n', forward_declaration);
    const auto forward_line_begin = forward_line_start == std::string::npos ? 0U : forward_line_start + 1U;
    const auto forward_line_end = source_text.find('\n', forward_declaration);
    ASSERT_NE(forward_line_end, std::string::npos);
    const auto forward_line_text =
        source_text.substr(forward_line_begin, forward_line_end - forward_line_begin);
    const auto forward_name_position = forward_line_text.find("Player");
    ASSERT_NE(forward_name_position, std::string::npos);
    const auto forward_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", path},
                {"line", forward_line},
                {"character", static_cast<std::int64_t>(forward_name_position)}}));
    ASSERT_FALSE(forward_symbol.is_null()) << forward_line_text;
    EXPECT_EQ(forward_symbol.at("entityType").string(), "type");
    EXPECT_EQ(forward_symbol.at("entityId").string(), "type.player");
    EXPECT_EQ(forward_symbol.at("editTarget").string(), "name");

    const auto field_marker = source_text.find("uint32_t id;");
    ASSERT_NE(field_marker, std::string::npos);
    const auto line_start = source_text.rfind('\n', field_marker);
    const auto line_end = source_text.find('\n', field_marker);
    ASSERT_NE(line_end, std::string::npos);
    const auto line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(field_marker), '\n'));
    const auto line_text = source_text.substr(line_start == std::string::npos ? 0U : line_start + 1U,
                                              line_end - (line_start == std::string::npos ? 0U : line_start + 1U));
    const auto type_position = line_text.find("uint32_t");
    const auto field_position = line_text.find("id", type_position + std::string_view{"uint32_t"}.size());
    ASSERT_NE(type_position, std::string::npos);
    ASSERT_NE(field_position, std::string::npos);

    const auto type_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(type_position)}}));
    ASSERT_FALSE(type_symbol.is_null());
    EXPECT_EQ(type_symbol.at("entityType").string(), "field");
    EXPECT_EQ(type_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(type_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(type_symbol.at("fieldId").string(), "type.player.field.id");
    const auto field_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(field_position)}}));
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(field_symbol.at("editTarget").string(), "name");

    // The analyzer's bit-field fixture has its own generated header; reading it here protects both file binding and
    // cursor-to-width mapping without coupling it to the unrelated built-in Player declaration.
    const auto integration_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, tree.at("files").array().end());
    const auto integration_path = integration_file->at("absolutePath").string();
    std::ifstream integration_file_stream(integration_path);
    ASSERT_TRUE(integration_file_stream) << "Unable to read analyzer integration header: " << integration_path;
    std::ostringstream integration_source;
    integration_source << integration_file_stream.rdbuf();
    const auto integration_source_text = integration_source.str();
    const auto bitfield_width_marker = integration_source_text.find("std::uint32_t mode : 3;");
    ASSERT_NE(bitfield_width_marker, std::string::npos) << integration_source_text;
    const auto bitfield_line_number = static_cast<std::int64_t>(
        std::count(integration_source_text.begin(),
                   integration_source_text.begin() + static_cast<std::ptrdiff_t>(bitfield_width_marker), '\n'));
    const auto bitfield_line_start = integration_source_text.rfind('\n', bitfield_width_marker);
    const auto bitfield_line_end = integration_source_text.find('\n', bitfield_width_marker);
    ASSERT_NE(bitfield_line_end, std::string::npos);
    const auto bitfield_line = integration_source_text.substr(
        bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U,
        bitfield_line_end - (bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U));
    const auto type_source_map = service().handle("source/map", object({{"documentPath", integration_path}}));
    const auto mapped_width = std::ranges::find_if(type_source_map.at("entries").array(), [](const auto& entry) {
        const auto* edit_target = entry.find("editTarget");
        return edit_target != nullptr && edit_target->string() == "bit-size" &&
               entry.at("entityId").string() == "type.packet_control_flags.field.mode";
    });
    ASSERT_NE(mapped_width, type_source_map.at("entries").array().end());
    EXPECT_EQ(mapped_width->at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(mapped_width->at("bitSize").integer(), 3);
    EXPECT_EQ(mapped_width->at("range").at("startLine").integer(), bitfield_line_number);
    const auto mapped_width_position = static_cast<std::size_t>(mapped_width->at("range").at("startCharacter").integer());
    ASSERT_LT(mapped_width_position, bitfield_line.size()) << bitfield_line << "\n" << mapped_width->stringify();
    EXPECT_EQ(bitfield_line[mapped_width_position], '3')
        << "Bit-size source mapping must point at the literal in the generated field declaration: " << bitfield_line
        << "\n" << mapped_width->stringify();
    const auto bitfield_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", integration_path},
                                        {"line", bitfield_line_number},
                                        {"character", static_cast<std::int64_t>(mapped_width_position)}}));
    ASSERT_FALSE(bitfield_symbol.is_null());
    EXPECT_EQ(bitfield_symbol.at("entityType").string(), "field");
    EXPECT_EQ(bitfield_symbol.at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(bitfield_symbol.at("editTarget").string(), "bit-size");
    EXPECT_EQ(bitfield_symbol.at("bitSize").integer(), 3);

    const auto typedef_marker = source_text.find("using PlayerId =");
    ASSERT_NE(typedef_marker, std::string::npos);
    const auto typedef_line_start = source_text.rfind('\n', typedef_marker);
    const auto typedef_line_end = source_text.find('\n', typedef_marker);
    ASSERT_NE(typedef_line_end, std::string::npos);
    const auto typedef_line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(typedef_marker), '\n'));
    const auto typedef_line =
        source_text.substr(typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U,
                           typedef_line_end - (typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U));
    const auto typedef_name_position = typedef_line.find("PlayerId");
    ASSERT_NE(typedef_name_position, std::string::npos);
    const auto typedef_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_name_position)}}));
    ASSERT_FALSE(typedef_symbol.is_null());
    EXPECT_EQ(typedef_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_symbol.at("editTarget").string(), "name");
    EXPECT_EQ(typedef_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_symbol.at("ownerTypeId").string(), "type.player_id");

    const auto typedef_target_position = typedef_line.find("uint32_t", typedef_name_position + 1U);
    ASSERT_NE(typedef_target_position, std::string::npos);
    const auto typedef_target_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_target_position)}}));
    ASSERT_FALSE(typedef_target_symbol.is_null());
    EXPECT_EQ(typedef_target_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_target_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("typeId").string(), "type.uint32");
    EXPECT_EQ(typedef_target_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_target_symbol.at("ownerTypeId").string(), "type.player_id");
}

/// Verifies type-header cursor lookup accepts the native path spelling returned by VS Code on Windows.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeCursorResolutionAcceptsNativeEditorPathSeparators) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    const auto player_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(player_file, tree.at("files").array().end());
    const auto path = player_file->at("absolutePath").string();
    std::ifstream source_file(path);
    ASSERT_TRUE(source_file) << "Unable to read generated player header: " << path;
    std::ostringstream source;
    source << source_file.rdbuf();
    const auto source_text = source.str();
    const auto field_marker = source_text.find("uint32_t id;");
    ASSERT_NE(field_marker, std::string::npos);
    const auto line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(field_marker), '\n'));
    const auto line_start = source_text.rfind('\n', field_marker);
    const auto line_text_start = line_start == std::string::npos ? 0U : line_start + 1U;
    const auto type_position = source_text.find("uint32_t", line_text_start);
    ASSERT_NE(type_position, std::string::npos);
    const auto character = static_cast<std::int64_t>(type_position - line_text_start);

    auto native_path = path;
#ifdef _WIN32
    std::ranges::replace(native_path, '/', '\\');
#endif
    const auto symbol = service().handle("source/resolveSymbol",
                                         object({{"documentPath", native_path},
                                                 {"line", line_number},
                                                 {"character", character}}));

    ASSERT_FALSE(symbol.is_null()) << "No editable field type resolved for native editor path " << native_path;
    EXPECT_EQ(symbol.at("entityType").string(), "field");
    EXPECT_EQ(symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(symbol.at("editTarget").string(), "type");

    const auto field_name_position = source_text.find("id", type_position + std::string_view{"uint32_t"}.size());
    ASSERT_NE(field_name_position, std::string::npos);
    const auto field_name_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", native_path},
                {"line", line_number},
                {"character", static_cast<std::int64_t>(field_name_position - line_text_start)}}));
    ASSERT_FALSE(field_name_symbol.is_null()) << "No editable field name resolved for native editor path " << native_path;
    EXPECT_EQ(field_name_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(field_name_symbol.at("editTarget").string(), "name");

    const auto typedef_marker = source_text.find("using PlayerId =");
    ASSERT_NE(typedef_marker, std::string::npos);
    const auto typedef_line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(typedef_marker), '\n'));
    const auto typedef_line_start = source_text.rfind('\n', typedef_marker);
    const auto typedef_text_start = typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U;
    const auto typedef_name_position = source_text.find("PlayerId", typedef_marker);
    ASSERT_NE(typedef_name_position, std::string::npos);
    const auto typedef_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", native_path},
                {"line", typedef_line_number},
                {"character", static_cast<std::int64_t>(typedef_name_position - typedef_text_start)}}));
    ASSERT_FALSE(typedef_symbol.is_null()) << "No editable typedef name resolved for native editor path " << native_path;
    EXPECT_EQ(typedef_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_symbol.at("editTarget").string(), "name");
    EXPECT_EQ(typedef_symbol.at("typeKind").string(), "typedef");

    constexpr std::string_view signature_relative_path{"types/rpc-native-editor-signature.h"};
    auto signature = signature_descriptor("type.rpc.native-editor-signature", "RpcNativeEditorSignature");
    signature.object()["functionSignature"].object()["parameters"].array().front().object()["id"] =
        "parameter.rpc.native-editor-signature.value";
    static_cast<void>(service().handle(
        "type/create",
        object({{"type", std::move(signature)}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.native-editor-signature"},
                {"role", "declaration"}, {"relativePath", std::string{signature_relative_path}}})));
    const auto signature_tree = service().handle("source/tree", object({}));
    const auto signature_file = std::ranges::find_if(signature_tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == signature_relative_path;
    });
    ASSERT_NE(signature_file, signature_tree.at("files").array().end());
    auto native_signature_path = signature_file->at("absolutePath").string();
#ifdef _WIN32
    std::ranges::replace(native_signature_path, '/', '\\');
#endif
    std::ifstream signature_source_file(signature_file->at("absolutePath").string());
    ASSERT_TRUE(signature_source_file) << "Unable to read generated function-signature header: "
                                       << signature_file->at("absolutePath").string();
    std::ostringstream signature_source;
    signature_source << signature_source_file.rdbuf();
    const auto signature_source_text = signature_source.str();
    const auto signature_declaration = signature_source_text.find("RpcNativeEditorSignature");
    ASSERT_NE(signature_declaration, std::string::npos) << signature_source_text;
    const auto return_type_position = signature_source_text.find("uint32_t", signature_declaration);
    ASSERT_NE(return_type_position, std::string::npos) << signature_source_text;
    const auto signature_line_number = static_cast<std::int64_t>(
        std::count(signature_source_text.begin(),
                   signature_source_text.begin() + static_cast<std::ptrdiff_t>(return_type_position), '\n'));
    const auto signature_line_start = signature_source_text.rfind('\n', return_type_position);
    const auto signature_line_text_start =
        signature_line_start == std::string::npos ? 0U : signature_line_start + 1U;
    const auto signature_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", native_signature_path},
                {"line", signature_line_number},
                {"character", static_cast<std::int64_t>(return_type_position - signature_line_text_start)}}));
    ASSERT_FALSE(signature_symbol.is_null()) << "No editable function-signature type resolved for native editor path "
                                             << native_signature_path;
    EXPECT_EQ(signature_symbol.at("entityType").string(), "type");
    EXPECT_EQ(signature_symbol.at("entityId").string(), "type.rpc.native-editor-signature");
    EXPECT_EQ(signature_symbol.at("typeId").string(), "type.uint32");
    EXPECT_EQ(signature_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(signature_symbol.at("typeKind").string(), "function-signature");
}

/// Verifies structure grouping moves the type declaration with pointer-first-parameter functions into one source pair.
TEST_F(BackendServiceIntegrationTest, StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    static_cast<void>(wait_for_generated_source_tree());
    // The generated implementation includes update_entity's declaration, so import its exact PDB ABI too before
    // asserting that the complete generated translation unit compiles.
    const std::array<std::string_view, 2> pdb_targets{"update_entity_pointer", "update_entity"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    // Grouped implementations must retain headers for direct callees outside the grouped structure.
    const auto callee_function_id = function_id_for_export("update_entity");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", callee_function_id}})));
    static_cast<void>(wait_for_function_source_files(callee_function_id));
    const auto function_id = function_id_for_export("update_entity_pointer");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(function.find("prototype"), nullptr) << function.stringify();
    auto prototype = function.at("prototype");
    auto* parameters = prototype.find("parameters");
    ASSERT_NE(parameters, nullptr);
    ASSERT_TRUE(parameters->is_array());
    ASSERT_FALSE(parameters->array().empty());
    parameters->array().front().object()["typeId"] = "type.integration.entity_pointer";
    parameters->array().front().object()["name"] = "entity";
    static_cast<void>(service().handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    // Wait for this edited function to appear in the bounded type-use index page. A project-wide generated-source
    // materialization is unnecessary here and can advance layout revisions while the asynchronous index catches up.
    const auto index_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{15};
    JsonValue dependency_page;
    JsonValue index_status;
    const auto target_is_indexed = [&] {
        return std::ranges::any_of(dependency_page.at("functions").array(), [&](const auto& id) {
            return id.string() == function_id;
        });
    };
    do {
        dependency_page = service().handle("function/dependents", object({{"entityKind", "dataType"},
                                                                           {"entityId", "type.integration.entity"},
                                                                           {"limit", std::int64_t{500}}}));
        index_status = service().handle("taskQueue/status", object({}));
        const auto& work = index_status.at("decompilationWork");
        if (work.at("ready").boolean() && dependency_page.at("indexedRevision").integer() ==
                                               work.at("projectRevision").integer() && target_is_indexed())
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    } while (std::chrono::steady_clock::now() < index_deadline);
    const auto& decompilation_work = index_status.at("decompilationWork");
    ASSERT_TRUE(decompilation_work.at("ready").boolean() &&
                dependency_page.at("indexedRevision").integer() == decompilation_work.at("projectRevision").integer() &&
                target_is_indexed())
        << "The edited function did not reach the current type-use index revision: "
        << "indexed=" << dependency_page.at("indexedRevision").integer()
        << " project=" << decompilation_work.at("projectRevision").integer()
        << " target_indexed=" << target_is_indexed()
        << " work=" << decompilation_work.stringify()
        << " counts=" << index_status.at("counts").stringify()
        << " backfill=" << index_status.at("backfill").stringify()
        << " retry_tasks=" << service().handle(
               "taskQueue/list", object({{"status", "retry_wait"}, {"limit", std::int64_t{10}}})).stringify();

    const auto collect_with_index_retry = [&](JsonValue params) {
        std::string last_grouping_error;
        const auto grouping_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{15};
        while (std::chrono::steady_clock::now() < grouping_deadline) {
            try {
                return service().handle("source/collectStructureMethods", params);
            } catch (const RpcError& error) {
                last_grouping_error = error.what();
                if (const auto queued_function_id = queued_source_function_id(last_grouping_error)) {
                    wait_for_decompilation_task(service(), *queued_function_id, grouping_deadline);
                    continue;
                }
                // Stale-index rejection happens before the ownership transaction, so retrying is safe after the
                // background dependency update advances the semantic and physical-file indexes to the current
                // project revision.
                if (last_grouping_error.find("Retry after the current dependency-index update completes.") ==
                        std::string::npos &&
                    last_grouping_error.find("Generated-source include index is stale for the current project "
                                             "revision") == std::string::npos)
                    throw;
                std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
        }
        throw std::runtime_error("Grouping stayed blocked by index synchronization: " + last_grouping_error + " / " +
                                 service().handle("taskQueue/status", object({})).at("decompilationWork").stringify());
    };
    telemetry::SpanCaptureScope grouped_telemetry{"source.structure_methods.collect"};
    // Moving the structure to a fresh header invalidates some durable function source rows. Grouping must reuse
    // the immutable artifacts validated before ownership changes when it publishes the shared implementation.
    const auto grouped = collect_with_index_retry(
        object({{"typeId", "type.integration.entity"}, {"relativePath", "classes/initial/EntityMethods.h"}}));
    const auto grouped_span = std::ranges::find_if(grouped_telemetry.spans(), [](const auto& span) {
        return span.outcome == "ok";
    });
    ASSERT_NE(grouped_span, grouped_telemetry.spans().end());
    const auto span_integer_attribute = [](const auto& span, std::string_view key) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (found == span.attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&found->value))
            return *value;
        return std::nullopt;
    };
    EXPECT_EQ(span_integer_attribute(*grouped_span, "recode.source.structure_methods.function_count"),
              grouped.at("functionCount").integer());
    EXPECT_EQ(span_integer_attribute(*grouped_span, "recode.source.structure_methods.candidate_function_count"),
              grouped.at("candidateFunctionCount").integer());
    ASSERT_GE(grouped.at("functionCount").integer(), 1);
    EXPECT_EQ(grouped.at("candidateFunctionCount").integer(),
              grouped.at("functionCount").integer() + grouped.at("skippedFunctionCount").integer());
    // Parent-relative destinations must be rejected before they can escape the generated source root.
    telemetry::SpanCaptureScope rejected_telemetry{"source.structure_methods.collect"};
    telemetry::DiagnosticCaptureScope rejected_logs;
    EXPECT_THROW(static_cast<void>(service().handle(
                     "source/collectStructureMethods",
                     object({{"typeId", "type.integration.entity"}, {"relativePath", "../outside.h"}}))),
                 RpcError);
    const auto rejected_span = std::ranges::find_if(rejected_telemetry.spans(), [](const auto& span) {
        return span.outcome == "error";
    });
    ASSERT_NE(rejected_span, rejected_telemetry.spans().end());
    const auto span_string_attribute = [](const auto& span, std::string_view key) -> std::string_view {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (found == span.attributes.end())
            return {};
        if (const auto* value = std::get_if<std::string>(&found->value))
            return *value;
        return {};
    };
    EXPECT_EQ(span_string_attribute(*rejected_span, "recode.source.structure_methods.failure_stage"),
              "validate_destination");
    ASSERT_EQ(rejected_logs.logs().size(), 1U);
    EXPECT_EQ(rejected_logs.logs().front().component, "source");
    EXPECT_EQ(rejected_logs.logs().front().severity, telemetry::Severity::warning);
    EXPECT_EQ(rejected_logs.logs().front().message, "Structure method grouping failed");
    // Moving the already grouped structure to a user-selected header exercises path overrides after the default move.
    const auto regrouped = collect_with_index_retry(
        object({{"typeId", "type.integration.entity"}, {"relativePath", "classes/grouped/EntityMethods.h"}}));
    EXPECT_EQ(regrouped.at("functionCount").integer(), grouped.at("functionCount").integer());
    // Relocating the structure refreshes existing function headers that depend on its old owner path. Wait for the
    // resulting source-refresh coordinator before compiling the new grouped implementation, so the compile check
    // observes the final set of headers after both synchronous grouping and queued dependency refresh work.
    static_cast<void>(wait_for_function_source_files(function_id));
    static_cast<void>(wait_for_function_source_files(callee_function_id));
    const auto dependency_coverage =
        service().handle("function/dependents", object({{"entityKind", "dataType"},
                                                        {"entityId", "type.integration.entity"},
                                                        {"limit", static_cast<std::int64_t>(1)}}));
    const auto is_known_index_coverage = [](std::string_view value) {
        return value == "complete" || value == "partial" || value == "unknown";
    };
    // The reverse index can advance while generated snapshots are being published. These RPCs sample coverage at
    // different moments, so each result must satisfy the coverage contract without requiring a cross-call snapshot.
    EXPECT_TRUE(is_known_index_coverage(grouped.at("indexCoverage").string())) << grouped.stringify();
    EXPECT_TRUE(is_known_index_coverage(dependency_coverage.at("coverage").string()))
        << dependency_coverage.stringify();
    const auto& changed_files = regrouped.at("changedFiles").array();
    const auto header_path = std::ranges::find_if(changed_files, [](const auto& path) {
        return path.is_string() && path.string() == "classes/grouped/EntityMethods.h";
    });
    ASSERT_NE(header_path, changed_files.end()) << regrouped.stringify();
    auto implementation_path = header_path->string();
    implementation_path.replace(implementation_path.size() - 2U, 2U, ".cpp");

    const auto header_layout = wait_for_generated_source_file_layout(service(), header_path->string());
    const auto implementation_layout = wait_for_generated_source_file_layout(service(), implementation_path);
    const auto has_member = [](const JsonValue& layout, std::string_view kind, std::string_view id,
                               std::string_view role) {
        return std::ranges::any_of(layout.at("members").array(), [&](const auto& member) {
            return member.at("entityKind").string() == kind && member.at("entityId").string() == id &&
                   member.at("role").string() == role;
        });
    };
    EXPECT_TRUE(has_member(header_layout, "type", "type.integration.entity", "declaration"));
    EXPECT_TRUE(has_member(header_layout, "function", function_id, "declaration"));
    EXPECT_TRUE(has_member(implementation_layout, "function", function_id, "definition"));
    EXPECT_EQ(header_layout.at("orderMode").string(), "automatic") << header_layout.stringify();
    EXPECT_TRUE(header_layout.at("groupByNamespace").boolean()) << header_layout.stringify();
    EXPECT_EQ(implementation_layout.at("orderMode").string(), "automatic") << implementation_layout.stringify();
    EXPECT_TRUE(implementation_layout.at("groupByNamespace").boolean()) << implementation_layout.stringify();

    const auto read_generated_file = [](const std::string& path) {
        std::ifstream input(path, std::ios::binary);
        if (!input) throw std::runtime_error("Unable to read generated structure file: " + path);
        return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    };
    const auto header_text = read_generated_file(header_layout.at("absolutePath").string());
    const auto implementation_text = read_generated_file(implementation_layout.at("absolutePath").string());
    EXPECT_NE(header_text.find("// <recode-type id=\"type.integration.entity\">"), std::string::npos);
    EXPECT_NE(header_text.find("update_entity_pointer("), std::string::npos);
    EXPECT_NE(implementation_text.find("update_entity_pointer("), std::string::npos);

    const auto function_name = function.at("name").string();
    const auto layout_function_member = [&](const JsonValue& layout, std::string_view role) {
        return std::ranges::find_if(layout.at("members").array(), [&](const auto& member) {
            return member.at("entityKind").string() == "function" && member.at("entityId").string() == function_id &&
                   member.at("role").string() == role;
        });
    };
    const auto declaration_layout_member = layout_function_member(header_layout, "declaration");
    ASSERT_NE(declaration_layout_member, header_layout.at("members").array().end()) << header_layout.stringify();
    const auto definition_layout_member = layout_function_member(implementation_layout, "definition");
    ASSERT_NE(definition_layout_member, implementation_layout.at("members").array().end())
        << implementation_layout.stringify();
    for (const auto* member : {std::addressof(*declaration_layout_member), std::addressof(*definition_layout_member)}) {
        ASSERT_NE(member->find("displayName"), nullptr) << member->stringify();
        EXPECT_NE(member->at("displayName").string(), function_id);
        EXPECT_NE(member->at("displayName").string().find(function_name), std::string::npos);
    }

    std::vector<std::string> source_function_order;
    std::istringstream implementation_lines{implementation_text};
    constexpr std::string_view function_marker{"// <recode-function id=\""};
    std::string implementation_line;
    while (std::getline(implementation_lines, implementation_line)) {
        const auto marker = implementation_line.find(function_marker);
        if (marker == std::string::npos)
            continue;
        const auto id_start = marker + function_marker.size();
        const auto id_end = implementation_line.find('"', id_start);
        if (id_end != std::string::npos)
            source_function_order.emplace_back(implementation_line.substr(id_start, id_end - id_start));
    }
    std::vector<std::string> layout_function_order;
    for (const auto& member : implementation_layout.at("members").array())
        if (member.at("entityKind").string() == "function" && member.at("role").string() == "definition")
            layout_function_order.push_back(member.at("entityId").string());
    EXPECT_EQ(layout_function_order, source_function_order) << implementation_layout.stringify() << "\n"
                                                            << implementation_text;

    const auto selected_type_map = source_map_when_ready(
        service(), object({{"documentPath", header_layout.at("absolutePath").string()},
                           {"generatedFileRelativePath", header_path->string()}}),
        function_id);
    const auto field_type_entry = std::ranges::find_if(selected_type_map.at("entries").array(), [](const auto& entry) {
        const auto* target = entry.find("editTarget");
        return target != nullptr && target->is_string() && target->string() == "type" &&
               entry.find("fieldId") != nullptr;
    });
    ASSERT_NE(field_type_entry, selected_type_map.at("entries").array().end()) << selected_type_map.stringify();
    const auto& field_type_range = field_type_entry->at("range");
    const auto resolved_field_type = service().handle(
        "source/resolveSymbol", object({{"documentPath", header_layout.at("absolutePath").string()},
                                        {"line", field_type_range.at("startLine").integer()},
                                        {"character", field_type_range.at("startCharacter").integer()}}));
    ASSERT_FALSE(resolved_field_type.is_null()) << selected_type_map.stringify();
    EXPECT_EQ(resolved_field_type.at("editTarget").string(), "type") << resolved_field_type.stringify();
    EXPECT_EQ(resolved_field_type.at("entityType").string(), "field") << resolved_field_type.stringify();
    const auto field_id = field_type_entry->at("fieldId").string();
    const auto field_name_entry = std::ranges::find_if(selected_type_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == field_id &&
               entry.at("editTarget").string() == "name";
    });
    ASSERT_NE(field_name_entry, selected_type_map.at("entries").array().end()) << selected_type_map.stringify();
    const auto& field_name_range = field_name_entry->at("range");
    const auto resolved_field_name = service().handle(
        "source/resolveSymbol", object({{"documentPath", header_layout.at("absolutePath").string()},
                                        {"line", field_name_range.at("startLine").integer()},
                                        {"character", field_name_range.at("startCharacter").integer()}}));
    ASSERT_FALSE(resolved_field_name.is_null()) << selected_type_map.stringify();
    EXPECT_EQ(resolved_field_name.at("editTarget").string(), "name") << resolved_field_name.stringify();
    EXPECT_EQ(resolved_field_name.at("entityId").string(), field_id) << resolved_field_name.stringify();

    const auto grouped_header_map = source_map_when_ready(
        service(), object({{"documentPath", header_layout.at("absolutePath").string()},
                           {"functionIds", JsonValue::Array{JsonValue{function_id}}}}),
        function_id);
    EXPECT_TRUE(std::ranges::any_of(grouped_header_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
               entry.at("editTarget").string() == "prototype";
    })) << grouped_header_map.stringify();
    // Path strings are no longer accepted as namespace identities; an unknown stable ID is rejected.
    try {
        static_cast<void>(service().handle(
            "source/renameNamespace",
            object({{"namespaceId", "namespace_missing_for_test"},
                    {"newName", "rpc_namespace_probe"},
                    {"documentPath", header_layout.at("absolutePath").string()},
                    {"functionId", function_id}})));
        FAIL() << "An unmapped namespace path unexpectedly changed the grouped header";
    } catch (const RpcError& error) {
        EXPECT_STREQ(error.what(), "The selected namespace identity is no longer current");
    }
    const auto grouped_parameter_name = std::ranges::find_if(
        grouped_header_map.at("entries").array(), [](const auto& entry) {
            return entry.at("entityType").string() == "parameter" &&
                   entry.at("name").string() == "entity";
        });
    ASSERT_NE(grouped_parameter_name, grouped_header_map.at("entries").array().end())
        << grouped_header_map.stringify();
    const auto resolved_grouped_parameter_name = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", header_layout.at("absolutePath").string()},
                {"functionId", function_id},
                {"line", grouped_parameter_name->at("range").at("startLine")},
                {"character", grouped_parameter_name->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_grouped_parameter_name.is_null()) << grouped_parameter_name->stringify();
    EXPECT_EQ(resolved_grouped_parameter_name.at("entityId").string(),
              grouped_parameter_name->at("entityId").string())
        << resolved_grouped_parameter_name.stringify();
    EXPECT_EQ(resolved_grouped_parameter_name.at("entityType").string(), "parameter")
        << resolved_grouped_parameter_name.stringify();
    const auto grouped_parameter_type = std::ranges::find_if(
        grouped_header_map.at("entries").array(), [](const auto& entry) {
            const auto* edit_target = entry.find("editTarget");
            return entry.at("entityType").string() == "type" &&
                   entry.find("fieldId") != nullptr && edit_target != nullptr &&
                   edit_target->string() == "type";
        });
    ASSERT_NE(grouped_parameter_type, grouped_header_map.at("entries").array().end())
        << grouped_header_map.stringify();
    const auto resolved_grouped_parameter_type = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", header_layout.at("absolutePath").string()},
                {"functionId", function_id},
                {"line", grouped_parameter_type->at("range").at("startLine")},
                {"character", grouped_parameter_type->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_grouped_parameter_type.is_null()) << grouped_parameter_type->stringify();
    EXPECT_EQ(resolved_grouped_parameter_type.at("editTarget").string(), "type")
        << resolved_grouped_parameter_type.stringify();
    EXPECT_EQ(resolved_grouped_parameter_type.at("fieldId").string(),
              grouped_parameter_type->at("fieldId").string())
        << resolved_grouped_parameter_type.stringify();
    const auto grouped_implementation_map = source_map_when_ready(
        service(), object({{"documentPath", implementation_layout.at("absolutePath").string()},
                           {"functionIds", JsonValue::Array{JsonValue{function_id}}}}),
        function_id);
    const auto grouped_implementation_function = std::ranges::find_if(
        grouped_implementation_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
                   entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "prototype";
        });
    ASSERT_NE(grouped_implementation_function, grouped_implementation_map.at("entries").array().end())
        << "Grouped implementation source map must expose the function signature used by CodeLens: "
        << grouped_implementation_map.stringify();

    auto generated_root = std::filesystem::path{header_layout.at("absolutePath").string()};
    for (const auto& unused : std::filesystem::path{header_path->string()}) {
        static_cast<void>(unused);
        generated_root = generated_root.parent_path();
    }
    const auto compile_source_path = generated_root / "verify-mixed-structure-header.cpp";
    const auto compile_executable_path = generated_root / "verify-mixed-structure-header.exe";
    const auto compile_object_path = generated_root / "verify-mixed-structure-header.obj";
    {
        std::ofstream compile_source(compile_source_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(compile_source) << "Unable to write mixed-header compiler fixture: " << compile_source_path;
        compile_source << "#include \"" << header_path->string() << "\"\nint main() { return 0; }\n";
        ASSERT_TRUE(compile_source.good()) << "Unable to finish mixed-header compiler fixture: " << compile_source_path;
    }
    const auto compiler_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_CXX_COMPILER)) +
                                  " /nologo /std:c++latest /EHsc /I" + shell_path(generated_root) + " " +
                                  shell_path(compile_source_path) + " /Fo" + shell_path(compile_object_path) +
                                  " /Fe" + shell_path(compile_executable_path);
    const auto compile_command = "cmd.exe /d /s /c " + shell_path(compiler_command);
    ASSERT_EQ(std::system(compile_command.c_str()), 0)
        << "MSVC failed to compile the materialized mixed header: " << compile_command << "\n" << header_text;

    const auto implementation_object_path = generated_root / "verify-grouped-structure-implementation.obj";
    const auto implementation_compiler_command =
        shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_CXX_COMPILER)) +
        " /nologo /std:c++latest /EHsc /c /I" + shell_path(generated_root) + " " +
        shell_path(std::filesystem::path{implementation_layout.at("absolutePath").string()}) +
        " /Fo" + shell_path(implementation_object_path);
    const auto implementation_compile_command = "cmd.exe /d /s /c " + shell_path(implementation_compiler_command);
    ASSERT_EQ(std::system(implementation_compile_command.c_str()), 0)
        << "MSVC failed to compile the materialized grouped implementation: " << implementation_compile_command <<
        "\n" << implementation_text;

    // Edit Source must extract one function from the shared namespace-grouped implementation/header, even though
    // the canonical pair also owns the type declaration and may own sibling function members.
    const auto sibling_function = service().handle("function/get", object({{"functionId", callee_function_id}}));
    const auto sibling_function_name = sibling_function.at("name").string();
    const auto editable = service().handle(
        "runtimePatch/editFunction", object({{"functionId", function_id}, {"implementation", "replacement"}}));
    ASSERT_TRUE(editable.at("status").string() == "created" || editable.at("status").string() == "existing")
        << editable.stringify();
    std::ifstream editable_source_file(editable.at("sourcePath").string(), std::ios::binary);
    ASSERT_TRUE(editable_source_file) << editable.at("sourcePath").string();
    const std::string editable_source{std::istreambuf_iterator<char>{editable_source_file},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_source.find(function_name + "("), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("// <recode-function id="), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find(sibling_function_name + "("), std::string::npos) << editable_source;
    std::ifstream editable_header_file(editable.at("headerPath").string(), std::ios::binary);
    ASSERT_TRUE(editable_header_file) << editable.at("headerPath").string();
    const std::string editable_header{std::istreambuf_iterator<char>{editable_header_file},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_header.find(function_name + "("), std::string::npos) << editable_header;
    EXPECT_EQ(editable_header.find(sibling_function_name + "("), std::string::npos) << editable_header;

    const auto grouped_map = source_map_when_ready(
        service(), object({{"documentPath", implementation_layout.at("absolutePath").string()},
                           {"functionId", function_id}}),
        function_id);
    const auto grouped_function_entry = std::ranges::find_if(grouped_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
               entry.at("editTarget").string() == "prototype";
    });
    ASSERT_NE(grouped_function_entry, grouped_map.at("entries").array().end()) << grouped_map.stringify();
    const auto declaration_name = implementation_text.find("update_entity_pointer(");
    ASSERT_NE(declaration_name, std::string::npos) << implementation_text;
    const auto declaration_line_start = implementation_text.rfind('\n', declaration_name);
    const auto declaration_line = static_cast<std::int64_t>(
        std::count(implementation_text.begin(),
                   implementation_text.begin() + static_cast<std::ptrdiff_t>(declaration_name), '\n'));
    const auto declaration_column = static_cast<std::int64_t>(
        declaration_name - (declaration_line_start == std::string::npos ? 0U : declaration_line_start + 1U));
    const auto& mapped_declaration_range = grouped_function_entry->at("range");
    EXPECT_EQ(mapped_declaration_range.at("startLine").integer(), declaration_line) << implementation_text;
    EXPECT_LE(mapped_declaration_range.at("startCharacter").integer(), declaration_column);
    EXPECT_GE(mapped_declaration_range.at("endCharacter").integer(),
              declaration_column + static_cast<std::int64_t>(std::string_view{"update_entity_pointer"}.size()));
    const auto resolved_declaration = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", implementation_layout.at("absolutePath").string()},
                {"functionId", function_id},
                {"line", declaration_line},
                {"character", declaration_column}}));
    ASSERT_FALSE(resolved_declaration.is_null()) << grouped_function_entry->stringify() << "\n"
                                                 << implementation_text;
    EXPECT_EQ(resolved_declaration.at("entityType").string(), "function");
    EXPECT_EQ(resolved_declaration.at("entityId").string(), function_id);

    // A structure with no indexed methods still groups successfully as a header-only file. Grouping itself must not
    // emit an empty implementation file; explicitly opening its adjacent .cpp may create an ordinary empty layout.
    constexpr std::string_view empty_structure_id{"type.rpc.empty_group_structure"};
    constexpr std::string_view empty_structure_header{"types/rpc-empty-group-structure.h"};
    static_cast<void>(service().handle(
        "type/create",
        object({{"type", object({{"id", std::string{empty_structure_id}},
                                 {"name", "RpcEmptyGroupStructure"},
                                 {"kind", "structure"},
                                 {"size", std::int64_t{1}},
                                 {"alignment", std::int64_t{1}},
                                 {"fields", JsonValue{JsonValue::Array{}}}})}})));
    const auto empty_group_path = "classes/RpcEmptyGroupStructure/RpcEmptyGroupStructure.h";
    const auto empty_group = collect_with_index_retry(
        object({{"typeId", std::string{empty_structure_id}}, {"relativePath", empty_group_path}}));
    EXPECT_EQ(empty_group.at("functionCount").integer(), 0);
    const auto empty_group_changed = std::ranges::find_if(empty_group.at("changedFiles").array(), [&](const auto& path) {
        return path.is_string() && path.string() == empty_group_path;
    });
    ASSERT_NE(empty_group_changed, empty_group.at("changedFiles").array().end()) << empty_group.stringify();
    const auto empty_group_header_layout =
        service().handle("source/file/get", object({{"relativePath", empty_group_path}}));
    EXPECT_TRUE(has_member(empty_group_header_layout, "type", empty_structure_id, "declaration"));
    const auto empty_implementation_path = "classes/RpcEmptyGroupStructure/RpcEmptyGroupStructure.cpp";
    const auto empty_implementation_absolute_path =
        std::filesystem::path{empty_group_header_layout.at("absolutePath").string()}
            .replace_filename("RpcEmptyGroupStructure.cpp");
    EXPECT_FALSE(std::filesystem::exists(empty_implementation_absolute_path));
    const auto empty_implementation_layout =
        service().handle("source/file/get", object({{"relativePath", empty_implementation_path}}));
    EXPECT_EQ(empty_implementation_layout.at("relativePath").string(), empty_implementation_path);
    EXPECT_TRUE(empty_implementation_layout.at("members").array().empty());
    EXPECT_FALSE(std::filesystem::exists(empty_implementation_absolute_path));

    // An existing empty managed implementation is retired from the SQLite layout and removed through the runtime
    // artifact provider when collection still finds no eligible methods.
    {
        std::ofstream stale_implementation{empty_implementation_absolute_path, std::ios::binary};
        ASSERT_TRUE(stale_implementation.is_open());
        stale_implementation << "// stale empty grouped implementation\n";
        ASSERT_TRUE(stale_implementation.good());
    }
    const auto regrouped_empty = collect_with_index_retry(
        object({{"typeId", std::string{empty_structure_id}}, {"relativePath", empty_group_path}}));
    EXPECT_EQ(regrouped_empty.at("functionCount").integer(), 0);
    EXPECT_FALSE(std::filesystem::exists(empty_implementation_absolute_path));
    EXPECT_TRUE(std::ranges::any_of(regrouped_empty.at("removedFiles").array(), [&](const auto& path) {
        return path.is_string() && path.string() == empty_implementation_path;
    })) << regrouped_empty.stringify();
}
} // namespace
} // namespace recode::runtime::rpc::tests
