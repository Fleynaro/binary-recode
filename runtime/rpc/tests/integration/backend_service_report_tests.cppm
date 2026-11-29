// Module purpose: Covers function reports for imported wrappers, PDB namespaces, and named export globals.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.report_integration_tests;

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
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies PDB-backed reports preserve imported IAT and CRT wrapper argument and return contracts.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesImportedTailWrapperCalls) {
    // The report scenario selects the expanded PDB fixture; this guard leaves shared tests with a clean event store.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide an assertion or RPC failure from the imported-tail regression.
        }
    };
    // The custom deleter only closes the shared service; the non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // The report fixture's supported PDB path avoids making this regression depend on registered DIA COM.
        if (analyzer_id != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer_id);
    }
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    EXPECT_TRUE(analysis.at("status").string() == "queued" || analysis.at("status").string() == "running")
        << analysis.stringify();
    // The wrapper snapshot remains searchable by its own name; the indirect branch below verifies the imported call.
    const auto function_results = service().handle(
        "search/global", object({{"query", "FlsGetValue"}, {"filter", "functions"}, {"requestId", "h6-import"}}));
    const auto wrapper_function = std::ranges::find_if(function_results.at("results").array(), [](const JsonValue& row) {
        const auto& name = row.at("name").string();
        return name == "acrt::FlsGetValue" && row.at("category").string() == "internal";
    });
    ASSERT_NE(wrapper_function, function_results.at("results").array().end()) << function_results.stringify();
    EXPECT_EQ(wrapper_function->at("navigation").at("address").string(), "0x140003C8C");
    const auto image = service().handle("workspace/load", object({})).at("image").at("imageId").string();
    const auto wrapper_instruction = service().handle(
        "instructions/get", object({{"imageId", image}, {"startAddress", "0x140003C8C"},
                                    {"endAddress", "0x140003C8C"}}));
    ASSERT_EQ(wrapper_instruction.at("instructions").array().size(), 1U) << wrapper_instruction.stringify();
    const auto& wrapper_pcode = wrapper_instruction.at("instructions").array().front().at("pcode").array();
    ASSERT_EQ(wrapper_pcode.size(), 1U) << wrapper_instruction.stringify();
    EXPECT_NE(wrapper_pcode.front().at("text").string().find("BRANCHIND ram[0x14000c0d8]"), std::string::npos)
        << wrapper_instruction.stringify();

    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view>, 5> expectations{{
        {"0x140003C8C", "FlsGetValue(param_1)", "void_t* __cdecl FlsGetValue(uint4 param_1)"},
        {"0x140003CA0", "FlsSetValue(param_1,param_2)",
         "int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)"},
        {"0x140003CA8", "InitializeCriticalSectionEx(param_1,param_2,param_3)",
         "int4 __cdecl InitializeCriticalSectionEx(::RTL::CRITICAL_SECTION* param_1, uint4 param_2, "
         "uint4 param_3)"},
        {"0x140009884", "EnterCriticalSection(param_1 + 6)", "void_t __cdecl _lock_file(::_iobuf* param_1)"},
        {"0x140009890", "LeaveCriticalSection(param_1 + 6)", "void_t __cdecl _unlock_file(::_iobuf* param_1)"},
    }};
    JsonValue::Array function_ids;
    for (const auto& expectation : expectations)
        function_ids.emplace_back(function_id_at_entry(std::get<0>(expectation)));

    // Selecting only these functions guarantees fresh decompilation requests and keeps the test independent of the
    // much larger whole-corpus report-generation batch.
    for (const auto& function_id : function_ids)
        static_cast<void>(decompiler_get_when_ready(service(), function_id.string()));
    const auto generated =
        service().handle("function/reports/generate", object({{"functionIds", JsonValue{std::move(function_ids)}}}));
    ASSERT_EQ(generated.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(expectations.size()))
        << generated.stringify();
    for (const auto& [address, expected_call, expected_signature] : expectations) {
        const auto report = std::ranges::find_if(generated.at("reports").array(), [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, generated.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        const auto call_offset = markdown.find(expected_call);
        ASSERT_NE(call_offset, std::string::npos) << address << "\n" << markdown;
        EXPECT_NE(markdown.find("return", call_offset + expected_call.size()), std::string::npos)
            << "The imported call result must remain connected to the wrapper's return value: " << address << "\n"
            << markdown;
        EXPECT_EQ(markdown.find("WARNING: Treating indirect jump as call"), std::string::npos)
            << address << "\n" << markdown;
    }

    // The same RPC path must replace a native FUN_<address> declaration when the project knows the real function name.
    const auto named_function_id = function_id_at_entry("0x140002AB4");
    static_cast<void>(decompiler_get_when_ready(service(), named_function_id));
    const auto named_function = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{named_function_id}}}));
    ASSERT_EQ(named_function.at("generatedFunctionCount").integer(), 1) << named_function.stringify();
    const auto& named_markdown = named_function.at("reports").array().front().at("markdown").string();
    const auto c_fence_start = named_markdown.find("```c", named_markdown.find("## Decompiled C"));
    ASSERT_NE(c_fence_start, std::string::npos) << named_markdown;
    const auto c_source_start = c_fence_start + std::string_view{"```c"}.size();
    const auto c_source_end = named_markdown.find("```", c_source_start);
    ASSERT_NE(c_source_end, std::string::npos) << named_markdown;
    const auto named_c_source = std::string_view{named_markdown}.substr(c_source_start, c_source_end - c_source_start);
    EXPECT_NE(named_c_source.find("errno_map_os_error_ptd("), std::string_view::npos) << named_markdown;
    EXPECT_EQ(named_c_source.find("FUN_140002AB4("), std::string_view::npos) << named_markdown;

    // The eight-argument fixture wraps its native declaration, so this RPC check protects name propagation across lines.
    const auto multiline_named_function_id = function_id_at_entry("0x140001BF0");
    static_cast<void>(decompiler_get_when_ready(service(), multiline_named_function_id));
    const auto multiline_named_function = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{multiline_named_function_id}}}));
    ASSERT_EQ(multiline_named_function.at("generatedFunctionCount").integer(), 1)
        << multiline_named_function.stringify();
    const auto& multiline_named_markdown = multiline_named_function.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(multiline_named_function.at("reports").array().front().at("name").string(),
              "eight_argument_caller")
        << multiline_named_markdown;
    EXPECT_NE(multiline_named_markdown.find("- **Namespace:** `snapshot`"), std::string::npos)
        << multiline_named_markdown;
    const auto multiline_c_fence_start =
        multiline_named_markdown.find("```c", multiline_named_markdown.find("## Decompiled C"));
    ASSERT_NE(multiline_c_fence_start, std::string::npos) << multiline_named_markdown;
    const auto multiline_c_source_start = multiline_c_fence_start + std::string_view{"```c"}.size();
    const auto multiline_c_source_end = multiline_named_markdown.find("```", multiline_c_source_start);
    ASSERT_NE(multiline_c_source_end, std::string::npos) << multiline_named_markdown;
    const auto multiline_named_c_source = std::string_view{multiline_named_markdown}.substr(
        multiline_c_source_start, multiline_c_source_end - multiline_c_source_start);
    constexpr std::string_view multiline_function_name{"eight_argument_caller"};
    const auto multiline_function_name_offset = multiline_named_c_source.find(multiline_function_name);
    ASSERT_NE(multiline_function_name_offset, std::string_view::npos) << multiline_named_markdown;
    const auto parameter_list_offset = multiline_named_c_source.find_first_not_of(
        " \t\r\n", multiline_function_name_offset + multiline_function_name.size());
    ASSERT_NE(parameter_list_offset, std::string_view::npos) << multiline_named_markdown;
    EXPECT_EQ(multiline_named_c_source[parameter_list_offset], '(') << multiline_named_markdown;
    EXPECT_EQ(multiline_named_c_source.find("FUN_140001BF0("), std::string_view::npos) << multiline_named_markdown;

    // This larger function ends in an imported tail branch, but its own zero-parameter ABI is not TerminateProcess's
    // ABI. Its two values must remain sourced from the caller body until an imported prototype is available.
    const auto watson_id = function_id_at_entry("0x14000299C");
    static_cast<void>(decompiler_get_when_ready(service(), watson_id));
    const auto watson = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{watson_id}}}));
    ASSERT_EQ(watson.at("generatedFunctionCount").integer(), 1) << watson.stringify();
    ASSERT_EQ(watson.at("reports").array().size(), 1U);
    const auto& watson_markdown = watson.at("reports").array().front().at("markdown").string();
    EXPECT_NE(watson_markdown.find("TerminateProcess(xVar3,0xc0000417)"), std::string::npos) << watson_markdown;
    EXPECT_EQ(watson_markdown.find("DAT_14000c080"), std::string::npos) << watson_markdown;

    // These internal CRT procedures have PDB prototypes even though the default analyzer profile leaves them
    // untyped. Their stack arguments and live return values must survive the PDB-to-project-to-report pipeline.
    constexpr std::array<std::tuple<std::string_view, std::size_t, bool>, 9> crt_signatures{{
        {"0x140002828", 5U, false},
        {"0x140004ED4", 6U, true},
        {"0x1400053A0", 1U, true},
        {"0x140005A98", 8U, true},
        {"0x1400069E8", 4U, true},
        {"0x140007618", 12U, false},
        {"0x140007F20", 8U, true},
        {"0x140008158", 8U, true},
        {"0x1400094E0", 5U, true},
    }};
    JsonValue::Array crt_function_ids;
    for (const auto& [address, expected_parameter_count, expected_non_void_return] : crt_signatures) {
        static_cast<void>(expected_parameter_count);
        static_cast<void>(expected_non_void_return);
        crt_function_ids.emplace_back(function_id_at_entry(address));
    }
    for (const auto& function_id : crt_function_ids)
        static_cast<void>(decompiler_get_when_ready(service(), function_id.string()));
    const auto crt_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(crt_function_ids)}}}));
    ASSERT_EQ(crt_reports.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(crt_signatures.size()))
        << crt_reports.stringify();
    // The C printer wraps long calls across lines; compare the rendered operand sequence independently of formatting.
    const auto compact_source = [](std::string_view source) {
        std::string compact;
        compact.reserve(source.size());
        for (const unsigned char character : source) {
            if (!std::isspace(character))
                compact.push_back(static_cast<char>(character));
        }
        return compact;
    };
    for (const auto& [address, expected_parameter_count, expected_non_void_return] : crt_signatures) {
        const auto function_id = function_id_at_entry(address);
        const auto metadata = service().handle("function/get", object({{"functionId", function_id}}));
        EXPECT_EQ(metadata.at("parameterCount").integer(),
                  static_cast<std::int64_t>(expected_parameter_count))
            << address << "\n" << metadata.stringify();
        if (expected_non_void_return)
            EXPECT_NE(metadata.at("returnType").string(), "void_t") << address << "\n" << metadata.stringify();
        else
            EXPECT_EQ(metadata.at("returnType").string(), "void_t") << address << "\n" << metadata.stringify();

        const auto report = std::ranges::find_if(crt_reports.at("reports").array(), [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, crt_reports.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find("- **Signature:** `"), std::string::npos) << address << "\n" << markdown;
        if (expected_non_void_return) {
            const auto code_start = markdown.find("## Decompiled C");
            ASSERT_NE(code_start, std::string::npos) << address << "\n" << markdown;
            EXPECT_NE(markdown.find("return", code_start), std::string::npos) << address << "\n" << markdown;
        }
        if (address == "0x140004ED4") {
            const auto compact = compact_source(markdown);
            EXPECT_NE(compact.find("MultiByteToWideChar(param_1,param_2,param_3,param_4,param_5,param_6)"),
                      std::string::npos)
                << markdown;
            EXPECT_EQ(compact.find("DAT_14000c130"), std::string::npos) << markdown;
        }
        if (address == "0x140005A98") {
            const auto compact = compact_source(markdown);
            EXPECT_NE(compact.find("WideCharToMultiByte(param_1,param_2,param_3,param_4,param_5,param_6,param_7,lpUsedDefaultChar)"),
                      std::string::npos)
                << markdown;
            EXPECT_EQ(compact.find("DAT_14000c140"), std::string::npos) << markdown;
        }
    }

    // The wrapper's five inputs are forwarded into its internal helper, including the two stack-passed values.
    const auto invalid_parameter_report = std::ranges::find_if(
        crt_reports.at("reports").array(), [](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == "0x140002828";
        });
    ASSERT_NE(invalid_parameter_report, crt_reports.at("reports").array().end());
    const auto& invalid_parameter_markdown = invalid_parameter_report->at("markdown").string();
    EXPECT_NE(invalid_parameter_markdown.find("_invalid_parameter_internal(param_1,param_2,param_3,param_4,param_5"),
              std::string::npos)
        << invalid_parameter_markdown;
}

