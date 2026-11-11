// Module purpose: Covers type-file ownership, ordering, path validation, and canonical source mutations.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.type_file_integration_tests;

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
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies type-file creation, ordering, reassignment on deletion, and strict path/member validation.
TEST_F(BackendServiceIntegrationTest, TypeFileBindingsAreOrderedAndSafe) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto first_file = service().handle(
        "type/file/create",
        object({{"file", object({{"fileId", "type-file.rpc.group"},
                                 {"relativePath", "types/rpc-group.h"},
                                 {"typeIds", JsonValue{strings({"type.player_kind", "type.player_id"})}}})}}));
    EXPECT_EQ(first_file.at("fileBinding").at("fileId").string(), "type-file.rpc.group");
    const auto filtered = service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}}));
    ASSERT_EQ(filtered.array().size(), 1U);
    ASSERT_EQ(filtered.array().front().at("typeIds").array().size(), 2U);
    EXPECT_EQ(filtered.array().front().at("typeIds").array()[0].string(), "type.player_kind");
    const auto all_files_after_move = service().handle("type/file/list", object({}));
    for (const auto moved_id : {std::string_view{"type.player_kind"}, std::string_view{"type.player_id"}}) {
        std::size_t ownership_count = 0;
        for (const auto& file : all_files_after_move.array())
            ownership_count += static_cast<std::size_t>(std::ranges::count(
                file.at("typeIds").array(), moved_id, [](const auto& value) { return value.string(); }));
        EXPECT_EQ(ownership_count, 1U);
    }

    const auto file_revision = filtered.array().front().at("revision").integer();
    const auto reordered = service().handle(
        "type/file/update", object({{"fileId", "type-file.rpc.group"},
                                    {"expectedRevision", file_revision},
                                    {"relativePath", "types/rpc-group-renamed.h"},
                                    {"typeIds", JsonValue{strings({"type.player_id", "type.player_kind"})}}}));
    EXPECT_EQ(reordered.at("fileBinding").at("relativePath").string(), "types/rpc-group-renamed.h");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/update",
                                    object({{"fileId", "type-file.rpc.group"}, {"expectedRevision", file_revision}}));
        },
        -32602, "Stale type file revision");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create",
                                    object({{"fileId", "type-file.bad"}, {"relativePath", "../escape.h"}}));
        },
        -32602, "normalized project-relative .h path");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create", object({{"fileId", "type-file.bad"},
                                                                {"relativePath", "types/bad.h"},
                                                                {"typeIds", JsonValue{strings({"missing"})}}}));
        },
        -32602, "unknown type");

    const auto empty = service().handle(
        "type/file/create", object({{"fileId", "type-file.rpc.empty"}, {"relativePath", "types/rpc-empty.h"}}));
    ASSERT_EQ(empty.at("fileBinding").at("fileId").string(), "type-file.rpc.empty");
    const auto non_empty_delete = service().handle(
        "type/file/delete", object({{"fileId", "type-file.rpc.group"}, {"reassignFileId", "type-file.rpc.empty"}}));
    EXPECT_EQ(non_empty_delete.at("entityId").string(), "type-file.rpc.group");
    EXPECT_FALSE(non_empty_delete.at("removedFiles").array().empty());
    EXPECT_TRUE(non_empty_delete.at("invalidatedFiles").is_array());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}})).array().empty());
    EXPECT_EQ(service()
                  .handle("type/file/delete",
                          object({{"fileId", "type-file.rpc.empty"}, {"reassignFileId", "type-file.primitives"}}))
                  .at("entityId")
                  .string(),
              "type-file.rpc.empty");
    expect_rpc_error([&] { return service().handle("type/file/delete", object({{"fileId", "missing"}})); }, -32602,
                     "Unknown type file");
}

