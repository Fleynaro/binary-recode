// Module purpose: Covers generated-source maps, breakpoint mapping, and marker/settings round trips.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.source_map_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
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

/// Verifies Global Search can resolve one declaration from its stable symbol identity without mapping every global.
TEST_F(BackendServiceIntegrationTest, SelectedGlobalSourceMapUsesIndexedIdentityAndReturnsExactNameRange) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    // Exercise the identity emitted by Global Search. Its row ID is the projected symbol identity used to open
    // source; `dependencyEntityId` is the address-based identity used by function references and overlays.
    const auto search = service().handle(
        "search/global", object({{"query", "state"}, {"filter", "globals"}, {"requestId", "global-nav"}}));
    // A preceding integration case may rename the fixture symbol while retaining its export address. Resolve
    // the address-backed dependency identity directly so this test does not depend on mutable display text.
    const auto image = service().handle("workspace/load", object({})).at("image");
    const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
    const auto relative_address = export_relative_address("engine_state");
    ASSERT_LE(relative_address, (std::numeric_limits<std::uint64_t>::max)() - preferred_base);
    const auto expected_dependency_id = std::format("global.ram.0x{:X}", preferred_base + relative_address);
    const auto result = std::ranges::find_if(search.at("results").array(), [&](const auto& entry) {
        return entry.at("kind").string() == "globals" &&
               entry.at("dependencyEntityId").string() == expected_dependency_id;
    });
    ASSERT_NE(result, search.at("results").array().end()) << search.stringify();
    const auto global_id = result->at("id").string();
    ASSERT_FALSE(global_id.empty());
    const auto global_file = std::ranges::find_if(tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "global", global_id, "declaration");
    });
    ASSERT_NE(global_file, tree.at("files").array().end());

    telemetry::SpanCaptureScope captured;
    const auto mapped = service().handle(
        "source/map", object({{"documentPath", global_file->at("absolutePath")}, {"globalId", global_id}}));

    const auto& entries = mapped.at("entries").array();
    ASSERT_EQ(entries.size(), 3U) << mapped.stringify();
    const auto global_name = std::ranges::find_if(entries, [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
               entry.at("editTarget").string() == "name";
    });
    ASSERT_NE(global_name, entries.end()) << mapped.stringify();
    EXPECT_EQ(std::ranges::count_if(entries, [&](const auto& entry) {
                  return entry.at("entityType").string() == "global" &&
                         entry.at("entityId").string() == global_id &&
                         entry.at("editTarget").string() == "name";
              }),
              1U);
    const auto global_type = std::ranges::find_if(entries, [&](const auto& entry) {
        return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(global_type, entries.end()) << mapped.stringify();
    const auto type_definition = std::ranges::find_if(entries, [](const auto& entry) {
        return entry.at("entityType").string() == "type";
    });
    ASSERT_NE(type_definition, entries.end()) << mapped.stringify();
    const auto& qualified_search_name = result->at("name").string();
    const auto qualified_separator = qualified_search_name.rfind("::");
    EXPECT_EQ(global_name->at("name").string(),
              qualified_search_name.substr(qualified_separator == std::string::npos ? 0U : qualified_separator + 2U));
    ASSERT_FALSE(global_type->at("typeId").string().empty()) << mapped.stringify();
    EXPECT_EQ(type_definition->at("typeId").string(), global_type->at("typeId").string());
    EXPECT_EQ(type_definition->at("definitionTypePath").string(), "types/builtins.h");
    const auto& declaration = *global_name;
    EXPECT_EQ(declaration.at("entityType").string(), "global");
    EXPECT_EQ(declaration.at("entityId").string(), global_id);
    EXPECT_EQ(declaration.at("editTarget").string(), "name");
    std::ifstream input{global_file->at("absolutePath").string(), std::ios::binary};
    ASSERT_TRUE(input);
    const auto target_line = declaration.at("range").at("startLine").integer();
    ASSERT_GE(target_line, 0);
    std::string line;
    std::string marker_line;
    for (std::int64_t line_index{}; line_index <= target_line && std::getline(input, line); ++line_index) {
        if (line_index + 1 == target_line)
            marker_line = line;
        if (line_index != target_line)
            continue;
        const auto start = static_cast<std::size_t>(declaration.at("range").at("startCharacter").integer());
        const auto end = static_cast<std::size_t>(declaration.at("range").at("endCharacter").integer());
        ASSERT_LE(end, line.size());
        EXPECT_EQ(line.substr(start, end - start), declaration.at("name").string());
    }
    EXPECT_EQ(marker_line, "// <recode-global id=\"" + global_id + "\">");

    const auto dependency_id = result->at("dependencyEntityId").string();
    ASSERT_NE(dependency_id, global_id);
    const auto alias_map = service().handle(
        "source/map", object({{"documentPath", global_file->at("absolutePath")}, {"globalId", dependency_id}}));
    EXPECT_EQ(std::ranges::count_if(alias_map.at("entries").array(), [&](const auto& entry) {
                  return entry.at("entityType").string() == "global" &&
                         entry.at("entityId").string() == global_id &&
                         entry.at("editTarget").string() == "name";
              }),
              1U) << alias_map.stringify();
    EXPECT_FALSE(std::ranges::any_of(alias_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "global" &&
               entry.at("entityId").string() == dependency_id;
    })) << alias_map.stringify();
    EXPECT_EQ(service().handle("global/get", object({{"globalId", dependency_id}})).at("id").string(), global_id);

    const auto resolved = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", global_file->at("absolutePath")},
                {"line", declaration.at("range").at("startLine")},
                {"character", declaration.at("range").at("startCharacter")},
                {"globalId", dependency_id},
                {"globalDeclarationText", line}}));
    EXPECT_EQ(resolved.at("entityId").string(), global_id) << resolved.stringify();
    const auto rpc_span = std::ranges::find(captured.spans(), "rpc.source.map", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(rpc_span, captured.spans().end());
    EXPECT_TRUE(std::ranges::any_of(rpc_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.rpc.source.map.global_lookup" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "indexed_identity_and_declaration_range";
    }));
}

/// Verifies global-header source maps resolve markers and types from one source snapshot instead of per-symbol SQL.
TEST_F(BackendServiceIntegrationTest, GlobalHeaderSourceMapUsesOnePassMarkerAndTypeIndexes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // Populate the bounded generated-artifact cache with a fixture function that references engine_state. The
    // section/namespace header inventory is intentionally lazy and can otherwise be empty in this test fixture.
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto tree = service().handle("source/tree", object({}));
    const auto global_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "global", "declaration");
    });
    ASSERT_NE(global_file, tree.at("files").array().end());

    telemetry::SpanCaptureScope captured;
    const auto mapped = service().handle("source/map", object({{"documentPath", global_file->at("absolutePath")}}));

    EXPECT_FALSE(mapped.at("entries").array().empty()) << mapped.stringify();
    const auto entry_map = std::ranges::find(captured.spans(), "source.global_header.entry_map",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(entry_map, captured.spans().end());

    const auto snapshot_count = std::ranges::count_if(captured.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_projection.query_snapshot";
    });
    std::string snapshot_diagnostic;
    for (const auto& span : captured.spans())
        if (span.name == "storage.sqlite_projection.query_snapshot") {
            snapshot_diagnostic += span.name;
            for (const auto& attribute : span.attributes)
                if (const auto* value = std::get_if<std::string>(&attribute.value))
                    snapshot_diagnostic += " " + attribute.key + "=" + *value;
            snapshot_diagnostic += "\n";
        }
    // One indexed layout lookup, one batched symbol lookup, and a pinned metadata revision require a fixed small
    // number of SQLite snapshots. Type resolution for the header's many declarations must use the shared metadata
    // index instead of opening one snapshot per type.
    EXPECT_LE(snapshot_count, 4U) << "Global-header query snapshots must stay bounded independently of its symbols\n"
                                  << snapshot_diagnostic;
    const auto find_integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key)
        -> const std::int64_t* {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        return found == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&found->value);
    };
    const auto* type_lookups = find_integer_attribute(*entry_map, "recode.source.global_header.entry_map.type_lookup_count");
    const auto* fallback_lookups =
        find_integer_attribute(*entry_map, "recode.source.global_header.entry_map.fallback_type_lookup_count");
    ASSERT_NE(type_lookups, nullptr);
    ASSERT_NE(fallback_lookups, nullptr);
    EXPECT_GT(*type_lookups, 0);
    EXPECT_EQ(*fallback_lookups, 0)
        << "Global declaration type mapping must not fall back to one database query per declaration or wrapper";
}

/// Verifies selected type navigation can recreate only its indexed header when a deferred inventory omitted the file.
TEST_F(BackendServiceIntegrationTest, SelectedTypeSourceMapMaterializesMissingIndexedHeader) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    const auto type_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "type", "type.player_kind", "declaration") &&
               file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(type_file, tree.at("files").array().end());
    std::error_code remove_error;
    ASSERT_TRUE(std::filesystem::remove(type_file->at("absolutePath").string(), remove_error));
    ASSERT_FALSE(remove_error) << remove_error.message();

    telemetry::SpanCaptureScope captured_type_map;
    const auto type_map_started = std::chrono::steady_clock::now();
    const auto mapped = service().handle(
        "source/map", object({{"documentPath", type_file->at("absolutePath")},
                              {"generatedFileRelativePath", "types/player.h"}}));
    const auto full_map_event_read_count = std::ranges::count_if(captured_type_map.spans(), [](const auto& span) {
        return span.name == "event_store.read_event";
    });
    EXPECT_LT(std::chrono::steady_clock::now() - type_map_started, std::chrono::seconds{1})
        << "One selected header should map within the average RPC latency target";

    ASSERT_TRUE(std::filesystem::is_regular_file(type_file->at("absolutePath").string()));
    EXPECT_TRUE(std::ranges::any_of(mapped.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "type" && entry.at("entityId").string() == "type.player_kind";
    })) << mapped.stringify();
    const auto first_page = service().handle(
        "source/map", object({{"documentPath", type_file->at("absolutePath")},
                              {"generatedFileRelativePath", "types/player.h"},
                              {"entryLimit", std::int64_t{8}}}));
    ASSERT_TRUE(first_page.find("mapPage") != nullptr) << first_page.stringify();
    EXPECT_FALSE(first_page.at("mapPage").at("fileGeneration").string().empty());
    EXPECT_FALSE(first_page.at("mapPage").at("projectRevision").string().empty());
    EXPECT_FALSE(first_page.at("mapPage").at("contentDigest").string().empty());
    EXPECT_EQ(first_page.at("entries").array().size(), 8U);
    EXPECT_TRUE(first_page.at("instructionMappings").array().empty());
    EXPECT_TRUE(first_page.at("instructionCoverageMappings").array().empty());
    EXPECT_TRUE(std::ranges::any_of(first_page.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "type" && entry.at("entityId").string() == "type.player_kind" &&
               entry.at("typeKind").string() == "enum";
    })) << first_page.stringify();
    EXPECT_TRUE(std::ranges::any_of(captured_type_map.spans(), [](const auto& span) {
        return span.name == "source.map.persisted_entry_page" || span.name == "dependency_index.source_map.page";
    })) << "Paged source-map reads should be observable through the normal map trace";
    ASSERT_TRUE(first_page.at("mapPage").find("nextCursor") != nullptr) << first_page.stringify();
    const auto second_page = service().handle(
        "source/map", object({{"documentPath", type_file->at("absolutePath")},
                              {"generatedFileRelativePath", "types/player.h"},
                              {"entryLimit", std::int64_t{8}},
                              {"entryAfterOrdinal", first_page.at("mapPage").at("nextCursor").string()}}));
    ASSERT_EQ(second_page.at("entries").array().size(), 8U) << second_page.stringify();
    EXPECT_EQ(second_page.at("mapPage").at("fileGeneration").string(),
              first_page.at("mapPage").at("fileGeneration").string());
    EXPECT_EQ(second_page.at("mapPage").at("contentDigest").string(),
              first_page.at("mapPage").at("contentDigest").string());
    const auto filtered_page = service().handle(
        "source/map", object({{"documentPath", type_file->at("absolutePath")},
                              {"generatedFileRelativePath", "types/player.h"},
                              {"entryLimit", std::int64_t{8}},
                              {"entryEntityFilter", JsonValue::Array{object({{"entityType", "type"},
                                                                              {"entityId", "type.player_kind"}})}}}));
    ASSERT_TRUE(filtered_page.find("mapPage") != nullptr) << filtered_page.stringify();
    ASSERT_FALSE(filtered_page.at("entries").array().empty()) << filtered_page.stringify();
    EXPECT_LE(filtered_page.at("entries").array().size(), 8U);
    EXPECT_TRUE(std::ranges::all_of(filtered_page.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "type" && entry.at("entityId").string() == "type.player_kind";
    })) << filtered_page.stringify();
    EXPECT_TRUE(std::ranges::any_of(filtered_page.at("entries").array(), [](const auto& entry) {
        return entry.at("typeKind").string() == "enum";
    })) << filtered_page.stringify();
    const auto selected_field_page = service().handle(
        "source/map", object({{"documentPath", type_file->at("absolutePath")},
                              {"generatedFileRelativePath", "types/player.h"},
                              {"entryLimit", std::int64_t{8}},
                              {"entryEntityFilter", JsonValue::Array{object({{"entityType", "field"},
                                                                              {"entityId", "type.player.field.kind"}})}}}));
    ASSERT_TRUE(selected_field_page.find("mapPage") != nullptr) << selected_field_page.stringify();
    ASSERT_FALSE(selected_field_page.at("entries").array().empty()) << selected_field_page.stringify();
    EXPECT_TRUE(std::ranges::all_of(selected_field_page.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "field" &&
               entry.at("entityId").string() == "type.player.field.kind";
    })) << selected_field_page.stringify();
    EXPECT_TRUE(selected_field_page.at("instructionMappings").array().empty());
    EXPECT_TRUE(selected_field_page.at("instructionCoverageMappings").array().empty());
    bool saw_filtered_page_span{};
    for (const auto& span : captured_type_map.spans()) {
        if (span.name != "source.map.persisted_entry_page")
            continue;
        for (const auto& attribute : span.attributes)
            if (attribute.key == "recode.source.map.page.filter_count")
                if (const auto* count = std::get_if<std::int64_t>(&attribute.value); count != nullptr && *count == 1)
                    saw_filtered_page_span = true;
    }
    EXPECT_TRUE(saw_filtered_page_span) << "The filtered page request should record its selected-identity count";
    std::string type_map_lookup_diagnostic;
    for (const auto& span : captured_type_map.spans())
        if (span.name == "event_store.read_event" ||
            span.name == "storage.sqlite_entity_query.data_type_by_name")
            type_map_lookup_diagnostic += span.name + "\n";
    EXPECT_LE(full_map_event_read_count, 4U)
        << "Mapping/materializing one selected shared header must keep exact event reads bounded independently of "
           "its entity membership (members=" << type_file->at("members").array().size() << ")\n"
        << type_map_lookup_diagnostic;
}

