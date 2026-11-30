// Module purpose: Covers analyzer catalog execution and PDB-backed function/global symbol resolution.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.analysis_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.analysis;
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
/// Adds request context when an integration RPC throws before its assertion can describe the failing operation.
[[nodiscard]] JsonValue pdb_test_handle(BackendService& service, std::string_view method, const JsonValue& params) {
    try {
        return service.handle(method, params);
    } catch (const std::exception& error) {
        throw std::runtime_error(std::format("PDB integration RPC '{}' failed for {}: {}", method, params.stringify(),
                                             error.what()));
    }
}

/// Verifies the real analyzer catalog, selection validation, lifecycle events, and projected revision.
TEST_F(BackendServiceIntegrationTest, NativeAnalysisCatalogAndExecution) {
    const auto catalog = service().handle("analysis/catalog", object({}));
    ASSERT_EQ(catalog.array().size(), 30U);
    EXPECT_TRUE(std::ranges::none_of(catalog.array(), [](const auto& analyzer) {
        return analyzer.at("id").string() == "pe-load" || analyzer.at("id").string() == "native-analysis";
    }));
    const auto ascii_strings = std::ranges::find_if(
        catalog.array(), [](const auto& analyzer) { return analyzer.at("id").string() == "ascii-strings"; });
    ASSERT_NE(ascii_strings, catalog.array().end());
    EXPECT_TRUE(std::ranges::any_of(ascii_strings->at("settings").array(), [](const auto& setting) {
        return setting.at("id").string() == "minimumLength" && setting.at("kind").string() == "number";
    }));
    const auto pdb_universal = std::ranges::find_if(
        catalog.array(), [](const auto& analyzer) { return analyzer.at("id").string() == "pdb-universal"; });
    ASSERT_NE(pdb_universal, catalog.array().end());
    EXPECT_TRUE(std::ranges::any_of(pdb_universal->at("settings").array(), [](const auto& setting) {
        return setting.at("id").string() == "functionRvas" && setting.at("kind").string() == "text";
    }));

    const auto selected_undefined_options = AnalysisRpcService::validate_and_select_options(
        object({{"analyzerIds", JsonValue{strings({"undefined-function-coverage"})}}}));
    EXPECT_TRUE(selected_undefined_options.undefined_function_coverage);
    EXPECT_TRUE(selected_undefined_options.undefined_function_require_entry_reference);
    const auto undefined_analyzer = std::ranges::find_if(catalog.array(), [](const auto& analyzer) {
        return analyzer.at("id").string() == "undefined-function-coverage";
    });
    ASSERT_NE(undefined_analyzer, catalog.array().end());
    ASSERT_EQ(undefined_analyzer->at("settings").array().size(), 1U);
    EXPECT_EQ(undefined_analyzer->at("settings").array().front().at("id").string(), "requireEntryReference");
    EXPECT_EQ(undefined_analyzer->at("settings").array().front().at("kind").string(), "checkbox");
    EXPECT_TRUE(undefined_analyzer->at("settings").array().front().at("defaultValue").boolean());
    const auto relaxed_undefined_options = AnalysisRpcService::validate_and_select_options(
        object({{"analyzerIds", JsonValue{strings({"undefined-function-coverage"})}},
                {"settings", object({{"undefined-function-coverage", object({{"requireEntryReference", false}})}})}}));
    EXPECT_FALSE(relaxed_undefined_options.undefined_function_require_entry_reference);
    EXPECT_FALSE(selected_undefined_options.function_start_pre_search)
        << "A selected analyzer profile must not inherit the default-on Function Start Pre Search stage";
    EXPECT_FALSE(selected_undefined_options.pdb_universal)
        << "A selected analyzer profile must not inherit PDB Universal's default-on full-analysis setting";

    expect_rpc_error([&] { return service().handle("analysis/start", object({})); }, -32602, "at least one");
    expect_rpc_error(
        [&] { return service().handle("analysis/start", object({{"analyzerIds", JsonValue{strings({"unknown"})}}})); },
        -32602, "Unsupported analyzer ID");
    expect_rpc_error(
        [&] {
            return service().handle("analysis/start",
                                    object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                                            {"settings", object({{"ascii-strings", object({{"missing", true}})}})}}));
        },
        -32602, "Unsupported setting");
    expect_rpc_error(
        [&] {
            return service().handle(
                "analysis/start",
                object({{"analyzerIds", JsonValue{strings({"pdb-msdia", "pdb-universal"})}},
                        {"settings", object({{"pdb-msdia", object({{"pdbPath", "msdia.pdb"}})},
                                             {"pdb-universal", object({{"pdbPath", "universal.pdb"}})}})}}));
        },
        -32602, "same PDB path");
    expect_rpc_error(
        [&] {
            return service().handle(
                "analysis/start",
                object({{"analyzerIds", JsonValue{strings({"pdb-universal"})}},
                        {"settings", object({{"pdb-universal", object({{"functionRvas", "0x1000;invalid"}})}})}}));
        },
        -32602, "valid PE-relative integers");
    // Project-load deltas may still be draining after fixture setup, so wait for that single-run slot before testing
    // the explicit analyzer profile instead of letting background scheduling make this integration check flaky.
    const auto string_fact_count = [&] {
        const auto page = service().handle(
            "search/global", object({{"query", ""}, {"filter", "strings"}, {"requestId", "analysis-repeat"}}));
        return page.at("totalCount").integer();
    };
    const auto selected_analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                {"settings", object({{"ascii-strings", object({{"minimumLength", std::int64_t{8}}})}})}}));
    EXPECT_TRUE(selected_analysis.at("status").string() == "queued" ||
                selected_analysis.at("status").string() == "running");
    ASSERT_GT(selected_analysis.at("taskId").integer(), 0);
    const auto completed_tasks = service().handle(
        "taskQueue/list", object({{"queue", "analysis"}, {"afterTaskId", selected_analysis.at("taskId").integer() + 1},
                                  {"limit", std::int64_t{1}}, {"taskKind", "analysis_run"}}));
    ASSERT_EQ(completed_tasks.at("tasks").array().size(), 1U);
    EXPECT_EQ(completed_tasks.at("tasks").array().front().at("status").string(), "completed");
    const auto string_facts_after_first_run = string_fact_count();

    // A second run uses the same queue path and preserves the project while receiving its own task identity.
    const auto repeated_analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                {"settings", object({{"ascii-strings", object({{"minimumLength", std::int64_t{8}}})}})}}));
    EXPECT_TRUE(repeated_analysis.at("status").string() == "queued" ||
                repeated_analysis.at("status").string() == "running");
    EXPECT_NE(repeated_analysis.at("taskId").integer(), selected_analysis.at("taskId").integer());
    EXPECT_EQ(service().handle("project/status", object({})).at("analysisStatus").string(), "ready");
    EXPECT_EQ(string_fact_count(), string_facts_after_first_run)
        << "Repeating the same selected analyzer must not create duplicate string facts";

    // Do not let this intentionally partial analyzer profile contaminate the shared full-analysis fixture.
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
}