/// Rebinding several types updates both generated headers without leaving stale declarations in the old file.
TEST_F(BackendServiceIntegrationTest, TypeFileCreateMovesDeclarationsAndReconcilesBothHeaders) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view old_file_id{"type-file.rpc.rebind.old"};
    constexpr std::string_view old_path{"types/rpc-rebind-old.h"};
    constexpr std::string_view target_file_id{"type-file.rpc.rebind.target"};
    constexpr std::string_view target_path{"types/rpc-rebind-target.h"};
    constexpr std::string_view renamed_target_path{"types/rpc-rebind-target-renamed.h"};
    constexpr std::array<std::string_view, 4> type_ids{"type.rpc.rebind.first", "type.rpc.rebind.second",
                                                       "type.rpc.rebind.retained", "type.rpc.rebind.added"};

    for (std::size_t index = 0; index < type_ids.size(); ++index) {
        const auto descriptor = structure_descriptor(std::string{type_ids[index]},
                                                     "RpcRebindType" + std::to_string(index), std::string{old_file_id});
        static_cast<void>(
            service().handle("type/create", object({{"type", descriptor}, {"relativePath", std::string{old_path}}})));
    }

    const auto moved = service().handle(
        "type/file/create",
        object({{"file",
                 object({{"fileId", std::string{target_file_id}},
                         {"relativePath", std::string{target_path}},
                         {"typeIds", JsonValue{strings({std::string{type_ids[0]}, std::string{type_ids[1]}})}}})}}));
    const auto contains_path = [](const JsonValue& values, std::string_view path) {
        return std::ranges::any_of(values.array(),
                                   [&](const auto& value) { return value.is_string() && value.string() == path; });
    };
    EXPECT_TRUE(contains_path(moved.at("changedFiles"), old_path));
    EXPECT_TRUE(contains_path(moved.at("changedFiles"), target_path));
    EXPECT_TRUE(contains_path(moved.at("invalidatedFiles"), old_path));
    EXPECT_TRUE(contains_path(moved.at("invalidatedFiles"), target_path));

    const auto old_binding = service().handle("type/file/list", object({{"fileId", std::string{old_file_id}}}));
    ASSERT_EQ(old_binding.array().size(), 1U);
    ASSERT_EQ(old_binding.array().front().at("typeIds").array().size(), 2U);
    EXPECT_EQ(old_binding.array().front().at("typeIds").array().front().string(), type_ids[2]);
    EXPECT_EQ(old_binding.array().front().at("typeIds").array().back().string(), type_ids[3]);
    const auto target_binding = service().handle("type/file/list", object({{"fileId", std::string{target_file_id}}}));
    ASSERT_EQ(target_binding.array().size(), 1U);
    ASSERT_EQ(target_binding.array().front().at("typeIds").array().size(), 2U);

    const auto read_header = [&](std::string_view path) {
        std::ifstream input{project_root_ / "recode" / std::filesystem::path{path}, std::ios::binary};
        EXPECT_TRUE(input.is_open()) << path;
        return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    };
    const auto old_header = read_header(old_path);
    const auto target_header = read_header(target_path);
    const std::span<const std::string_view> moved_type_ids{type_ids.data(), 2U};
    const auto marker_for = [](std::string_view id) {
        return std::string{"<recode-type id=\""} + std::string{id} + "\">";
    };
    for (const auto id : moved_type_ids) {
        EXPECT_EQ(old_header.find(marker_for(id)), std::string::npos) << old_header;
        EXPECT_NE(target_header.find(marker_for(id)), std::string::npos) << target_header;
    }
    EXPECT_NE(old_header.find(marker_for(type_ids[2])), std::string::npos) << old_header;
    EXPECT_NE(old_header.find(marker_for(type_ids[3])), std::string::npos) << old_header;
    const auto old_layout = service().handle("source/file/get", object({{"relativePath", std::string{old_path}}}));
    EXPECT_EQ(std::ranges::count_if(old_layout.at("members").array(),
                                    [&](const auto& member) {
                                        return member.at("entityKind").string() == "type" &&
                                               std::ranges::find(moved_type_ids, member.at("entityId").string()) !=
                                                   moved_type_ids.end();
                                    }),
              0);

    const auto expanded = service().handle(
        "type/file/update",
        object({{"fileId", std::string{target_file_id}},
                {"typeIds",
                 JsonValue{strings({std::string{type_ids[0]}, std::string{type_ids[1]}, std::string{type_ids[3]}})}}}));
    EXPECT_TRUE(contains_path(expanded.at("changedFiles"), old_path));
    EXPECT_TRUE(contains_path(expanded.at("changedFiles"), target_path));
    const auto expanded_old_header = read_header(old_path);
    const auto expanded_target_header = read_header(target_path);
    EXPECT_NE(expanded_old_header.find(marker_for(type_ids[2])), std::string::npos) << expanded_old_header;
    EXPECT_EQ(expanded_old_header.find(marker_for(type_ids[3])), std::string::npos) << expanded_old_header;
    EXPECT_NE(expanded_target_header.find(marker_for(type_ids[3])), std::string::npos) << expanded_target_header;
    const auto expanded_target_layout =
        service().handle("source/file/get", object({{"relativePath", std::string{target_path}}}));
    ASSERT_EQ(expanded_target_layout.at("members").array().size(), 3U);

    const auto reduced = service().handle(
        "type/file/update",
        object({{"fileId", std::string{target_file_id}},
                {"typeIds", JsonValue{strings({std::string{type_ids[0]}, std::string{type_ids[3]}})}}}));
    EXPECT_TRUE(contains_path(reduced.at("changedFiles"), target_path));
    const auto reduced_binding = service().handle("type/file/list", object({{"fileId", std::string{target_file_id}}}));
    ASSERT_EQ(reduced_binding.array().size(), 1U);
    ASSERT_EQ(reduced_binding.array().front().at("typeIds").array().size(), 2U);
    EXPECT_EQ(reduced_binding.array().front().at("typeIds").array().front().string(), type_ids[0]);
    EXPECT_EQ(reduced_binding.array().front().at("typeIds").array().back().string(), type_ids[3]);
    const auto reduced_layout =
        service().handle("source/file/get", object({{"relativePath", std::string{target_path}}}));
    ASSERT_EQ(reduced_layout.at("members").array().size(), 2U);
    EXPECT_EQ(reduced_layout.at("members").array().front().at("entityId").string(), type_ids[0]);
    const auto unbound_type = service().handle("type/get", object({{"typeId", std::string{type_ids[1]}}}));
    EXPECT_TRUE(unbound_type.at("fileBinding").is_null());
    const auto reduced_header = read_header(target_path);
    EXPECT_NE(reduced_header.find(marker_for(type_ids[0])), std::string::npos) << reduced_header;
    EXPECT_NE(reduced_header.find(marker_for(type_ids[3])), std::string::npos) << reduced_header;
    EXPECT_EQ(reduced_header.find(marker_for(type_ids[1])), std::string::npos) << reduced_header;

    const auto renamed = service().handle(
        "type/file/update",
        object({{"fileId", std::string{target_file_id}}, {"relativePath", std::string{renamed_target_path}}}));
    EXPECT_TRUE(contains_path(renamed.at("changedFiles"), renamed_target_path));
    EXPECT_TRUE(contains_path(renamed.at("removedFiles"), target_path));
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode" / std::filesystem::path{target_path}));
    const auto renamed_header = read_header(renamed_target_path);
    EXPECT_NE(renamed_header.find(marker_for(type_ids[0])), std::string::npos) << renamed_header;
    EXPECT_NE(renamed_header.find(marker_for(type_ids[3])), std::string::npos) << renamed_header;
    EXPECT_EQ(renamed_header.find(marker_for(type_ids[1])), std::string::npos) << renamed_header;
}