/// Verifies F2 namespace renames use stable identities, republish the selected header, and compose through nested and
/// ancestor renames without rewriting the canonical type snapshot.
TEST_F(BackendServiceIntegrationTest, NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto namespace_name = "rpc_namespace_before_" + suffix;
    const auto initial_path = namespace_name + "::Nested";
    const auto type_id = "type.rpc.namespace.rename." + suffix;
    const auto relative_path = "types/rpc-namespace-rename-" + suffix + ".h";
    static_cast<void>(service().handle(
        "type/create",
        object({{"type", object({{"id", type_id},
                                  {"name", "RpcNamespaceRenameFixture"},
                                  {"namespaceName", initial_path},
                                  {"kind", "struct"},
                                  {"size", std::int64_t{1}},
                                  {"alignment", std::int64_t{1}},
                                  {"fields", JsonValue::Array{}}})}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", type_id}, {"role", "declaration"},
                {"relativePath", relative_path}})));
    const auto global_id = global_id_for_export("engine_state");
    static_cast<void>(service().handle(
        "source/renameSymbol",
        object({{"symbolId", global_id}, {"newName", initial_path + "::engine_state"}})));
    const auto document_path = (project_root_ / "recode" / relative_path).string();
    const auto initial_qualified_global = service().handle(
        "search/global", object({{"query", initial_path + "::engine_state"}, {"filter", "globals"},
                                  {"requestId", "rpc-qualified-global-before-namespace-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(initial_qualified_global.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id &&
               result.at("name").string() == initial_path + "::engine_state";
    })) << initial_qualified_global.stringify();
    const auto source_map = service().handle(
        "source/map", object({{"documentPath", document_path}}));
    const auto& entries = source_map.at("entries").array();
    const auto initial_namespace = std::ranges::find_if(entries, [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == initial_path;
    });
    ASSERT_NE(initial_namespace, entries.end()) << source_map.stringify();
    EXPECT_EQ(initial_namespace->at("editTarget").string(), "name");
    const auto nested_namespace_id = initial_namespace->at("namespaceId").string();
    const auto initial_namespace_search = service().handle(
        "search/global", object({{"query", initial_path}, {"filter", "namespaces"},
                                  {"requestId", "rpc-qualified-namespace-before-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(initial_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == nested_namespace_id && result.at("name").string() == initial_path &&
               result.at("kind").string() == "namespaces";
    })) << initial_namespace_search.stringify();
    const auto unqualified_namespace_search = service().handle(
        "search/global", object({{"query", "Nested"}, {"filter", "namespaces"},
                                  {"requestId", "rpc-unqualified-namespace-search"}}));
    EXPECT_TRUE(std::ranges::any_of(unqualified_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == nested_namespace_id && result.at("name").string() == initial_path;
    })) << unqualified_namespace_search.stringify();
    const auto initial_parent_namespace = std::ranges::find_if(entries, [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == namespace_name;
    });
    ASSERT_NE(initial_parent_namespace, entries.end()) << source_map.stringify();
    const auto parent_namespace_id = initial_parent_namespace->at("namespaceId").string();
    const auto resolved_namespace = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", document_path},
                {"line", initial_namespace->at("range").at("startLine")},
                {"character", initial_namespace->at("range").at("startCharacter")}}));
    EXPECT_EQ(resolved_namespace.at("entityType").string(), "namespace");
    EXPECT_EQ(resolved_namespace.at("namespacePath").string(), initial_path);

    std::vector<std::chrono::milliseconds> namespace_rename_latencies;
    const auto rename_namespace = [&](std::string namespace_id, std::string new_name, std::string_view step) {
        const auto started_at = std::chrono::steady_clock::now();
        try {
            auto response = service().handle("source/renameNamespace",
                                             object({{"namespaceId", std::move(namespace_id)},
                                                     {"newName", std::move(new_name)},
                                                     {"documentPath", document_path}}));
            namespace_rename_latencies.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started_at));
            return response;
        } catch (const std::exception& error) {
            namespace_rename_latencies.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started_at));
            throw std::runtime_error{std::string{step} + " failed: " + error.what()};
        }
    };
    const auto rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                              std::chrono::system_clock::now().time_since_epoch())
                                              .count();
    const auto outer_rename = rename_namespace(parent_namespace_id, "rpc_namespace_after_" + suffix, "parent rename");
    EXPECT_EQ(outer_rename.at("entityId").string(), parent_namespace_id);
    EXPECT_TRUE(outer_rename.at("changedFiles").array().empty());
    EXPECT_TRUE(std::ranges::find(outer_rename.at("invalidatedFiles").array(), relative_path,
                                  [](const auto& value) { return value.string(); }) !=
                outer_rename.at("invalidatedFiles").array().end());
    const auto renamed_qualified_global = service().handle(
        "search/global", object({{"query", "rpc_namespace_after_" + suffix + "::Nested::engine_state"},
                                  {"filter", "globals"},
                                  {"requestId", "rpc-qualified-global-after-namespace-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_qualified_global.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id &&
               result.at("name").string() == "rpc_namespace_after_" + suffix + "::Nested::engine_state";
    })) << renamed_qualified_global.stringify();
    const auto case_insensitive_renamed_global = service().handle(
        "search/global", object({{"query", "RPC_NAMESPACE_AFTER_" + suffix + "::NESTED::ENGINE_STATE"},
                                  {"filter", "globals"},
                                  {"requestId", "rpc-case-insensitive-global-after-namespace-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(case_insensitive_renamed_global.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id &&
               result.at("name").string() == "rpc_namespace_after_" + suffix + "::Nested::engine_state";
    })) << case_insensitive_renamed_global.stringify();
    const auto renamed_namespace_search = service().handle(
        "search/global", object({{"query", "rpc_namespace_after_" + suffix + "::Nested"},
                                  {"filter", "namespaces"},
                                  {"requestId", "rpc-qualified-namespace-after-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == nested_namespace_id &&
               result.at("name").string() == "rpc_namespace_after_" + suffix + "::Nested";
    })) << renamed_namespace_search.stringify();
    const auto stale_qualified_global = service().handle(
        "search/global", object({{"query", initial_path + "::engine_state"}, {"filter", "globals"},
                                  {"requestId", "rpc-qualified-global-stale-namespace-path"}}));
    EXPECT_FALSE(std::ranges::any_of(stale_qualified_global.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == global_id;
    })) << stale_qualified_global.stringify();
    const auto type_picker_namespace_search = service().handle(
        "search/global", object({{"query", "RPC_NAMESPACE_AFTER_" + suffix + "::NESTED"}, {"filter", "types"},
                                  {"typePicker", true}, {"requestId", "rpc-qualified-type-picker-namespace"},
                                  {"limit", std::int64_t{30}}}));
    EXPECT_TRUE(std::ranges::any_of(type_picker_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == type_id &&
               result.at("name").string() == "rpc_namespace_after_" + suffix + "::Nested::RpcNamespaceRenameFixture";
    })) << type_picker_namespace_search.stringify();
    const auto namespace_fanouts = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"limit", std::int64_t{100}}}));
    std::int64_t namespace_coordinator_task_id{};
    for (const auto& task : namespace_fanouts.at("tasks").array())
        if (task.at("taskName").string() == "Refresh changed source dependencies" &&
            task.at("updatedAtMs").integer() >= rename_requested_unix_ms)
            namespace_coordinator_task_id =
                (std::max)(namespace_coordinator_task_id, task.at("taskId").integer());
    ASSERT_NE(namespace_coordinator_task_id, 0)
        << "A namespace rename must schedule the shared function/file dependency coordinator: "
        << namespace_fanouts.stringify();
    JsonValue namespace_coordinator_page;
    bool namespace_coordinator_completed{};
    const auto coordinator_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    while (!namespace_coordinator_completed && std::chrono::steady_clock::now() < coordinator_deadline) {
        namespace_coordinator_page = service().handle(
            "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                      {"limit", std::int64_t{100}}}));
        const auto coordinator = std::ranges::find_if(namespace_coordinator_page.at("tasks").array(),
                                                       [&](const auto& task) {
                                                           return task.at("taskId").integer() ==
                                                                  namespace_coordinator_task_id;
                                                       });
        ASSERT_NE(coordinator, namespace_coordinator_page.at("tasks").array().end())
            << namespace_coordinator_page.stringify();
        const auto status = coordinator->at("status").string();
        ASSERT_NE(status, "failed") << coordinator->stringify();
        ASSERT_NE(status, "cancelled") << coordinator->stringify();
        ASSERT_NE(status, "superseded") << coordinator->stringify();
        namespace_coordinator_completed = status == "completed";
        if (!namespace_coordinator_completed)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(namespace_coordinator_completed)
        << "The coordinator must finish its function-artifact phase before admitting file tasks: "
        << namespace_coordinator_page.stringify();
    bool namespace_file_regeneration_queued{};
    JsonValue namespace_file_tasks;
    const auto source_task_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{5};
    while (!namespace_file_regeneration_queued && std::chrono::steady_clock::now() < source_task_deadline) {
        namespace_file_tasks = service().handle(
            "taskQueue/list", object({{"query", suffix}, {"limit", std::int64_t{100}}}));
        namespace_file_regeneration_queued = std::ranges::any_of(
            namespace_file_tasks.at("tasks").array(), [&](const auto& task) {
                return task.at("kind").string() == "regenerate_source_file" &&
                       task.at("taskName").string().starts_with("Regenerate source file: ") &&
                       task.at("updatedAtMs").integer() >= rename_requested_unix_ms;
            });
        if (!namespace_file_regeneration_queued)
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    EXPECT_TRUE(namespace_file_regeneration_queued)
        << "The namespace key must fan out to a source-file-only regeneration task: " << namespace_file_tasks.stringify();
    const auto namespace_file_layout =
        service().handle("source/file/get", object({{"relativePath", relative_path}}));
    static_cast<void>(wait_for_source_file_regeneration(service(), namespace_file_layout.at("fileId").string(),
                                                        rename_requested_unix_ms));

    const auto nested_rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::system_clock::now().time_since_epoch())
                                                     .count();
    static_cast<void>(rename_namespace(nested_namespace_id, "NestedRenamed",
                                       "nested rename after parent refresh"));
    static_cast<void>(wait_for_source_file_regeneration(service(), namespace_file_layout.at("fileId").string(),
                                                        nested_rename_requested_unix_ms));
    const auto nested_namespace_search = service().handle(
        "search/global", object({{"query", "rpc_namespace_after_" + suffix + "::NestedRenamed"},
                                  {"filter", "namespaces"},
                                  {"requestId", "rpc-qualified-namespace-after-nested-rename"}}));
    EXPECT_TRUE(std::ranges::any_of(nested_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == nested_namespace_id &&
               result.at("name").string() == "rpc_namespace_after_" + suffix + "::NestedRenamed";
    })) << nested_namespace_search.stringify();
    const auto renamed_leaf_namespace_search = service().handle(
        "search/global", object({{"query", "NestedRenamed"}, {"filter", "namespaces"},
                                  {"requestId", "rpc-renamed-leaf-namespace-search"}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_leaf_namespace_search.at("results").array(), [&](const auto& result) {
        return result.at("id").string() == nested_namespace_id;
    })) << renamed_leaf_namespace_search.stringify();
    const auto nested_map = service().handle(
        "source/map", object({{"documentPath", document_path}}));
    EXPECT_TRUE(std::ranges::any_of(nested_map.at("entries").array(), [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == "rpc_namespace_after_" + suffix + "::NestedRenamed";
    })) << nested_map.stringify();
    const auto ancestor_rename = rename_namespace(parent_namespace_id,
                                                   "rpc_namespace_final_" + suffix,
                                                   "ancestor rename after nested refresh");
    EXPECT_EQ(ancestor_rename.at("entityId").string(), parent_namespace_id);
    static_cast<void>(wait_for_latest_source_refresh());
    ASSERT_EQ(namespace_rename_latencies.size(), 3U);
    const auto slowest_namespace_rename =
        *std::ranges::max_element(namespace_rename_latencies);
    std::chrono::milliseconds total_namespace_rename_latency{};
    for (const auto latency : namespace_rename_latencies)
        total_namespace_rename_latency += latency;
    const auto sample_count = static_cast<std::chrono::milliseconds::rep>(namespace_rename_latencies.size());
    const auto average_namespace_rename_latency = total_namespace_rename_latency / sample_count;
    EXPECT_LT(slowest_namespace_rename, std::chrono::milliseconds{3000})
        << "Each namespace rename must return within the 3 second RPC limit";
    EXPECT_LT(average_namespace_rename_latency, std::chrono::milliseconds{1000})
        << "Namespace rename average exceeded the 1 second RPC target";

    const auto final_map = service().handle(
        "source/map", object({{"documentPath", document_path}}));
    const auto& final_entries = final_map.at("entries").array();
    const auto final_namespace = std::ranges::find_if(final_entries, [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == "rpc_namespace_final_" + suffix + "::NestedRenamed";
    });
    ASSERT_NE(final_namespace, final_entries.end()) << final_map.stringify();
    EXPECT_EQ(final_namespace->at("name").string(), "NestedRenamed");
    std::string generated_text;
    {
        std::ifstream generated_header{document_path, std::ios::binary};
        ASSERT_TRUE(generated_header);
        generated_text.assign(std::istreambuf_iterator<char>(generated_header), std::istreambuf_iterator<char>());
    }
    EXPECT_NE(generated_text.find("namespace rpc_namespace_final_" + suffix), std::string::npos)
        << generated_text;
    EXPECT_NE(generated_text.find("namespace NestedRenamed"), std::string::npos) << generated_text;

    // Namespace display names are hydrated from the stable identity after each rename.
    EXPECT_EQ(service().handle("type/get", object({{"typeId", type_id}})).at("namespaceName").string(),
              "rpc_namespace_final_" + suffix + "::NestedRenamed");
    static_cast<void>(service().handle("type/delete", object({{"typeId", type_id}})));
}

/// Verifies namespace rename maps an indexed type header even when its path is outside the conventional types/ tree.
TEST_F(BackendServiceIntegrationTest, NamespaceRenameUsesTheSelectedIndexedHeaderPath) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto namespace_path = "rpc_legacy_namespace_" + suffix;
    const auto type_id = "type.rpc.legacy.namespace.rename." + suffix;
    const auto relative_path = "migration/ghidra/namespace-rename-" + suffix + ".h";
    static_cast<void>(service().handle(
        "type/create",
        object({{"type",
                 object({{"id", type_id},
                         {"name", "RpcLegacyNamespaceRenameFixture"},
                         {"namespaceName", namespace_path},
                         {"kind", "struct"},
                         {"size", std::int64_t{1}},
                         {"alignment", std::int64_t{1}},
                         {"fields", JsonValue::Array{}}})}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", type_id}, {"role", "declaration"},
                {"relativePath", relative_path}})));
    const auto document_path = (project_root_ / "recode" / relative_path).string();
    const auto initial_map = service().handle(
        "source/map", object({{"documentPath", document_path}, {"generatedFileRelativePath", relative_path}}));
    const auto namespace_entry = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == namespace_path;
    });
    ASSERT_NE(namespace_entry, initial_map.at("entries").array().end()) << initial_map.stringify();

    telemetry::SpanCaptureScope invalid_rename_capture;
    EXPECT_ANY_THROW(static_cast<void>(service().handle(
        "source/renameNamespace", object({{"namespaceId", namespace_entry->at("namespaceId").string()},
                                           {"newName", "class"},
                                           {"documentPath", document_path}}))));
    const auto identifier_validation =
        std::ranges::find(invalid_rename_capture.spans(), "source.namespace.identifier_validation",
                          &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(identifier_validation, invalid_rename_capture.spans().end());
    const auto validation_result = std::ranges::find_if(identifier_validation->attributes, [](const auto& attribute) {
        return attribute.key == "recode.result";
    });
    ASSERT_NE(validation_result, identifier_validation->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(validation_result->value));
    EXPECT_EQ(std::get<std::string>(validation_result->value), "error");
    const auto validation_stage = std::ranges::find_if(identifier_validation->attributes, [](const auto& attribute) {
        return attribute.key == "recode.error.stage";
    });
    ASSERT_NE(validation_stage, identifier_validation->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(validation_stage->value));
    EXPECT_EQ(std::get<std::string>(validation_stage->value), "invalid_identifier");

    telemetry::SpanCaptureScope captured_rename;
    const auto renamed = service().handle("source/renameNamespace",
                                          object({{"namespaceId", namespace_entry->at("namespaceId").string()},
                                                  {"newName", "rpc_legacy_namespace_after_" + suffix},
                                                  {"documentPath", document_path}}));
    EXPECT_EQ(renamed.at("entityId").string(), namespace_entry->at("namespaceId").string());
    EXPECT_TRUE(std::ranges::find(renamed.at("invalidatedFiles").array(), relative_path,
                                 [](const auto& value) { return value.string(); }) !=
                renamed.at("invalidatedFiles").array().end());

    const auto membership_span = std::ranges::find_if(captured_rename.spans(), [](const auto& span) {
        return span.name == "source.namespace.map_membership";
    });
    ASSERT_NE(membership_span, captured_rename.spans().end());
    const auto membership_result = std::ranges::find_if(membership_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.result";
    });
    ASSERT_NE(membership_result, membership_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(membership_result->value));
    EXPECT_EQ(std::get<std::string>(membership_result->value), "dynamic_fallback_found");
}