/// Verifies PDB-backed methods preserve qualified scopes unless independent entity names support a prefix split.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesPdbMethodNamespaces) {
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide a namespace or report assertion from the isolated method-label scenario.
        }
    };
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // The raw PDB provider is sufficient for this scope test and does not depend on registered DIA COM.
        if (analyzer_id != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer_id);
    }
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    EXPECT_TRUE(analysis.at("status").string() == "queued" || analysis.at("status").string() == "running")
        << analysis.stringify();
    // The `demangle_fixture` class scope occurs on fewer than six independent declarations; member names and
    // CodeView nested records must not provide the missing support votes.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view>, 3> member_namespaces{{
        {"0x140001070", "add", "demangle_fixture::Calculator"},
        {"0x140001E90", "Asset", "engine::Asset"},
        {"0x140002090", "kind", "engine::Entity"},
    }};
    JsonValue::Array member_function_ids;
    for (const auto& member : member_namespaces)
        member_function_ids.emplace_back(function_id_at_entry(std::get<0>(member)));
    for (const auto& function_id : member_function_ids) {
        static_cast<void>(decompiler_get_when_ready(service(), function_id.string()));
        // Report generation reads the published source artifact too; the decompiler result can be ready while its
        // asynchronous generated-source refresh is still queued. Request that refresh before waiting for its files.
        static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id.string()}})));
        static_cast<void>(wait_for_function_source_files(function_id.string()));
    }
    const auto member_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(member_function_ids)}}}));
    ASSERT_EQ(member_reports.at("generatedFunctionCount").integer(), 3) << member_reports.stringify();
    for (const auto& [address, expected_name, expected_namespace] : member_namespaces) {
        const auto report = std::ranges::find_if(
            member_reports.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, member_reports.at("reports").array().end()) << address;
        EXPECT_EQ(report->at("name").string(), expected_name) << address;
        const auto& markdown = report->at("markdown").string();
        const auto qualified_name = std::string{expected_namespace} + "::" + std::string{expected_name};
        EXPECT_NE(markdown.find(std::string{"# Function `"} + qualified_name + "` at `" +
                                std::string{address} + "`"),
                  std::string::npos)
            << markdown;
        EXPECT_NE(markdown.find("- **Name:** `" + qualified_name + "`"), std::string::npos) << markdown;
        EXPECT_NE(markdown.find(std::string{"- **Namespace:** `"} + std::string{expected_namespace} + "`"),
                  std::string::npos)
            << markdown;
        if (address == "0x140001E90")
            EXPECT_NE(markdown.find("- **Signature:** `::engine::Asset_* __thiscall Asset("),
                      std::string::npos)
                << markdown;
        const auto c_fence_start = markdown.find("```c", markdown.find("## Decompiled C"));
        ASSERT_NE(c_fence_start, std::string::npos) << markdown;
        const auto c_source_start = c_fence_start + std::string_view{"```c"}.size();
        const auto c_source_end = markdown.find("```", c_source_start);
        ASSERT_NE(c_source_end, std::string::npos) << markdown;
        const auto c_source = std::string_view{markdown}.substr(c_source_start, c_source_end - c_source_start);
        EXPECT_NE(c_source.find(std::string{expected_name} + "("), std::string_view::npos) << markdown;
        if (address == "0x140001E90") {
            EXPECT_EQ(c_source.find("#include \"globals/default.h\""), std::string_view::npos) << markdown;
            EXPECT_NE(c_source.find("engine::Asset::vftable"), std::string_view::npos) << markdown;
            EXPECT_EQ(c_source.find("engine::Asset_1::vftable"), std::string_view::npos) << markdown;
            EXPECT_EQ(c_source.find("engine::Asset::`vftable'"), std::string_view::npos) << markdown;
        }
    }
}