/// Verifies the generated-file API falls back to legacy type-file bindings for both lookup forms.
TEST_F(BackendServiceIntegrationTest, GeneratedFileLayoutLookupResolvesLegacyTypeFileByIdOrPath) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto create_file_request = object({
        {"file", object({{"fileId", "type-file.rpc.layout-legacy"},
                          {"relativePath", "types/ghidra/engine/engine.h"},
                          {"typeIds", JsonValue{strings({"type.player_kind", "type.player_id"})}}})},
    });
    static_cast<void>(service().handle("type/file/create", create_file_request));

    const auto verify_members = [&](const JsonValue& layout) {
        EXPECT_EQ(layout.at("fileId").string(), "type-file.rpc.layout-legacy");
        ASSERT_EQ(layout.at("members").array().size(), 2U);
        EXPECT_EQ(layout.at("members").array()[0].at("entityKind").string(), "type");
        EXPECT_EQ(layout.at("members").array()[0].at("entityId").string(), "type.player_kind");
        EXPECT_EQ(layout.at("members").array()[0].at("displayName").string(),
                  service().handle("type/get", object({{"typeId", "type.player_kind"}})).at("name").string());
        EXPECT_TRUE(layout.at("members").array()[0].at("hasSourceDeclaration").boolean());
        EXPECT_EQ(layout.at("members").array()[1].at("entityKind").string(), "type");
        EXPECT_EQ(layout.at("members").array()[1].at("entityId").string(), "type.player_id");
        EXPECT_EQ(layout.at("members").array()[1].at("displayName").string(),
                  service().handle("type/get", object({{"typeId", "type.player_id"}})).at("name").string());
        EXPECT_TRUE(layout.at("members").array()[1].at("hasSourceDeclaration").boolean());
    };
    verify_members(service().handle("source/file/get", object({{"fileId", "type-file.rpc.layout-legacy"}})));
    const auto by_engine_path = service().handle(
        "source/file/get", object({{"relativePath", "types/ghidra/engine/engine.h"}}));
    verify_members(by_engine_path);
    const auto saved_manual_layout = service().handle(
        "source/file/layout/set", object({{"fileId", "type-file.rpc.layout-legacy"},
                                           {"expectedRevision", by_engine_path.at("revision")},
                                           {"orderMode", "manual"},
                                           {"groupByNamespace", true},
                                           {"namespaceOrder", JsonValue{strings({"engine"})}},
                                           {"memberOrder", JsonValue{JsonValue::Array{
                                                object({{"entityKind", "type"},
                                                        {"entityId", "type.player_id"},
                                                        {"role", "declaration"}}),
                                                object({{"entityKind", "type"},
                                                        {"entityId", "type.player_kind"},
                                                        {"role", "declaration"}})}}}}));
    EXPECT_FALSE(service().handle("source/file/get", object({{"fileId", "type-file.rpc.layout-legacy"}}))
                     .at("groupByNamespace")
                     .boolean());
    EXPECT_TRUE(service().handle("source/file/get", object({{"fileId", "type-file.rpc.layout-legacy"}}))
                    .at("namespaceOrder")
                    .array()
                    .empty());
    EXPECT_EQ(saved_manual_layout.at("fileId").string(), "type-file.rpc.layout-legacy");
}

/// Zero-sized function-signature descriptors still emit C++ aliases and must remain visible in generated layouts.
TEST_F(BackendServiceIntegrationTest, GeneratedLayoutRetainsZeroSizedFunctionSignatureAliases) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    auto signature = signature_descriptor("type.rpc.layout.zero-signature", "RpcZeroSizedFunctionAlias",
                                          "type-file.rpc.layout.zero-signature");
    signature.object()["size"] = std::int64_t{0};
    signature.object()["functionSignature"].object()["parameters"].array()[0].object()["id"] =
        "parameter.rpc.layout.zero-signature";
    static_cast<void>(service().handle(
        "type/create", object({{"type", signature}, {"relativePath", "types/rpc-zero-signature.h"}})));

    const auto layout = service().handle(
        "source/file/get", object({{"fileId", "type-file.rpc.layout.zero-signature"}}));
    const auto member = std::ranges::find_if(layout.at("members").array(), [](const auto& candidate) {
        return candidate.at("entityKind").string() == "type" &&
               candidate.at("entityId").string() == "type.rpc.layout.zero-signature";
    });
    ASSERT_NE(member, layout.at("members").array().end()) << layout.stringify();
    EXPECT_EQ(member->at("displayName").string(), "RpcZeroSizedFunctionAlias");
    EXPECT_TRUE(member->at("hasSourceDeclaration").boolean());
}