/// Verifies selecting an already published function in a deferred listing does not invalidate or requeue it.
TEST_F(BackendServiceIntegrationTest, EnsureSelectedFunctionSourceDoesNotRequeueMaterializedArtifact) {
    // This assertion exercises the first materialized function artifact in a project. Other shared-service tests may
    // leave stale function-file publication metadata behind, so give this case a fresh project root and queue.
    const auto closed = service().handle("project/close", object({}));
    ASSERT_EQ(closed.at("state").string(), "closed") << closed.stringify();
    reopen_after_close();
    ASSERT_TRUE(setup_error_.empty()) << setup_error_;
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition") && file.at("materialized").boolean();
    });
    ASSERT_NE(source_file, tree.at("files").array().end()) << tree.stringify();
    ASSERT_TRUE(std::filesystem::is_regular_file(source_file->at("absolutePath").string()))
        << source_file->stringify();

    telemetry::SpanCaptureScope captured;
    const auto ensured = service().handle(
        "source/refreshEntity", object({{"entityId", function_id}, {"ensureOnly", true}}));
    EXPECT_EQ(ensured.at("entityId").string(), function_id);
    const auto enqueue_span = std::ranges::find(captured.spans(), "source.function.refresh.enqueue",
                                                &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(enqueue_span, captured.spans().end());
    const auto outcome = std::ranges::find_if(enqueue_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.result";
    });
    ASSERT_NE(outcome, enqueue_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(outcome->value));
    EXPECT_EQ(std::get<std::string>(outcome->value), "already_materialized");

    auto header_path = std::filesystem::path{source_file->at("absolutePath").string()};
    header_path.replace_extension(".h");
    std::error_code remove_header_error;
    ASSERT_TRUE(std::filesystem::remove(header_path, remove_header_error)) << remove_header_error.message();
    telemetry::SpanCaptureScope repair_capture;
    const auto repaired = service().handle(
        "source/refreshEntity", object({{"entityId", function_id}, {"ensureOnly", true}}));
    EXPECT_EQ(repaired.at("entityId").string(), function_id);
    const auto repair_span = std::ranges::find(repair_capture.spans(), "source.function.refresh.enqueue",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(repair_span, repair_capture.spans().end());
    const auto repair_outcome = std::ranges::find_if(repair_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.result";
    });
    ASSERT_NE(repair_outcome, repair_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(repair_outcome->value));
    EXPECT_EQ(std::get<std::string>(repair_outcome->value), "queued")
        << "A source-only file is not a fully materialized function artifact pair";
    static_cast<void>(wait_for_function_source_files(function_id));
    EXPECT_TRUE(std::filesystem::is_regular_file(header_path));
}

/// Verifies an explicit refresh re-runs file tasks and rebuilds both outputs from an existing artifact.
TEST_F(BackendServiceIntegrationTest, FunctionSourceRefreshRegeneratesMissingFilesFromArtifact) {
    // Source publication has durable per-project dependency state. Give this refresh regression a clean project so
    // preceding shared-fixture tests cannot leave a source-refresh lease or publication marker behind.
    if (service().handle("project/status", object({})).at("state").string() == "open")
        static_cast<void>(service().handle("project/close", object({})));
    reopen_after_close();
    ASSERT_TRUE(setup_error_.empty()) << setup_error_;
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id, std::chrono::seconds{30}));
    const auto initial_tree = service().handle("source/tree", object({}));
    const auto find_file = [&](std::string_view file_kind) {
        return std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& file) {
            const auto is_definition = file_kind == "implementation";
            return file.at("kind").string() == file_kind &&
                   source_file_has_member(file, "function", function_id,
                                          is_definition ? "definition" : "declaration");
        });
    };
    const auto source_file = find_file("implementation");
    const auto header_file = find_file("header");
    ASSERT_NE(source_file, initial_tree.at("files").array().end()) << initial_tree.stringify();
    ASSERT_NE(header_file, initial_tree.at("files").array().end()) << initial_tree.stringify();
    const auto source_path = std::filesystem::path{source_file->at("absolutePath").string()};
    const auto header_path = std::filesystem::path{header_file->at("absolutePath").string()};
    std::error_code source_error;
    std::error_code header_error;
    static_cast<void>(std::filesystem::remove(source_path, source_error));
    static_cast<void>(std::filesystem::remove(header_path, header_error));
    ASSERT_FALSE(source_error) << source_error.message();
    ASSERT_FALSE(header_error) << header_error.message();

    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    EXPECT_EQ(refreshed.at("entityId").string(), function_id);
    const auto admitted_tasks = service().handle("taskQueue/list", object({{"limit", std::int64_t{100}}}));
    EXPECT_TRUE(std::ranges::any_of(admitted_tasks.at("tasks").array(), [](const auto& task) {
        return task.at("kind").string() == "source_refresh" &&
               task.at("taskName").string() == "Refresh changed source dependencies";
    })) << "The selected function refresh must be coordinated before source files are regenerated: "
       << admitted_tasks.stringify();
    const auto regenerated_tree = wait_for_function_source_files(function_id, std::chrono::seconds{30});
    const auto regenerated_source = std::ranges::find_if(
        regenerated_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
        });
    const auto regenerated_header = std::ranges::find_if(
        regenerated_tree.at("files").array(), [&](const auto& file) {
            return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
        });
    ASSERT_NE(regenerated_source, regenerated_tree.at("files").array().end()) << regenerated_tree.stringify();
    ASSERT_NE(regenerated_header, regenerated_tree.at("files").array().end()) << regenerated_tree.stringify();
    EXPECT_TRUE(regenerated_source->at("materialized").boolean()) << regenerated_source->stringify();
    EXPECT_TRUE(regenerated_header->at("materialized").boolean()) << regenerated_header->stringify();
    EXPECT_TRUE(std::filesystem::is_regular_file(source_path));
    EXPECT_TRUE(std::filesystem::is_regular_file(header_path));
}

