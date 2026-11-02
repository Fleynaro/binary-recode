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
import recode.test_report_snapshots;
import std;

namespace recode::tests::integration {
namespace {

using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;

/// Normalizes the same-width integer spellings observed for one Windows x64 state-management call argument.
/// The generated report stays raw in the build tree; only the golden comparison uses this canonical spelling.
[[nodiscard]] std::string normalize_state_management_argument_cast(std::string_view report) {
    constexpr std::string_view signed_cast{"__crt_state_management::value(0x140017ad0,(int8)param_6)"};
    constexpr std::string_view unsigned_cast{"__crt_state_management::value(0x140017ad0,(uint8)param_6)"};
    constexpr std::string_view canonical_call{"__crt_state_management::value(0x140017ad0,param_6)"};
    std::string normalized{report};
    for (const std::string_view spelling : {signed_cast, unsigned_cast}) {
        std::size_t position{};
        while ((position = normalized.find(spelling, position)) != std::string::npos) {
            normalized.replace(position, spelling.size(), canonical_call);
            position += canonical_call.size();
        }
    }
    return normalized;
}

/// Stabilizes equivalent frame-handler ABI spellings that depend on which parallel decompile worker first persisted
/// a callee's recovered ABI. Both forms are retained across scheduler orderings.
[[nodiscard]] std::string normalize_frame_handler_report_abi_spelling(std::string_view report) {
    const std::array<std::pair<std::string_view, std::string_view>, 5> call_spellings{{
        {"__FrameHandler3::StateFromIp((int8)param_5,(int8)param_4,param_4->TargetIp)",
         "__FrameHandler3::StateFromIp(param_5,param_4,param_4->TargetIp)"},
        {"__FrameHandler3::GetHandlerSearchState(param_2,param_4,(int8)param_5)",
         "__FrameHandler3::GetHandlerSearchState(param_2,param_4,param_5)"},
        {"__FrameHandler3::FrameUnwindToState(param_2,param_4,(int8)param_5,iVar1)",
         "__FrameHandler3::FrameUnwindToState(param_2,param_4,param_5,iVar1)"},
        {"__FrameHandler3::ExecutionInCatch(param_4,(int8)param_5)",
         "__FrameHandler3::ExecutionInCatch(param_4,param_5)"},
        {"__FrameHandler3::FrameUnwindToEmptyState(param_2,param_4,(int8)param_5)",
         "__FrameHandler3::FrameUnwindToEmptyState(param_2,param_4,param_5)"},
    }};
    std::string normalized{report};
    for (const auto& [cast_call, uncast_call] : call_spellings) {
        std::size_t position{};
        while ((position = normalized.find(cast_call, position)) != std::string::npos) {
            normalized.replace(position, cast_call.size(), uncast_call);
            position += uncast_call.size();
        }
    }
    const auto replace_all = [&normalized](std::string_view recovered, std::string_view canonical) {
        std::size_t position{};
        while ((position = normalized.find(recovered, position)) != std::string::npos) {
            normalized.replace(position, recovered.size(), canonical);
            position += canonical.size();
        }
    };
    replace_all("bool ExecutionInCatch(undefined8 param_1, int8 param_2)",
                "bool ExecutionInCatch(undefined8 param_1, undefined8 param_2)");
    replace_all("bool __FrameHandler3::ExecutionInCatch(undefined8 param_1,int8 param_2)",
                "bool __FrameHandler3::ExecutionInCatch(undefined8 param_1,undefined8 param_2)");
    replace_all("void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, int8 param_3)",
                "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, undefined8 param_3)");
    replace_all("void __FrameHandler3::FrameUnwindToEmptyState(undefined8 param_1,undefined8 param_2,int8 param_3)\n",
                "void __FrameHandler3::FrameUnwindToEmptyState\n"
                "               (undefined8 param_1,undefined8 param_2,undefined8 param_3)\n");
    constexpr std::string_view recovered_execution_in_catch_body{R"(  int4 iVar1;
  int8 iVar2;

  iVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,iVar1);
)"};
    constexpr std::string_view canonical_execution_in_catch_body{R"(  undefined4 xVar1;
  int8 iVar2;

  xVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);
  iVar2 = __FrameHandler3::CatchTryBlock(param_2,xVar1);
)"};
    replace_all(recovered_execution_in_catch_body, canonical_execution_in_catch_body);
    constexpr std::string_view recovered_frame_unwind_body{R"(  int4 iVar1;
  undefined8 xVar2;
  int8 iVar3;
  undefined4 xVar4;

  xVar2 = __FrameHandler3::GetEstablisherFrame();
  iVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar3 = __FrameHandler3::CatchTryBlock(param_3,iVar1);
  if (iVar3 == 0) {
    xVar4 = 0xffffffff;
  }
  else {
    xVar4 = *(undefined4 *)(iVar3 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar2,param_2,param_3,xVar4);
)"};
    constexpr std::string_view canonical_frame_unwind_body{R"(  undefined4 xVar1;
  int8 iVar2;
  undefined8 xVar3;

  xVar3 = __FrameHandler3::GetEstablisherFrame();
  xVar1 = __FrameHandler3::StateFromControlPc(param_3,param_2);
  iVar2 = __FrameHandler3::CatchTryBlock(param_3,xVar1);
  if (iVar2 == 0) {
    xVar1 = 0xffffffff;
  }
  else {
    xVar1 = *(undefined4 *)(iVar2 + 4);
  }
  __FrameHandler3::FrameUnwindToState(xVar3,param_2,param_3,xVar1);
)"};
    replace_all(recovered_frame_unwind_body, canonical_frame_unwind_body);
    return normalized;
}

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