/// A materialized declaration marker takes precedence over a wrapper-kind visibility heuristic for this exact file.
TEST_F(BackendServiceIntegrationTest, GeneratedLayoutShowsTypesDeclaredInTheMaterializedHeader) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view type_id{"type.rpc.layout.source-backed-pointer"};
    constexpr std::string_view relative_path{"types/rpc-layout-source-backed.h"};
    const auto descriptor = object({{"id", std::string{type_id}},
                                    {"name", "RpcLayoutSourceBackedPointer"},
                                    {"kind", "pointer"},
                                    {"size", std::int64_t{8}},
                                    {"alignment", std::int64_t{8}},
                                    {"elementTypeId", "type.uint32"},
                                    {"fileId", "type-file.rpc.layout.source-backed"}});
    const auto prior_refreshes = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                  {"limit", std::int64_t{100}}}));
    std::int64_t prior_refresh_task_id{};
    for (const auto& task : prior_refreshes.at("tasks").array())
        if (task.at("taskId").integer() > prior_refresh_task_id)
            prior_refresh_task_id = task.at("taskId").integer();
    static_cast<void>(service().handle(
        "type/create", object({{"type", descriptor}, {"relativePath", std::string{relative_path}}})));

    // Wait for the coordinator admitted by this type/file mutation, not an older completed task from fixture setup.
    static_cast<void>(wait_for_latest_source_refresh(service(), std::chrono::seconds{30}, prior_refresh_task_id));
    const auto source_layout = service().handle(
        "source/file/get", object({{"relativePath", std::string{relative_path}}}));
    static_cast<void>(wait_for_source_file_regeneration(service(), source_layout.at("fileId").string(), 0,
                                                        std::chrono::seconds{10}));

    // Type creation now schedules durable owner-file regeneration. Wait for it before editing the fixture file so
    // the background publisher cannot race the manual declaration marker below.
    const auto file_task_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    JsonValue file_task_page;
    bool file_task_completed{};
    while (!file_task_completed && std::chrono::steady_clock::now() < file_task_deadline) {
        file_task_page = service().handle(
            "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                      {"query", "type-file.rpc.layout.source-backed"},
                                      {"limit", std::int64_t{20}}}));
        std::size_t matching_file_task_count{};
        bool file_tasks_terminal{true};
        for (const auto& task : file_task_page.at("tasks").array()) {
            if (task.at("kind").string() != "regenerate_source_file" ||
                task.at("taskName").string() !=
                    "Regenerate source file: type-file.rpc.layout.source-backed")
                continue;
            ++matching_file_task_count;
            const auto status = task.at("status").string();
            ASSERT_NE(status, "failed") << task.stringify();
            ASSERT_NE(status, "cancelled") << task.stringify();
            file_tasks_terminal = file_tasks_terminal && status == "completed";
        }
        file_task_completed = matching_file_task_count != 0U && file_tasks_terminal;
        if (!file_task_completed)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(file_task_completed) << file_task_page.stringify();

    const auto pointer_only = service().handle(
        "source/file/get", object({{"relativePath", std::string{relative_path}}}));
    const auto find_member = [](const JsonValue& layout) {
        return std::ranges::find_if(layout.at("members").array(), [](const auto& member) {
            return member.at("entityKind").string() == "type" &&
                   member.at("entityId").string() == "type.rpc.layout.source-backed-pointer";
        });
    };
    auto member = find_member(pointer_only);
    ASSERT_NE(member, pointer_only.at("members").array().end()) << pointer_only.stringify();
    EXPECT_FALSE(member->at("hasSourceDeclaration").boolean());

    const auto header_path = project_root_ / "recode" / relative_path;
    std::error_code error;
    std::filesystem::create_directories(header_path.parent_path(), error);
    ASSERT_FALSE(error) << error.message();
    {
        std::ofstream output{header_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output);
        output << "// <recode-type id=\"type.rpc.layout.source-backed-pointer\">\n"
                  "using RpcLayoutSourceBackedPointer = std::uint32_t*;\n"
                  "// </recode-type>\n";
        ASSERT_TRUE(output);
    }

    const auto materialized = service().handle(
        "source/file/get", object({{"relativePath", std::string{relative_path}}}));
    member = find_member(materialized);
    ASSERT_NE(member, materialized.at("members").array().end()) << materialized.stringify();
    std::ifstream verify_header{header_path, std::ios::binary};
    const std::string header_contents{std::istreambuf_iterator<char>{verify_header},
                                      std::istreambuf_iterator<char>{}};
    EXPECT_TRUE(member->at("hasSourceDeclaration").boolean())
        << "Materialized layout: " << materialized.stringify() << "\nHeader bytes: " << header_contents
        << "\nRecent tasks: " << file_task_page.stringify();
}