/// Verifies bookmark and breakpoint identity, updates, removal, validation, and listing settings round trips.
TEST_F(BackendServiceIntegrationTest, MarkersAndSettingsRoundTripThroughRpc) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto entry = first_instruction_entry();
    const auto entry_id = entry.at("id").string();
    const auto address = entry.at("address").string();
    // The suite shares one project for speed, so assert this operation's count delta instead of a globally empty set.
    const auto bookmark_count_before =
        service().handle("listing/bookmarks", object({{"limit", std::int64_t{512}}})).at("items").array().size();
    const auto bookmark = service().handle(
        "listing/bookmark/create",
        object({{"entryId", entry_id}, {"address", address}, {"color", "blue"}, {"comment", "Initial"}}));
    ASSERT_FALSE(bookmark.at("id").string().empty());
    const auto bookmark_page = service().handle("listing/bookmarks", object({{"limit", std::int64_t{512}}}));
    EXPECT_EQ(bookmark_page.at("items").array().size(), bookmark_count_before + 1U);
    EXPECT_FALSE(bookmark_page.at("hasMore").boolean());
    const auto bookmark_get = service().handle("listing/bookmark/get", object({{"bookmarkId", bookmark.at("id")}}));
    EXPECT_EQ(bookmark_get.at("comment").string(), "Initial");
    const auto updated =
        service().handle("listing/bookmark/update",
                         object({{"bookmarkId", bookmark.at("id")}, {"color", "purple"}, {"comment", "Updated"}}));
    EXPECT_EQ(updated.at("comment").string(), "Updated");
    EXPECT_EQ(service()
                  .handle("listing/bookmark/get", object({{"bookmarkId", bookmark.at("id")}}))
                  .at("color")
                  .string(),
              "purple");
    const auto resolved_position = service().handle(
        "listing/resolvePosition", object({{"imageId", image}, {"address", address}}));
    JsonValue::Object range_params;
    range_params.emplace("imageId", JsonValue{image});
    range_params.emplace("startPosition", resolved_position.at("position"));
    range_params.emplace("count", JsonValue{std::int64_t{1}});
    const auto annotated_page = service().handle("listing/range", JsonValue{std::move(range_params)});
    ASSERT_EQ(annotated_page.at("entries").array().size(), 1U) << annotated_page.stringify();
    const auto* bookmark_marker = annotated_page.at("entries").array().front().find("bookmark");
    ASSERT_NE(bookmark_marker, nullptr) << annotated_page.stringify();
    EXPECT_EQ(bookmark_marker->at("id").string(), bookmark.at("id").string());
    EXPECT_EQ(service()
                  .handle("listing/bookmark/delete", object({{"bookmarkId", bookmark.at("id")}}))
                  .at("bookmarkId")
                  .string(),
              bookmark.at("id").string());
    EXPECT_EQ(service()
                  .handle("listing/bookmarks", object({{"limit", std::int64_t{512}}}))
                  .at("items")
                  .array()
                  .size(),
              bookmark_count_before);
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/bookmark/create",
                object({{"entryId", entry_id}, {"address", address}, {"color", "orange"}, {"comment", "bad"}}));
        },
        -32602, "Invalid bookmark color");
    expect_rpc_error([&] { return service().handle("listing/bookmark/delete", object({{"bookmarkId", "missing"}})); },
                     -32602, "Unknown bookmark");

    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    const auto breakpoint = service().handle("listing/breakpoint/set", object({{"entryId", entry_id},
                                                                               {"address", address},
                                                                               {"enabled", true},
                                                                               {"name", "Global counter update"},
                                                                               {"oneShot", true}}));
    ASSERT_FALSE(breakpoint.at("id").string().empty());
    EXPECT_EQ(breakpoint.at("name").string(), "Global counter update");
    EXPECT_TRUE(breakpoint.at("oneShot").boolean());
    EXPECT_EQ(service().handle("listing/breakpoints", object({})).array().size(), 1U);
    const auto breakpoint_search = service().handle(
        "search/global", object({{"query", "Global counter"}, {"filter", "breakpoints"}, {"requestId", "marker"}}));
    ASSERT_EQ(breakpoint_search.at("results").array().size(), 1U);
    EXPECT_EQ(breakpoint_search.at("results").array().front().at("name").string(), "Global counter update");
    EXPECT_GT(breakpoint_search.at("results").array().front().at("lastModified").integer(), 0);
    EXPECT_EQ(service()
                  .handle("search/delete", object({{"id", breakpoint.at("id")}, {"kind", "breakpoints"}}))
                  .at("deletedId")
                  .string(),
              breakpoint.at("id").string());
    const auto changed_breakpoint = service().handle(
        "listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}, {"enabled", false}}));
    EXPECT_TRUE(changed_breakpoint.is_null());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    expect_rpc_error(
        [&] {
            return service().handle("listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}}));
        },
        -32602, "enabled must be boolean");

    const auto defaults = service().handle("listing/settings/get", object({}));
    EXPECT_FALSE(defaults.at("showPCode").boolean());
    auto custom = defaults;
    custom.object()["showPCode"] = false;
    custom.object()["maxPCodeLines"] = std::int64_t{5000};
    custom.object()["columnWidths"].object()["address"] = std::int64_t{1};
    custom.object()["columnWidths"].object()["bytes"] = std::int64_t{999};
    custom.object()["columnWidths"].object()["code"] = std::int64_t{1};
    const auto effective = service().handle("listing/settings/set", custom);
    EXPECT_EQ(effective.at("maxPCodeLines").integer(), 1000);
    EXPECT_EQ(effective.at("columnWidths").at("address").integer(), 80);
    EXPECT_EQ(effective.at("columnWidths").at("bytes").integer(), 240);
    EXPECT_EQ(effective.at("columnWidths").at("code").integer(), 64);
    EXPECT_FALSE(service().handle("listing/settings/get", object({})).at("showPCode").boolean());
    expect_rpc_error([&] { return service().handle("listing/settings/set", object({{"showPCode", false}})); }, -32602,
                     "must be boolean");
    expect_rpc_error([&] { return service().handle("listing/settings/set", JsonValue{nullptr}); }, -32602,
                     "must be an object");
    EXPECT_NO_THROW(static_cast<void>(service().handle("source/tree", object({{"backgroundGeneration", true}}))));
}

/// Verifies queue-owned on-demand source publication, conditional source-selection ranges, and durable source-map resolution.
/// The type rename assertion also protects cursor resolution from a stale Listing query after a canonical edit.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMapsResolveFunctionsAndTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // A durable task can preserve source while its optional inferred-prototype column is empty; metadata must recover
    // the declaration from that stored C instead of treating the absent column as proof that no ABI exists.
    const auto scale_function_id = function_id_at_entry("0x140001090");
    const auto scale_refresh =
        service().handle("source/refreshEntity", object({{"entityId", scale_function_id}}));
    ASSERT_EQ(scale_refresh.at("entityId").string(), scale_function_id);
    static_cast<void>(decompiler_get_when_ready(service(), scale_function_id));
    const auto scale_metadata = service().handle("function/get", object({{"functionId", scale_function_id}}));
    EXPECT_NE(scale_metadata.at("signature").string().find("int4 scale(int4 param_1)"), std::string::npos)
        << scale_metadata.stringify();

    const auto start = std::chrono::steady_clock::now();
    const auto initial_tree = service().handle("source/tree", object({}));
    const auto initial_response_time = std::chrono::steady_clock::now() - start;
    EXPECT_LT(initial_response_time, std::chrono::seconds{5})
        << "A source inventory read must remain bounded while durable background decompilation is active";
    EXPECT_FALSE(initial_tree.at("generationPending").boolean());
    EXPECT_EQ(initial_tree.at("generation").at("state").string(), "idle");
    // This endpoint only inventories files; the project's durable backfill may already be publishing some pairs.
    for (const auto& file : initial_tree.at("files").array())
        if ((file.at("kind").string() == "implementation" || file.at("kind").string() == "header") &&
            file.at("materialized").boolean())
            EXPECT_TRUE(std::filesystem::is_regular_file(file.at("absolutePath").string()))
                << "A function marked materialized must already have its queued output on disk";
    const auto generated_functions_root = std::filesystem::path(initial_tree.at("rootPath").string()) / "functions";
    ASSERT_TRUE(std::filesystem::is_directory(generated_functions_root))
        << "source/tree must create recode/functions while publishing the project source inventory";

    // Refresh one known PDB-backed function while dependency backfill may already own the same durable generation.
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto pending_function_source = std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(pending_function_source, initial_tree.at("files").array().end());
    const auto selected_function_id = function_id;
    const auto selected_function_source_path = pending_function_source->at("absolutePath").string();
    const auto selected_function_refresh_started = std::chrono::steady_clock::now();
    const auto selected_function_refresh =
        service().handle("source/refreshEntity", object({{"entityId", selected_function_id}}));
    EXPECT_LT(std::chrono::steady_clock::now() - selected_function_refresh_started, std::chrono::seconds{10})
        << "One selected function must not wait for every generated source artifact";
    EXPECT_EQ(selected_function_refresh.at("entityId").string(), selected_function_id);
    EXPECT_TRUE(selected_function_refresh.at("changedFiles").array().empty());
    EXPECT_EQ(selected_function_refresh.at("invalidatedFiles").array().size(), 2U);
    static_cast<void>(wait_for_function_source_files(selected_function_id));
    EXPECT_TRUE(std::filesystem::is_regular_file(selected_function_source_path));
    const auto source_layout = service().handle(
        "source/file/get", object({{"relativePath", pending_function_source->at("relativePath")}}));
    const auto header_file = std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "header" && source_file_has_member(file, "function", selected_function_id, "declaration");
    });
    ASSERT_NE(header_file, initial_tree.at("files").array().end()) << initial_tree.stringify();
    const auto selected_function_header_path = std::filesystem::path(header_file->at("absolutePath").string());
    EXPECT_TRUE(std::filesystem::is_regular_file(selected_function_header_path));
    const auto header_layout = service().handle(
        "source/file/get", object({{"relativePath", header_file->at("relativePath")}}));
    const auto source_file_task_page = service().handle(
        "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                  {"query", source_layout.at("fileId")}, {"limit", std::int64_t{20}}}));
    const auto completed_source_task = std::ranges::find_if(
        source_file_task_page.at("tasks").array(), [&](const auto& task) {
            return task.at("taskName").string() ==
                   "Regenerate source file: " + source_layout.at("fileId").string();
        });
    ASSERT_NE(completed_source_task, source_file_task_page.at("tasks").array().end())
        << "The physical source file must have one durable global regeneration task";
    EXPECT_EQ(completed_source_task->at("status").string(), "completed");
    const auto source_file_task_id = completed_source_task->at("taskId").integer();
    const auto previous_source_file_runs = service().handle(
        "taskQueue/runs", object({{"taskId", source_file_task_id}, {"limit", std::int64_t{20}}}));
    std::int64_t previous_source_file_run_id{};
    for (const auto& run : previous_source_file_runs.at("runs").array())
        previous_source_file_run_id = (std::max)(previous_source_file_run_id, run.at("runId").integer());
    const auto header_file_task_page = service().handle(
        "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                  {"query", header_layout.at("fileId")}, {"limit", std::int64_t{20}}}));
    const auto completed_header_task = std::ranges::find_if(
        header_file_task_page.at("tasks").array(), [&](const auto& task) {
            return task.at("taskName").string() ==
                   "Regenerate source file: " + header_layout.at("fileId").string();
        });
    ASSERT_NE(completed_header_task, header_file_task_page.at("tasks").array().end())
        << "The physical header must have one durable global regeneration task";
    EXPECT_EQ(completed_header_task->at("status").string(), "completed");
    // Simulate externally lost editor output while retaining SQLite's current native artifact; repair must use the
    // durable publication task and return before it writes the files.
    std::error_code remove_source_error;
    ASSERT_TRUE(std::filesystem::remove(selected_function_source_path, remove_source_error))
        << remove_source_error.message();
    ASSERT_FALSE(remove_source_error) << remove_source_error.message();
    std::error_code remove_header_error;
    ASSERT_TRUE(std::filesystem::remove(selected_function_header_path, remove_header_error))
        << remove_header_error.message();
    ASSERT_FALSE(remove_header_error) << remove_header_error.message();
    const auto repeated_function_refresh =
        service().handle("source/refreshEntity", object({{"entityId", selected_function_id}}));
    EXPECT_EQ(repeated_function_refresh.at("entityId").string(), selected_function_id);
    EXPECT_TRUE(repeated_function_refresh.at("changedFiles").array().empty());
    static_cast<void>(wait_for_function_source_files(selected_function_id));
    EXPECT_TRUE(std::filesystem::is_regular_file(selected_function_source_path));
    EXPECT_TRUE(std::filesystem::is_regular_file(selected_function_header_path));
    const auto repeated_source_file_task_page = service().handle(
        "taskQueue/list", object({{"taskKind", "regenerate_source_file"}, {"status", "all"},
                                  {"query", source_layout.at("fileId")}, {"limit", std::int64_t{20}}}));
    const auto repeated_source_file_task = std::ranges::find_if(
        repeated_source_file_task_page.at("tasks").array(), [&](const auto& task) {
            return task.at("taskName").string() ==
                   "Regenerate source file: " + source_layout.at("fileId").string();
        });
    ASSERT_NE(repeated_source_file_task, repeated_source_file_task_page.at("tasks").array().end())
        << "Repair must reuse the one global task for this physical file";
    EXPECT_EQ(repeated_source_file_task->at("taskId").integer(), source_file_task_id);
    const auto repeated_source_file_runs = service().handle(
        "taskQueue/runs", object({{"taskId", source_file_task_id}, {"limit", std::int64_t{20}}}));
    EXPECT_TRUE(std::ranges::any_of(repeated_source_file_runs.at("runs").array(), [&](const auto& run) {
        return run.at("runId").integer() > previous_source_file_run_id && run.at("status").string() == "completed";
    })) << "Repair work must record a new run of the same global file task";
    {
        telemetry::SpanCaptureScope captured_function_map;
        const auto selected_function_map = source_map_when_ready(
            service(), object({{"documentPath", selected_function_source_path}}), selected_function_id);
        EXPECT_FALSE(selected_function_map.at("instructionMappings").array().empty());
        const auto function_map_span = std::ranges::find_if(captured_function_map.spans(), [](const auto& span) {
            return span.name == "rpc.source.map";
        });
        ASSERT_NE(function_map_span, captured_function_map.spans().end());
        EXPECT_FALSE(std::ranges::any_of(captured_function_map.spans(), [](const auto& span) {
            return span.name == "source.map.function_signature_recovery";
        })) << "Generated C++ source-map requests must use the signature captured in the artifact";
        EXPECT_TRUE(std::ranges::any_of(captured_function_map.spans(), [](const auto& span) {
            return span.name == "source.provider.signature_type_closure";
        })) << "Signature type reads must go through the runtime provider";
        const auto function_lookup_mode = std::ranges::find_if(
            function_map_span->attributes, [](const auto& attribute) {
                return attribute.key == "recode.rpc.source.map.lookup_mode";
            });
        ASSERT_NE(function_lookup_mode, function_map_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::string>(function_lookup_mode->value));
        EXPECT_EQ(std::get<std::string>(function_lookup_mode->value), "derived_generated_file")
            << "Function source maps should resolve the same generic file catalog without scanning it";
    }

    {
        telemetry::SpanCaptureScope captured_header_map;
        const auto header_map = service().handle(
            "source/map", object({{"documentPath", selected_function_header_path.string()}}));
        EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "function" &&
                   entry.at("entityId").string() == selected_function_id;
        })) << header_map.stringify();
        const auto provider_span = std::ranges::find(captured_header_map.spans(),
                                                     "source.provider.source_map_function_selection",
                                                     &telemetry::CapturedSpanRecord::name);
        ASSERT_NE(provider_span, captured_header_map.spans().end())
            << "Implicit document mapping must select functions from the indexed file membership";
        const auto selected_count = std::ranges::find(provider_span->attributes,
                                                      "recode.source.provider.function_count",
                                                      &telemetry::Field::key);
        ASSERT_NE(selected_count, provider_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(selected_count->value));
        EXPECT_EQ(std::get<std::int64_t>(selected_count->value), 1)
            << "Mapping one generated header must not hydrate the project's full function set";
    }

    const auto concurrent_request_started = std::chrono::steady_clock::now();
    EXPECT_NO_THROW(static_cast<void>(service().handle("workspace/load", object({}))));
    EXPECT_LT(std::chrono::steady_clock::now() - concurrent_request_started, std::chrono::seconds{2})
        << "A concurrent workspace request must remain independent of on-demand decompilation";

    const auto inventory_refresh_started = std::chrono::steady_clock::now();
    const auto tree = service().handle("source/tree", object({}));
    EXPECT_LT(std::chrono::steady_clock::now() - inventory_refresh_started, std::chrono::seconds{2})
        << "A matching source inventory read must reuse persisted artifacts without a project-wide pass";
    EXPECT_FALSE(tree.at("generationPending").boolean());
    const auto& files = tree.at("files").array();
    const auto generated_sources =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "implementation"; });
    const auto generated_headers =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "header"; });
    EXPECT_GT(generated_sources, 0);
    EXPECT_GT(generated_headers, 0);
    for (const auto& file : files)
        if (file.at("kind").string() == "implementation" || file.at("kind").string() == "header") {
            if (file.at("materialized").boolean())
                EXPECT_TRUE(std::filesystem::is_regular_file(file.at("absolutePath").string()))
                    << file.at("absolutePath").string();
        }
    const auto type_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "type", "type.player_kind", "declaration");
    });
    ASSERT_NE(type_file, files.end());
    auto type_map = JsonValue{nullptr};
    {
        telemetry::SpanCaptureScope captured_type_map;
        type_map = service().handle("source/map", object({{"documentPath", type_file->at("absolutePath")}}));
        EXPECT_FALSE(type_map.at("entries").array().empty());
        const auto type_map_span = std::ranges::find_if(captured_type_map.spans(), [](const auto& span) {
            return span.name == "rpc.source.map";
        });
        ASSERT_NE(type_map_span, captured_type_map.spans().end());
        const auto type_lookup_mode = std::ranges::find_if(type_map_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.rpc.source.map.lookup_mode";
        });
        ASSERT_NE(type_lookup_mode, type_map_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::string>(type_lookup_mode->value));
        EXPECT_EQ(std::get<std::string>(type_lookup_mode->value), "derived_generated_file");
        // Exact path reads deliberately suppress per-statement SQLite spans; the derived lookup mode above and
        // bounded no-page cursor checks below protect the generic indexed-file path instead.
    }
    bool resolved_type_symbol = false;
    for (const auto& entry : type_map.at("entries").array()) {
        const auto& range = entry.at("range");
        telemetry::SpanCaptureScope captured_type_resolution;
        const auto symbol =
            service().handle("source/resolveSymbol", object({{"documentPath", type_file->at("absolutePath")},
                                                             {"line", range.at("startLine")},
                                                             {"character", range.at("startCharacter")}}));
        if (!symbol.is_null()) {
            resolved_type_symbol = true;
            EXPECT_FALSE(symbol.at("entityId").string().empty());
            EXPECT_TRUE(std::ranges::any_of(captured_type_resolution.spans(), [](const auto& span) {
                return span.name == "source.map.persisted_generation_lookup";
            })) << "Cursor mapping should resolve its typed range from the committed file-generation snapshot";
            const auto projection_snapshot_count = std::ranges::count_if(
                captured_type_resolution.spans(), [](const auto& span) {
                    return span.name == "storage.sqlite_projection.query_snapshot";
                });
            EXPECT_LE(projection_snapshot_count, 2U)
                << "Resolving one type cursor must reuse the bounded revision type cache instead of opening one "
                   "SQLite query snapshot per type and field";
            const auto complete_type_page_count = std::ranges::count_if(
                captured_type_resolution.spans(), [](const auto& span) {
                    return span.name == "storage.sqlite_entity_query.page";
                });
            EXPECT_EQ(complete_type_page_count, 0U)
                << "Resolving one type header must not page through the project's complete source-file catalog";
            const auto individual_event_read_count = std::ranges::count_if(
                captured_type_resolution.spans(), [](const auto& span) { return span.name == "event_store.read_event"; });
            std::string type_resolution_lookup_diagnostic;
            for (const auto& span : captured_type_resolution.spans())
                if (span.name == "event_store.read_event" ||
                    span.name == "storage.sqlite_entity_query.data_type_by_name")
                    type_resolution_lookup_diagnostic += span.name + "\n";
            EXPECT_LE(individual_event_read_count, 2U)
                << "Type cursor resolution may read the generic file owner and selected type, but must not hydrate "
                   "each member type from the event store individually\n"
                << type_resolution_lookup_diagnostic;
            break;
        }
    }
    EXPECT_TRUE(resolved_type_symbol);

    const auto rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                              std::chrono::system_clock::now().time_since_epoch())
                                              .count();
    const auto renamed_type = service().handle(
        "source/renameSymbol", object({{"symbolId", "type.player_kind"}, {"newName", "PlayerCategory"}}));
    ASSERT_EQ(renamed_type.at("entityId").string(), "type.player_kind");
    const auto selected_type_file =
        service().handle("source/file/get", object({{"relativePath", "types/player.h"}}));
    static_cast<void>(wait_for_source_file_regeneration(service(), selected_type_file.at("fileId").string(),
                                                        rename_requested_unix_ms));
    const auto updated_type_map =
        service().handle("source/map", object({{"documentPath", type_file->at("absolutePath")}}));
    const auto renamed_type_entry = std::ranges::find_if(updated_type_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "type" && entry.at("entityId").string() == "type.player_kind";
    });
    ASSERT_NE(renamed_type_entry, updated_type_map.at("entries").array().end());
    const auto& renamed_type_range = renamed_type_entry->at("range");
    // Cursor resolution must see the canonical rename even while Listing still pins the prior type query.
    const auto renamed_type_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", type_file->at("absolutePath")},
                {"line", renamed_type_range.at("startLine")},
                {"character", renamed_type_range.at("endCharacter").integer() - 1}}));
    ASSERT_FALSE(renamed_type_symbol.is_null());
    EXPECT_EQ(renamed_type_symbol.at("entityId").string(), "type.player_kind");
    EXPECT_EQ(renamed_type_symbol.at("name").string(), "PlayerCategory");
    EXPECT_EQ(renamed_type_symbol.at("range").at("endCharacter").integer(),
              renamed_type_range.at("endCharacter").integer());

    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", function_id, "definition");
    });
    ASSERT_NE(function_file, files.end());
    EXPECT_TRUE(function_file->at("materialized").boolean());
    const auto function_map = source_map_when_ready(
        service(), object({{"documentPath", function_file->at("absolutePath")}}), function_id);
    EXPECT_FALSE(function_map.at("instructionMappings").array().empty());
    EXPECT_FALSE(function_map.at("entries").array().empty());
    const auto instruction_map_page = service().handle(
        "source/map", object({{"documentPath", function_file->at("absolutePath")}, {"functionId", function_id},
                              {"functionMapKind", "instruction"}, {"functionMapLimit", std::int64_t{1}}}));
    ASSERT_TRUE(instruction_map_page.find("functionMapPage") != nullptr) << instruction_map_page.stringify();
    EXPECT_EQ(instruction_map_page.at("instructionMappings").array().size(), 1U)
        << instruction_map_page.stringify();
    EXPECT_EQ(instruction_map_page.at("instructionMappings").array().front().stringify(),
              function_map.at("instructionMappings").array().front().stringify());
    EXPECT_EQ(instruction_map_page.at("functionMapPage").at("mapKind").string(), "instruction");
    if (instruction_map_page.at("functionMapPage").find("nextCursor") != nullptr) {
        const auto next_instruction_map_page = service().handle(
            "source/map", object({{"documentPath", function_file->at("absolutePath")},
                                  {"functionId", function_id}, {"functionMapKind", "instruction"},
                                  {"functionMapLimit", std::int64_t{1}},
                                  {"functionMapAfterOrdinal",
                                   instruction_map_page.at("functionMapPage").at("nextCursor").string()}}));
        ASSERT_EQ(next_instruction_map_page.at("instructionMappings").array().size(), 1U)
            << next_instruction_map_page.stringify();
        ASSERT_GE(function_map.at("instructionMappings").array().size(), 2U);
        EXPECT_EQ(next_instruction_map_page.at("instructionMappings").array().front().stringify(),
                  function_map.at("instructionMappings").array()[1U].stringify());
        EXPECT_EQ(next_instruction_map_page.at("functionMapPage").at("inputFingerprint").string(),
                  instruction_map_page.at("functionMapPage").at("inputFingerprint").string());
    }
    const auto function_entry_page = service().handle(
        "source/map",
        object({{"documentPath", function_file->at("absolutePath")},
                {"generatedFileRelativePath", function_file->at("relativePath")},
                {"entryLimit", std::int64_t{16}},
                {"entryEntityFilter", JsonValue::Array{object({{"entityType", "function"},
                                                                 {"entityId", function_id}})}}}));
    ASSERT_NE(function_entry_page.find("mapPage"), nullptr);
    EXPECT_FALSE(function_entry_page.at("mapPage").at("fileGeneration").string().empty());
    EXPECT_TRUE(function_entry_page.at("instructionMappings").array().empty());
    EXPECT_TRUE(std::ranges::any_of(function_entry_page.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
               entry.at("editTarget").string() == "prototype";
    })) << function_entry_page.stringify();
    ASSERT_NE(function_map.find("instructionCoverageMappings"), nullptr);
    ASSERT_TRUE(function_map.at("instructionCoverageMappings").is_array());
    if (!function_map.at("instructionCoverageMappings").array().empty()) {
        const auto& coverage_mapping = function_map.at("instructionCoverageMappings").array().front();
        const auto resolved_coverage = source_resolve_address_when_ready(
            service(), object({{"address", coverage_mapping.at("address")}}), function_id);
        ASSERT_FALSE(resolved_coverage.is_null());
        EXPECT_EQ(resolved_coverage.at("documentPath").string(), function_file->at("absolutePath").string());
        EXPECT_EQ(resolved_coverage.at("line").integer(), coverage_mapping.at("range").at("startLine").integer());
    }
    const auto workspace = service().handle("workspace/load", object({}));
    EXPECT_FALSE(workspace.at("image").at("preferredImageBase").string().empty());
    const auto& first_instruction_mapping = function_map.at("instructionMappings").array().front();
    ASSERT_FALSE(first_instruction_mapping.at("addresses").array().empty());
    const auto first_instruction_address = first_instruction_mapping.at("addresses").array().front();
    const auto expected_instruction_mapping = std::ranges::min_element(
        function_map.at("instructionMappings").array(), [&](const auto& left, const auto& right) {
            const auto owns_address = [&](const auto& mapping) {
                return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                    return candidate.stringify() == first_instruction_address.stringify();
                });
            };
            const bool left_owns = owns_address(left);
            const bool right_owns = owns_address(right);
            if (left_owns != right_owns)
                return left_owns;
            const auto line_span = [](const auto& mapping) {
                const auto& range = mapping.at("range");
                return range.at("endLine").integer() - range.at("startLine").integer();
            };
            return line_span(left) < line_span(right);
        });
    ASSERT_NE(expected_instruction_mapping, function_map.at("instructionMappings").array().end());
    ASSERT_TRUE(std::ranges::any_of(expected_instruction_mapping->at("addresses").array(), [&](const auto& address) {
        return address.stringify() == first_instruction_address.stringify();
    }));
    auto resolved_instruction = JsonValue{nullptr};
    std::size_t containment_query_count{};
    std::size_t provider_containment_count{};
    bool provider_owner_span_found{};
    {
        telemetry::SpanCaptureScope captured_address_resolution;
        resolved_instruction = source_resolve_address_when_ready(
            service(), object({{"address", first_instruction_address}}), function_id);
        containment_query_count = std::ranges::count_if(captured_address_resolution.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.functions_containing";
        });
        provider_containment_count = std::ranges::count_if(captured_address_resolution.spans(), [](const auto& span) {
            return span.name == "source.provider.functions_containing";
        });
        provider_owner_span_found = std::ranges::any_of(captured_address_resolution.spans(), [](const auto& span) {
            return span.name == "source.provider.generated_source_owner";
        });
    }
    ASSERT_FALSE(resolved_instruction.is_null());
    EXPECT_EQ(resolved_instruction.at("functionId").string(), function_id)
        << "Address resolved to a different function for " << first_instruction_address.stringify();
    EXPECT_EQ(containment_query_count, 1U)
        << "Address resolution must use one indexed body-containment lookup rather than enumerate all functions";
    EXPECT_EQ(provider_containment_count, 1U)
        << "Address ownership lookup must pass through the runtime materialization provider";
    EXPECT_TRUE(provider_owner_span_found)
        << "Generated source ownership lookup must pass through the runtime materialization provider";
    EXPECT_EQ(resolved_instruction.at("documentPath").string(), function_file->at("absolutePath").string());
    EXPECT_EQ(resolved_instruction.at("line").integer(),
              expected_instruction_mapping->at("range").at("startLine").integer());
    EXPECT_EQ(resolved_instruction.at("range").stringify(), expected_instruction_mapping->at("range").stringify());
    const auto function_prototype_entry = std::ranges::find_if(
        function_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id &&
                   entry.at("editTarget").string() == "prototype";
        });
    ASSERT_NE(function_prototype_entry, function_map.at("entries").array().end()) << function_map.stringify();
    const auto resolved_function = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", function_file->at("absolutePath")},
                           {"line", function_prototype_entry->at("range").at("startLine")},
                           {"character", function_prototype_entry->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("editTarget").string(), "prototype");

    const auto recursive_function_id = function_id_at_entry("0x140001150");
    const auto recursive_refresh =
        service().handle("source/refreshEntity", object({{"entityId", recursive_function_id}}));
    EXPECT_EQ(recursive_refresh.at("entityId").string(), recursive_function_id);
    const auto recursive_tree = wait_for_function_source_files(recursive_function_id);
    const auto& recursive_files = recursive_tree.at("files").array();
    const auto recursive_file = std::ranges::find_if(recursive_files, [&](const auto& file) {
        return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", recursive_function_id, "definition");
    });
    ASSERT_NE(recursive_file, recursive_files.end());
    std::ifstream recursive_generated_file(recursive_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(recursive_generated_file) << recursive_file->at("absolutePath").string();
    const std::string recursive_source((std::istreambuf_iterator<char>(recursive_generated_file)),
                                       std::istreambuf_iterator<char>());
    const auto recursive_source_map = source_map_when_ready(
        service(), object({{"documentPath", recursive_file->at("absolutePath")},
                           {"includeHighPcodeSourceNodes", true}}),
        recursive_function_id);
    const auto recursive_high_pcode = service().handle("highPcode/get", object({{"functionId", recursive_function_id}}));
    const auto& recursive_coverage = recursive_source_map.at("instructionCoverageMappings").array();
    const auto recursive_condition_mapping = std::ranges::find_if(recursive_coverage, [](const auto& candidate) {
        return candidate.at("address").string() == "0x14000115B";
    });
    const auto& recursive_instruction_mappings = recursive_source_map.at("instructionMappings").array();
    const auto recursive_semantic_mapping = std::ranges::find_if(
        recursive_instruction_mappings, [](const auto& candidate) {
            return std::ranges::any_of(candidate.at("addresses").array(), [](const auto& address) {
                return address.string() == "0x14000115B";
            });
        });
    ASSERT_TRUE(recursive_condition_mapping != recursive_coverage.end() ||
                recursive_semantic_mapping != recursive_instruction_mappings.end())
        << "Recursive branch source map: " << recursive_source_map.stringify() << "\nHigh P-code: "
        << recursive_high_pcode.stringify() << "\nSource:\n" << recursive_source;
    const auto predicate_offset = recursive_source.find("param_1 < 2");
    ASSERT_NE(predicate_offset, std::string::npos) << recursive_source;
    const auto predicate_line_start = recursive_source.rfind('\n', predicate_offset);
    const auto predicate_line = static_cast<std::int64_t>(
        std::ranges::count(std::string_view{recursive_source}.substr(0U, predicate_offset), '\n'));
    const auto predicate_start_column = static_cast<std::int64_t>(
        predicate_offset - (predicate_line_start == std::string::npos ? 0U : predicate_line_start + 1U));
    const auto predicate_end_column =
        predicate_start_column + static_cast<std::int64_t>(std::string_view{"param_1 < 2"}.size());
    const auto& recursive_range = recursive_condition_mapping != recursive_coverage.end()
                                      ? recursive_condition_mapping->at("range")
                                      : recursive_semantic_mapping->at("range");
    EXPECT_EQ(recursive_range.at("startLine").integer(), predicate_line)
        << recursive_range.stringify() << "\nSource:\n" << recursive_source;
    EXPECT_LE(recursive_range.at("startCharacter").integer(), predicate_start_column)
        << (recursive_condition_mapping != recursive_coverage.end() ? recursive_condition_mapping->stringify()
                                                                   : recursive_semantic_mapping->stringify());
    EXPECT_GE(recursive_range.at("endCharacter").integer(), predicate_end_column)
        << (recursive_condition_mapping != recursive_coverage.end() ? recursive_condition_mapping->stringify()
                                                                   : recursive_semantic_mapping->stringify())
        << "\nSource:\n" << recursive_source;
    const auto resolved_recursive_branch = source_resolve_address_when_ready(
        service(), object({{"address", "0x14000115B"}}), recursive_function_id);
    ASSERT_FALSE(resolved_recursive_branch.is_null()) << recursive_source_map.stringify();
    EXPECT_EQ(resolved_recursive_branch.at("line").integer(), predicate_line);
    /// Finds the native return instruction's generated-source mapping.
    /// @param candidate Source mapping being checked for the return instruction address.
    /// @return Whether this mapping owns address `0x14000115D`.
    const auto& recursive_mappings = recursive_source_map.at("instructionMappings").array();
    const auto return_mapping = std::ranges::find_if(recursive_mappings, [](const auto& candidate) {
        return std::ranges::any_of(candidate.at("addresses").array(), [](const auto& address) {
            return address.string() == "0x14000115D";
        });
    });
    ASSERT_NE(return_mapping, recursive_mappings.end());
    const auto return_expression_offset = recursive_source.find("return 1");
    ASSERT_NE(return_expression_offset, std::string::npos) << recursive_source;
    const auto return_line_start = recursive_source.rfind('\n', return_expression_offset);
    const auto return_line = static_cast<std::int64_t>(
        std::ranges::count(std::string_view{recursive_source}.substr(0U, return_expression_offset), '\n'));
    const auto return_start_column = static_cast<std::int64_t>(
        return_expression_offset - (return_line_start == std::string::npos ? 0U : return_line_start + 1U));
    const auto return_end_column = return_start_column + static_cast<std::int64_t>(std::string_view{"return 1"}.size());
    const auto& return_range = return_mapping->at("range");
    // Reverse navigation must retain the executable return statement context when the native instruction maps to its literal.
    EXPECT_EQ(return_range.at("startLine").integer(), return_line)
        << return_range.stringify() << "\nSource:\n" << recursive_source;
    EXPECT_LE(return_range.at("startCharacter").integer(), return_start_column) << return_mapping->stringify();
    EXPECT_GE(return_range.at("endCharacter").integer(), return_end_column)
        << return_mapping->stringify() << "\nSource:\n" << recursive_source << "\nMarkup nodes:\n"
        << recursive_source_map.at("highPcodeSourceNodes").stringify();

    const auto function_header = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "header" && source_file_has_member(file, "function", function_id, "declaration");
    });
    ASSERT_NE(function_header, files.end());
    for (const auto* document : {&*function_file, &*function_header}) {
        std::ifstream document_stream(document->at("absolutePath").string(), std::ios::binary);
        ASSERT_TRUE(document_stream) << document->at("relativePath").string();
        const std::string document_source((std::istreambuf_iterator<char>(document_stream)),
                                          std::istreambuf_iterator<char>());
        const auto source_map = source_map_when_ready(
            service(), object({{"documentPath", document->at("absolutePath")}}), function_id);
        const auto parameter = std::ranges::find_if(source_map.at("entries").array(), [](const auto& entry) {
            return entry.at("entityType").string() == "parameter";
        });
        ASSERT_NE(parameter, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto parameter_name = source_resolve_symbol_when_ready(
            service(), object({{"documentPath", document->at("absolutePath")},
                               {"line", parameter->at("range").at("startLine")},
                               {"character", parameter->at("range").at("startCharacter")}}),
            function_id);
        ASSERT_FALSE(parameter_name.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(parameter_name.at("entityType").string(), "parameter");

        const auto parameter_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            const auto* owner_type_id = entry.find("ownerTypeId");
            return entry.at("entityType").string() == "type" && entry.find("fieldId") != nullptr &&
                   owner_type_id != nullptr && owner_type_id->is_string() &&
                   owner_type_id->string() == function_id;
        });
        // The replacement analyzer fixture gives this export a built-in `int8*` parameter. Built-in
        // pointer spellings have no project-owned type identity to navigate, so only resolve the
        // parameter type when materialization emitted a stable type target for it.
        if (parameter_type != source_map.at("entries").array().end()) {
            const auto resolved_parameter_type = source_resolve_symbol_when_ready(
                service(), object({{"documentPath", document->at("absolutePath")},
                                   {"line", parameter_type->at("range").at("startLine")},
                                   {"character", parameter_type->at("range").at("startCharacter")}}),
                function_id);
            ASSERT_FALSE(resolved_parameter_type.is_null()) << document->at("relativePath").string();
            EXPECT_EQ(resolved_parameter_type.at("entityType").string(), "type")
                << "Parameter type map entry: " << parameter_type->stringify()
                << "\nResolved source symbol: " << resolved_parameter_type.stringify();
            EXPECT_EQ(resolved_parameter_type.at("editTarget").string(), "type")
                << "Parameter type map entry: " << parameter_type->stringify()
                << "\nResolved source symbol: " << resolved_parameter_type.stringify();
        }

        const auto return_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            const auto* owner_type_id = entry.find("ownerTypeId");
            return entry.at("entityType").string() == "type" && entry.find("fieldId") == nullptr &&
                   owner_type_id != nullptr && owner_type_id->is_string() &&
                   owner_type_id->string() == function_id;
        });
        ASSERT_NE(return_type, source_map.at("entries").array().end())
            << document->at("relativePath").string() << "\nSource:\n" << document_source
            << "\nSource-map entries: " << source_map.stringify();
        const auto resolved_return_type = source_resolve_symbol_when_ready(
            service(), object({{"documentPath", document->at("absolutePath")},
                               {"line", return_type->at("range").at("startLine")},
                               {"character", return_type->at("range").at("startCharacter")}}),
            function_id);
        ASSERT_FALSE(resolved_return_type.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(resolved_return_type.at("entityType").string(), "type");
        EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    }
    const auto function_source_entries_only = service().handle(
        "source/map", object({{"documentPath", function_file->at("absolutePath")},
                              {"functionId", function_id}, {"functionSourceMapEntriesOnly", true}}));
    EXPECT_TRUE(function_source_entries_only.at("instructionMappings").array().empty())
        << function_source_entries_only.stringify();
    EXPECT_TRUE(function_source_entries_only.at("instructionCoverageMappings").array().empty())
        << function_source_entries_only.stringify();
    ASSERT_FALSE(function_source_entries_only.at("entries").array().empty())
        << function_source_entries_only.stringify();
    EXPECT_LT(function_source_entries_only.at("entries").array().size(), function_map.at("entries").array().size())
        << function_source_entries_only.stringify();
    EXPECT_TRUE(std::ranges::all_of(function_source_entries_only.at("entries").array(), [&](const auto& entry) {
        const auto* owner = entry.find("ownerTypeId");
        return (entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id) ||
               (owner != nullptr && owner->is_string() && owner->string() == function_id);
    })) << function_source_entries_only.stringify();
    EXPECT_EQ(function_source_entries_only.find("highPcodeSourceNodes"), nullptr)
        << function_source_entries_only.stringify();
    const auto missing_document_symbol = service().handle(
        "source/resolveSymbol",
        object({{"documentPath", "missing.cpp"}, {"line", std::int64_t{0}}, {"character", std::int64_t{0}}}));
    EXPECT_TRUE(missing_document_symbol.is_null()) << missing_document_symbol.stringify();
    expect_rpc_error(
        [&] {
            return service().handle("source/resolveSymbol", object({{"documentPath", function_file->at("absolutePath")},
                                                                    {"line", std::int64_t{-1}},
                                                                    {"character", std::int64_t{0}}}));
        },
        -32602, "non-negative");
}

