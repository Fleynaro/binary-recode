// Module purpose: This module verifies architecture-level analysis through the project facade and production RPC
// services against checked-in PE fixtures, including full native function-report generation.
module;

#include <gtest/gtest.h>

export module recode.tests.integration;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.json;
import recode.tests.integration.report;
import std;

namespace recode::tests::integration {
namespace {

using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;

/// Owns an isolated RPC-backed PE project for architecture-level report generation.
/// The fixture keeps the report oracle inside the end-to-end suite while using the same production BackendService,
/// analyzer catalog, and report endpoint as runtime RPC tests.
class NativeFunctionReportGenerationTest : public ::testing::Test {
protected:
    /// Creates a fresh backend project from the full analyzer PE fixture and its profile metadata.
    /// @return No value; setup failures are surfaced through GoogleTest assertions.
    void SetUp() override {
        const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
        fixture_path_ = root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration.exe";
        project_root_ = std::filesystem::temp_directory_path() /
                        ("recode-report-generation-" +
                         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

        std::error_code filesystem_error;
        std::filesystem::create_directories(project_root_, filesystem_error);
        ASSERT_FALSE(filesystem_error) << "Could not create isolated project directory: " << filesystem_error.message();
        ASSERT_TRUE(std::filesystem::is_regular_file(fixture_path_)) << fixture_path_.string();

        service_ = std::make_unique<recode::runtime::rpc::BackendService>();
        try {
            const auto response = service().handle(
                "project/create",
                recode::runtime::rpc::object({{"project", recode::runtime::rpc::object(
                                                         {{"id", "architecture-report-project"},
                                                          {"name", "Architecture report generation"},
                                                          {"rootPath", project_root_.string()},
                                                          {"binaryPath", fixture_path_.string()},
                                                          {"architecture", "x86-64"},
                                                          {"compiler", "windows-msvc"},
                                                          {"fixtureProfile", "test-analyzers-integration"},
                                                          {"analysisComplete", false}})}}));
            ASSERT_EQ(response.at("state").string(), "open") << response.stringify();
        } catch (const std::exception& error) {
            FAIL() << "Could not create the RPC-backed report fixture: " << error.what();
        }
    }

    /// Stops background runtime work before removing this test's temporary project database.
    /// @return No value; cleanup failures are reported as test failures.
    void TearDown() override {
        service_.reset();
        if (project_root_.empty())
            return;

        std::error_code filesystem_error;
        std::filesystem::remove_all(project_root_, filesystem_error);
        EXPECT_FALSE(filesystem_error) << "Could not remove isolated project directory: " << filesystem_error.message();
    }

    /// Returns the backend service created for this test instance.
    /// @return The fixture-owned service; its lifetime ends after TearDown completes.
    /// @throws std::runtime_error If setup did not initialize the service.
    [[nodiscard]] recode::runtime::rpc::BackendService& service() {
        if (!service_)
            throw std::runtime_error("native function report fixture has no backend service");
        return *service_;
    }

    /// Starts analyzer work after an automatic project-load run releases the single-run lifecycle slot.
    /// @param params Analyzer IDs and settings accepted by analysis/start.
    /// @return The completed analysis response.
    /// @throws std::exception If the backend reports a non-transient failure or remains busy past the deadline.
    [[nodiscard]] recode::runtime::rpc::JsonValue start_analysis_when_idle(
        recode::runtime::rpc::JsonValue params) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{30};
        while (true) {
            try {
                return service().handle("analysis/start", params);
            } catch (const std::exception& error) {
                // Project creation can enqueue a native-only delta; retry only that documented transient conflict.
                if (std::string_view{error.what()}.find("Another project analysis run is still active") ==
                    std::string_view::npos)
                    throw;
                if (std::chrono::steady_clock::now() >= deadline)
                    throw std::runtime_error("Timed out waiting for automatic project analysis to finish: " +
                                             std::string{error.what()});
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
            }
        }
    }