/// Verifies imported wchar_t arrays use the project compiler ABI instead of an inaccurate GZF scalar size.
TEST_F(BackendServiceIntegrationTest, ImportedWcharArraysUseTargetCompilerAbiWithoutByteOverlays) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view relative_path{"types/rpc-imported-wchar-layout.h"};
    constexpr std::string_view file_id{"type-file.rpc.imported-wchar-layout"};
    static_cast<void>(service().handle(
        "type/create",
        object({{"type", object({{"id", "type.rpc.imported.wchar"},
                                 {"name", "wchar_t"},
                                 {"kind", "unknown"},
                                 {"size", std::int64_t{1}},
                                 {"alignment", std::int64_t{1}},
                                 {"fileId", std::string{file_id}}})},
                {"relativePath", std::string{relative_path}}})));

    const auto create_array = [&](std::string id, std::string name, std::int64_t byte_size,
                                  std::int64_t element_count) {
        static_cast<void>(service().handle(
            "type/create",
            object({{"type", object({{"id", std::move(id)},
                                     {"name", std::move(name)},
                                     {"kind", "array"},
                                     {"size", byte_size},
                                     {"alignment", std::int64_t{2}},
                                     {"elementTypeId", "type.rpc.imported.wchar"},
                                     {"elementCount", element_count},
                                     {"fileId", std::string{file_id}}})},
                    {"relativePath", std::string{relative_path}}})));
    };
    create_array("type.rpc.imported.wchar.array.64", "RpcWcharArray64", 128, 64);
    create_array("type.rpc.imported.wchar.array.16", "RpcWcharArray16", 32, 16);
    create_array("type.rpc.imported.wchar.array.85", "RpcWcharArray85", 170, 85);

    const auto structure = object({
        {"id", "type.rpc.imported.locale-strings"},
        {"name", "RpcLocaleStrings"},
        {"kind", "struct"},
        {"size", std::int64_t{458}},
        {"alignment", std::int64_t{2}},
        {"fileId", std::string{file_id}},
        {"fields", JsonValue{JsonValue::Array{
                       object({{"id", "field.rpc.imported.locale.language"},
                               {"name", "szLanguage"},
                               {"typeId", "type.rpc.imported.wchar.array.64"},
                               {"offset", std::int64_t{0}},
                               {"length", std::int64_t{128}},
                               {"ordinal", std::int64_t{0}}}),
                       object({{"id", "field.rpc.imported.locale.country"},
                               {"name", "szCountry"},
                               {"typeId", "type.rpc.imported.wchar.array.64"},
                               {"offset", std::int64_t{128}},
                               {"length", std::int64_t{128}},
                               {"ordinal", std::int64_t{1}}}),
                       object({{"id", "field.rpc.imported.locale.code-page"},
                               {"name", "szCodePage"},
                               {"typeId", "type.rpc.imported.wchar.array.16"},
                               {"offset", std::int64_t{256}},
                               {"length", std::int64_t{32}},
                               {"ordinal", std::int64_t{2}}}),
                       object({{"id", "field.rpc.imported.locale.name"},
                               {"name", "szLocaleName"},
                               {"typeId", "type.rpc.imported.wchar.array.85"},
                               {"offset", std::int64_t{288}},
                               {"length", std::int64_t{170}},
                               {"ordinal", std::int64_t{3}}}),
                   }}}});
    static_cast<void>(service().handle(
        "type/create", object({{"type", structure}, {"relativePath", std::string{relative_path}}})));

    const auto header_path = project_root_ / "recode" / relative_path;
    std::ifstream input{header_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << header_path;
    const std::string header{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_padding_"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLanguage[64]; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCountry[64]; // offset 128"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCodePage[16]; // offset 256"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLocaleName[85]; // offset 288"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(RpcLocaleStrings) == 458"), std::string::npos) << header;
}

/// A generic layout record may share a header with a legacy type binding; both sources must appear in one layout.
TEST_F(BackendServiceIntegrationTest, GeneratedLayoutMergesLegacyTypesIntoGenericFileMembership) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::string relative_path{"types/rpc-mixed-layout.h"};
    const auto generic_file_id = std::string{"generated-source:"} + relative_path;
    const auto legacy_binding = object({{"fileId", "type-file.rpc.mixed-layout"},
                                        {"relativePath", relative_path},
                                        {"typeIds", JsonValue{strings({"type.player_kind", "type.player_id"})}}});
    static_cast<void>(service().handle(
        "type/file/create", object({{"file", legacy_binding}})));
    const auto type_member = [](std::string_view entity_id) {
        return object({{"entityKind", "type"}, {"entityId", std::string{entity_id}},
                       {"role", "declaration"}});
    };

    // A partial manual order is rejected because the missing legacy member still occupies this physical header.
    const auto partial_order = JsonValue{JsonValue::Array{type_member("type.player_kind")}};
    const auto partial_request = object({{"fileId", generic_file_id},
                                         {"expectedRevision", std::int64_t{0}},
                                         {"orderMode", "manual"},
                                         {"memberOrder", partial_order}});
    expect_rpc_error(
        [&] { return service().handle("source/file/layout/set", partial_request); },
        -32602, "memberOrder must contain every current member exactly once");

    const auto complete_order = JsonValue{JsonValue::Array{
        type_member("type.player_id"), type_member("type.player_kind")}};
    const auto complete_request = object({{"fileId", generic_file_id},
                                         {"expectedRevision", std::int64_t{0}},
                                         {"orderMode", "manual"},
                                         {"memberOrder", complete_order}});
    const auto saved = service().handle(
        "source/file/layout/set", complete_request);
    EXPECT_EQ(saved.at("fileId").string(), generic_file_id);

    const auto layout = service().handle(
        "source/file/get", object({{"fileId", generic_file_id}}));
    ASSERT_EQ(layout.at("members").array().size(), 2U);
    EXPECT_EQ(layout.at("members").array()[0].at("entityId").string(), "type.player_id");
    EXPECT_EQ(layout.at("members").array()[1].at("entityId").string(), "type.player_kind");

    // Older callers may still hold the type-file identity; resolve it to the canonical shared-path layout as well.
    const auto legacy_id_lookup = service().handle(
        "source/file/get", object({{"fileId", "type-file.rpc.mixed-layout"}}));
    EXPECT_EQ(legacy_id_lookup.at("fileId").string(), generic_file_id);
    ASSERT_EQ(legacy_id_lookup.at("members").array().size(), 2U);
    EXPECT_EQ(legacy_id_lookup.at("members").array()[0].at("entityId").string(), "type.player_id");
    EXPECT_EQ(legacy_id_lookup.at("members").array()[1].at("entityId").string(), "type.player_kind");
}

