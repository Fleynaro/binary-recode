// Module purpose: Covers generic generated-source ownership, mixed headers, path validation, and type rendering.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.source_file_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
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

TEST_F(BackendServiceIntegrationTest, GenericSourceFileSharesTypeFunctionAndGlobalMembers) {
    // Other integration cases share this backend process and can leave project symbols or analysis state behind.
    // Run this membership test against a fresh root so its global lookup comes from its own fixture analysis.
    const auto closed = service().handle("project/close", object({}));
    ASSERT_EQ(closed.at("state").string(), "closed");
    reopen_after_close();
    ASSERT_TRUE(setup_error_.empty()) << setup_error_;

    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : service().handle("analysis/catalog", object({})).array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        if (analyzer_id != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer_id);
    }
    static_cast<void>(
        start_analysis_when_idle(object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}})));

    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto secondary_function_id = function_id_for_export("filler_engine_a");
    ASSERT_NE(secondary_function_id, function_id);
    // Only these two function artifacts are inputs to this shared-file case. Request them directly rather than
    // materializing every function in the analyzed project.
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(decompiler_get_when_ready(service(), secondary_function_id));

    constexpr std::string_view shared_path{"classes/RpcShared/RpcShared.h"};
    const auto created = service().handle(
        "type/create", object({{"type", structure_descriptor("type.rpc.shared-header", "RpcSharedHeader")}}));
    ASSERT_EQ(created.at("entityId").string(), "type.rpc.shared-header");
    const auto set_location = [](std::string_view entity_kind, std::string entity_id,
                                 std::string_view role, std::string_view path) {
        try {
            return service().handle(
                "source/entity/location/set",
                object({{"entityKind", std::string{entity_kind}}, {"entityId", std::move(entity_id)},
                        {"role", std::string{role}}, {"relativePath", std::string{path}}}));
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string{entity_kind} + " location assignment failed: " + error.what());
        }
    };
    SCOPED_TRACE("assigning the new type to the shared header");
    const auto assigned_type = set_location("type", "type.rpc.shared-header", "declaration", shared_path);
    EXPECT_EQ(assigned_type.at("fileId").string(), "generated-source:classes/RpcShared/RpcShared.h");

    SCOPED_TRACE("assigning the existing function to the shared header");
    const auto assigned_function = set_location("function", function_id, "declaration", shared_path);
    EXPECT_EQ(assigned_function.at("fileId").string(), "generated-source:classes/RpcShared/RpcShared.h");
    SCOPED_TRACE("assigning a second function to the shared header");
    const auto assigned_secondary_function =
        set_location("function", secondary_function_id, "declaration", shared_path);
    EXPECT_EQ(assigned_secondary_function.at("fileId").string(), "generated-source:classes/RpcShared/RpcShared.h");

    // This test needs one analyzed global identity, not project-wide source generation and a scan of every global
    // header. Use the same bounded symbol search used by other integration tests; selected file generation is tested
    // below when the global is placed into the shared source units.
    const auto global_id = global_id_for_export("engine_state");
    ASSERT_FALSE(global_id.empty());

    const auto assigned_global = set_location("global", global_id, "declaration", shared_path);
    EXPECT_EQ(assigned_global.at("fileId").string(), "generated-source:classes/RpcShared/RpcShared.h");
    constexpr std::string_view shared_definition_path{"classes/RpcShared/RpcShared.cpp"};
    const auto assigned_global_definition = set_location("global", global_id, "definition", shared_definition_path);
    EXPECT_EQ(assigned_global_definition.at("fileId").string(),
              "generated-source:classes/RpcShared/RpcShared.cpp");

    auto shared_file = service().handle(
        "source/file/get", object({{"relativePath", std::string{shared_path}}}));
    EXPECT_EQ(shared_file.at("fileId").string(), "generated-source:classes/RpcShared/RpcShared.h");
    EXPECT_EQ(shared_file.at("kind").string(), "header");
    EXPECT_FALSE(shared_file.at("generateMasm").boolean());
    EXPECT_TRUE(source_file_has_member(shared_file, "type", "type.rpc.shared-header", "declaration"))
        << shared_file.stringify();
    EXPECT_TRUE(source_file_has_member(shared_file, "function", function_id, "declaration"))
        << shared_file.stringify();
    EXPECT_TRUE(source_file_has_member(shared_file, "function", secondary_function_id, "declaration"))
        << shared_file.stringify();
    EXPECT_TRUE(source_file_has_member(shared_file, "global", global_id, "declaration"))
        << shared_file.stringify();

    // Force a function-member order opposite the SQLite identity query's ascending order. The runtime provider
    // must restore persisted layout order after its bounded batch lookup before the source map is composed.
    std::vector<JsonValue> ordered_function_members;
    JsonValue::Array manual_member_order;
    for (const auto& member : shared_file.at("members").array()) {
        if (member.at("entityKind").string() == "function" &&
            member.at("role").string() == "declaration")
            ordered_function_members.push_back(member);
        else
            manual_member_order.push_back(member);
    }
    ASSERT_EQ(ordered_function_members.size(), 2U);
    std::ranges::sort(ordered_function_members, [](const JsonValue& left, const JsonValue& right) {
        return left.at("entityId").string() > right.at("entityId").string();
    });
    std::vector<std::string> expected_function_order;
    for (const auto& member : ordered_function_members) {
        expected_function_order.push_back(member.at("entityId").string());
        manual_member_order.push_back(member);
    }
    auto ascending_function_order = expected_function_order;
    std::ranges::sort(ascending_function_order);
    ASSERT_NE(expected_function_order, ascending_function_order);
    static_cast<void>(service().handle(
        "source/file/layout/set",
        object({{"fileId", shared_file.at("fileId")}, {"orderMode", "manual"},
                {"memberOrder", JsonValue{std::move(manual_member_order)}}})));
    shared_file = service().handle("source/file/get", object({{"fileId", shared_file.at("fileId")}}));
    telemetry::SpanCaptureScope captured_shared_header_map;
    const auto shared_header_map = source_map_when_ready(
        service(), object({{"documentPath", (project_root_ / "recode" / shared_path).string()},
                           {"generatedFileRelativePath", std::string{shared_path}}}),
        secondary_function_id);
    std::vector<std::string> mapped_function_order;
    // Each function intentionally contributes a narrow name range and a full declaration range. Compare the
    // ordered function identities while retaining both navigation ranges in the actual map.
    for (const auto& entry : shared_header_map.at("entries").array())
        if (entry.at("entityType").string() == "function" &&
            entry.at("editTarget").string() == "prototype") {
            const auto& function_id = entry.at("entityId").string();
            if (mapped_function_order.empty() || mapped_function_order.back() != function_id)
                mapped_function_order.push_back(function_id);
        }
    EXPECT_EQ(mapped_function_order, expected_function_order) << shared_header_map.stringify();
    const auto shared_header_provider = std::ranges::find(captured_shared_header_map.spans(),
                                                          "source.provider.source_map_function_selection",
                                                          &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(shared_header_provider, captured_shared_header_map.spans().end());
    const auto selected_shared_function_count = std::ranges::find(shared_header_provider->attributes,
                                                                  "recode.source.provider.function_count",
                                                                  &telemetry::Field::key);
    ASSERT_NE(selected_shared_function_count, shared_header_provider->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(selected_shared_function_count->value));
    EXPECT_EQ(std::get<std::int64_t>(selected_shared_function_count->value), 2)
        << "The shared header map must query only its two function members";

    const auto type_detail = service().handle("type/get", object({{"typeId", "type.rpc.shared-header"}}));
    EXPECT_EQ(type_detail.at("sourceFile").at("fileId").string(), shared_file.at("fileId").string());
    EXPECT_EQ(type_detail.at("sourceFile").at("relativePath").string(), std::string{shared_path});

    const auto global_detail = service().handle("global/get", object({{"globalId", global_id}}));
    const auto definition_path = global_detail.at("definitionPath").string();
    ASSERT_FALSE(definition_path.empty()) << global_detail.stringify();
    EXPECT_EQ(definition_path, std::string{shared_definition_path});
    const auto default_definition = service().handle(
        "source/file/get", object({{"relativePath", definition_path}}));
    EXPECT_EQ(default_definition.at("fileId").string(), "generated-source:" + definition_path);
    EXPECT_EQ(default_definition.at("kind").string(), "implementation");
    EXPECT_FALSE(default_definition.at("generateMasm").boolean());
    EXPECT_TRUE(source_file_has_member(default_definition, "global", global_id, "definition"))
        << default_definition.stringify();
    auto global_definition_assembly_path = std::filesystem::path{definition_path};
    global_definition_assembly_path.replace_extension(".asm");
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / global_definition_assembly_path))
        << "A globals-only .cpp must not publish an empty MASM companion";
    const auto default_definition_map = service().handle(
        "source/map", object({{"documentPath", (project_root_ / "recode" / definition_path).string()},
                               {"generatedFileRelativePath", definition_path}}));
    const auto& definition_entries = default_definition_map.at("entries").array();
    const auto global_name_entry = std::ranges::find_if(definition_entries, [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
               entry.at("editTarget").string() == "name";
    });
    ASSERT_NE(global_name_entry, definition_entries.end()) << default_definition_map.stringify();
    const auto& global_name_range = global_name_entry->at("range");
    const auto resolved_definition_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", (project_root_ / "recode" / definition_path).string()},
                {"line", global_name_range.at("startLine").integer()},
                {"character", global_name_range.at("startCharacter").integer()}}));
    ASSERT_TRUE(resolved_definition_symbol.is_object()) << resolved_definition_symbol.stringify();
    EXPECT_EQ(resolved_definition_symbol.at("entityType").string(), "global");
    EXPECT_EQ(resolved_definition_symbol.at("entityId").string(), global_id);

    // A global implementation joins an ordinary function .cpp through the same physical-file membership model.
    // This catches regressions where global definitions are published as synthetic globals-only companions.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto function_tree = wait_for_function_source_files(function_id);
    const auto function_implementation = std::ranges::find_if(function_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" &&
               source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(function_implementation, function_tree.at("files").array().end()) << function_tree.stringify();
    const auto mixed_path = function_implementation->at("relativePath").string();
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "global"}, {"entityId", global_id}, {"role", "definition"},
                {"relativePath", mixed_path}})));

    const auto mixed_file = service().handle("source/file/get", object({{"relativePath", mixed_path}}));
    EXPECT_TRUE(source_file_has_member(mixed_file, "global", global_id, "definition"))
        << mixed_file.stringify();
    EXPECT_TRUE(source_file_has_member(mixed_file, "function", function_id, "definition"))
        << mixed_file.stringify();
    ASSERT_TRUE(mixed_file.at("generateMasm").boolean()) << mixed_file.stringify();
    std::ifstream mixed_source{project_root_ / "recode" / mixed_path, std::ios::binary};
    ASSERT_TRUE(mixed_source) << mixed_path;
    const std::string mixed_text{std::istreambuf_iterator<char>{mixed_source},
                                 std::istreambuf_iterator<char>{}};
    EXPECT_NE(mixed_text.find("// <recode-global id=\"" + global_id + "\">"), std::string::npos)
        << mixed_text;
    EXPECT_NE(mixed_text.find("// <recode-function id=\"" + function_id + "\">"), std::string::npos)
        << mixed_text;
    telemetry::SpanCaptureScope captured_mixed_map;
    const auto mapped_definition = service().handle(
        "source/map", object({{"documentPath", (project_root_ / "recode" / mixed_path).string()},
                               {"generatedFileRelativePath", mixed_path}}));
    EXPECT_TRUE(std::ranges::any_of(mapped_definition.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id;
    })) << mapped_definition.stringify();
    EXPECT_TRUE(std::ranges::any_of(mapped_definition.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
               entry.at("editTarget").string() == "prototype";
    })) << mapped_definition.stringify();
    const auto source_map_provider = std::ranges::find(captured_mixed_map.spans(),
                                                       "source.provider.source_map_function_selection",
                                                       &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(source_map_provider, captured_mixed_map.spans().end())
        << "Grouped documents must resolve functions through runtime file membership";
    const auto selected_function_count = std::ranges::find(source_map_provider->attributes,
                                                           "recode.source.provider.function_count",
                                                           &telemetry::Field::key);
    ASSERT_NE(selected_function_count, source_map_provider->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(selected_function_count->value));
    EXPECT_EQ(std::get<std::int64_t>(selected_function_count->value), 1)
        << "The mixed document map must only load its one function member";

}