    /// Owns the project image used for both the PE and its adjacent analyzer PDB.
    std::filesystem::path fixture_path_;
    /// Owns persistent runtime state until the backend is destroyed during teardown.
    std::filesystem::path project_root_;
    /// Owns production RPC dispatch so this architecture test exercises the runtime boundary directly.
    std::unique_ptr<recode::runtime::rpc::BackendService> service_;
};

/// Delegates the complete fixture pipeline, bounded report generation, and
/// golden comparison to the reusable integration report module.
TEST(ArchitectureIntegrationTest, FullPeRuntimePipelineProducesProjectionAndReport) {
    const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
    const auto report = std::filesystem::path(RECODE_INTEGRATION_REPORT_PATH);
    const auto golden = std::filesystem::path(RECODE_INTEGRATION_GOLDEN_REPORT_PATH);
    const auto result = report::run_full_pipeline_report(root, report, golden);
    ASSERT_TRUE(result) << (result ? "" : result.error());
}

/// Verifies exact PE functions retain their persisted CFGs and produce C through the native decompiler.
/// Verifies the abort, engine tick, and bitfield mutator fixture functions produce C through the real native
/// decompiler.
TEST(ArchitectureIntegrationTest, DecompilesKnownFixtureFunctionsToC) {
    const auto root = std::filesystem::path(RECODE_INTEGRATION_ROOT);
    const auto fixture =
        root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration_core.exe";
    const auto specification = root / "services" / "sleigh" / "specifications" / "x86-64.sla";
    const auto project_directory =
        std::filesystem::temp_directory_path() /
        ("recode-bitfield-fixture-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    recode::runtime::project::ProjectConfig config;
    config.id = recode::core::ProjectId{"bitfield-fixture-integration"};
    config.directory = project_directory;
    // Leave the content digest unpinned so the loader can bind identity to the checked-in fixture bytes.
    config.primary_artifact = recode::core::BinaryArtifact{
        .id = recode::core::ArtifactId{"integration-input"},
        .display_name = "test_analyzers_integration_core.exe",
        .format = "PE",
        .locator = fixture.string(),
        .byte_size = 0U,
        .sha256 = {},
        .architecture_hint = "x86-64",
        .primary = true};
    config.sleigh_specification = specification;
    config.promote_legacy_analysis = true;
    auto runtime = std::make_shared<recode::runtime::project::RuntimeCore>();
    const auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    const auto facade = *opened;

    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    ASSERT_TRUE(report::wait_for_project_analysis_quiescence(*facade, runtime->workers()))
        << "Loading-triggered analysis did not return to a stable idle state";
    const auto initially_loaded_functions = facade->query()->functions();
    const auto initially_loaded_symbols = facade->query()->symbols();
    /// Finds an exported function by its PE symbol address, independent of generated labels and linker layout.
    /// @param available_functions Projected functions to search for the symbol's entry address.
    /// @param available_symbols PE and analysis symbols used to resolve the exported name.
    /// @param export_name Exact exported function name to locate.
    /// @return The matching function iterator, or `end()` if the export is absent or has no address.
    const auto find_function_for_export = [](const auto& available_functions, const auto& available_symbols,
                                             std::string_view export_name) {
        for (const auto& symbol : available_symbols) {
            // Only an address-bearing symbol that resolves to a projected function can identify this fixture target.
            if (symbol.name != export_name || !symbol.address)
                continue;
            const auto entry = symbol.address->offset;
            const auto function = std::ranges::find_if(
                available_functions, [entry](const auto& candidate) { return candidate.key.entry.offset == entry; });
            if (function != available_functions.end())
                return function;
        }
        return available_functions.end();
    };
    const auto initial_conditional_function =
        find_function_for_export(initially_loaded_functions, initially_loaded_symbols, "abort_path_one");
    ASSERT_NE(initial_conditional_function, initially_loaded_functions.end());
    // The PE seed must expose its branch graph before the optional legacy analysis pass runs.
    ASSERT_EQ(initial_conditional_function->blocks.size(), 3U);
    const auto entry = initial_conditional_function->key.entry.offset;
    EXPECT_EQ(initial_conditional_function->blocks[0].instruction_starts.front(), entry);
    EXPECT_GT(initial_conditional_function->blocks[1].instruction_starts.front(), entry);
    EXPECT_GT(initial_conditional_function->blocks[2].instruction_starts.front(), entry);
    ASSERT_EQ(initial_conditional_function->blocks[0].successors.size(), 2U);
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(report::wait_for_project_analysis_quiescence(*facade, runtime->workers()))
        << "Analysis-triggered hypothesis deltas did not return to a stable idle state";

    const auto functions = facade->query()->functions();
    const auto symbols = facade->query()->symbols();
    const auto engine_abort = find_function_for_export(functions, symbols, "engine_abort");
    ASSERT_NE(engine_abort, functions.end());
    ASSERT_TRUE(engine_abort->no_return) << "The promoted engine_abort prototype must suppress return flow";

    const std::array<std::string_view, 3> fixture_functions = {"abort_path_three", "engine_tick",
                                                               "update_packet_control_flags"};
    for (const auto function_name : fixture_functions) {
        const auto function = find_function_for_export(functions, symbols, function_name);
        if (function == functions.end()) {
            ADD_FAILURE() << "The real PE projection is missing exported function " << function_name;
            continue;
        }

        if (function_name == "abort_path_three") {
            // This conditional-branch fixture must survive function-event serialization and projection replay.
            ASSERT_EQ(function->blocks.size(), 3U);
            const auto entry = function->key.entry.offset;
            const auto block_start = [](const auto& block) { return block.ranges.ranges().front().start.offset; };
            EXPECT_EQ(block_start(function->blocks[0]), entry);
            EXPECT_GT(block_start(function->blocks[1]), entry);
            EXPECT_GT(block_start(function->blocks[2]), entry);
            ASSERT_EQ(function->blocks[0].successors.size(), 2U);
            EXPECT_NE(std::ranges::find(function->blocks[0].successors, function->blocks[1].id),
                      function->blocks[0].successors.end());
            EXPECT_NE(std::ranges::find(function->blocks[0].successors, function->blocks[2].id),
                      function->blocks[0].successors.end());
        }

        std::string body_ranges;
        for (const auto& range : function->body.ranges()) {
            if (!body_ranges.empty())
                body_ranges += ", ";
            body_ranges += std::to_string(range.start.offset) + "-" + std::to_string(range.end.offset);
        }
        const auto result = facade->decompile(function->key).get();
        if (!result) {
            ADD_FAILURE() << "Decompilation request failed for " << function_name << ": " << result.error().message;
            continue;
        }

        std::string diagnostics;
        for (const auto& diagnostic : result->diagnostics) {
            if (!diagnostics.empty())
                diagnostics += "\n";
            diagnostics += diagnostic.message;
        }
        EXPECT_EQ(result->status, recode::core::DecompilationStatus::complete)
            << "Function " << function_name << ": " << diagnostics << "\nBody ranges: " << body_ranges
            << "; projected instruction starts: " << std::dec << function->instruction_starts.size()
            << "\nGenerated source:\n"
            << result->c_source;
        EXPECT_FALSE(result->c_source.empty()) << "Function " << function_name;
        EXPECT_NE(result->c_source.find(';'), std::string::npos)
            << "Function " << function_name << " has no C statements:\n"
            << result->c_source;
        EXPECT_FALSE(result->raw_instructions.empty()) << "Function " << function_name;
        if (function_name == "update_packet_control_flags")
            EXPECT_NE(result->c_source.find("return"), std::string::npos) << result->c_source;
    }

    facade->close();
    runtime->shutdown();
    std::error_code error;
    std::filesystem::remove_all(project_directory, error);
    EXPECT_FALSE(error) << "Unable to remove integration project directory: " << error.message();
}

/// Verifies PDB-aligned reports, exact flow ownership, imported tail-call names and arguments, and event-store isolation.
TEST_F(NativeFunctionReportGenerationTest, FunctionReportGenerationWritesAllOracleStyleFiles) {
    // The report test selects the PDB-backed snapshot fixture; closing the shared service on every exit gives later
    // focused snapshot analyses a fresh event store instead of reusing this all-analyzer run's listing identities.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the assertion or RPC error that ended the report-generation test.
        }
    };
    // The custom deleter only closes the shared service; the non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};
    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    std::vector<const JsonValue*> selected_analyzers;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // Match the shared RPC fixture policy: DIA requires a machine-registered COM server and has separate tests.
        if (analyzer_id == "pdb-msdia")
            continue;
        analyzer_ids.emplace_back(analyzer_id);
        selected_analyzers.push_back(std::addressof(analyzer));
    }
    ASSERT_FALSE(analyzer_ids.empty()) << "The native analyzer catalog returned no selectable analyzers";