/// Verifies path-based type moves reuse existing headers and remove each emptied generated header.
TEST_F(BackendServiceIntegrationTest, TypeUpdateCreatesOrReusesHeaderAndRemovesEmptyOldHeader) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", structure_descriptor("type.rpc.header.move", "RpcHeaderMove", "type-file.rpc.header.move")},
                {"relativePath", "types/rpc-header-move-old.h"}}));
    const auto initial_revision = created.at("type").at("revision").integer();

    // A custom path creates the destination binding in the same type update, without a separate file-create
    // request.
    const auto custom_move =
        service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                {"expectedRevision", initial_revision},
                                                {"relativePath", "types/rpc-header-move-custom.h"}}));
    EXPECT_EQ(custom_move.at("type").at("fileBinding").at("relativePath").string(), "types/rpc-header-move-custom.h");
    EXPECT_NE(std::ranges::find(custom_move.at("invalidatedFiles").array(), "types/rpc-header-move-old.h",
                                [](const auto& value) { return value.string(); }),
              custom_move.at("invalidatedFiles").array().end());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.move"}})).array().empty());

    // Matching an existing path joins its binding and removes the newly empty custom header.
    static_cast<void>(service().handle("type/file/create", object({{"fileId", "type-file.rpc.header.target"},
                                                                   {"relativePath", "types/rpc-header-target.h"}})));
    const auto target_revision = custom_move.at("type").at("revision").integer();
    const auto existing_move = service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                                       {"expectedRevision", target_revision},
                                                                       {"relativePath", "types/rpc-header-target.h"}}));
    EXPECT_EQ(existing_move.at("type").at("fileBinding").at("fileId").string(), "type-file.rpc.header.target");
    EXPECT_NE(std::ranges::find(existing_move.at("invalidatedFiles").array(), "types/rpc-header-move-custom.h",
                                [](const auto& value) { return value.string(); }),
              existing_move.at("invalidatedFiles").array().end());
    const auto target_files = service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.target"}}));
    ASSERT_EQ(target_files.array().size(), 1U);
    EXPECT_NE(std::ranges::find(target_files.array().front().at("typeIds").array(), "type.rpc.header.move",
                                [](const auto& value) { return value.string(); }),
              target_files.array().front().at("typeIds").array().end());
}

