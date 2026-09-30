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
    const auto fixture = root / "services" / "analyzers" / "tests" / "data" / "test_analyzers_integration.exe";
    const auto specification = root / "services" / "sleigh" / "specifications" / "x86-64.sla";
    const auto project_directory =
        std::filesystem::temp_directory_path() /
        ("recode-bitfield-fixture-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    recode::runtime::project::ProjectConfig config;
    config.id = recode::core::ProjectId{"bitfield-fixture-integration"};
    config.directory = project_directory;
    config.primary_artifact = recode::core::BinaryArtifact{recode::core::ArtifactId{"integration-input"},
                                                           "test_analyzers_integration.exe",
                                                           "PE",
                                                           fixture.string(),
                                                           0,
                                                           "fixture",
                                                           "x86-64",
                                                           true};
    config.sleigh_specification = specification;
    config.promote_legacy_analysis = true;
    auto runtime = std::make_shared<recode::runtime::project::RuntimeCore>();
    const auto opened = recode::runtime::api::ProjectFacade::open(runtime, config);
    ASSERT_TRUE(opened) << (opened ? "" : opened.error().message);
    const auto facade = *opened;

    const auto loaded = facade->load();
    ASSERT_TRUE(loaded) << (loaded ? "" : loaded.error().message);
    const auto initially_loaded_functions = facade->query()->functions();
    const auto initial_conditional_function = std::ranges::find_if(
        initially_loaded_functions, [](const auto& function) { return function.key.entry.offset == 0x1400013A0; });
    ASSERT_NE(initial_conditional_function, initially_loaded_functions.end());
    // The PE seed must expose its branch graph before the optional legacy analysis pass runs.
    ASSERT_EQ(initial_conditional_function->blocks.size(), 3U);
    EXPECT_EQ(initial_conditional_function->blocks[0].instruction_starts.front(), 0x1400013A0U);
    EXPECT_EQ(initial_conditional_function->blocks[1].instruction_starts.front(), 0x1400013AFU);
    EXPECT_EQ(initial_conditional_function->blocks[2].instruction_starts.front(), 0x1400013C3U);
    ASSERT_EQ(initial_conditional_function->blocks[0].successors.size(), 2U);
    const auto analyzed = facade->analyze();
    ASSERT_TRUE(analyzed) << (analyzed ? "" : analyzed.error().message);

    const auto functions = facade->query()->functions();
    const auto engine_abort = std::ranges::find_if(
        functions, [](const auto& candidate) { return candidate.key.entry.offset == 0x140001320; });
    ASSERT_NE(engine_abort, functions.end());
    ASSERT_TRUE(engine_abort->no_return) << "The promoted engine_abort prototype must suppress return flow";

    const std::array<std::pair<std::string_view, std::uint64_t>, 3> fixture_functions = {
        {{"abort_path_three", 0x1400013A0},
         {"engine_tick", 0x1400014B0},
         {"update_packet_control_flags", 0x140001740}}};
    for (const auto& [function_name, entry] : fixture_functions) {
        const auto function = std::ranges::find_if(
            functions, [entry](const auto& candidate) { return candidate.key.entry.offset == entry; });
        if (function == functions.end()) {
            ADD_FAILURE() << "The real PE projection is missing function " << function_name << " at 0x" << std::hex
                          << entry;
            continue;
        }

        if (entry == 0x1400013A0) {
            // This conditional-branch fixture must survive function-event serialization and projection replay as three
            // blocks.
            ASSERT_EQ(function->blocks.size(), 3U);
            const auto block_start = [](const auto& block) { return block.ranges.ranges().front().start.offset; };
            EXPECT_EQ(block_start(function->blocks[0]), 0x1400013A0U);
            EXPECT_EQ(block_start(function->blocks[1]), 0x1400013AFU);
            EXPECT_EQ(block_start(function->blocks[2]), 0x1400013C3U);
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