    // Ghidra searches for the matching PDB beside the PE; pass that same sidecar to the selected native profile so
    // missing function entries and names measure analyzer behavior instead of different input configuration.
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    ASSERT_EQ(analysis.at("status").string(), "completed") << analysis.stringify();

    const auto reports = service().handle("function/reports/generate", object({}));
    ASSERT_GT(reports.at("totalLocalFunctionCount").integer(), 0) << reports.stringify();
    ASSERT_EQ(reports.at("generatedFunctionCount").integer(), reports.at("totalLocalFunctionCount").integer())
        << reports.stringify();
    ASSERT_EQ(reports.at("functionOrder").string(), "entryAddressAscending");
    ASSERT_EQ(reports.at("reports").array().size(),
              static_cast<std::size_t>(reports.at("totalLocalFunctionCount").integer()));

    // The root ABI is reused for a resolved import only by one-instruction wrappers; a larger root retains the
    // independently recovered inputs to its indirect TerminateProcess call.
    const auto watson = std::ranges::find_if(reports.at("reports").array(), [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x14000299C";
    });
    ASSERT_NE(watson, reports.at("reports").array().end());
    const auto& watson_markdown = watson->at("markdown").string();
    EXPECT_NE(watson_markdown.find("TerminateProcess(xVar3,0xc0000417)"), std::string::npos) << watson_markdown;
    EXPECT_EQ(watson_markdown.find("DAT_14000c080"), std::string::npos) << watson_markdown;