/// Verifies a retyped field can consume a compatible trailing layout gap without an artificial union overlay.
TEST_F(BackendServiceIntegrationTest, RetypingFieldToUint8UsesTrailingGapWithoutUnion) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    constexpr std::string_view type_id{"type.rpc.retype.vehicle"};
    constexpr std::string_view file_id{"type-file.rpc.retype.vehicle"};
    constexpr std::string_view field_id{"field.rpc.retype.vehicle.fuel"};
    auto vehicle = object({{"id", std::string{type_id}},
                           {"name", "Vehicle"},
                           {"kind", "struct"},
                           {"size", std::int64_t{32}},
                           {"alignment", std::int64_t{8}},
                           {"fileId", std::string{file_id}},
                           {"fields", JsonValue{JsonValue::Array{
                                           object({{"id", std::string{field_id}},
                                                   {"name", "fuel"},
                                                   {"typeId", "type.uint4"},
                                                   {"offset", std::int64_t{24}},
                                                   {"length", std::int64_t{4}},
                                                   {"ordinal", std::int64_t{0}}}),
                                       }}}});
    const auto created = service().handle(
        "type/create", object({{"type", std::move(vehicle)}, {"relativePath", "types/rpc-retyped-vehicle.h"}}));
    EXPECT_EQ(created.at("entityId").string(), type_id);

    const auto retyped = service().handle(
        "source/setSymbolType", object({{"symbolId", std::string{field_id}}, {"newTypeId", "type.uint8"}}));
    EXPECT_EQ(retyped.at("entityId").string(), field_id);

    const auto updated_type = service().handle("type/get", object({{"typeId", std::string{type_id}}}));
    ASSERT_EQ(updated_type.at("fields").array().size(), 1U);
    EXPECT_EQ(updated_type.at("fields").array().front().at("typeId").string(), "type.uint8");
    // Source-level retyping preserves the recovered four-byte length; the emitted eight-byte type can use the
    // remaining structure extent instead of adding an overlay that grows the structure past its declared size.
    EXPECT_EQ(updated_type.at("fields").array().front().at("length").integer(), 4);

    const auto file = service().handle("type/file/list", object({{"fileId", std::string{file_id}}}));
    ASSERT_EQ(file.array().size(), 1U);
    const auto header_path = std::filesystem::path{file.array().front().at("absolutePath").string()};
    std::ifstream input{header_path, std::ios::binary};
    ASSERT_TRUE(input.is_open()) << header_path;
    const std::string header{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("fuel; // offset 24 | No comment"), std::string::npos) << header;
    EXPECT_EQ(header.find("trailing layout gap (synthetic)"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(Vehicle_) == 32"), std::string::npos) << header;
}

/// Verifies rename, type assignment, enum-value, comment, refresh, and optimistic source mutations.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMutationsUpdateCanonicalTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto has_type = [](std::string_view id) {
        try {
            static_cast<void>(service().handle("type/get", object({{"typeId", std::string{id}}})));
            return true;
        } catch (const RpcError& error) {
            if (error.code() == -32602)
                return false;
            throw;
        }
    };
    if (!has_type("type.rpc.mutation.struct")) {
        auto mutation_struct =
            structure_descriptor("type.rpc.mutation.struct", "RpcMutationStruct", "type-file.rpc.mutation.struct");
        mutation_struct.object()["fields"].array()[0].object()["id"] = "field.rpc.mutation.first";
        mutation_struct.object()["fields"].array()[1].object()["id"] = "field.rpc.mutation.second";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_struct}, {"relativePath", "types/rpc-mutation.h"}})));
        auto mutation_enum =
            enum_descriptor("type.rpc.mutation.enum", "RpcMutationMode", "type-file.rpc.mutation.enum");
        mutation_enum.object()["enumValues"].array()[0].object()["id"] = "enum.rpc.mutation.zero";
        mutation_enum.object()["enumValues"].array()[1].object()["id"] = "enum.rpc.mutation.one";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_enum}, {"relativePath", "types/rpc-mutation-enum.h"}})));
        auto mutation_signature = signature_descriptor("type.rpc.mutation.signature", "RpcMutationCallback",
                                                       "type-file.rpc.mutation.signature");
        mutation_signature.object()["functionSignature"].object()["parameters"].array()[0].object()["id"] =
            "parameter.rpc.mutation.value";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_signature}, {"relativePath", "types/rpc-mutation-signature.h"}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.typedef"},
                                                                    {"name", "RpcMutationAlias"},
                                                                    {"kind", "typedef"},
                                                                    {"size", std::int64_t{4}},
                                                                    {"alignment", std::int64_t{4}},
                                                                    {"targetTypeId", "type.uint32"},
                                                                    {"fileId", "type-file.rpc.mutation.typedef"}})}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.pointer"},
                                                                    {"name", "RpcMutationStructPtr"},
                                                                    {"kind", "pointer"},
                                                                    {"size", std::int64_t{8}},
                                                                    {"alignment", std::int64_t{8}},
                                                                    {"targetTypeId", "type.rpc.mutation.struct"},
                                                                    {"fileId", "type-file.rpc.mutation.pointer"}})}})));
        static_cast<void>(
            service().handle("type/create", object({{"type", object({{"id", "type.rpc.mutation.array"},
                                                                     {"name", "RpcMutationArray"},
                                                                     {"kind", "array"},
                                                                     {"size", std::int64_t{16}},
                                                                     {"alignment", std::int64_t{4}},
                                                                     {"elementTypeId", "type.uint32"},
                                                                     {"elementCount", std::int64_t{4}},
                                                                     {"fileId", "type-file.rpc.mutation.array"}})}})));
    }
    const auto enum_file = service().handle("type/file/list", object({{"fileId", "type-file.rpc.mutation.enum"}}));
    ASSERT_EQ(enum_file.array().size(), 1U);
    const auto enum_path = enum_file.array().front().at("absolutePath").string();
    const auto enum_map = service().handle("source/map", object({{"documentPath", enum_path}}));
    const auto enum_comment_entry = std::ranges::find_if(enum_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityId").string() == "enum.rpc.mutation.zero" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(enum_comment_entry, enum_map.at("entries").array().end()) << enum_map.stringify();
    const auto resolve_comment_entry = [](std::string_view path, const auto& entry) {
        const auto& range = entry.at("range");
        return service().handle("source/resolveSymbol",
                                object({{"documentPath", std::string{path}},
                                        {"line", range.at("startLine")},
                                        {"character", range.at("startCharacter")}}));
    };
    const auto resolved_enum_comment = resolve_comment_entry(enum_path, *enum_comment_entry);
    EXPECT_EQ(resolved_enum_comment.at("entityId").string(), "enum.rpc.mutation.zero");
    EXPECT_EQ(resolved_enum_comment.at("editTarget").string(), "comment");
    ASSERT_NE(resolved_enum_comment.find("comment"), nullptr);
    EXPECT_TRUE(resolved_enum_comment.at("comment").string().empty());

    const auto enum_name_entry = std::ranges::find_if(enum_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityId").string() == "enum.rpc.mutation.zero" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "name";
    });
    ASSERT_NE(enum_name_entry, enum_map.at("entries").array().end()) << enum_map.stringify();
    const auto enum_value_entry = std::ranges::find_if(enum_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityId").string() == "enum.rpc.mutation.zero" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "value";
    });
    ASSERT_NE(enum_value_entry, enum_map.at("entries").array().end()) << enum_map.stringify();
    EXPECT_EQ(enum_value_entry->at("value").string(), "-1");
    const auto resolve_enum_entry = [&](const auto& entry, std::int64_t character) {
        const auto& range = entry.at("range");
        return service().handle("source/resolveSymbol",
                                object({{"documentPath", enum_path},
                                        {"line", range.at("startLine")},
                                        {"character", range.at("startCharacter").integer() + character}}));
    };
    const auto enum_name_symbol = resolve_enum_entry(*enum_name_entry, 1);
    EXPECT_EQ(enum_name_symbol.at("entityId").string(), "enum.rpc.mutation.zero");
    EXPECT_EQ(enum_name_symbol.at("editTarget").string(), "name");
    const auto enum_value_symbol = resolve_enum_entry(*enum_value_entry, 0);
    EXPECT_EQ(enum_value_symbol.at("entityId").string(), "enum.rpc.mutation.zero");
    EXPECT_EQ(enum_value_symbol.at("editTarget").string(), "value");
    EXPECT_EQ(enum_value_symbol.at("value").string(), "-1");

    const auto struct_file = service().handle("type/file/list", object({{"fileId", "type-file.rpc.mutation.struct"}}));
    ASSERT_EQ(struct_file.array().size(), 1U);
    const auto struct_path = struct_file.array().front().at("absolutePath").string();
    const auto struct_map = service().handle("source/map", object({{"documentPath", struct_path}}));
    const auto field_comment_entry = std::ranges::find_if(struct_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityId").string() == "field.rpc.mutation.first" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(field_comment_entry, struct_map.at("entries").array().end()) << struct_map.stringify();
    const auto resolved_field_comment = resolve_comment_entry(struct_path, *field_comment_entry);
    EXPECT_EQ(resolved_field_comment.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(resolved_field_comment.at("editTarget").string(), "comment");

    const auto signature_file =
        service().handle("type/file/list", object({{"fileId", "type-file.rpc.mutation.signature"}}));
    ASSERT_EQ(signature_file.array().size(), 1U);
    const auto signature_path = signature_file.array().front().at("absolutePath").string();
    const auto signature_map = service().handle("source/map", object({{"documentPath", signature_path}}));
    const auto parameter_comment_entry =
        std::ranges::find_if(signature_map.at("entries").array(), [](const auto& entry) {
            return entry.at("entityId").string() == "parameter.rpc.mutation.value" &&
                   entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "comment";
        });
    ASSERT_NE(parameter_comment_entry, signature_map.at("entries").array().end()) << signature_map.stringify();
    const auto resolved_parameter_comment = resolve_comment_entry(signature_path, *parameter_comment_entry);
    EXPECT_EQ(resolved_parameter_comment.at("entityId").string(), "parameter.rpc.mutation.value");
    EXPECT_EQ(resolved_parameter_comment.at("editTarget").string(), "comment");

    const auto rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "RpcMutationStruct"}}));
    EXPECT_EQ(rename.at("entityId").string(), "type.rpc.mutation.struct");
    EXPECT_FALSE(rename.at("changedFiles").array().empty());
    const auto normalized_type_rename = service().handle(
        "source/renameSymbol",
        object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "not-valid!"}}));
    EXPECT_EQ(normalized_type_rename.at("renamedTo").string(), "not_valid");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("name")
                  .string(),
              "not_valid");
    EXPECT_EQ(normalized_type_rename.stringify().find("not-valid!"), std::string::npos);

    const auto type_comment = service().handle(
        "source/setComment", object({{"symbolId", "type.rpc.mutation.struct"}, {"comment", "Mutation test comment"}}));
    EXPECT_EQ(type_comment.at("entityId").string(), "type.rpc.mutation.struct");
    const auto field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(field_type.at("entityId").string(), "field.rpc.mutation.first");
    const auto field_comment = service().handle(
        "source/setComment",
        object({{"symbolId", resolved_field_comment.at("entityId")}, {"comment", "Updated field comment"}}));
    EXPECT_EQ(field_comment.at("entityId").string(), resolved_field_comment.at("entityId").string());
    const auto field_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "field.rpc.mutation.first"}, {"newName", "primary"}}));
    EXPECT_EQ(field_rename.at("entityId").string(), "field.rpc.mutation.first");
    const auto pointer_field = service().handle(
        "source/setSymbolType",
        object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.pointer"}}));
    EXPECT_EQ(pointer_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.pointer");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeName")
                  .string(),
              "not_valid*");
    const auto array_field =
        service().handle("source/setSymbolType",
                         object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.array"}}));
    EXPECT_EQ(array_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.array");
    const auto final_field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(final_field_type.at("entityId").string(), "field.rpc.mutation.first");

    const auto typedef_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.typedef"},
                                                         {"targetKind", "typedef"},
                                                         {"ownerTypeId", "type.rpc.mutation.typedef"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(typedef_type.at("entityId").string(), "type.rpc.mutation.typedef");
    EXPECT_EQ(
        service().handle("type/get", object({{"typeId", "type.rpc.mutation.typedef"}})).at("targetTypeId").string(),
        "type.uint64");

    expect_rpc_error(
        [&] {
            return service().handle("source/setEnumValue",
                                    object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "7"}}));
        },
        -32602, "already exists");
    const auto enum_value =
        service().handle("source/setEnumValue", object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "9"}}));
    EXPECT_EQ(enum_value.at("entityId").string(), "enum.rpc.mutation.zero");
    const auto enum_comment = service().handle(
        "source/setComment",
        object({{"symbolId", resolved_enum_comment.at("entityId")}, {"comment", "Updated enum comment"}}));
    EXPECT_EQ(enum_comment.at("entityId").string(), resolved_enum_comment.at("entityId").string());
    const auto enum_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "enum.rpc.mutation.zero"}, {"newName", "ZeroValue"}}));
    EXPECT_EQ(enum_rename.at("entityId").string(), "enum.rpc.mutation.zero");

    const auto parameter_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(parameter_type.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto parameter_comment = service().handle(
        "source/setComment",
        object({{"symbolId", resolved_parameter_comment.at("entityId")}, {"comment", "Updated parameter"}}));
    EXPECT_EQ(parameter_comment.at("entityId").string(), resolved_parameter_comment.at("entityId").string());
    const auto parameter_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newName", "inputValue"}}));
    EXPECT_EQ(parameter_rename.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto return_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.signature"},
                                                         {"targetKind", "return-type"},
                                                         {"ownerTypeId", "type.rpc.mutation.signature"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(return_type.at("entityId").string(), "type.rpc.mutation.signature");

    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(refreshed.at("entityId").string(), "type.rpc.mutation.struct");
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(detail.at("name").string(), "not_valid");
    EXPECT_EQ(detail.at("comment").string(), "Mutation test comment");
    EXPECT_EQ(detail.at("fields").array().front().at("typeId").string(), "type.uint64");
    EXPECT_EQ(detail.at("fields").array().front().at("name").string(), "primary");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.signature"}}))
                  .at("functionSignature")
                  .at("returnTypeId")
                  .string(),
              "type.uint64");
}
} // namespace
} // namespace recode::runtime::rpc::tests
