// Module purpose: This module verifies end-to-end native project behavior against checked-in PE fixtures.
module;

#include <gtest/gtest.h>

export module recode.tests.integration;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.tests.integration.report;
import std;

namespace recode::tests::integration {
namespace {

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

} // namespace
} // namespace recode::tests::integration