/// Verifies that named PE exports reach the native symbol table used by single-function report generation.
TEST_F(BackendServiceIntegrationTest, FunctionReportGenerationPreservesNamedExportGlobalNames) {
    // The loader materializes PE exports before PDB analysis; the report below explicitly requests its selected
    // function so this test does not depend on project-wide automatic decompilation admission.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the analyzer or report assertion that ended this focused scenario.
        }
    };
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};
    const auto globals = service().handle(
        "search/global", object({{"query", "engine_state"}, {"filter", "globals"}, {"requestId", "snapshot-engine-state"}}));
    const auto engine_state = std::ranges::find_if(globals.at("results").array(), [](const JsonValue& result) {
        return result.at("name").string() == "engine_state";
    });
    ASSERT_NE(engine_state, globals.at("results").array().end()) << globals.stringify();
    ASSERT_EQ(engine_state->at("navigation").at("address").string(), "0x140017AB4") << engine_state->stringify();
    ASSERT_TRUE(engine_state->at("id").string().starts_with("export-")) << engine_state->stringify();

    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto target_function_id = function_id_at_entry("0x140001000");
    static_cast<void>(decompiler_get_when_ready(service(), target_function_id));
    const auto report = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{target_function_id}}}));
    ASSERT_EQ(report.at("generatedFunctionCount").integer(), 1) << report.stringify();
    ASSERT_EQ(report.at("reports").array().size(), 1U);
    const auto& markdown = report.at("reports").array().front().at("markdown").string();
    EXPECT_NE(markdown.find("engine_state = engine_state + 0x11"), std::string::npos) << markdown;
    EXPECT_EQ(markdown.find("DAT_140017ab4"), std::string::npos) << markdown;
}
} // namespace
} // namespace recode::runtime::rpc::tests