/// Verifies a PDB-enabled project imports namespaced aggregate fields and uses them in decompiled function reports.
TEST_F(BackendServiceIntegrationTest, PdbUniversalResolvesFixtureFunctionAndGlobalNames) {
    std::string failure_phase{"project creation"};
    try {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-pdb-name-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService pdb_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto created =
        pdb_test_handle(pdb_service, "project/create", object({{"project", object({{"id", "rpc-pdb-name-project"},
                                                                         {"name", "RPC PDB name integration"},
                                                                         {"rootPath", project_root.string()},
                                                                         {"binaryPath", fixture_path_.string()},
                                                                         {"architecture", "x86-64"},
                                                                         {"compiler", "windows-msvc"},
                                                                         {"fixtureProfile", "test-analyzers-integration"},
                                                                         {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    // The ready-on-open path runs native analysis without a configured PDB input, so explicitly run the profile that
    // imports the adjacent sidecar before asserting on PDB-only symbols.
    const auto catalog = pdb_test_handle(pdb_service, "analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        // This fixture is covered by the portable PDB reader; registered DIA COM is intentionally optional.
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    }
    ASSERT_FALSE(analyzer_ids.empty());
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    // Project creation can enqueue native analysis before the explicit PDB profile starts.
    const auto analysis = start_analysis_when_idle(
        pdb_service,
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    EXPECT_TRUE(analysis.at("status").string() == "queued" || analysis.at("status").string() == "running")
        << analysis.stringify();

    failure_phase = "enumerating imported PDB types";
    JsonValue type_summaries{JsonValue::Array{}};
    for (std::size_t offset{};;) {
        const auto page = pdb_test_handle(pdb_service,
            "types/get", object({{"offset", static_cast<std::int64_t>(offset)}, {"limit", std::int64_t{64}}}));
        ASSERT_LE(page.array().size(), 64U);
        for (const auto& type : page.array())
            type_summaries.array().push_back(type);
        if (page.array().size() < 64U)
            break;
        offset += page.array().size();
    }
    // Every source-compatible global PDB declaration must own a real header instead of a search fallback path.
    const auto is_cpp_identifier = [](std::string_view name) {
        if (name.empty())
            return false;
        const auto is_initial = [](unsigned char character) {
            return std::isalpha(character) != 0 || character == '_';
        };
        if (!is_initial(static_cast<unsigned char>(name.front())))
            return false;
        return std::ranges::all_of(name.substr(1U), [](unsigned char character) {
            return std::isalnum(character) != 0 || character == '_';
        });
    };
    const auto is_complete_declaration = [](const JsonValue& type) {
        const auto kind = type.at("kind").string();
        return (kind == "struct" && (type.at("size").integer() > 1 || type.at("fieldCount").integer() > 0)) ||
               (kind == "enum" && type.at("enumValueCount").integer() > 0) ||
               (kind == "typedef" && type.find("targetTypeId") != nullptr);
    };
    std::vector<std::string> unbound_global_pdb_types;
    std::vector<std::string> unbound_global_pdb_type_details;
    for (const auto& type : type_summaries.array()) {
        if (type.at("id").string().starts_with("type.pdb.named.") &&
            type.at("namespaceName").string().empty() && is_complete_declaration(type) &&
            is_cpp_identifier(type.at("name").string()) &&
            (type.find("sourceFile") == nullptr || type.at("sourceFile").is_null()))
            unbound_global_pdb_types.push_back(type.at("name").string()),
                unbound_global_pdb_type_details.push_back(type.stringify());
    }
    std::ranges::sort(unbound_global_pdb_types);
    std::string unbound_global_pdb_type_names;
    for (const auto& name : unbound_global_pdb_types)
        unbound_global_pdb_type_names += (unbound_global_pdb_type_names.empty() ? "" : ", ") + name;
    ASSERT_TRUE(unbound_global_pdb_types.empty())
        << "Global named PDB declarations without generated source files: " << unbound_global_pdb_type_names
        << "\nDescriptors: " << std::ranges::fold_left(unbound_global_pdb_type_details, std::string{},
                                                        [](std::string result, const std::string& detail) {
                                                            return result + "\n" + detail;
                                                        });

    const auto ped_type = std::ranges::find_if(type_summaries.array(), [](const JsonValue& type) {
        return type.at("name").string() == "Ped_" && type.at("namespaceName").string() == "engine";
    });
    failure_phase = "checking the engine::Ped_ source owner";
    ASSERT_NE(ped_type, type_summaries.array().end()) << type_summaries.stringify();
    ASSERT_NE(ped_type->find("sourceFile"), nullptr) << ped_type->stringify();
    ASSERT_TRUE(ped_type->at("sourceFile").is_object()) << ped_type->stringify();
    EXPECT_TRUE(ped_type->at("sourceFile").at("fileId").string().starts_with("generated-source:"))
        << ped_type->stringify();
    const auto ped_file = pdb_test_handle(pdb_service,
        "source/file/get", object({{"fileId", ped_type->at("sourceFile").at("fileId")}}));
    EXPECT_EQ(ped_file.at("relativePath").string(), "types/pdb/engine/engine.h")
        << ped_file.stringify();
    const auto missing_imported_path = pdb_test_handle(pdb_service,
        "source/file/search", object({{"pathPrefix", "types/pdb_imported.h"}, {"kind", "header"}}));
    EXPECT_TRUE(missing_imported_path.at("files").array().empty()) << missing_imported_path.stringify();
    const auto type_source_map =
        pdb_test_handle(pdb_service, "source/map", object({{"documentPath", ped_file.at("absolutePath").string()}}));
    EXPECT_TRUE(std::ranges::any_of(type_source_map.at("entries").array(), [&](const JsonValue& entry) {
        return entry.at("entityId").string() == ped_type->at("id").string();
    })) << type_source_map.stringify();
    const auto ped_detail = pdb_test_handle(pdb_service, "type/get", object({{"typeId", ped_type->at("id")}}));
    const auto health_field = std::ranges::find_if(ped_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "health";
    });
    ASSERT_NE(health_field, ped_detail.at("fields").array().end()) << ped_detail.stringify();
    EXPECT_EQ(health_field->at("offset").integer(), 24);

    // PDB prefix inference places repeated CRT names under the crt namespace while keeping the layout navigable.
    const auto crt_type = std::ranges::find_if(type_summaries.array(), [](const JsonValue& type) {
        return type.at("name").string() == "cached_ptd_host_" &&
               type.at("namespaceName").string() == "crt";
    });
    failure_phase = "checking the global CRT host type source owner";
    ASSERT_NE(crt_type, type_summaries.array().end()) << type_summaries.stringify();
    ASSERT_NE(crt_type->find("sourceFile"), nullptr) << crt_type->stringify();
    ASSERT_TRUE(crt_type->at("sourceFile").is_object()) << crt_type->stringify();
    const auto crt_source_layout = pdb_test_handle(pdb_service,
        "source/file/get", object({{"fileId", crt_type->at("sourceFile").at("fileId")}}));
    EXPECT_EQ(crt_source_layout.at("relativePath").string(), "types/pdb/crt/crt.h")
        << crt_source_layout.stringify();
    const auto crt_detail = pdb_test_handle(pdb_service, "type/get", object({{"typeId", crt_type->at("id")}}));
    ASSERT_EQ(crt_detail.at("fields").array().size(), 7U) << crt_detail.stringify();
    const auto current_errno = std::ranges::find_if(crt_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_current_errno";
    });
    ASSERT_NE(current_errno, crt_detail.at("fields").array().end()) << crt_detail.stringify();
    EXPECT_EQ(current_errno->at("offset").integer(), 44);
    const auto current_doserrno = std::ranges::find_if(crt_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_current_doserrno";
    });
    ASSERT_NE(current_doserrno, crt_detail.at("fields").array().end()) << crt_detail.stringify();
    EXPECT_EQ(current_doserrno->at("offset").integer(), 52);

    // These global CRT/exception records previously appeared in search without owning generated definition files.
    const auto find_global_pdb_type = [&](std::string_view name) {
        return std::ranges::find_if(type_summaries.array(), [&](const JsonValue& type) {
            return type.at("id").string().starts_with("type.pdb.named.") && type.at("name").string() == name &&
                   type.at("namespaceName").string().empty();
        });
    };
    const auto iobuf_type = find_global_pdb_type("_iobuf");
    failure_phase = "checking the global _iobuf source owner";
    ASSERT_NE(iobuf_type, type_summaries.array().end()) << type_summaries.stringify();
    ASSERT_NE(iobuf_type->find("sourceFile"), nullptr) << iobuf_type->stringify();
    ASSERT_TRUE(iobuf_type->at("sourceFile").is_object()) << iobuf_type->stringify();
    const auto iobuf_file = pdb_test_handle(pdb_service,
        "source/file/get", object({{"fileId", iobuf_type->at("sourceFile").at("fileId")}}));
    EXPECT_EQ(iobuf_file.at("relativePath").string(), "types/pdb/_global/_global.h") << iobuf_file.stringify();
    const auto iobuf_detail = pdb_test_handle(pdb_service, "type/get", object({{"typeId", iobuf_type->at("id")}}));
    EXPECT_TRUE(std::ranges::any_of(iobuf_detail.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_Placeholder";
    })) << iobuf_detail.stringify();

    const auto exception_list_type = find_global_pdb_type("_s_ESTypeList");
    failure_phase = "checking the global exception-list source owner";
    ASSERT_NE(exception_list_type, type_summaries.array().end()) << type_summaries.stringify();
    ASSERT_NE(exception_list_type->find("sourceFile"), nullptr) << exception_list_type->stringify();
    ASSERT_TRUE(exception_list_type->at("sourceFile").is_object()) << exception_list_type->stringify();
    const auto exception_list_file = pdb_test_handle(pdb_service,
        "source/file/get", object({{"fileId", exception_list_type->at("sourceFile").at("fileId")}}));
    EXPECT_EQ(exception_list_file.at("relativePath").string(), "types/pdb/_global/_global.h")
        << exception_list_file.stringify();
    const auto exception_list_detail =
        pdb_test_handle(pdb_service, "type/get", object({{"typeId", exception_list_type->at("id")}}));
    for (const auto expected_field : {"nCount", "dispTypeArray"}) {
        EXPECT_TRUE(std::ranges::any_of(exception_list_detail.at("fields").array(), [&](const JsonValue& field) {
            return field.at("name").string() == expected_field;
        })) << exception_list_detail.stringify();
    }

    // Nested CodeView template aggregates keep their inner names so the recovered field accesses remain meaningful.
    failure_phase = "fetching nested errno type details";
    const auto errno_cache = pdb_test_handle(pdb_service, "type/get", object({{"typeId", current_errno->at("typeId")}}));
    failure_phase = "checking nested errno type fields";
    const auto errno_value = std::ranges::find_if(errno_cache.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_value";
    });
    const auto errno_valid = std::ranges::find_if(errno_cache.at("fields").array(), [](const JsonValue& field) {
        return field.at("name").string() == "_valid";
    });
    ASSERT_NE(errno_value, errno_cache.at("fields").array().end()) << errno_cache.stringify();
    ASSERT_NE(errno_valid, errno_cache.at("fields").array().end()) << errno_cache.stringify();

    failure_phase = "loading PDB workspace functions";
    const auto fclose_workspace = pdb_test_handle(pdb_service, "workspace/load", object({}));
    const auto fclose_function = std::ranges::find_if(
        fclose_workspace.at("functions").array(), [](const JsonValue& function) {
            return function.at("name").string() == "_fclose_internal_";
        });
    ASSERT_NE(fclose_function, fclose_workspace.at("functions").array().end()) << fclose_workspace.stringify();
    // Prime the selected artifact so the later source-tree pass renders its declaration from the PDB-backed signature.
    failure_phase = "decompiling the PDB-backed fclose function";
    const auto fclose_decompiled = decompiler_get_when_ready(pdb_service, fclose_function->at("id").string());
    EXPECT_NE(fclose_decompiled.at("source").string().find("_current_errno"), std::string::npos)
        << fclose_decompiled.at("source").string();

    failure_phase = "generating the PDB-backed fclose report";
    const auto fclose_reports = pdb_test_handle(pdb_service,
        "function/reports/generate", object({{"functionIds", JsonValue::Array{fclose_function->at("id")}}}));
    ASSERT_EQ(fclose_reports.at("generatedFunctionCount").integer(), 1) << fclose_reports.stringify();
    const auto& fclose_markdown = fclose_reports.at("reports").array().front().at("markdown").string();
    EXPECT_NE(fclose_markdown.find("param_2->_current_errno"), std::string::npos) << fclose_markdown;
    EXPECT_NE(fclose_markdown.find("._valid"), std::string::npos) << fclose_markdown;
    EXPECT_NE(fclose_markdown.find("._value"), std::string::npos) << fclose_markdown;

    failure_phase = "searching for the typed damage function";
    const auto damage_results = pdb_test_handle(pdb_service,
        "search/global", object({{"query", "snapshot::damage"}, {"filter", "functions"},
                                 {"requestId", "pdb-snapshot-damage-type"}}));
    const auto damage_function = std::ranges::find_if(damage_results.at("results").array(), [](const JsonValue& row) {
        return row.at("name").string() == "snapshot::damage";
    });
    failure_phase = "resolving the typed damage function search result";
    ASSERT_NE(damage_function, damage_results.at("results").array().end()) << damage_results.stringify();
    failure_phase = "decompiling the typed damage function";
    static_cast<void>(decompiler_get_when_ready(pdb_service, damage_function->at("id").string()));
    failure_phase = "generating the typed damage function report";
    const auto damage_reports = pdb_test_handle(pdb_service,
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{damage_function->at("id")}}}));
    ASSERT_EQ(damage_reports.at("generatedFunctionCount").integer(), 1) << damage_reports.stringify();
    const auto& damage_markdown = damage_reports.at("reports").array().front().at("markdown").string();
    EXPECT_NE(damage_markdown.find("engine::Ped_* param_1"), std::string::npos) << damage_markdown;
    EXPECT_NE(damage_markdown.find("param_1->health"), std::string::npos) << damage_markdown;
    failure_phase = "resolving the exception-spec function";
    const auto exception_spec_function = std::ranges::find_if(
        fclose_workspace.at("functions").array(), [](const JsonValue& function) {
            return function.at("name").string() == "IsInExceptionSpec";
        });
    ASSERT_NE(exception_spec_function, fclose_workspace.at("functions").array().end())
        << fclose_workspace.stringify();
    // Decompilation leaves the generated files to the shared source-refresh coordinator, so explicitly request and
    // wait for this function's owning files before checking the materialized header below.
    failure_phase = "refreshing exception-spec source files";
    static_cast<void>(pdb_test_handle(pdb_service, "source/refreshEntity", object({{"entityId", exception_spec_function->at("id")}})));
    static_cast<void>(wait_for_function_source_files(pdb_service, exception_spec_function->at("id").string()));
    failure_phase = "decompiling the exception-spec function";
    const auto exception_spec_decompiled =
        decompiler_get_when_ready(pdb_service, exception_spec_function->at("id").string());
    EXPECT_NE(exception_spec_decompiled.at("source").string().find("_s_ESTypeList"), std::string::npos)
        << exception_spec_decompiled.at("source").string();

    const auto fclose_id = fclose_function->at("id").string();
    static_cast<void>(pdb_test_handle(pdb_service, "source/refreshEntity", object({{"entityId", fclose_id}})));
    const auto fclose_source_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
    JsonValue pdb_source_tree;
    bool fclose_source_ready{};
    while (std::chrono::steady_clock::now() < fclose_source_deadline) {
        const auto coordinators = pdb_test_handle(pdb_service,
            "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"},
                                      {"limit", std::int64_t{100}}}));
        const JsonValue* latest_coordinator = nullptr;
        for (const auto& task : coordinators.at("tasks").array())
            if (task.at("taskName").string() == "Refresh changed source dependencies" &&
                (latest_coordinator == nullptr ||
                 task.at("taskId").integer() > latest_coordinator->at("taskId").integer()))
                latest_coordinator = &task;
        if (latest_coordinator != nullptr && latest_coordinator->at("status").string() == "completed") {
            pdb_source_tree = pdb_test_handle(pdb_service, "source/tree", object({}));
            const auto header = std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const auto& file) {
                return file.at("kind").string() == "header" && source_file_has_member(file, "function", fclose_id, "declaration");
            });
            if (header != pdb_source_tree.at("files").array().end() && header->at("materialized").boolean()) {
                fclose_source_ready = true;
                break;
            }
        }
        if (latest_coordinator != nullptr &&
            (latest_coordinator->at("status").string() == "failed" ||
             latest_coordinator->at("status").string() == "cancelled" ||
             latest_coordinator->at("status").string() == "superseded"))
            FAIL() << "PDB function source coordinator failed: " << latest_coordinator->stringify();
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    ASSERT_TRUE(fclose_source_ready) << "PDB function source regeneration did not complete: "
                                     << pdb_source_tree.stringify();

    // Imported PDB fields need stable source-map IDs so F2 and Change Type target the real declaration from body uses.
    std::set<std::string> sourceable_global_pdb_file_ids;
    for (const auto& type : type_summaries.array()) {
        const auto* source_file = type.find("sourceFile");
        if (type.at("id").string().starts_with("type.pdb.named.") &&
            type.at("namespaceName").string().empty() && is_complete_declaration(type) &&
            is_cpp_identifier(type.at("name").string()) && source_file != nullptr && source_file->is_object())
            sourceable_global_pdb_file_ids.insert(source_file->at("fileId").string());
    }
    for (const auto& file_id : sourceable_global_pdb_file_ids) {
        const auto binding = pdb_test_handle(pdb_service, "source/file/get", object({{"fileId", file_id}}));
        EXPECT_TRUE(std::ranges::any_of(binding.at("members").array(), [](const JsonValue& member) {
            return member.at("entityKind").string() == "type";
        })) << "Missing PDB type membership: " << binding.stringify();
        const auto generated_header = std::ranges::find_if(
            pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
                return file.at("kind").string() == "header" && file.at("fileId").string() == file_id;
            });
        ASSERT_NE(generated_header, pdb_source_tree.at("files").array().end())
            << "Missing generated PDB header for " << file_id;
        EXPECT_TRUE(generated_header->at("materialized").boolean()) << generated_header->stringify();
        EXPECT_TRUE(std::filesystem::is_regular_file(generated_header->at("absolutePath").string()))
            << generated_header->stringify();
    }

    const auto fclose_header = std::ranges::find_if(
        pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "header" && source_file_has_member(file, "function", fclose_function->at("id").string(), "declaration");
        });
    ASSERT_NE(fclose_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream fclose_header_file(fclose_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(fclose_header_file) << fclose_header->stringify();
    const std::string fclose_header_source((std::istreambuf_iterator<char>(fclose_header_file)),
                                           std::istreambuf_iterator<char>());
    fclose_header_file.close();
    EXPECT_NE(fclose_header_source.find("#include \"types/pdb/_global/_global.h\""), std::string::npos)
        << fclose_header_source;

    // Read each generated PDB header to ensure the shared file record points at a materialized definition for F12.
    const auto iobuf_header = std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
        return file.at("kind").string() == "header" &&
               file.at("fileId").string() == iobuf_type->at("sourceFile").at("fileId").string();
    });
    ASSERT_NE(iobuf_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream iobuf_header_file(iobuf_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(iobuf_header_file) << iobuf_header->stringify();
    const std::string iobuf_header_source((std::istreambuf_iterator<char>(iobuf_header_file)),
                                          std::istreambuf_iterator<char>());
    iobuf_header_file.close();
    EXPECT_NE(iobuf_header_source.find("struct alignas(8) _iobuf"), std::string::npos) << iobuf_header_source;
    EXPECT_NE(iobuf_header_source.find("_Placeholder"), std::string::npos) << iobuf_header_source;

    const auto crt_header = std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
        return file.at("kind").string() == "header" &&
               file.at("fileId").string() == crt_type->at("sourceFile").at("fileId").string();
    });
    ASSERT_NE(crt_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream crt_header_file(crt_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(crt_header_file) << crt_header->stringify();
    const std::string crt_header_source((std::istreambuf_iterator<char>(crt_header_file)),
                                        std::istreambuf_iterator<char>());
    crt_header_file.close();
    EXPECT_NE(crt_header_source.find("_current_errno"), std::string::npos) << crt_header_source;
    EXPECT_NE(crt_header_source.find("_current_doserrno"), std::string::npos) << crt_header_source;

    const auto exception_list_header =
        std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "header" &&
                   file.at("fileId").string() == exception_list_type->at("sourceFile").at("fileId").string();
        });
    ASSERT_NE(exception_list_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream exception_list_header_file(exception_list_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(exception_list_header_file) << exception_list_header->stringify();
    const std::string exception_list_header_source((std::istreambuf_iterator<char>(exception_list_header_file)),
                                                   std::istreambuf_iterator<char>());
    exception_list_header_file.close();
    EXPECT_NE(exception_list_header_source.find("struct alignas(4) _s_ESTypeList"), std::string::npos)
        << exception_list_header_source;
    EXPECT_NE(exception_list_header_source.find("nCount"), std::string::npos) << exception_list_header_source;
    EXPECT_NE(exception_list_header_source.find("dispTypeArray"), std::string::npos) << exception_list_header_source;

    const auto exception_spec_header =
        std::ranges::find_if(pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "header" && source_file_has_member(file, "function", exception_spec_function->at("id").string(), "declaration");
        });
    ASSERT_NE(exception_spec_header, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    std::ifstream exception_spec_header_file(exception_spec_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(exception_spec_header_file) << exception_spec_header->stringify();
    const std::string exception_spec_header_source((std::istreambuf_iterator<char>(exception_spec_header_file)),
                                                   std::istreambuf_iterator<char>());
    exception_spec_header_file.close();
    EXPECT_NE(exception_spec_header_source.find("#include \"types/pdb/_global/_global.h\""), std::string::npos)
        << exception_spec_header_source;

    // Search navigation must use the owned generated paths, never the legacy synthetic `types/<name>.h` fallback.
    const auto iobuf_search = pdb_test_handle(pdb_service,
        "search/global", object({{"query", "_iobuf"}, {"filter", "types"}, {"requestId", "pdb-type-iobuf"}}));
    const auto iobuf_search_result = std::ranges::find_if(
        iobuf_search.at("results").array(), [](const JsonValue& result) {
            return result.at("kind").string() == "types" && result.at("name").string() == "_iobuf";
        });
    ASSERT_NE(iobuf_search_result, iobuf_search.at("results").array().end()) << iobuf_search.stringify();
    EXPECT_EQ(iobuf_search_result->at("navigation").at("file").string(), iobuf_file.at("absolutePath").string());

    const auto exception_list_search = pdb_test_handle(pdb_service,
        "search/global", object({{"query", "_s_ESTypeList"}, {"filter", "types"},
                                 {"requestId", "pdb-type-exception-list"}}));
    const auto exception_list_search_result = std::ranges::find_if(
        exception_list_search.at("results").array(), [](const JsonValue& result) {
            return result.at("kind").string() == "types" && result.at("name").string() == "_s_ESTypeList";
        });
    ASSERT_NE(exception_list_search_result, exception_list_search.at("results").array().end())
        << exception_list_search.stringify();
    EXPECT_EQ(exception_list_search_result->at("navigation").at("file").string(),
              exception_list_file.at("absolutePath").string());

    const auto damage_source = std::ranges::find_if(
        pdb_source_tree.at("files").array(), [&](const JsonValue& file) {
            return file.at("kind").string() == "implementation" && source_file_has_member(file, "function", damage_function->at("id").string(), "definition");
        });
    ASSERT_NE(damage_source, pdb_source_tree.at("files").array().end()) << pdb_source_tree.stringify();
    const auto damage_source_map = source_map_when_ready(
        pdb_service, object({{"documentPath", damage_source->at("absolutePath")}}),
        damage_function->at("id").string());
    const auto health_use = std::ranges::find_if(
        damage_source_map.at("entries").array(), [](const JsonValue& entry) {
            return entry.at("entityType").string() == "field" && entry.at("name").string() == "health";
        });
    ASSERT_NE(health_use, damage_source_map.at("entries").array().end()) << damage_source_map.stringify();
    EXPECT_EQ(health_use->at("entityId").string(), health_field->at("id").string());
    const auto resolved_health_use = pdb_test_handle(pdb_service,
        "source/resolveSymbol",
        object({{"documentPath", damage_source->at("absolutePath")},
                {"line", health_use->at("range").at("startLine")},
                {"character", health_use->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_health_use.is_null()) << damage_source_map.stringify();
    EXPECT_EQ(resolved_health_use.at("entityType").string(), "field");
    EXPECT_EQ(resolved_health_use.at("fieldId").string(), health_field->at("id").string());

    const auto status = pdb_test_handle(pdb_service, "project/status", object({}));
    ASSERT_EQ(status.at("analysisStatus").string(), "ready") << status.stringify();
    ASSERT_TRUE(status.at("project").at("analysisComplete").boolean()) << status.stringify();
    const auto image = pdb_test_handle(pdb_service, "workspace/load", object({})).at("image");
    const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);

    // These first names map to the generated labels from the user report; the additional PDB-only records ensure the
    // complete profile actually loads the sidecar rather than passing solely because of PE export metadata.
    const auto function_results = pdb_test_handle(pdb_service,
        "search/global",
        object({{"query", "update_entity"}, {"filter", "functions"}, {"requestId", "pdb-function-name-address"}}));
    // Require the exact source name so a generated FUN_ label cannot satisfy this address lookup.
    const auto function = std::ranges::find_if(function_results.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "update_entity";
    });
    ASSERT_NE(function, function_results.at("results").array().end()) << function_results.stringify();
    EXPECT_EQ(function->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().function_address("update_entity", preferred_base)))
        << function->stringify();

    const auto global_results = pdb_test_handle(pdb_service,
        "search/global",
        object({{"query", "engine::state"}, {"filter", "all"}, {"requestId", "pdb-global-name-address"}}));
    // Require the exact source name so a generated DAT_ label cannot satisfy this address lookup.
    const auto global = std::ranges::find_if(global_results.at("results").array(), [](const auto& result) {
        return result.at("name").string() == "engine::state" && result.at("kind").string() == "globals";
    });
    ASSERT_NE(global, global_results.at("results").array().end()) << global_results.stringify();
    EXPECT_EQ(global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().global_address("engine_state", preferred_base)))
        << global->stringify();
    EXPECT_EQ(std::ranges::count_if(global_results.at("results").array(), [](const auto& result) {
                  return result.at("name").string() == "engine::state" && result.at("kind").string() == "globals";
              }),
              1U) << global_results.stringify();
    EXPECT_TRUE(global->at("id").string().starts_with("pdb-")) << global->stringify();
    const auto typed_global = pdb_test_handle(pdb_service, "global/get", object({{"globalId", global->at("id")}}));
    ASSERT_FALSE(typed_global.at("typeId").string().empty()) << typed_global.stringify();
    const auto global_type = pdb_test_handle(pdb_service, "type/get", object({{"typeId", typed_global.at("typeId")}}));
    EXPECT_EQ(global_type.at("id").string(), "type.uint4") << global_type.stringify();
    EXPECT_EQ(global_type.at("name").string(), "uint4") << global_type.stringify();
    EXPECT_EQ(global_type.at("size").integer(), 4) << global_type.stringify();
    EXPECT_EQ(global_type.at("kind").string(), "primitive") << global_type.stringify();
    EXPECT_FALSE(global_type.at("signed").boolean()) << global_type.stringify();

    const auto filtered_global_results = pdb_test_handle(pdb_service,
        "search/global",
        object({{"query", "engine::state"}, {"filter", "globals"}, {"requestId", "pdb-global-filter"}}));
    const auto filtered_global =
        std::ranges::find_if(filtered_global_results.at("results").array(), [](const auto& result) {
            return result.at("name").string() == "engine::state" && result.at("kind").string() == "globals";
        });
    ASSERT_NE(filtered_global, filtered_global_results.at("results").array().end())
        << filtered_global_results.stringify();
    EXPECT_EQ(filtered_global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().global_address("engine_state", preferred_base)));

    const auto pdb_only_function_results =
        pdb_test_handle(pdb_service, "search/global", object({{"query", "engine::Entity::update"},
                                                    {"filter", "functions"},
                                                    {"requestId", "pdb-only-function-name-address"}}));
    // Search accepts and displays the complete namespace-qualified PDB spelling.
    const auto pdb_only_function_address =
        std::format("0x{:X}", fixture_symbols().function_address("engine::Entity::update", preferred_base));
    const auto pdb_only_function = std::ranges::find_if(
        pdb_only_function_results.at("results").array(), [&](const auto& result) {
            return result.at("navigation").at("address").string() == pdb_only_function_address &&
                   result.at("detail").string().starts_with("native function at ");
        });
    ASSERT_NE(pdb_only_function, pdb_only_function_results.at("results").array().end())
        << pdb_only_function_results.stringify();
    EXPECT_EQ(pdb_only_function->at("name").string(), "engine::Entity::update") << pdb_only_function->stringify();
    EXPECT_TRUE(pdb_only_function->at("detail").string().starts_with("native function at "))
        << pdb_only_function->stringify();

    const auto pdb_only_global_results = pdb_test_handle(pdb_service,
        "search/global",
        object({{"query", "engine::static_cache"}, {"filter", "all"},
                {"requestId", "pdb-only-global-name-address"}}));
    // This non-exported static name proves PDB global data records entered the project search index.
    const auto pdb_only_global =
        std::ranges::find_if(pdb_only_global_results.at("results").array(),
                             [](const auto& result) { return result.at("name").string() == "engine::static_cache"; });
    ASSERT_NE(pdb_only_global, pdb_only_global_results.at("results").array().end())
        << pdb_only_global_results.stringify();
    EXPECT_EQ(pdb_only_global->at("navigation").at("address").string(),
              std::format("0x{:X}", fixture_symbols().data_address("engine_static_cache", preferred_base)))
        << pdb_only_global->stringify();

    // Ordinary analyzer globals use the current SQLite symbol identity even when the initial Listing model did not
    // contain the analyzer-added symbol. Listing must expose that same identity for source declaration navigation.
    const auto global_image = pdb_test_handle(pdb_service, "workspace/load", object({})).at("image");
    const auto global_address = pdb_only_global->at("navigation").at("address").string();
    const auto global_position = pdb_test_handle(pdb_service,
        "listing/resolvePosition",
        object({{"imageId", global_image.at("imageId")}, {"address", global_address}}));
    const auto global_listing = pdb_test_handle(pdb_service,
        "listing/range",
        object({{"imageId", global_image.at("imageId")},
                {"startPosition", global_position.at("position")}, {"count", std::int64_t{4}}}));
    const auto global_listing_entry = std::ranges::find_if(
        global_listing.at("entries").array(), [&](const auto& entry) {
            return entry.at("address").string() == global_address;
        });
    ASSERT_NE(global_listing_entry, global_listing.at("entries").array().end()) << global_listing.stringify();
    ASSERT_NE(global_listing_entry->find("symbolName"), nullptr) << global_listing_entry->stringify();
    EXPECT_EQ(global_listing_entry->at("symbolName").string(), "static_cache")
        << global_listing_entry->stringify();
    ASSERT_NE(global_listing_entry->find("globalId"), nullptr) << global_listing_entry->stringify();
    EXPECT_EQ(global_listing_entry->at("globalId").string(), pdb_only_global->at("id").string())
        << global_listing_entry->stringify();

    const auto generated_tree = pdb_test_handle(pdb_service, "source/tree", object({}));
    const auto global_header = std::ranges::find_if(generated_tree.at("files").array(), [&](const auto& file) {
        return file.at("kind").string() == "header" &&
               source_file_has_member(file, "global", pdb_only_global->at("id").string(), "declaration");
    });
    ASSERT_NE(global_header, generated_tree.at("files").array().end()) << generated_tree.stringify();
    const std::filesystem::path global_header_relative_path{global_header->at("relativePath").string()};
    EXPECT_EQ(global_header_relative_path.begin()->string(), "globals");
    EXPECT_GE(std::distance(global_header_relative_path.begin(), global_header_relative_path.end()), 4)
        << "Analysis globals must retain their PE section and namespace directory components";
    std::size_t materialized_global_file_count{};
    for (const auto& entry : std::filesystem::recursive_directory_iterator(project_root / "recode" / "globals"))
        if (entry.is_regular_file() &&
            (entry.path().extension() == ".h" || entry.path().extension() == ".cpp"))
            ++materialized_global_file_count;
    std::ifstream global_manifest_file{project_root / ".recode" / "runtime" / "generated-global-header.json",
                                       std::ios::binary};
    ASSERT_TRUE(global_manifest_file.is_open());
    const auto global_manifest = JsonValue::parse(
        std::string{std::istreambuf_iterator<char>{global_manifest_file}, std::istreambuf_iterator<char>{}});
    EXPECT_EQ(global_manifest.at("fileCount").integer(),
              static_cast<std::int64_t>(materialized_global_file_count));
    const auto global_source_map = pdb_test_handle(pdb_service,
        "source/map", object({{"documentPath", global_header->at("absolutePath")},
                               {"globalId", pdb_only_global->at("id")}}));
    const auto& global_source_entries = global_source_map.at("entries").array();
    const auto mapped_global_name = std::ranges::find_if(global_source_entries, [&](const auto& entry) {
        return entry.at("entityType").string() == "global" &&
               entry.at("entityId").string() == pdb_only_global->at("id").string() &&
               entry.at("editTarget").string() == "name";
    });
    ASSERT_NE(mapped_global_name, global_source_entries.end()) << global_source_map.stringify();
    EXPECT_EQ(mapped_global_name->at("name").string(), "static_cache")
        << global_source_map.stringify();

    // Namespace renames keep entity snapshots stable and resolve their current names from NamespaceId.
    const auto ped_namespace_map = pdb_test_handle(pdb_service,
        "source/map", object({{"documentPath", ped_file.at("absolutePath")}}));
    const auto engine_namespace = std::ranges::find_if(ped_namespace_map.at("entries").array(), [](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr && path->string() == "engine";
    });
    ASSERT_NE(engine_namespace, ped_namespace_map.at("entries").array().end()) << ped_namespace_map.stringify();
    const auto renamed_engine =
        "rpc_renamed_engine_" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto pdb_function_id = pdb_only_function->at("id").string();
    static_cast<void>(decompiler_get_when_ready(pdb_service, pdb_function_id));
    const auto function_run_before_namespace_rename =
        latest_function_source_run_id(pdb_service, pdb_function_id);
    const auto namespace_rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                        std::chrono::system_clock::now().time_since_epoch())
                                                        .count();
    static_cast<void>(pdb_test_handle(pdb_service,
        "source/renameNamespace", object({{"namespaceId", engine_namespace->at("namespaceId").string()},
                                           {"newName", renamed_engine},
                                           {"documentPath", ped_file.at("absolutePath")}})));
    static_cast<void>(wait_for_function_source_task_after(pdb_service, pdb_function_id,
                                                          function_run_before_namespace_rename));
    const auto renamed_function = pdb_test_handle(pdb_service,
        "function/get", object({{"functionId", pdb_only_function->at("id")}}));
    const auto renamed_function_source = decompiler_get_when_ready(pdb_service, pdb_function_id).at("source").string();
    EXPECT_NE(renamed_function_source.find(renamed_engine + "::Entity"), std::string::npos)
        << renamed_function_source;
    EXPECT_EQ(renamed_function_source.find("engine::Entity"), std::string::npos)
        << renamed_function_source << "\nFunction query: " << renamed_function.stringify();
    const auto ped_layout = pdb_test_handle(pdb_service,
        "source/file/get", object({{"relativePath", ped_file.at("relativePath").string()}}));
    static_cast<void>(wait_for_latest_source_refresh(pdb_service));
    static_cast<void>(wait_for_source_file_regeneration(pdb_service, ped_layout.at("fileId").string(),
                                                        namespace_rename_requested_unix_ms));

    EXPECT_EQ(renamed_function.at("namespace").string(), renamed_engine + "::Entity")
        << renamed_function.stringify();
    const auto function_summary = pdb_test_handle(pdb_service,
        "function/resolveAddress", object({{"imageId", global_image.at("imageId")},
                                           {"address", pdb_only_function_address}}));
    EXPECT_EQ(function_summary.at("namespace").string(), renamed_engine + "::Entity")
        << function_summary.stringify();

    const auto renamed_function_search = pdb_test_handle(pdb_service,
        "search/global", object({{"query", renamed_engine + "::Entity::update"},
                                 {"filter", "functions"},
                                 {"requestId", "pdb-renamed-function-namespace"}}));
    const auto renamed_function_result = std::ranges::find_if(
        renamed_function_search.at("results").array(), [&](const auto& result) {
            return result.at("navigation").at("address").string() == pdb_only_function_address;
        });
    ASSERT_NE(renamed_function_result, renamed_function_search.at("results").array().end())
        << renamed_function_search.stringify();
    EXPECT_EQ(renamed_function_result->at("name").string(), renamed_engine + "::Entity::update")
        << renamed_function_result->stringify();
    const auto original_function_search = pdb_test_handle(pdb_service,
        "search/global", object({{"query", "engine::Entity::update"},
                                 {"filter", "functions"},
                                 {"requestId", "pdb-original-function-namespace"}}));
    const auto original_function_result = std::ranges::find_if(
        original_function_search.at("results").array(), [&](const auto& result) {
            return result.at("navigation").at("address").string() == pdb_only_function_address;
        });
    EXPECT_EQ(original_function_result, original_function_search.at("results").array().end())
        << "The old namespace path must no longer resolve the renamed function: "
        << original_function_search.stringify();

    const auto renamed_type_map =
        pdb_test_handle(pdb_service, "source/map", object({{"documentPath", ped_file.at("absolutePath")}}));
    EXPECT_TRUE(std::ranges::any_of(renamed_type_map.at("entries").array(), [&](const auto& entry) {
        const auto* path = entry.find("namespacePath");
        return entry.at("entityType").string() == "namespace" && path != nullptr &&
               path->string() == renamed_engine;
    })) << renamed_type_map.stringify();

    const auto function_position = pdb_test_handle(pdb_service,
        "listing/resolvePosition", object({{"imageId", global_image.at("imageId")},
                                           {"address", pdb_only_function_address}}));
    const auto position = function_position.at("position").integer();
    const auto function_listing = pdb_test_handle(pdb_service,
        "listing/range", object({{"imageId", global_image.at("imageId")},
                                 {"startPosition", std::max<std::int64_t>(0, position - 2)},
                                 {"count", std::int64_t{5}}}));
    const auto function_header = std::ranges::find_if(function_listing.at("entries").array(), [&](const auto& entry) {
        const auto* function = entry.find("function");
        return entry.at("kind").string() == "function-header" && function != nullptr &&
               function->at("functionId").string() == pdb_only_function->at("id").string();
    });
    ASSERT_NE(function_header, function_listing.at("entries").array().end()) << function_listing.stringify();
    EXPECT_EQ(function_header->at("function").at("namespace").string(), renamed_engine + "::Entity")
        << function_header->stringify();

    // Group a namespaced PDB method, then exercise F2's grouped-header path through a successful namespace rename.
    // The mixed-header publisher must render the current sparse namespace override, not the imported spelling.
    const auto entity_type = std::ranges::find_if(type_summaries.array(), [](const JsonValue& type) {
        return type.at("name").string() == "Entity_" && type.at("namespaceName").string() == "engine";
    });
    ASSERT_NE(entity_type, type_summaries.array().end()) << type_summaries.stringify();
    const auto entity_type_id = entity_type->at("id").string();
    const auto entity_function_id = pdb_only_function->at("id").string();
    static_cast<void>(decompiler_get_when_ready(pdb_service, entity_function_id));
    const auto dependency_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{20};
    JsonValue entity_dependency_page;
    JsonValue entity_index_status;
    const auto entity_function_is_indexed = [&] {
        return std::ranges::any_of(entity_dependency_page.at("functions").array(), [&](const auto& id) {
            return id.string() == entity_function_id;
        });
    };
    do {
        entity_dependency_page = pdb_test_handle(pdb_service,
            "function/dependents",
            object({{"entityKind", "dataType"}, {"entityId", entity_type_id}, {"limit", std::int64_t{500}}}));
        entity_index_status = pdb_test_handle(pdb_service, "taskQueue/status", object({}));
        const auto& work = entity_index_status.at("decompilationWork");
        if (work.at("ready").boolean() && entity_dependency_page.at("indexedRevision").integer() ==
                                                work.at("projectRevision").integer() &&
            entity_function_is_indexed())
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{50});
    } while (std::chrono::steady_clock::now() < dependency_deadline);
    ASSERT_TRUE(entity_index_status.at("decompilationWork").at("ready").boolean() &&
                entity_dependency_page.at("indexedRevision").integer() ==
                    entity_index_status.at("decompilationWork").at("projectRevision").integer() &&
                entity_function_is_indexed())
        << "The namespaced method did not reach the current type-use index: "
        << entity_dependency_page.stringify() << " / " << entity_index_status.stringify();
    ASSERT_EQ(entity_dependency_page.at("functionDetails").at(entity_function_id).at("namespaceName").string(),
              renamed_engine + "::Entity")
        << entity_dependency_page.stringify();

    const auto entity_type_name = entity_type->at("name").string();
    const auto entity_group_header = "classes/" + entity_type_name + "/" + entity_type_name + ".h";
    const auto grouped_entity = pdb_test_handle(pdb_service,
        "source/collectStructureMethods",
        object({{"typeId", entity_type_id}, {"relativePath", entity_group_header}}));
    ASSERT_GT(grouped_entity.at("functionCount").integer(), 0) << grouped_entity.stringify();
    const auto grouped_entity_layout = pdb_test_handle(pdb_service,
        "source/file/get", object({{"relativePath", entity_group_header}}));
    ASSERT_TRUE(std::ranges::any_of(grouped_entity_layout.at("members").array(), [&](const auto& member) {
        return member.at("entityKind").string() == "function" &&
               member.at("entityId").string() == entity_function_id && member.at("role").string() == "declaration";
    })) << grouped_entity_layout.stringify();
    const auto grouped_entity_path = grouped_entity_layout.at("absolutePath").string();
    const auto grouped_entity_map = source_map_when_ready(
        pdb_service, object({{"documentPath", grouped_entity_path}, {"functionId", entity_function_id}}),
        entity_function_id);
    const auto current_group_namespace = std::ranges::find_if(
        grouped_entity_map.at("entries").array(), [&](const auto& entry) {
            const auto* path = entry.find("namespacePath");
            return entry.at("entityType").string() == "namespace" && path != nullptr &&
                   path->string() == renamed_engine && entry.at("editTarget").string() == "name";
        });
    ASSERT_NE(current_group_namespace, grouped_entity_map.at("entries").array().end())
        << grouped_entity_map.stringify();
    const auto new_group_namespace =
        "rpc_grouped_namespace_" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto grouped_namespace_rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                                std::chrono::system_clock::now().time_since_epoch())
                                                                .count();
    const auto group_namespace_rename = pdb_test_handle(pdb_service,
        "source/renameNamespace",
        object({{"namespaceId", current_group_namespace->at("namespaceId").string()},
                {"newName", new_group_namespace},
                {"documentPath", grouped_entity_path},
                {"functionId", entity_function_id}}));
    EXPECT_TRUE(std::ranges::find(group_namespace_rename.at("invalidatedFiles").array(),
                                  entity_group_header,
                                  [](const auto& value) { return value.string(); }) !=
                group_namespace_rename.at("invalidatedFiles").array().end())
        << group_namespace_rename.stringify();
    static_cast<void>(wait_for_latest_source_refresh(pdb_service));
    static_cast<void>(wait_for_source_file_regeneration(
        pdb_service, grouped_entity_layout.at("fileId").string(), grouped_namespace_rename_requested_unix_ms));
    const auto grouped_entity_text = [&] {
        std::ifstream input{grouped_entity_path, std::ios::binary};
        if (!input)
            throw std::runtime_error("Unable to read the renamed grouped entity header: " + grouped_entity_path);
        return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    }();
    EXPECT_NE(grouped_entity_text.find("namespace " + new_group_namespace + " {"), std::string::npos)
        << grouped_entity_text;
    const auto renamed_group_namespace_map = source_map_when_ready(
        pdb_service, object({{"documentPath", grouped_entity_path}, {"functionId", entity_function_id}}),
        entity_function_id);
    const auto renamed_group_namespace_entry = std::ranges::find_if(
        renamed_group_namespace_map.at("entries").array(), [&](const auto& entry) {
            const auto* path = entry.find("namespacePath");
            return entry.at("entityType").string() == "namespace" && path != nullptr &&
                   path->string() == new_group_namespace;
        });
    ASSERT_NE(renamed_group_namespace_entry, renamed_group_namespace_map.at("entries").array().end())
        << renamed_group_namespace_map.stringify();
    const auto resolved_renamed_group_namespace = pdb_test_handle(pdb_service,
        "source/resolveSymbol",
        object({{"documentPath", grouped_entity_path},
                {"functionId", entity_function_id},
                {"line", renamed_group_namespace_entry->at("range").at("startLine")},
                {"character", renamed_group_namespace_entry->at("range").at("startCharacter")}}));
    EXPECT_EQ(resolved_renamed_group_namespace.at("namespacePath").string(), new_group_namespace)
        << resolved_renamed_group_namespace.stringify();

    EXPECT_EQ(pdb_test_handle(pdb_service, "project/close", object({})).at("state").string(), "closed");
    } catch (const std::exception& error) {
        FAIL() << "PDB integration test failed during " << failure_phase << ": " << error.what();
    }
}