/// Exercises sidecar publication and layout toggles with the same projected switch references as the migration profile.
TEST_F(BackendServiceIntegrationTest, GeneratedCppFileDefaultsToAndTogglesMasmCompanion) {
    const auto project_root = std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-masm-switch-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService migration_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto imported = migration_service.handle(
        "project/migrate", object({{"formatId", "ghidra.gzf"}, {"sourcePath", RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH},
                                   {"destinationPath", project_root.string()}, {"projectName", "GZF MASM switch"}}));
    ASSERT_EQ(imported.at("manifest").at("formatId").string(), "ghidra.gzf");
    static_cast<void>(migration_service.handle("workspace/load", object({})));

    // The native PE analysis fixture has no computed edges for these switches; the archive preserves the XREFs
    // required to verify both ordinary dispatch and orphaned case recovery through the real publication path. The
    // target set mixes functions with jump-table/global entities, so MASM function snapshot loading must filter
    // non-function identities instead of treating them as missing function definitions.
    const auto workspace = migration_service.handle("workspace/load", object({}));
    const auto switch_function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& function) {
        return function.at("name").string() == "switch_mode" && function.at("namespace").string().empty();
    });
    ASSERT_NE(switch_function, workspace.at("functions").array().end()) << workspace.stringify();
    const auto function_id = switch_function->at("id").string();
    const auto refresh = migration_service.handle("source/refreshEntity", object({{"entityId", function_id}}));
    ASSERT_FALSE(refresh.at("invalidatedFiles").array().empty()) << refresh.stringify();
    const auto mixed_path = refresh.at("invalidatedFiles").array().front().string();
    ASSERT_TRUE(mixed_path.ends_with(".cpp")) << refresh.stringify();
    const auto layout = wait_for_generated_source_file_layout(migration_service, mixed_path);
    ASSERT_TRUE(layout.at("generateMasm").boolean()) << layout.stringify();

    auto masm_path = std::filesystem::path{mixed_path};
    masm_path.replace_extension(".asm");
    const auto masm_file_path = project_root / "recode" / masm_path;
    std::string masm_wait_error;
    /// Polls for sidecar output and records file/task failures for actionable test diagnostics.
    const auto wait_for_masm_companion = [&] {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        const auto file_id = layout.at("fileId").string();
        while (std::chrono::steady_clock::now() < deadline) {
            std::error_code file_error;
            if (std::filesystem::is_regular_file(masm_file_path, file_error))
                return true;
            if (file_error && file_error != std::errc::no_such_file_or_directory) {
                masm_wait_error = "Unable to inspect the expected MASM companion: " + file_error.message();
                return false;
            }
            const auto tasks = migration_service.handle(
                "taskQueue/list", object({{"queue", "masm_companion_generation"},
                                          {"taskKind", "regenerate_masm_companion"}, {"status", "all"},
                                          {"query", file_id}, {"limit", std::int64_t{20}}}));
            const auto task_name = "Regenerate MASM companion: " + file_id;
            const auto task = std::ranges::find_if(tasks.at("tasks").array(), [&](const auto& candidate) {
                return candidate.at("taskName").string() == task_name;
            });
            if (task != tasks.at("tasks").array().end()) {
                const auto status = task->at("status").string();
                if (status == "failed" || status == "cancelled" || status == "superseded") {
                    masm_wait_error = "MASM companion task ended as " + status + ": " + task->stringify();
                    return false;
                }
                if (status == "completed") {
                    masm_wait_error = "MASM companion task completed without publishing " + masm_file_path.string();
                    return false;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        }
        masm_wait_error = "Timed out waiting for MASM companion " + masm_file_path.string();
        return false;
    };
    ASSERT_TRUE(wait_for_masm_companion()) << masm_wait_error;
    std::ifstream masm_source{masm_file_path, std::ios::binary};
    ASSERT_TRUE(masm_source) << masm_file_path.string();
    const std::string masm_text{std::istreambuf_iterator<char>{masm_source},
                                std::istreambuf_iterator<char>{}};
    masm_source.close();
    EXPECT_NE(masm_text.find("OPTION CASEMAP:NONE"), std::string::npos) << masm_text;
    EXPECT_NE(masm_text.find(".code"), std::string::npos) << masm_text;
    const auto function_end = masm_text.find(" ENDP\n");
    const auto data_segment = masm_text.find("recode_masm_rdata SEGMENT");
    const auto dispatch_table = masm_text.find(" LABEL DWORD\n");
    ASSERT_NE(function_end, std::string::npos) << masm_text;
    ASSERT_NE(data_segment, std::string::npos) << masm_text;
    ASSERT_NE(dispatch_table, std::string::npos) << masm_text;
    EXPECT_LT(function_end, data_segment) << masm_text;
    EXPECT_LT(data_segment, dispatch_table) << masm_text;
    const auto table_definition = masm_text.find(" LABEL DWORD\nDD IMAGEREL L_ram_", data_segment);
    ASSERT_NE(table_definition, std::string::npos) << masm_text;
    const auto table_line_start = masm_text.rfind('\n', table_definition);
    ASSERT_NE(table_line_start, std::string::npos) << masm_text;
    auto table_name = std::string_view{masm_text}.substr(table_line_start + 1U,
                                                         table_definition - table_line_start - 1U);
    const auto table_name_start = table_name.find_first_not_of(" \t");
    ASSERT_NE(table_name_start, std::string_view::npos) << masm_text;
    table_name.remove_prefix(table_name_start);
    const auto table_name_end = table_name.find_last_not_of(" \t");
    ASSERT_NE(table_name_end, std::string_view::npos) << masm_text;
    table_name = table_name.substr(0U, table_name_end + 1U);
    EXPECT_NE(masm_text.find(std::string{"IMAGEREL "} + std::string{table_name}), std::string::npos) << masm_text;
    EXPECT_EQ(masm_text.find("Unresolved copied address field"), std::string::npos) << masm_text;

    const auto disabled = migration_service.handle(
        "source/file/layout/set",
        object({{"fileId", layout.at("fileId")}, {"generateMasm", false}}));
    const auto disabled_layout = migration_service.handle("source/file/get", object({{"fileId", layout.at("fileId")}}));
    EXPECT_FALSE(disabled_layout.at("generateMasm").boolean()) << disabled_layout.stringify();
    EXPECT_TRUE(std::ranges::any_of(disabled.at("removedFiles").array(), [&](const auto& path) {
        return path.string() == masm_path.generic_string();
    })) << disabled.stringify();
    EXPECT_FALSE(std::filesystem::exists(masm_file_path));

    static_cast<void>(migration_service.handle(
        "source/file/layout/set",
        object({{"fileId", layout.at("fileId")}, {"generateMasm", true}})));
    EXPECT_TRUE(wait_for_masm_companion()) << masm_wait_error;
}

TEST_F(BackendServiceIntegrationTest, GenericSourceFileLookupRequiresOneStoredFileRecord) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    expect_rpc_error(
        [&] {
            return service().handle("source/file/get", object({{"relativePath", "types/not-created.h"}}));
        },
        -32602, "Unknown generated source file");
    expect_rpc_error(
        [&] {
            return service().handle("source/file/layout/set",
                                    object({{"fileId", "generated-source:types/not-created.h"},
                                            {"orderMode", "manual"}, {"memberOrder", JsonValue::Array{}}}));
        },
        -32602, "Unknown generated source file");
    expect_rpc_error(
        [&] {
            return service().handle("source/entity/location/set",
                                    object({{"entityKind", "type"}, {"entityId", "type.player_kind"},
                                            {"role", "declaration"}, {"relativePath", "../escape.h"}}));
        },
        -32602, "empty or escaping path segment");
}