    // The PE fixture stores qsort's cold body and cookie epilogue as chained unwind rows; the native report must
    // preserve them as one function, retain its separate branch-reachable regions, and avoid fragment functions.
    const auto& qsort_report = reports.at("reports").array();
    // This report depends on carrying the named PE data export into native global-symbol setup.
    const auto filler_engine_a = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140001000";
    });
    ASSERT_NE(filler_engine_a, qsort_report.end());
    const auto filler_engine_a_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{filler_engine_a->at("functionId")}}}));
    ASSERT_EQ(filler_engine_a_selected.at("generatedFunctionCount").integer(), 1)
        << filler_engine_a_selected.stringify();
    ASSERT_EQ(filler_engine_a_selected.at("reports").array().size(), 1U);
    const auto& filler_engine_a_markdown =
        filler_engine_a_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(filler_engine_a_markdown.find("engine_state = engine_state + 0x11"), std::string::npos)
        << filler_engine_a_markdown;
    EXPECT_EQ(filler_engine_a_markdown.find("DAT_140017ab4"), std::string::npos) << filler_engine_a_markdown;

    const auto qsort = std::find_if(qsort_report.begin(), qsort_report.end(), [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140002200";
    });
    ASSERT_NE(qsort, qsort_report.end());
    EXPECT_EQ(qsort->at("originalInstructionCount").integer(), 263);
    EXPECT_NE(qsort->at("markdown").string().find("- **Body address count:** `916`"), std::string::npos);
    EXPECT_NE(qsort->at("markdown").string().find(
                  "- **Body ranges:** `0x140002200-0x14000244B, 0x140002450-0x140002597`"),
              std::string::npos)
        << qsort->at("markdown").string();
    EXPECT_EQ(qsort->at("markdown").string().find("Function flows out of bounds"), std::string::npos)
        << qsort->at("markdown").string();
    EXPECT_EQ(qsort->at("markdown").string().find("halt_missing()"), std::string::npos)
        << qsort->at("markdown").string();
    const auto qsort_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{qsort->at("functionId")}}}));
    ASSERT_EQ(qsort_selected.at("generatedFunctionCount").integer(), 1) << qsort_selected.stringify();
    ASSERT_EQ(qsort_selected.at("reports").array().size(), 1U);
    const auto& qsort_selected_markdown = qsort_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(qsort_selected_markdown.find("Function flows out of bounds"), std::string::npos)
        << qsort_selected_markdown;
    EXPECT_EQ(qsort_selected_markdown.find("halt_missing()"), std::string::npos) << qsort_selected_markdown;
    const auto qsort_candidates =
        service().handle("function/candidates", object({{"functionId", qsort->at("functionId")}}));
    const auto exact_qsort_candidate = std::ranges::find_if(
        qsort_candidates.at("candidates").array(), [](const JsonValue& candidate) {
            const auto& ranges = candidate.at("bodyRanges").array();
            return ranges.size() == 2U && ranges[0].at("start").string() == "0x140002200" &&
                   ranges[0].at("endExclusive").string() == "0x14000244C" &&
                   ranges[1].at("start").string() == "0x140002450" &&
                   ranges[1].at("endExclusive").string() == "0x140002598";
        });
    EXPECT_NE(exact_qsort_candidate, qsort_candidates.at("candidates").array().end())
        << qsort_candidates.stringify();
    EXPECT_TRUE(exact_qsort_candidate != qsort_candidates.at("candidates").array().end() &&
                exact_qsort_candidate->at("eligible").boolean())
        << qsort_candidates.stringify();
    EXPECT_EQ(std::ranges::count_if(qsort_candidates.at("candidates").array(), [](const JsonValue& candidate) {
                  return candidate.at("eligible").boolean();
              }),
              1U)
        << qsort_candidates.stringify();
    EXPECT_TRUE(std::none_of(qsort_report.begin(), qsort_report.end(), [](const JsonValue& report) {
        const auto& address = report.at("entryAddress").string();
        return address == "0x140002292" || address == "0x140002578";
    }));

    // Low p-code proves this bounded mask-indexed table even though its callback entries are outside the root body.
    // A second pass must include only complete, type-compatible target bodies and preserve their return expressions.
    const auto invoke_callback = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140001290";
    });
    ASSERT_NE(invoke_callback, qsort_report.end());
    const auto invoke_callback_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{invoke_callback->at("functionId")}}}));
    ASSERT_EQ(invoke_callback_selected.at("generatedFunctionCount").integer(), 1)
        << invoke_callback_selected.stringify();
    ASSERT_EQ(invoke_callback_selected.at("reports").array().size(), 1U);
    const auto& invoke_callback_markdown = invoke_callback_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(invoke_callback_markdown.find("Function flows out of bounds"), std::string::npos)
        << invoke_callback_markdown;
    EXPECT_EQ(invoke_callback_markdown.find("halt_missing()"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2 + 0x11"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2 << 3"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("0xffa5a5a5"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("param_2"), std::string::npos) << invoke_callback_markdown;
    EXPECT_NE(invoke_callback_markdown.find("return"), std::string::npos) << invoke_callback_markdown;

    // The IAT value at this helper's first tail jump can resemble a one-entry switch table; it must not extend the
    // helper body to another function and create a synthetic out-of-bounds halt absent from the Ghidra report.
    const auto fls_get_value = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x140008A1C";
    });
    ASSERT_NE(fls_get_value, qsort_report.end());
    const auto& fls_get_value_markdown = fls_get_value->at("markdown").string();
    EXPECT_EQ(fls_get_value_markdown.find("Function flows out of bounds"), std::string::npos)
        << fls_get_value_markdown;
    EXPECT_EQ(fls_get_value_markdown.find("halt_missing()"), std::string::npos) << fls_get_value_markdown;
    const auto fls_get_value_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{fls_get_value->at("functionId")}}}));
    ASSERT_EQ(fls_get_value_selected.at("generatedFunctionCount").integer(), 1)
        << fls_get_value_selected.stringify();
    ASSERT_EQ(fls_get_value_selected.at("reports").array().size(), 1U);
    const auto& fls_get_value_selected_markdown =
        fls_get_value_selected.at("reports").array().front().at("markdown").string();
    EXPECT_EQ(fls_get_value_selected_markdown.find("halt_missing()"), std::string::npos)
        << fls_get_value_selected_markdown;

    // A read-only PE constant used as a float operand must fold to its numeric value before C rendering.
    const auto combine = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x1400010C0";
    });
    ASSERT_NE(combine, qsort_report.end());
    const auto& combine_markdown = combine->at("markdown").string();
    EXPECT_NE(combine_markdown.find("0.25"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("DAT_14000c390"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("(float)"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("(float4)"), std::string::npos) << combine_markdown;
    EXPECT_EQ(combine_markdown.find("in_XMM4"), std::string::npos) << combine_markdown;

    // Re-request the previously false-positive CRT helper through the explicit selector so this RPC path verifies
    // the corrected no-return flag and its returning instruction body against the oracle-backed function entry.
    const auto getptd = std::ranges::find_if(qsort_report, [](const JsonValue& report) {
        return report.at("entryAddress").string() == "0x1400070E8";
    });
    ASSERT_NE(getptd, qsort_report.end());
    const auto getptd_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue::Array{getptd->at("functionId")}}}));
    ASSERT_EQ(getptd_selected.at("generatedFunctionCount").integer(), 1) << getptd_selected.stringify();
    ASSERT_EQ(getptd_selected.at("reports").array().size(), 1U);
    const auto& getptd_markdown = getptd_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(getptd_markdown.find("- **Body ranges:** `0x1400070E8-0x1400070FF`"), std::string::npos);
    EXPECT_NE(getptd_markdown.find("- **No return:** `false`"), std::string::npos);

    // Select every oracle-disputed PDB procedure together so the RPC path verifies imported CodeView flags in its
    // serialized function reports, not only in the analyzer's in-memory context. The two ExitProcess callers also
    // prove that an exact imported terminal CALLIND retains its observed argument and no-return status without
    // borrowing the caller ABI.
    const std::array<std::string_view, 7> pdb_no_return_addresses{
        "0x140001890", "0x14000299C", "0x1400031E8", "0x14000327C", "0x140006138", "0x140008CA8", "0x140008D50"};
    JsonValue::Array pdb_no_return_function_ids;
    for (const std::string_view address : pdb_no_return_addresses) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        pdb_no_return_function_ids.emplace_back(report->at("functionId"));
    }
    const auto pdb_no_return_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(pdb_no_return_function_ids)}}}));
    ASSERT_EQ(pdb_no_return_selected.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(pdb_no_return_addresses.size()))
        << pdb_no_return_selected.stringify();
    for (const std::string_view address : {std::string_view{"0x140001890"}, std::string_view{"0x1400031E8"}}) {
        const auto report = std::ranges::find_if(pdb_no_return_selected.at("reports").array(), [&](const JsonValue& row) {
            return row.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, pdb_no_return_selected.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_EQ(markdown.find("Function flows out of bounds"), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("halt_missing()"), std::string::npos) << markdown;
        EXPECT_NE(markdown.find("ExitProcess("), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("ExitProcess()"), std::string::npos) << markdown;
        EXPECT_EQ(markdown.find("ExitProcess((uint8)"), std::string::npos) << markdown;
    }
    for (const std::string_view address : pdb_no_return_addresses) {
        const auto report = std::ranges::find_if(
            pdb_no_return_selected.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, pdb_no_return_selected.at("reports").array().end()) << address;
        EXPECT_NE(report->at("markdown").string().find("- **No return:** `true`"), std::string::npos) << address;
    }

    // Select the three IAT jump wrappers so reports verify the PDB ABI and the imported call's name and arguments.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view, std::string_view>, 3>
        import_stub_expectations{{
            {"0x140003C8C", "__acrt_FlsGetValue", "void_t* __cdecl __acrt_FlsGetValue(uint4 param_1)",
             "FlsGetValue(param_1)"},
            {"0x140003CA0", "__acrt_FlsSetValue", "int4 __cdecl __acrt_FlsSetValue(uint4 param_1, void_t* param_2)",
             "FlsSetValue(param_1,param_2)"},
            {"0x140003CA8", "__acrt_InitializeCriticalSectionEx",
             "int4 __cdecl __acrt_InitializeCriticalSectionEx(_RTL_CRITICAL_SECTION* param_1, uint4 param_2, "
             "uint4 param_3)", "InitializeCriticalSectionEx(param_1,param_2,param_3)"},
    }};
    JsonValue::Array import_stub_function_ids;
    for (const auto& [address, expected_name, expected_signature, expected_call] : import_stub_expectations) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        EXPECT_EQ(report->at("name").string(), expected_name);
        EXPECT_NE(report->at("markdown").string().find(std::string{"- **Signature:** `"} +
                                                        std::string{expected_signature} + "`"),
                  std::string::npos)
            << address;
        import_stub_function_ids.emplace_back(report->at("functionId"));
    }
    const auto import_stub_selected = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(import_stub_function_ids)}}}));
    ASSERT_EQ(import_stub_selected.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(import_stub_expectations.size()))
        << import_stub_selected.stringify();
    for (const auto& [address, expected_name, expected_signature, expected_call] : import_stub_expectations) {
        const auto report = std::ranges::find_if(
            import_stub_selected.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, import_stub_selected.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(expected_call), std::string::npos) << address << "\n" << markdown;
        EXPECT_EQ(markdown.find("WARNING: Treating indirect jump as call"), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find("- **Calling convention:** `__cdecl`"), std::string::npos) << address;
        EXPECT_NE(markdown.find(std::string{"# Function `"} + std::string{expected_name} + "` at `" +
                                std::string{address} + "`"),
                  std::string::npos)
            << address;
        EXPECT_NE(markdown.find("- **Function kind:** `ordinary`"), std::string::npos) << address;
        EXPECT_NE(markdown.find("- **Thunk:** `false`"), std::string::npos) << address;
        EXPECT_NE(markdown.find(std::string{"- **Body ranges:** `"} + std::string{address} + "-" +
                                (address == "0x140003C8C" ? "0x140003C92" :
                                 address == "0x140003CA0" ? "0x140003CA6" : "0x140003CAE") + "`"),
                  std::string::npos)
            << address;
    }

    // Re-generate the representative member reports through the public RPC selector so tests compare persisted,
    // canonical prototypes rather than only the temporary analyzer context. Function identifiers stay unqualified;
    // PDB namespaces remain explicit in report metadata and receiver types.
    constexpr std::array<std::tuple<std::string_view, std::string_view, std::string_view, std::string_view>, 3>
        member_signature_expectations{{
            {"0x140001070", "add", "Calculator",
             "int4 __thiscall add(demangle_fixture::Calculator* this, int4 param_1, int4 param_2)"},
            {"0x140001E90", "Asset", "Asset", "engine::Asset* __thiscall Asset(engine::Asset* this, uint4 param_1)"},
            {"0x140002090", "kind", "Entity", "int1* __thiscall kind(engine::Entity* this)"},
        }};
    JsonValue::Array member_function_ids;
    for (const auto& [address, expected_name, receiver_type, expected_signature] : member_signature_expectations) {
        static_cast<void>(receiver_type);
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        EXPECT_NE(report->at("name").string().find(expected_name), std::string::npos) << address;
        EXPECT_NE(report->at("markdown").string().find(std::string{"- **Signature:** `"} +
                                                        std::string{expected_signature} + "`"),
                  std::string::npos)
            << address;
        member_function_ids.emplace_back(report->at("functionId"));
    }
    const auto member_reports = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(member_function_ids)}}}));
    ASSERT_EQ(member_reports.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(member_signature_expectations.size()))
        << member_reports.stringify();
    for (const auto& [address, expected_name, receiver_type, expected_signature] : member_signature_expectations) {
        const auto report = std::ranges::find_if(
            member_reports.at("reports").array(), [&](const JsonValue& candidate) {
                return candidate.at("entryAddress").string() == address;
            });
        ASSERT_NE(report, member_reports.at("reports").array().end()) << address;
        const auto& markdown = report->at("markdown").string();
        EXPECT_NE(markdown.find(std::string{"# Function `"} + std::string{expected_name}), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(std::string{"- **Signature:** `"} + std::string{expected_signature} + "`"),
                  std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find("- **Calling convention:** `__thiscall`"), std::string::npos)
            << address << "\n" << markdown;
        EXPECT_NE(markdown.find(std::string{receiver_type} + "* this"), std::string::npos)
            << address << "\n" << markdown;
        const auto decompiled = markdown.find("## Decompiled C");
        ASSERT_NE(decompiled, std::string::npos) << address;
        const auto c_body = std::string_view{markdown}.substr(decompiled);
        if (address == "0x140001070")
            EXPECT_NE(c_body.find("param_1 + param_2"), std::string_view::npos) << markdown;
        else if (address == "0x140001E90")
            EXPECT_NE(c_body.find("return this;"), std::string_view::npos) << markdown;
        else
            // The literal-string recovery should render the entity name directly instead of an integer pointer cast.
            EXPECT_NE(c_body.find("return \"Entity\";"), std::string_view::npos) << markdown;
    }

    // The imported PDB prototype now identifies update_entity's second parameter, allowing the indirect virtual
    // damage call to retain both the object receiver and its value while the later kind call retains its receiver.
    const auto update_entity_seed = std::ranges::find_if(qsort_report, [](const JsonValue& candidate) {
        return candidate.at("entryAddress").string() == "0x1400012B0";
    });
    ASSERT_NE(update_entity_seed, qsort_report.end());
    const auto update_entity_selected = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue{JsonValue::Array{update_entity_seed->at("functionId")}}}}));
    ASSERT_EQ(update_entity_selected.at("generatedFunctionCount").integer(), 1);
    ASSERT_EQ(update_entity_selected.at("reports").array().size(), 1U);
    const auto& update_entity_markdown = update_entity_selected.at("reports").array().front().at("markdown").string();
    EXPECT_NE(update_entity_markdown.find(
                  "- **Signature:** `int4 __cdecl update_entity(engine::Entity* param_1, int4 param_2)`"),
              std::string::npos)
        << update_entity_markdown;
    const auto update_entity_c_start = update_entity_markdown.find("## Decompiled C");
    ASSERT_NE(update_entity_c_start, std::string::npos) << update_entity_markdown;
    const auto update_entity_c = std::string_view{update_entity_markdown}.substr(update_entity_c_start);
    const auto damage_call_start = update_entity_c.find("iVar1 = ");
    ASSERT_NE(damage_call_start, std::string_view::npos) << update_entity_c;
    const auto damage_call_end = update_entity_c.find(';', damage_call_start);
    ASSERT_NE(damage_call_end, std::string_view::npos) << update_entity_c;
    const auto damage_call = update_entity_c.substr(damage_call_start, damage_call_end - damage_call_start);
    EXPECT_NE(damage_call.find(")(param_1,"), std::string_view::npos) << damage_call;
    EXPECT_NE(damage_call.find("CONCAT44("), std::string_view::npos) << damage_call;
    EXPECT_NE(damage_call.find(",param_2))"), std::string_view::npos) << damage_call;
    const auto kind_call_start = update_entity_c.find("pcVar2 = ", damage_call_end);
    ASSERT_NE(kind_call_start, std::string_view::npos) << update_entity_c;
    const auto kind_call_end = update_entity_c.find(';', kind_call_start);
    ASSERT_NE(kind_call_end, std::string_view::npos) << update_entity_c;
    const auto kind_call = update_entity_c.substr(kind_call_start, kind_call_end - kind_call_start);
    EXPECT_NE(kind_call.find("(param_1)"), std::string_view::npos) << kind_call;

    // Re-request only abort's affected call chain so the regression checks the RPC selector path and its oracle-visible
    // boundaries after no-return analysis has repaired previously truncated callers.
    const std::array<std::string_view, 4> abort_chain_addresses{
        "0x140002B38", "0x140003288", "0x1400032D0", "0x140003A60"};
    JsonValue::Array abort_chain_function_ids;
    for (const std::string_view address : abort_chain_addresses) {
        const auto report = std::ranges::find_if(qsort_report, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        ASSERT_NE(report, qsort_report.end()) << address;
        abort_chain_function_ids.emplace_back(report->at("functionId"));
    }
    const auto abort_chain = service().handle(
        "function/reports/generate", object({{"functionIds", JsonValue{std::move(abort_chain_function_ids)}}}));
    ASSERT_EQ(abort_chain.at("generatedFunctionCount").integer(),
              static_cast<std::int64_t>(abort_chain_addresses.size()))
        << abort_chain.stringify();
    const auto& abort_chain_reports = abort_chain.at("reports").array();
    // The selected response is ordered by address, making each exact body assertion independent of request order.
    const auto selected_report_at = [&](std::string_view address) -> const JsonValue* {
        const auto report = std::ranges::find_if(abort_chain_reports, [&](const JsonValue& candidate) {
            return candidate.at("entryAddress").string() == address;
        });
        return report == abort_chain_reports.end() ? nullptr : std::addressof(*report);
    };
    const auto abort_report = selected_report_at("0x140002B38");
    ASSERT_NE(abort_report, nullptr);
    const auto& abort_markdown = abort_report->at("markdown").string();
    EXPECT_GE(abort_report->at("originalInstructionCount").integer(), 20);
    const bool oracle_abort_range = abort_markdown.find("0x140002B38-0x140002B8C") != std::string::npos;
    const bool includes_exit_trap_padding = abort_markdown.find("0x140002B38-0x140002B8D") != std::string::npos;
    EXPECT_TRUE(oracle_abort_range || includes_exit_trap_padding) << abort_markdown;
    // Require every oracle instruction; the only currently accepted extension is one INT3 byte after the unresolved _exit wrapper.
    const std::array<std::string_view, 20> oracle_abort_instruction_addresses{
        "0x140002B38", "0x140002B3C", "0x140002B41", "0x140002B44", "0x140002B46", "0x140002B4B",
        "0x140002B50", "0x140002B57", "0x140002B59", "0x140002B5E", "0x140002B64", "0x140002B66",
        "0x140002B68", "0x140002B6D", "0x140002B6F", "0x140002B75", "0x140002B7A", "0x140002B7E",
        "0x140002B83", "0x140002B88"};
    for (const std::string_view address : oracle_abort_instruction_addresses) {
        const auto heading = std::string{"### `"} + std::string{address} + "` ";
        EXPECT_NE(abort_markdown.find(heading), std::string::npos) << address;
    }
    const auto guarded_call_report = selected_report_at("0x140003288");
    ASSERT_NE(guarded_call_report, nullptr);
    EXPECT_EQ(guarded_call_report->at("originalInstructionCount").integer(), 21);
    EXPECT_NE(guarded_call_report->at("markdown").string().find(
                  "- **Body ranges:** `0x140003288-0x1400032CF`"),
              std::string::npos);
    EXPECT_NE(guarded_call_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);
    const auto handler_report = selected_report_at("0x1400032D0");
    ASSERT_NE(handler_report, nullptr);
    EXPECT_EQ(handler_report->at("originalInstructionCount").integer(), 12);
    EXPECT_NE(handler_report->at("markdown").string().find(
                  "- **Body ranges:** `0x1400032D0-0x1400032FD`"),
              std::string::npos);
    EXPECT_NE(handler_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);
    const auto unlock_report = selected_report_at("0x140003A60");
    ASSERT_NE(unlock_report, nullptr);
    EXPECT_EQ(unlock_report->at("originalInstructionCount").integer(), 5);
    EXPECT_NE(unlock_report->at("markdown").string().find("- **No return:** `false`"), std::string::npos);

    // Explicit selectors are ordered by function entry, not by caller array order, before applying the limit.
    const auto& first_page = reports.at("reports").array();
    const auto selected = service().handle(
        "function/reports/generate",
        object({{"functionIds", JsonValue::Array{first_page[1].at("functionId"), first_page[0].at("functionId")}},
                {"limit", std::int64_t{1}}}));
    ASSERT_EQ(selected.at("generatedFunctionCount").integer(), 1);
    EXPECT_EQ(selected.at("reports").array().front().at("functionId").string(),
              first_page[0].at("functionId").string());

    const auto report_directory = std::filesystem::path{RECODE_INTEGRATION_ROOT} / "tests" / "integration" / "reports" /
                                  "native-function-report-generation";
    std::error_code filesystem_error;
    std::filesystem::create_directories(report_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << "Could not create report directory: " << filesystem_error.message();

    // Remove only prior function documents owned by this test so stale addresses cannot look like current output.
    for (std::filesystem::directory_iterator entry{report_directory, filesystem_error}, end;
         !filesystem_error && entry != end; entry.increment(filesystem_error)) {
        if (!entry->is_regular_file(filesystem_error) || filesystem_error)
            break;
        const auto filename = entry->path().filename().string();
        if (filename.starts_with("FUN_") && entry->path().extension() == ".md") {
            std::filesystem::remove(entry->path(), filesystem_error);
            if (filesystem_error)
                break;
        }
    }
    ASSERT_FALSE(filesystem_error) << "Could not prepare report directory: " << filesystem_error.message();

    const auto workspace = service().handle("workspace/load", object({}));
    const auto& image = workspace.at("image");
    std::size_t instruction_total{};
    std::size_t pcode_total{};
    std::ostringstream summary;
    summary << "# Native function report generation\n\n"
            << "## Input and analysis\n\n"
            << "- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`\n"
            << "- Architecture: `" << image.at("architecture").string() << "`\n"
            << "- Image base: `" << image.at("imageBase").string() << "`\n"
            << "- Image end: `" << image.at("imageEnd").string() << "`\n"
            << "- Backend version: `" << workspace.at("backendVersion").string() << "`\n"
            << "- Analysis status: `" << analysis.at("status").string() << "`\n"
            << "- Local functions in project: `" << reports.at("totalLocalFunctionCount").integer() << "`\n"
            << "- Reports generated: `" << reports.at("generatedFunctionCount").integer() << "`\n"
            << "- Function order: entry address ascending\n"
            << "- Explicit per-analyzer settings: `pdb-universal.pdbPath` uses the adjacent fixture PDB; other analyzer "
               "catalog defaults apply\n"
            << "- `pdb-msdia` was omitted because it requires machine-registered DIA COM and has dedicated tests.\n\n"
            << "## Selected analyzers\n\n";
    for (const auto* analyzer : selected_analyzers) {
        summary << "- `" << analyzer->at("id").string() << "` - " << analyzer->at("name").string() << "\n";
        for (const auto& setting : analyzer->at("settings").array())
            summary << "  - `" << setting.at("id").string() << "` default: `"
                    << setting.at("defaultValue").stringify() << "`\n";
    }

    summary << "\n## Generated functions\n\n"
            << "| # | Name | Entry address | Original instructions | P-code operations | Report |\n"
            << "| ---: | --- | --- | ---: | ---: | --- |\n";
    std::uint64_t previous_entry{};
    bool first_report = true;
    for (std::size_t index = 0; index < reports.at("reports").array().size(); ++index) {
        const auto& report = reports.at("reports").array()[index];
        const auto address = report.at("entryAddress").string();
        const auto numeric_entry = std::stoull(address, nullptr, 0);
        ASSERT_TRUE(first_report || previous_entry < numeric_entry)
            << "Function report order does not match PyGhidra address ordering: " << address;
        first_report = false;
        previous_entry = numeric_entry;

        const auto filename = std::format("FUN_{:X}.md", numeric_entry);
        const auto markdown = report.at("markdown").string();
        EXPECT_NE(markdown.find("# Function "), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Function information"), std::string::npos) << filename;
        EXPECT_EQ(markdown.find("Memory blocks"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Call relationships"), std::string::npos) << filename;
        // Summary counts stay outside the expandable edge lists so report previews can validate graph cardinality.
        const auto call_relationship_details = markdown.find("<details>", markdown.find("## Call relationships"));
        ASSERT_NE(call_relationship_details, std::string::npos) << filename;
        const auto called_function_count = markdown.find("- **Called functions:**", markdown.find("## Call relationships"));
        const auto calling_function_count = markdown.find("- **Calling functions:**", markdown.find("## Call relationships"));
        EXPECT_NE(called_function_count, std::string::npos) << filename;
        EXPECT_NE(calling_function_count, std::string::npos) << filename;
        EXPECT_LT(called_function_count, call_relationship_details) << filename;
        EXPECT_LT(calling_function_count, call_relationship_details) << filename;
        EXPECT_NE(markdown.find("<summary>Show called and calling functions</summary>"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("### Functions called"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("### Calling functions"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("<details>"), std::string::npos) << filename;
        EXPECT_NE(markdown.find("## Decompiled C"), std::string::npos) << filename;
        EXPECT_EQ(markdown.find("**Comment:**"), std::string::npos) << filename;
        // The fixture's first address-ordered function is called by a later local function with a separate report path.
        if (address == "0x140001000")
            EXPECT_NE(markdown.find("[FUN_140001C30.md](FUN_140001C30.md)"), std::string::npos) << filename;

        const auto report_path = report_directory / filename;
        std::ofstream output{report_path, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << "Could not open report file: " << report_path.string();
        output.write(markdown.data(), static_cast<std::streamsize>(markdown.size()));
        output.close();
        ASSERT_TRUE(output) << "Could not finish report file: " << report_path.string();

        instruction_total += static_cast<std::size_t>(report.at("originalInstructionCount").integer());
        pcode_total += static_cast<std::size_t>(report.at("pcodeOperationCount").integer());
        summary << "| " << index + 1U << " | `" << report.at("name").string() << "` | `" << address << "` | "
                << report.at("originalInstructionCount").integer() << " | "
                << report.at("pcodeOperationCount").integer() << " | [`" << filename << "`](" << filename << ") |\n";
    }
    summary << "\n- Original instructions across these reports: `" << instruction_total << "`\n"
            << "- P-code operations across these reports: `" << pcode_total << "`\n"
            << "- Call-relationship links to functions outside this generated report set are marked as not included.\n"
            << "- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.\n"
            << "- The function Markdown is generated by the native backend and is intended for direct comparison with "
               "the corresponding PyGhidra oracle files.\n";

    const auto summary_path = report_directory / "SUMMARY.md";
    const auto summary_text = summary.str();
    std::ofstream summary_output{summary_path, std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(summary_output) << "Could not open summary file: " << summary_path.string();
    summary_output.write(summary_text.data(), static_cast<std::streamsize>(summary_text.size()));
    summary_output.close();
    ASSERT_TRUE(summary_output) << "Could not finish summary file: " << summary_path.string();
}


} // namespace
} // namespace recode::tests::integration