/// Verifies named PDB arrays and language-declared Sleigh operations survive native function-report generation.
TEST_F(BackendServiceIntegrationTest, PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations) {
    const auto project_root =
        std::filesystem::temp_directory_path() /
        ("recode-runtime-rpc-pdb-lock-userops-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ScopedRpcProjectDirectory project_directory{project_root};
    BackendService pdb_service{DebuggerSessionHosting::managed_workers, runtime_rpc_test_sqlite_configuration()};
    const auto created = pdb_service.handle(
        "project/create",
        object({{"project", object({{"id", "rpc-pdb-lock-userops-project"},
                                    {"name", "RPC PDB lock user-operation integration"},
                                    {"rootPath", project_root.string()},
                                    {"binaryPath", fixture_path_.string()},
                                    {"architecture", "x86-64"},
                                    {"compiler", "windows-msvc"},
                                    {"analysisComplete", false}})}}));
    ASSERT_EQ(created.at("state").string(), "open");

    // Select the portable PDB analyzer so the test exercises the CodeView type index from the adjacent sidecar.
    const auto catalog = pdb_service.handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array())
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    ASSERT_FALSE(analyzer_ids.empty());
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        pdb_service,
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    EXPECT_TRUE(analysis.at("status").string() == "queued" || analysis.at("status").string() == "running")
        << analysis.stringify();

    // Confirm the portable PDB installed each array at the oracle's preferred-image address before testing decompilation.
    const std::array expected_arrays{
        std::pair<std::string_view, std::string_view>{"function_pointers", "0x14001A000"},
        std::pair<std::string_view, std::string_view>{"module_handles", "0x140017D80"},
        std::pair<std::string_view, std::string_view>{"module_names", "0x14000CC90"},
        std::pair<std::string_view, std::string_view>{"function_pointers", "0x140017F48"},
        std::pair<std::string_view, std::string_view>{"module_handles", "0x140017F30"},
        std::pair<std::string_view, std::string_view>{"module_names", "0x140010EB0"},
    };
    std::map<std::string, std::set<std::string>> assigned_names_by_base;
    for (const auto& [name, address] : expected_arrays) {
        const auto global_results = pdb_service.handle(
            "search/global", object({{"query", std::string{name}}, {"filter", "globals"},
                                     {"requestId", "pdb-global-" + std::string{name}}}));
        const auto global = std::ranges::find_if(global_results.at("results").array(), [&](const JsonValue& row) {
            return row.at("name").string().starts_with(std::string{name} + "_") &&
                   row.at("navigation").at("address").string() == address;
        });
        ASSERT_NE(global, global_results.at("results").array().end()) << global_results.stringify();
        EXPECT_TRUE(assigned_names_by_base[std::string{name}].insert(global->at("name").string()).second)
            << "Global Search must return distinct durable names for same-named globals: "
            << global_results.stringify();
    }
    for (const auto& [name, address] : expected_arrays) {
        static_cast<void>(address);
        EXPECT_EQ(assigned_names_by_base[std::string{name}].size(), 2U) << name;
    }

    const auto image = pdb_service.handle("workspace/load", object({}));
    const auto preferred_base = std::stoull(image.at("image").at("preferredImageBase").string(), nullptr, 0);

    // Select by preferred-image RVA and return only the C section so low-p-code diagnostics cannot satisfy source
    // assertions for native CALLOTHER names.
    const auto generated_c_at_rva = [&](std::uint32_t rva) {
        const auto entry = std::format("0x{:X}", preferred_base + rva);
        const auto selected = std::ranges::find_if(image.at("functions").array(), [&](const JsonValue& row) {
            return row.at("entry").string() == entry;
        });
        EXPECT_NE(selected, image.at("functions").array().end()) << image.stringify();
        if (selected == image.at("functions").array().end())
            return std::string{};
        static_cast<void>(decompiler_get_when_ready(pdb_service, selected->at("id").string()));
        const auto generated = pdb_service.handle(
            "function/reports/generate",
            object({{"functionIds", JsonValue::Array{selected->at("id")}}}));
        EXPECT_EQ(generated.at("generatedFunctionCount").integer(), 1) << generated.stringify();
        if (generated.at("reports").array().empty())
            return std::string{};
        const std::string& function_markdown = generated.at("reports").array().front().at("markdown").string();
        const auto c_section = function_markdown.find("## Decompiled C");
        EXPECT_NE(c_section, std::string::npos) << function_markdown;
        return c_section == std::string::npos ? std::string{} : function_markdown.substr(c_section);
    };

    const std::string cached_export_c = generated_c_at_rva(0x3A7CU);
    EXPECT_NE(cached_export_c.find("function_pointers_"), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("module_handles_"), std::string::npos) << cached_export_c;
    EXPECT_NE(cached_export_c.find("module_names_"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x14001a000"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x140017d80"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("0x14000cc90"), std::string::npos) << cached_export_c;
    EXPECT_TRUE(cached_export_c.find("LOCK();") != std::string::npos ||
                cached_export_c.find("&LOCK") != std::string::npos ||
                cached_export_c.find("invoke(&LOCK)") != std::string::npos) << cached_export_c;
    EXPECT_TRUE(cached_export_c.find("UNLOCK();") != std::string::npos ||
                cached_export_c.find("&UNLOCK") != std::string::npos ||
                cached_export_c.find("invoke(&UNLOCK)") != std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("userop_17"), std::string::npos) << cached_export_c;
    EXPECT_EQ(cached_export_c.find("userop_18"), std::string::npos) << cached_export_c;

    const std::string function_lookup_c = generated_c_at_rva(0x88CCU);
    EXPECT_NE(function_lookup_c.find("function_pointers_"), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("module_handles_"), std::string::npos) << function_lookup_c;
    EXPECT_NE(function_lookup_c.find("module_names_"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140017f48"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140017f30"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("0x140010eb0"), std::string::npos) << function_lookup_c;
    EXPECT_TRUE(function_lookup_c.find("LOCK();") != std::string::npos ||
                function_lookup_c.find("&LOCK") != std::string::npos ||
                function_lookup_c.find("invoke(&LOCK)") != std::string::npos) << function_lookup_c;
    EXPECT_TRUE(function_lookup_c.find("UNLOCK();") != std::string::npos ||
                function_lookup_c.find("&UNLOCK") != std::string::npos ||
                function_lookup_c.find("invoke(&UNLOCK)") != std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("userop_17"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(function_lookup_c.find("userop_18"), std::string::npos) << function_lookup_c;
    EXPECT_EQ(pdb_service.handle("project/close", object({})).at("state").string(), "closed");
}
} // namespace
} // namespace recode::runtime::rpc::tests