TEST_F(BackendServiceIntegrationTest, GenericSourceFileLayoutRetainsZeroSizedFunctionSignatureAliases) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view relative_path{"types/rpc-zero-signature.h"};
    auto signature = signature_descriptor("type.rpc.layout.zero-signature", "RpcZeroSizedFunctionAlias");
    signature.object()["size"] = std::int64_t{0};
    signature.object()["functionSignature"].object()["parameters"].array()[0].object()["id"] =
        "parameter.rpc.layout.zero-signature";
    static_cast<void>(service().handle("type/create", object({{"type", signature}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.layout.zero-signature"},
                {"role", "declaration"}, {"relativePath", std::string{relative_path}}})));

    const auto layout = service().handle(
        "source/file/get", object({{"relativePath", std::string{relative_path}}}));
    const auto member = std::ranges::find_if(layout.at("members").array(), [](const auto& candidate) {
        return candidate.at("entityKind").string() == "type" &&
               candidate.at("entityId").string() == "type.rpc.layout.zero-signature";
    });
    ASSERT_NE(member, layout.at("members").array().end()) << layout.stringify();
    EXPECT_EQ(member->at("displayName").string(), "RpcZeroSizedFunctionAlias");
    EXPECT_TRUE(member->at("hasSourceDeclaration").boolean());
}