/// Verifies CMP coverage owns sparse_mode's condition and CMOVNZ maps to its source assignment.
TEST_F(BackendServiceIntegrationTest, SparseModeInstructionMappingsUseExactOperationStatementOwners) {
    ASSERT_EQ(fixture_path_, snapshot_fixture_path_)
        << "Sparse-mode source mapping requires the expanded PDB-backed analyzer fixture";
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"sparse_mode"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001260");
    std::string phase{"materialize sparse_mode files"};
    try {
        static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
        JsonValue source_tree;
        try {
            source_tree = wait_for_function_source_files(function_id);
        } catch (const std::exception& error) {
            FAIL() << "Unable to materialize sparse_mode source files: " << error.what();
            return;
        }
        const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
            return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
        });
        ASSERT_NE(source_file, source_tree.at("files").array().end());
        // The default tree request is synchronous, so source-map assertions require the selected function's published
        // file.
        ASSERT_TRUE(source_file->at("materialized").boolean()) << source_tree.at("generation").stringify();

        const auto source_path = source_file->at("absolutePath").string();
        std::ifstream generated_file(source_path, std::ios::binary);
        ASSERT_TRUE(generated_file) << "Unable to read generated sparse_mode source " << source_path;
        const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
        JsonValue source_map;
        try {
            source_map = service().handle(
                "source/map", object({{"documentPath", source_path}, {"functionId", function_id},
                                       {"includeHighPcodeSourceNodes", true}}));
        } catch (const std::exception& error) {
            FAIL() << "Unable to map sparse_mode generated source " << source_path << ": " << error.what();
            return;
        }
        ASSERT_NE(source_map.find("instructionMappings"), nullptr) << source_map.stringify();
        const auto& mappings = source_map.at("instructionMappings").array();
        ASSERT_FALSE(mappings.empty()) << source_map.stringify();
        for (const auto& mapping : mappings)
            EXPECT_EQ(mapping.at("functionId").string(), function_id);
        const auto entry_address_map = service().handle(
            "source/map",
            object({{"documentPath", source_path},
                    {"functionIds", JsonValue::Array{JsonValue{function_id}}},
                    {"functionEntryAddressesOnly", true}}));
        EXPECT_TRUE(entry_address_map.at("entries").array().empty()) << entry_address_map.stringify();
        EXPECT_TRUE(entry_address_map.at("instructionMappings").array().empty()) << entry_address_map.stringify();
        ASSERT_EQ(entry_address_map.at("functionEntryAddresses").array().size(), 1U)
            << entry_address_map.stringify();
        EXPECT_EQ(entry_address_map.at("functionEntryAddresses").array().front().at("functionId").string(),
                  function_id);
        EXPECT_FALSE(entry_address_map.at("functionEntryAddresses").array().front().at("address").string().empty());
        ASSERT_NE(source_map.find("instructionCoverageMappings"), nullptr) << source_map.stringify();
        const auto& coverage_mappings = source_map.at("instructionCoverageMappings").array();
        JsonValue high_pcode;
        phase = "read sparse_mode high P-code";
        try {
            high_pcode = service().handle("highPcode/get", object({{"functionId", function_id}}));
        } catch (const std::exception& error) {
            FAIL() << "Unable to load sparse_mode high P-code for " << function_id << ": " << error.what();
            return;
        }
        ASSERT_NE(high_pcode.find("operations"), nullptr) << high_pcode.stringify();
        ASSERT_NE(source_map.find("highPcodeSourceNodes"), nullptr) << source_map.stringify();
        const auto high_pcode_map_page = service().handle(
            "source/map", object({{"documentPath", source_path}, {"functionId", function_id},
                                  {"functionMapKind", "highPcode"}, {"functionMapLimit", std::int64_t{1}}}));
        ASSERT_NE(high_pcode_map_page.find("functionMapPage"), nullptr) << high_pcode_map_page.stringify();
        EXPECT_EQ(high_pcode_map_page.at("functionMapPage").at("mapKind").string(), "highPcode");
        if (!source_map.at("highPcodeSourceNodes").array().empty()) {
            ASSERT_EQ(high_pcode_map_page.at("highPcodeSourceNodes").array().size(), 1U)
                << high_pcode_map_page.stringify();
            EXPECT_EQ(high_pcode_map_page.at("highPcodeSourceNodes").array().front().stringify(),
                      source_map.at("highPcodeSourceNodes").array().front().stringify());
        }
        for (std::size_t index{}; index < mappings.size(); ++index)
            ASSERT_NE(mappings[index].find("addresses"), nullptr)
                << "Sparse source mapping " << index << " has no addresses array: " << mappings[index].stringify();
        for (std::size_t index{}; index < mappings.size(); ++index)
            ASSERT_NE(mappings[index].find("range"), nullptr)
                << "Sparse source mapping " << index << " has no source range: " << mappings[index].stringify();

        const auto selected_mapping_line = mappings.front().at("range").at("startLine").integer();
        const auto overlaps_selected_line = [selected_mapping_line](const JsonValue& value) {
            const auto& range = value.at("range");
            return range.at("startLine").integer() <= selected_mapping_line &&
                   range.at("endLine").integer() >= selected_mapping_line;
        };
        const auto expected_instruction_mappings = std::ranges::count_if(mappings, overlaps_selected_line);
        const auto expected_coverage_mappings =
            std::ranges::count_if(coverage_mappings, overlaps_selected_line);
        const auto expected_high_pcode_nodes = std::ranges::count_if(
            source_map.at("highPcodeSourceNodes").array(), overlaps_selected_line);
        const auto line_filtered_map = service().handle(
            "source/map",
            object({{"documentPath", source_path},
                    {"functionId", function_id},
                    {"includeHighPcodeSourceNodes", true},
                    {"mappingLines", JsonValue::Array{JsonValue{selected_mapping_line}}}}));
        EXPECT_EQ(line_filtered_map.at("instructionMappings").array().size(),
                  static_cast<std::size_t>(expected_instruction_mappings));
        EXPECT_EQ(line_filtered_map.at("instructionCoverageMappings").array().size(),
                  static_cast<std::size_t>(expected_coverage_mappings));
        EXPECT_EQ(line_filtered_map.at("highPcodeSourceNodes").array().size(),
                  static_cast<std::size_t>(expected_high_pcode_nodes));
        for (const auto& mapping : line_filtered_map.at("instructionMappings").array())
            EXPECT_TRUE(overlaps_selected_line(mapping)) << mapping.stringify();
        for (const auto& mapping : line_filtered_map.at("instructionCoverageMappings").array())
            EXPECT_TRUE(overlaps_selected_line(mapping)) << mapping.stringify();
        for (const auto& node : line_filtered_map.at("highPcodeSourceNodes").array())
            EXPECT_TRUE(overlaps_selected_line(node)) << node.stringify();

        const auto line_filtered_file_map = service().handle(
            "source/map",
            object({{"documentPath", source_path},
                    {"includeHighPcodeSourceNodes", true},
                    {"mappingLines", JsonValue::Array{JsonValue{selected_mapping_line}}}}));
        EXPECT_EQ(line_filtered_file_map.at("instructionMappings").array().size(),
                  line_filtered_map.at("instructionMappings").array().size());
        EXPECT_EQ(line_filtered_file_map.at("instructionCoverageMappings").array().size(),
                  line_filtered_map.at("instructionCoverageMappings").array().size());
        EXPECT_EQ(line_filtered_file_map.at("highPcodeSourceNodes").array().size(),
                  line_filtered_map.at("highPcodeSourceNodes").array().size());
        for (const auto& mapping : line_filtered_file_map.at("instructionMappings").array())
            EXPECT_EQ(mapping.at("functionId").string(), function_id) << mapping.stringify();
        for (const auto& mapping : line_filtered_file_map.at("instructionCoverageMappings").array())
            EXPECT_EQ(mapping.at("functionId").string(), function_id) << mapping.stringify();
        for (const auto& node : line_filtered_file_map.at("highPcodeSourceNodes").array())
            EXPECT_TRUE(overlaps_selected_line(node)) << node.stringify();

        /// Finds one zero-based source line so assertions remain stable if generated declarations above the function
        /// move.
        /// @param marker Unique source fragment whose owning line is expected.
        /// @return Zero-based line containing the marker, or nullopt when the fixture source changed unexpectedly.
        const auto line_containing = [&source](std::string_view marker) -> std::optional<std::int64_t> {
            const auto offset = source.find(marker);
            if (offset == std::string::npos)
                return std::nullopt;
            return static_cast<std::int64_t>(std::ranges::count(std::string_view{source}.substr(0U, offset), '\n'));
        };
        /// Finds the semantic mapping that contains one exact preferred-image instruction address.
        /// @param address Canonical address spelling returned by source/map for the analyzer fixture.
        /// @return The first source mapping containing that instruction address.
        const auto mapping_for_address = [&mappings](std::string_view address) {
            return std::ranges::find_if(mappings, [&](const auto& mapping) {
                return std::ranges::any_of(mapping.at("addresses").array(),
                                           [&](const auto& candidate) { return candidate.string() == address; });
            });
        };
        /// Counts instruction-map entries that claim one address so a duplicated source owner cannot pass by order.
        /// @param address Canonical address spelling returned by source/map for the analyzer fixture.
        /// @return Number of instruction mappings that include the selected address.
        const auto mapping_count_for_address = [&mappings](std::string_view address) {
            return std::ranges::count_if(mappings, [&](const auto& mapping) {
                return std::ranges::any_of(mapping.at("addresses").array(),
                                           [&](const auto& candidate) { return candidate.string() == address; });
            });
        };
        /// Finds the debugger coverage fallback that contains one native address without claiming semantic ownership.
        /// @param address Canonical address spelling returned by source/map for the analyzer fixture.
        /// @return The first coverage mapping containing that instruction address.
        const auto coverage_mapping_for_address = [&coverage_mappings](std::string_view address) {
            return std::ranges::find_if(coverage_mappings, [&](const auto& mapping) {
                return mapping.at("address").string() == address;
            });
        };
        const auto coverage_mapping_count_for_address = [&coverage_mappings](std::string_view address) {
            return std::ranges::count_if(coverage_mappings, [&](const auto& mapping) {
                return mapping.at("address").string() == address;
            });
        };

        phase = "match source lines to instruction mappings";
        const auto condition_line = line_containing("if (param_1 != 1000)");
        const auto assignment_line = line_containing("iVar1 = 0;");
        ASSERT_TRUE(condition_line.has_value()) << source;
        ASSERT_TRUE(assignment_line.has_value()) << source;
        const auto comparison_mapping = mapping_for_address("0x140001271");
        const auto comparison_coverage_mapping = coverage_mapping_for_address("0x140001271");
        const auto conditional_move_mapping = mapping_for_address("0x140001277");
        EXPECT_EQ(comparison_mapping, mappings.end())
            << "CMP is debugger coverage for the branch condition and must not claim semantic ownership\n"
            << source_map.stringify();
        ASSERT_NE(comparison_coverage_mapping, coverage_mappings.end())
            << "CMP has no debugger coverage mapping\nSource map:\n" << source_map.stringify() << "\nSource:\n" << source;
        ASSERT_NE(conditional_move_mapping, mappings.end()) << "CMOVNZ has no semantic source mapping";

        EXPECT_EQ(comparison_coverage_mapping->at("range").at("startLine").integer(), *condition_line)
            << comparison_coverage_mapping->stringify();
        EXPECT_EQ(conditional_move_mapping->at("range").at("startLine").integer(), *assignment_line)
            << conditional_move_mapping->stringify() << "\nSource:\n"
            << source << "\nHigh P-code:\n"
            << high_pcode.at("operations").stringify() << "\nMarkup nodes:\n"
            << source_map.at("highPcodeSourceNodes").stringify();
        EXPECT_EQ(mapping_count_for_address("0x140001277"), 1);
        EXPECT_EQ(coverage_mapping_count_for_address("0x140001271"), 1);

        phase = "resolve mapped instruction addresses";
        const auto resolved_comparison =
            service().handle("source/resolveAddress", object({{"address", "0x140001271"}}));
        const auto resolved_conditional_move =
            service().handle("source/resolveAddress", object({{"address", "0x140001277"}}));
        ASSERT_FALSE(resolved_comparison.is_null());
        ASSERT_FALSE(resolved_conditional_move.is_null());
        EXPECT_EQ(resolved_comparison.at("line").integer(), *condition_line);
        EXPECT_EQ(resolved_conditional_move.at("line").integer(), *assignment_line);

        // The equal-operation tie-break must still keep the first expression occurrence used by the preceding LEA case.
        phase = "verify equal-operation tie-break for add";
        const auto add_function_id = function_id_at_entry("0x140001070");
        static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", add_function_id}})));
        const auto add_tree = wait_for_function_source_files(add_function_id);
        const auto add_source_file = std::ranges::find_if(add_tree.at("files").array(), [&](const auto& candidate) {
            return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", add_function_id, "definition");
        });
        ASSERT_NE(add_source_file, add_tree.at("files").array().end());
        const auto add_source_path = add_source_file->at("absolutePath").string();
        std::ifstream add_generated_file(add_source_path, std::ios::binary);
        ASSERT_TRUE(add_generated_file) << "Unable to read generated add source " << add_source_path;
        const std::string add_source((std::istreambuf_iterator<char>(add_generated_file)),
                                     std::istreambuf_iterator<char>());
        // Parameter names are analyzer-dependent; the stable ownership distinction is assignment versus return.
        const auto add_assignment = add_source.find("engine::state =");
        const auto add_return = add_source.find("return ");
        ASSERT_NE(add_assignment, std::string::npos) << add_source;
        ASSERT_NE(add_return, std::string::npos) << add_source;
        const auto add_assignment_line = static_cast<std::int64_t>(
            std::ranges::count(std::string_view{add_source}.substr(0U, add_assignment), '\n'));
        const auto add_return_line =
            static_cast<std::int64_t>(std::ranges::count(std::string_view{add_source}.substr(0U, add_return), '\n'));
        const auto add_source_map = service().handle("source/map", object({{"documentPath", add_source_path}}));
        const auto& add_mappings = add_source_map.at("instructionMappings").array();
        const auto lea_mapping = std::ranges::find_if(add_mappings, [](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(),
                                       [](const auto& address) { return address.string() == "0x140001070"; });
        });
        ASSERT_NE(lea_mapping, add_mappings.end()) << "LEA has no source mapping";
        EXPECT_EQ(lea_mapping->at("range").at("startLine").integer(), add_assignment_line);
        EXPECT_NE(lea_mapping->at("range").at("startLine").integer(), add_return_line);
    } catch (const std::exception& error) {
        FAIL() << "Sparse-mode source mapping failed while attempting to " << phase << ": " << error.what();
    }
}

