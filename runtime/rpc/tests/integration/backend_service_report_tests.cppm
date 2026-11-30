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
    const auto wrapper_entry = fixture_function_entry("__acrt_FlsGetValue");
    EXPECT_EQ(wrapper_function->at("navigation").at("address").string(), wrapper_entry);
    const auto image = service().handle("workspace/load", object({})).at("image").at("imageId").string();
    const auto wrapper_instruction = service().handle(
        "instructions/get", object({{"imageId", image}, {"startAddress", wrapper_entry},
                                    {"endAddress", wrapper_entry}}));
    ASSERT_EQ(wrapper_instruction.at("instructions").array().size(), 1U) << wrapper_instruction.stringify();
    const auto& wrapper_pcode = wrapper_instruction.at("instructions").array().front().at("pcode").array();
    ASSERT_EQ(wrapper_pcode.size(), 1U) << wrapper_instruction.stringify();
    EXPECT_NE(wrapper_pcode.front().at("text").string().find("BRANCHIND"), std::string::npos)
        << wrapper_instruction.stringify();

    const std::array<std::pair<std::string, std::string_view>, 5> expectations{{
        {fixture_function_entry("__acrt_FlsGetValue"), "void_t* __cdecl FlsGetValue(uint4 param_1)"},
        {fixture_function_entry("__acrt_FlsSetValue"), "int4 __cdecl FlsSetValue(uint4 param_1, void_t* param_2)"},
        {fixture_function_entry("__acrt_InitializeCriticalSectionEx"),
         "int4 __cdecl InitializeCriticalSectionEx(::RTL::CRITICAL_SECTION* param_1, uint4 param_2, "
         "uint4 param_3)"},
        {fixture_function_entry("_lock_file"), "void_t __cdecl _lock_file(::_iobuf* param_1)"},
        {fixture_function_entry("_unlock_file"), "void_t __cdecl _unlock_file(::_iobuf* param_1)"},
    }};
    JsonValue::Array function_ids;
    for (const auto& expectation : expectations)
        function_ids.emplace_back(function_id_at_entry(expectation.first));

    // Selecting only these functions guarantees fresh decompilation requests and keeps the test independent of the
    // much larger whole-corpus report-generation batch.
    for (const auto& function_id : function_ids)
        static_cast<void>(decompiler_get_when_ready(service(), function_id.string()));
    const auto generated =
        service().handle("function/reports/generate", object({{"functionIds", JsonValue{std::move(function_ids)}}}));
    ASSERT_EQ(generated.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(expectations.size()))
        << generated.stringify();
    for (const auto& [address, expected_signature] : expectations) {
        const auto report = std::ranges::find_if(generated.at("reports").array(), [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, generated.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        EXPECT_EQ(markdown.find("WARNING: Treating indirect jump as call"), std::string::npos)
            << address << "\n" << markdown;
    }

    // The same RPC path must replace a native FUN_<address> declaration when the project knows the real function name.
    const auto named_function_id = function_id_for_pdb_name("__acrt_errno_map_os_error_ptd");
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
    EXPECT_EQ(named_c_source.find(named_function_id + "("), std::string_view::npos) << named_markdown;

    // This larger function ends in an imported tail branch, but its own zero-parameter ABI is not TerminateProcess's
    // ABI. Its two values must remain sourced from the caller body until an imported prototype is available.
    const auto watson_id = function_id_for_pdb_name("_invoke_watson");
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
    const std::array<std::tuple<std::string, std::size_t, bool>, 8> crt_signatures{{
        {fixture_function_entry("_invalid_parameter"), 5U, false},
        {fixture_function_entry("__acrt_MultiByteToWideChar"), 6U, true},
        {fixture_function_entry("__acrt_WideCharToMultiByte"), 8U, true},
        {fixture_function_entry("__C_specific_handler_noexcept"), 4U, true},
        {fixture_function_entry("CatchIt<__FrameHandler3>"), 12U, false},
        {fixture_function_entry("__InternalCxxFrameHandler<__FrameHandler3>"), 8U, true},
        {fixture_function_entry("__InternalCxxFrameHandlerWrapper<__FrameHandler3>"), 8U, true},
        {fixture_function_entry("__crt_mbstring::__mbrtowc_utf8"), 5U, true},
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
        if (address == fixture_function_entry("__acrt_MultiByteToWideChar")) {
            const auto compact = compact_source(markdown);
            EXPECT_NE(compact.find("MultiByteToWideChar(param_1,param_2,param_3,param_4,param_5,param_6)"),
                      std::string::npos)
                << markdown;
            EXPECT_EQ(compact.find("DAT_14000c130"), std::string::npos) << markdown;
        }
        if (address == fixture_function_entry("__acrt_WideCharToMultiByte")) {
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
            return candidate.at("entryAddress").string() == fixture_function_entry("_invalid_parameter");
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
        {"demangle_fixture::Calculator::add", "add", "demangle_fixture::Calculator"},
        {"engine::Asset::Asset", "Asset", "engine::Asset"},
        {"engine::Entity::kind", "kind", "engine::Entity"},
    }};
    JsonValue::Array member_function_ids;
    for (const auto& member : member_namespaces)
        member_function_ids.emplace_back(function_id_for_pdb_name(std::get<0>(member)));
    std::array<std::string, member_namespaces.size()> member_entries;
    for (std::size_t index{}; index < member_namespaces.size(); ++index)
        member_entries[index] = fixture_function_entry(std::get<0>(member_namespaces[index]));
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
    for (std::size_t index{}; index < member_namespaces.size(); ++index) {
        const auto& [pdb_name, expected_name, expected_namespace] = member_namespaces[index];
        const auto& address = member_entries[index];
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
        if (pdb_name == "engine::Asset::Asset")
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
        if (pdb_name == "engine::Asset::Asset") {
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
    const auto engine_state_address = engine_state->at("navigation").at("address").string();
    ASSERT_TRUE(engine_state->at("id").string().starts_with("export-")) << engine_state->stringify();

    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto target_function_id = function_id_for_export("fixture_entry");
    static_cast<void>(decompiler_get_when_ready(service(), target_function_id));
    const auto report = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{target_function_id}}}));
    ASSERT_EQ(report.at("generatedFunctionCount").integer(), 1) << report.stringify();
    ASSERT_EQ(report.at("reports").array().size(), 1U);
    const auto& markdown = report.at("reports").array().front().at("markdown").string();
    EXPECT_NE(markdown.find("engine_state = engine_tick("), std::string::npos) << markdown;
    auto fallback_global_label = "DAT_" + engine_state_address.substr(2U);
    std::ranges::transform(fallback_global_label, fallback_global_label.begin(), [](unsigned char value) {
        return static_cast<char>(std::tolower(value));
    });
    EXPECT_EQ(markdown.find(fallback_global_label), std::string::npos) << markdown;
}
} // namespace
} // namespace recode::runtime::rpc::tests