TEST_F(BackendServiceIntegrationTest, ImportedWcharArraysUseTargetCompilerAbiWithoutByteOverlays) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view relative_path{"types/rpc-imported-wchar-layout.h"};
    const auto assign_type = [&](std::string_view type_id) {
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", std::string{type_id}},
                    {"role", "declaration"}, {"relativePath", std::string{relative_path}}})));
    };
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.imported.wchar"},
                                                 {"name", "wchar_t"}, {"kind", "unknown"},
                                                 {"size", std::int64_t{1}}, {"alignment", std::int64_t{1}}})}})));
    assign_type("type.rpc.imported.wchar");

    const auto create_array = [&](std::string id, std::string name, std::int64_t byte_size,
                                  std::int64_t element_count) {
        const auto type_id = id;
        static_cast<void>(service().handle(
            "type/create", object({{"type", object({{"id", std::move(id)}, {"name", std::move(name)},
                                                     {"kind", "array"}, {"size", byte_size},
                                                     {"alignment", std::int64_t{2}},
                                                     {"elementTypeId", "type.rpc.imported.wchar"},
                                                     {"elementCount", element_count}})}})));
        assign_type(type_id);
    };
    create_array("type.rpc.imported.wchar.array.64", "RpcWcharArray64", 128, 64);
    create_array("type.rpc.imported.wchar.array.16", "RpcWcharArray16", 32, 16);
    create_array("type.rpc.imported.wchar.array.85", "RpcWcharArray85", 170, 85);

    const auto structure = object({
        {"id", "type.rpc.imported.locale-strings"}, {"name", "RpcLocaleStrings"}, {"kind", "struct"},
        {"size", std::int64_t{458}}, {"alignment", std::int64_t{2}},
        {"fields", JsonValue{JsonValue::Array{
                       object({{"id", "field.rpc.imported.locale.language"}, {"name", "szLanguage"},
                               {"typeId", "type.rpc.imported.wchar.array.64"}, {"offset", std::int64_t{0}},
                               {"length", std::int64_t{128}}, {"ordinal", std::int64_t{0}}}),
                       object({{"id", "field.rpc.imported.locale.country"}, {"name", "szCountry"},
                               {"typeId", "type.rpc.imported.wchar.array.64"}, {"offset", std::int64_t{128}},
                               {"length", std::int64_t{128}}, {"ordinal", std::int64_t{1}}}),
                       object({{"id", "field.rpc.imported.locale.code-page"}, {"name", "szCodePage"},
                               {"typeId", "type.rpc.imported.wchar.array.16"}, {"offset", std::int64_t{256}},
                               {"length", std::int64_t{32}}, {"ordinal", std::int64_t{2}}}),
                       object({{"id", "field.rpc.imported.locale.name"}, {"name", "szLocaleName"},
                               {"typeId", "type.rpc.imported.wchar.array.85"}, {"offset", std::int64_t{288}},
                               {"length", std::int64_t{170}}, {"ordinal", std::int64_t{3}}}),
                   }}}});
    static_cast<void>(service().handle("type/create", object({{"type", structure}})));
    assign_type("type.rpc.imported.locale-strings");

    const auto header_path = project_root_ / "recode" / relative_path;
    std::ifstream input{header_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << header_path;
    const std::string header{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>()};
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_padding_"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLanguage[64]; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCountry[64]; // offset 128"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCodePage[16]; // offset 256"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLocaleName[85]; // offset 288"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(RpcLocaleStrings) == 458"), std::string::npos) << header;
}

} // namespace
} // namespace recode::runtime::rpc::tests