    /// Explicitly materializes every indexed internal function before comparing its report with oracle snapshots.
    /// @return A refreshed generated-source inventory after queued dependency refresh and decompilation work drains.
    /// @throws std::runtime_error If indexing or queued decompilation fails or remains active past five minutes.
    [[nodiscard]] recode::runtime::rpc::JsonValue wait_for_generated_source_tree() {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::minutes{5};
        auto queue_status = service().handle("taskQueue/status", object({}));
        while (!queue_status.at("decompilationWork").at("ready").boolean() &&
               std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
            queue_status = service().handle("taskQueue/status", object({}));
        }
        if (!queue_status.at("decompilationWork").at("ready").boolean())
            throw std::runtime_error("Function indexing did not complete before report generation: " +
                                     queue_status.stringify());

        if (queue_status.at("decompilationWork").at("pendingFunctions").integer() > 0) {
            const auto started = service().handle("taskQueue/startDecompileAll", object({}));
            const auto task_id = started.at("taskId").integer();
            bool run_completed{};
            while (std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(std::chrono::milliseconds{50});
                queue_status = service().handle("taskQueue/status", object({}));
                const auto& task = queue_status.at("projectDecompilationTask");
                if (!task.is_object() || task.at("taskId").integer() != task_id)
                    throw std::runtime_error("Project decompilation coordinator disappeared before report generation");
                const auto runs = service().handle(
                    "taskQueue/runs", object({{"taskId", task_id}, {"limit", std::int64_t{20}}}));
                const auto& run_rows = runs.at("runs").array();
                const auto run = std::ranges::find_if(run_rows, [&](const auto& candidate) {
                    return candidate.at("runId").integer() == task.at("currentRunId").integer();
                });
                if (run == run_rows.end())
                    continue;
                const auto run_state = run->at("status").string();
                if (run_state == "completed") {
                    run_completed = true;
                    break;
                }
                if (run_state == "failed" || run_state == "cancelled" || run_state == "superseded")
                    throw std::runtime_error("Project decompilation failed before report generation: " +
                                             run->stringify());
            }
            if (!run_completed)
                throw std::runtime_error("Project decompilation did not complete before report generation: " +
                                         queue_status.stringify());
        }

        // The project-wide coordinator waits for its function pages, but dependency-fanout tasks are separate queue
        // rows. Let those indexed refreshes finish before reading reports so a caller cannot be compared while one
        // of its callees is still publishing a recovered prototype.
        while (std::chrono::steady_clock::now() < deadline) {
            queue_status = service().handle("taskQueue/status", object({}));
            const auto& counts = queue_status.at("counts");
            if (counts.at("pending").integer() == 0 && counts.at("running").integer() == 0 &&
                counts.at("retryWait").integer() == 0)
                break;
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        const auto& drained_counts = queue_status.at("counts");
        if (drained_counts.at("pending").integer() != 0 || drained_counts.at("running").integer() != 0 ||
            drained_counts.at("retryWait").integer() != 0)
            throw std::runtime_error("Project source queue did not drain before report generation: " +
                                     queue_status.stringify());
        if (queue_status.at("decompilationWork").at("pendingFunctions").integer() != 0)
            throw std::runtime_error("Function source coverage remained incomplete before report generation: " +
                                     queue_status.stringify());

        return service().handle(
            "source/tree", recode::runtime::rpc::object({{"backgroundGeneration", true}}));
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
    // CFG ownership is durable through each block range; instruction_starts is intentionally a transient cache.
    const auto block_start = [](const auto& block) { return block.ranges.ranges().front().start.offset; };
    for (const auto& block : initial_conditional_function->blocks)
        ASSERT_FALSE(block.ranges.ranges().empty()) << "A persisted CFG block must own at least one address range";
    EXPECT_EQ(block_start(initial_conditional_function->blocks[0]), entry);
    EXPECT_GT(block_start(initial_conditional_function->blocks[1]), entry);
    EXPECT_GT(block_start(initial_conditional_function->blocks[2]), entry);
    ASSERT_EQ(initial_conditional_function->blocks[0].successors.size(), 2U);
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);
    ASSERT_TRUE(report::wait_for_project_analysis_quiescence(*facade, runtime->workers()))
        << "Analysis-triggered analysis deltas did not return to a stable idle state";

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

TEST(ReportSnapshotCanonicalizationTest, SameWidthStateManagementArgumentCastsNormalizeConsistently) {
    constexpr std::string_view with_cast{
        "__crt_state_management::value(0x140017ad0,(int8)param_6)"};
    constexpr std::string_view without_cast{
        "__crt_state_management::value(0x140017ad0,param_6)"};
    EXPECT_EQ(normalize_state_management_argument_cast(with_cast),
              normalize_state_management_argument_cast(without_cast));
    EXPECT_EQ(normalize_state_management_argument_cast("other_call((int8)param_6)"),
              "other_call((int8)param_6)");
}

TEST(ReportSnapshotCanonicalizationTest, FrameHandlerAbiSpellingsNormalizeConsistently) {
    constexpr std::string_view recovered{
        "bool ExecutionInCatch(undefined8 param_1, int8 param_2)\n"
        "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, int8 param_3)\n"
        "__FrameHandler3::ExecutionInCatch(param_4,(int8)param_5)\n"
        "  int4 iVar1;\n"
        "  int8 iVar2;\n\n"
        "  iVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);\n"
        "  iVar2 = __FrameHandler3::CatchTryBlock(param_2,iVar1);\n"};
    constexpr std::string_view canonical{
        "bool ExecutionInCatch(undefined8 param_1, undefined8 param_2)\n"
        "void_t FrameUnwindToEmptyState(undefined8 param_1, undefined8 param_2, undefined8 param_3)\n"
        "__FrameHandler3::ExecutionInCatch(param_4,param_5)\n"
        "  undefined4 xVar1;\n"
        "  int8 iVar2;\n\n"
        "  xVar1 = __FrameHandler3::StateFromControlPc(param_2,param_1);\n"
        "  iVar2 = __FrameHandler3::CatchTryBlock(param_2,xVar1);\n"};
    EXPECT_EQ(normalize_frame_handler_report_abi_spelling(recovered), canonical);
}

/// Verifies the complete native function-report set by comparing generated Markdown snapshots with their baselines.
TEST_F(NativeFunctionReportGenerationTest, FunctionReportGenerationWritesAllOracleStyleFiles) {
    // Closing the shared service on every exit gives later focused analyses a fresh event store and listing identity.
    const auto close_shared_project = [this](void*) noexcept {
        try {
            if (service().handle("project/status", object({})).at("state").string() == "open")
                static_cast<void>(service().handle("project/close", object({})));
        } catch (...) {
            // Cleanup must not hide the report comparison failure that ended the test.
        }
    };
    // The custom deleter only closes the shared service; this non-null fixture pointer is a borrowed lifetime token.
    const std::unique_ptr<void, decltype(close_shared_project)> close_shared_project_on_exit{this,
                                                                                           close_shared_project};

    const auto catalog = service().handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    std::vector<const JsonValue*> selected_analyzers;
    for (const auto& analyzer : catalog.array()) {
        const auto& analyzer_id = analyzer.at("id").string();
        // DIA needs a machine-registered COM server, so this deterministic run uses the portable analyzer profile.
        if (analyzer_id == "pdb-msdia")
            continue;
        analyzer_ids.emplace_back(analyzer_id);
        selected_analyzers.push_back(std::addressof(analyzer));
    }

    // Use the fixture's adjacent PDB so report snapshots cover the same input configuration across analyzer runs.
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    const auto analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()}})}})}}));
    static_cast<void>(wait_for_generated_source_tree());
    const auto reports = service().handle("function/reports/generate", object({}));
    const auto workspace = service().handle("workspace/load", object({}));
    const auto& image = workspace.at("image");

    const auto repository_root = std::filesystem::path{RECODE_INTEGRATION_ROOT};
    const auto generated_directory = std::filesystem::path{RECODE_INTEGRATION_NATIVE_REPORT_PATH};
    const auto snapshot_directory = repository_root / "tests" / "integration" / "reports" /
                                    "native-function-report-generation";
    std::size_t instruction_total{};
    std::size_t pcode_total{};
    std::ostringstream summary;
    summary << "# Native function report generation\n\n"
            << "## Input and analysis\n\n"
            << "- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`\n"
            << "- Architecture: `" << image.at("architecture").string() << "`\n"
            << "- Image base: `" << image.at("preferredImageBase").string() << "`\n"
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
    for (std::size_t index = 0; index < reports.at("reports").array().size(); ++index) {
        const auto& report = reports.at("reports").array()[index];
        const auto& address = report.at("entryAddress").string();
        const auto filename = std::format("FUN_{:X}.md", std::stoull(address, nullptr, 0));
        const auto& markdown = report.at("markdown").string();
        const auto normalizer = filename == "FUN_1400028C4.md"
                                    ? &normalize_state_management_argument_cast
                                    : (filename == "FUN_1400063F4.md" || filename == "FUN_140006420.md" ||
                                       filename == "FUN_1400076EC.md" || filename == "FUN_140007F20.md")
                                          ? &normalize_frame_handler_report_abi_spelling
                                          : recode::tests::report_snapshots::SnapshotTextNormalizer{};
        const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(
            generated_directory / filename, snapshot_directory / filename, markdown, normalizer);
        EXPECT_TRUE(comparison.success) << comparison.message;
        if (comparison.snapshot_written)
            std::cout << comparison.message << '\n';

        instruction_total += static_cast<std::size_t>(report.at("originalInstructionCount").integer());
        pcode_total += static_cast<std::size_t>(report.at("pcodeOperationCount").integer());
        summary << "| " << index + 1U << " | `" << report.at("name").string() << "` | `" << address << "` | "
                << report.at("originalInstructionCount").integer() << " | "
                << report.at("pcodeOperationCount").integer() << " | [`" << filename << "`](" << filename
                << ") |\n";
    }
    summary << "\n- Original instructions across these reports: `" << instruction_total << "`\n"
            << "- P-code operations across these reports: `" << pcode_total << "`\n"
            << "- Call-relationship links to functions outside this generated report set are marked as not included.\n"
            << "- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.\n"
            << "- The function Markdown is generated by the native backend and is intended for direct comparison with "
               "the corresponding PyGhidra oracle files.\n";

    const auto summary_comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_directory / "SUMMARY.md", snapshot_directory / "SUMMARY.md", summary.str());
    EXPECT_TRUE(summary_comparison.success) << summary_comparison.message;
    if (summary_comparison.snapshot_written)
        std::cout << summary_comparison.message << '\n';
}


} // namespace
} // namespace recode::tests::integration