/// Verifies condition and body instructions keep distinct source owners in the expanded analyzer fixture.
TEST_F(BackendServiceIntegrationTest, SourceBreakpointMappingSeparatesConditionAndBodyCommands) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    // Main's report oracle confirms 0x140002292 is inside qsort, not a separate function entry in this fixture.
    const auto function_id = function_id_for_pdb_name("qsort");
    ASSERT_FALSE(function_id.empty()) << "The breakpoint regression function is missing from the expanded fixture";
    const auto previous_source_run_id = latest_function_source_run_id(function_id);
    // Project-open source generation is intentionally asynchronous, so queue only qsort before testing its map.
    const auto refreshed_source = service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    ASSERT_EQ(refreshed_source.at("entityId").string(), function_id);
    EXPECT_TRUE(refreshed_source.at("changedFiles").array().empty());
    EXPECT_EQ(refreshed_source.at("invalidatedFiles").array().size(), 2U);
    // A project-wide source-tree wait in an earlier test may have left an older artifact on disk. Wait for the
    // post-refresh function artifact and its separate source-file publication so the source map cannot validate a
    // stale cache entry or observe an admitted-but-unmaterialized layout.
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_source_run_id));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());
    // The targeted refresh must leave the selected source visible in the returned tree inventory.
    ASSERT_TRUE(source_file->at("materialized").boolean()) << source_tree.at("generation").stringify();

    const auto source_path = source_file->at("absolutePath").string();
    std::ifstream generated_file(source_path, std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated breakpoint regression source " << source_path;
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle(
        "source/map", object({{"documentPath", source_path}, {"functionId", function_id},
                               {"includeHighPcodeSourceNodes", true}}));
    const auto& mappings = source_map.at("instructionMappings").array();
    const auto high_pcode = service().handle("highPcode/get", object({{"functionId", function_id}}));

    /// Converts a generated-source byte offset into its zero-based line number for stable text-based assertions.
    /// @param offset Byte offset within the generated UTF-8 source.
    /// @return The zero-based source line containing the offset.
    const auto line_at = [&source](std::size_t offset) {
        return static_cast<std::int64_t>(std::ranges::count(std::string_view{source}.substr(0U, offset), '\n'));
    };
    /// Checks whether one source-map record assigns an exact machine address to a source line.
    /// @param address Preferred-image instruction address emitted by the fixture.
    /// @param line Expected zero-based source line from the generated C++ text.
    /// @return True when any semantic instruction mapping contains both the address and source line.
    const auto has_mapping = [&mappings](std::string_view address, std::int64_t line) {
        return std::ranges::any_of(mappings, [&](const auto& mapping) {
            return mapping.at("range").at("startLine").integer() == line &&
                   std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                       return candidate.string() == address;
                   });
        });
    };

    // The merged qsort source has a similar predicate in each arm; the address sequence under test belongs to the else arm.
    constexpr std::string_view condition_marker = "if (param_1 < pxVar6)";
    constexpr std::string_view body_marker = "local_438[local_448] = (uint8)param_1;";
    const auto body_offset = source.find(body_marker);
    ASSERT_NE(body_offset, std::string::npos) << source;
    // The decompiler can repeat an identical condition elsewhere; bind this test to the nearest one before its body.
    const auto condition_offset = source.rfind(condition_marker, body_offset);
    ASSERT_NE(condition_offset, std::string::npos) << source;
    const auto condition_line = line_at(condition_offset);
    const auto body_line = line_at(body_offset);
    ASSERT_NE(condition_line, body_line) << source;

    const auto mapping_diagnostics = [&] {
        auto diagnostic = "instructionMappings=" + std::to_string(mappings.size()) +
                          ", instructionCoverageMappings=" +
                          std::to_string(source_map.at("instructionCoverageMappings").array().size());
        diagnostic += "\nsourcePath=" + source_path;
        const auto source_line = [&source](std::size_t target_line) {
            std::size_t start{};
            for (std::size_t line{}; line < target_line; ++line) {
                const auto newline = source.find('\n', start);
                if (newline == std::string::npos)
                    return std::string{};
                start = newline + 1U;
            }
            const auto newline = source.find('\n', start);
            return source.substr(start, newline == std::string::npos ? std::string::npos : newline - start);
        };
        diagnostic += "\nexpected condition line " + std::to_string(condition_line) + ": " +
                      source_line(static_cast<std::size_t>(condition_line));
        diagnostic += "\nexpected body line " + std::to_string(body_line) + ": " +
                      source_line(static_cast<std::size_t>(body_line));
        for (const auto& mapping : mappings) {
            const auto mapped_line = mapping.at("range").at("startLine").integer();
            diagnostic += "\nall mapping line " + std::to_string(mapped_line) + " addresses " +
                          mapping.at("addresses").stringify();
            if (mapped_line != condition_line && mapped_line != body_line)
                continue;
            diagnostic += "\nline " + std::to_string(mapped_line) + " instruction mapping " +
                          mapping.at("addresses").stringify();
        }
        for (const auto& mapping : source_map.at("instructionCoverageMappings").array())
            diagnostic += "\nline " + std::to_string(mapping.at("range").at("startLine").integer()) +
                          " coverage address " + mapping.at("address").string();
        for (const auto address : {std::string_view{"0x140002502"}, std::string_view{"0x140002505"},
                                   std::string_view{"0x140002507"}})
            for (const auto& mapping : mappings)
                if (std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& candidate) {
                        return candidate.string() == address;
                    })) {
                    const auto line = static_cast<std::size_t>(mapping.at("range").at("startLine").integer());
                    diagnostic += "\naddress " + std::string{address} + " maps to line " +
                                  std::to_string(line) + ": " + source_line(line);
                }
        std::set<std::uint64_t> selected_markup_node_ids;
        for (const auto& operation : high_pcode.at("operations").array()) {
            const auto& address = operation.at("address").string();
            const auto& operation_id = operation.at("id").string();
            if (address != "0x140002502" && address != "0x140002505" && address != "0x140002507" &&
                operation_id != "op.810")
                continue;
            diagnostic += "\nP-code " + operation_id + " at " + address + ": " + operation.stringify();
            for (const auto& node_id : operation.at("clangNodeIds").array())
                selected_markup_node_ids.emplace(static_cast<std::uint64_t>(node_id.integer()));
        }
        const auto& source_nodes = source_map.at("highPcodeSourceNodes").array();
        diagnostic += "\nhighPcodeSourceNodes=" + std::to_string(source_nodes.size());
        if (!source_nodes.empty())
            diagnostic += " first source node: " + source_nodes.front().stringify();
        for (const auto& node : source_nodes) {
            const auto mapped_line = node.at("range").at("startLine").integer();
            if (mapped_line == 45 || mapped_line == condition_line || mapped_line == body_line)
                diagnostic += "\nsource node on relevant line: " + node.stringify();
            if (node.at("id").is_integer() && node.at("id").integer() >= 2470 &&
                node.at("id").integer() <= 2530)
                diagnostic += "\nnearby source node: " + node.stringify();
            if (node.at("id").is_integer() &&
                selected_markup_node_ids.contains(static_cast<std::uint64_t>(node.at("id").integer())))
                diagnostic += "\nP-code source node: " + node.stringify();
        }
        return diagnostic;
    };
    const auto addresses_for_line = [&](std::int64_t line) {
        std::set<std::string, std::less<>> addresses;
        for (const auto& mapping : mappings)
            if (mapping.at("range").at("startLine").integer() == line)
                for (const auto& address : mapping.at("addresses").array())
                    addresses.emplace(address.string());
        return addresses;
    };
    const auto condition_addresses = addresses_for_line(condition_line);
    const auto body_addresses = addresses_for_line(body_line);
    ASSERT_FALSE(condition_addresses.empty()) << mapping_diagnostics();
    ASSERT_FALSE(body_addresses.empty()) << mapping_diagnostics();
    EXPECT_TRUE(std::ranges::none_of(condition_addresses, [&](const auto& address) {
        return body_addresses.contains(address);
    })) << "Condition and body source lines must map to separate instructions: " << mapping_diagnostics();

    constexpr std::string_view selected_token{"param_1"};
    const auto selected_token_offset = source.find(selected_token, condition_offset);
    ASSERT_NE(selected_token_offset, std::string::npos) << source;
    const auto selected_line_start = source.rfind('\n', selected_token_offset);
    const auto selected_token_line = line_at(selected_token_offset);
    const auto selected_token_character = static_cast<std::int64_t>(
        selected_token_offset - (selected_line_start == std::string::npos ? 0U : selected_line_start + 1U));
    const auto selected_map = service().handle(
        "source/map",
        object({{"documentPath", source_path},
                {"functionId", function_id},
                {"includeHighPcodeSourceNodes", true},
                {"highPcodeSelectionRange",
                 object({{"startLine", selected_token_line},
                         {"startCharacter", selected_token_character},
                         {"endLine", selected_token_line},
                         {"endCharacter", selected_token_character +
                                               static_cast<std::int64_t>(selected_token.size())}})}}));
    const auto& selected_nodes = selected_map.at("highPcodeSourceNodes").array();
    const auto& full_nodes = source_map.at("highPcodeSourceNodes").array();
    EXPECT_FALSE(selected_nodes.empty()) << "The selected variable token lost its High P-Code source mapping";
    EXPECT_LE(selected_nodes.size(), full_nodes.size());
    EXPECT_LE(selected_nodes.size(), 256U);
    EXPECT_TRUE(selected_map.at("instructionMappings").array().empty());
    EXPECT_TRUE(selected_map.at("instructionCoverageMappings").array().empty());
    for (const auto& node : selected_nodes) {
        const auto& range = node.at("range");
        EXPECT_LE(range.at("startLine").integer(), selected_token_line);
        EXPECT_GE(range.at("endLine").integer(), selected_token_line);
        if (range.at("startLine").integer() == selected_token_line)
            EXPECT_LE(range.at("startCharacter").integer(), selected_token_character);
        if (range.at("endLine").integer() == selected_token_line)
            EXPECT_GE(range.at("endCharacter").integer(),
                      selected_token_character + static_cast<std::int64_t>(selected_token.size()));
    }
    for (const auto& entry : selected_map.at("entries").array()) {
        const auto& range = entry.at("range");
        EXPECT_LE(range.at("startLine").integer(), selected_token_line);
        EXPECT_GE(range.at("endLine").integer(), selected_token_line);
        if (range.at("startLine").integer() == selected_token_line)
            EXPECT_LE(range.at("startCharacter").integer(), selected_token_character);
        if (range.at("endLine").integer() == selected_token_line)
            EXPECT_GE(range.at("endCharacter").integer(),
                      selected_token_character + static_cast<std::int64_t>(selected_token.size()));
    }

    const auto resolved_compare = service().handle(
        "source/resolveAddress", object({{"address", *condition_addresses.begin()}}));
    const auto resolved_body_command = service().handle(
        "source/resolveAddress", object({{"address", *body_addresses.begin()}}));
    ASSERT_FALSE(resolved_compare.is_null());
    ASSERT_FALSE(resolved_body_command.is_null());
    EXPECT_EQ(resolved_compare.at("line").integer(), condition_line);
    EXPECT_EQ(resolved_body_command.at("line").integer(), body_line);
}
} // namespace
} // namespace recode::runtime::rpc::tests
