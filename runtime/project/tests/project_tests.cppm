// Module purpose: This module verifies project-session loading, analysis, mutation, and lifecycle behavior so event history and owned resources remain consistent.
module;

#include <gtest/gtest.h>

export module recode.runtime.project.tests;

import recode.core;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.runtime.workers.pool;
import std;

namespace recode::runtime::project::tests {
namespace {

/// Creates a deterministic copy-on-test project path under the platform temp directory.
[[nodiscard]] std::filesystem::path test_directory() {
    const auto path = std::filesystem::temp_directory_path() / "recode-end-to-end-project";
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

/// Exercises opening, PE loading, event-backed listing materialization, analysis, and native decompilation.
TEST(ProjectRuntimeTest, RealExecutableCompletesNativePipeline) {
    const auto fixture = std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "analyzers" / "tests" /
                         "data" / "test_analyzers_integration.exe";
    const auto specification =
        std::filesystem::path(RECODE_PROJECT_FIXTURE_DIR) / "services" / "sleigh" / "specifications" / "x86-64.sla";
    ProjectConfig config;
    config.id = core::ProjectId{"end-to-end-project"};
    config.directory = test_directory();
    config.primary_artifact = core::BinaryArtifact{
        core::ArtifactId{"primary"}, "test.exe", "PE", fixture.string(), 0, "fixture", "x86-64", true};
    config.sleigh_specification = specification;
    std::shared_ptr<RuntimeCore> runtime;
    try {
        runtime = std::make_shared<RuntimeCore>(RuntimeConfig{recode::runtime::workers::WorkerPoolConfig{2, 64}});
    } catch (const std::exception& error) {
        FAIL() << "runtime construction threw: " << error.what();
        return;
    } catch (...) {
        FAIL() << "runtime construction threw an unknown exception";
        return;
    }
    core::Result<std::shared_ptr<recode::runtime::api::ProjectFacade>> facade;
    try {
        facade = recode::runtime::api::ProjectFacade::open(runtime, config);
    } catch (const std::exception& error) {
        FAIL() << "open threw: " << error.what();
        return;
    } catch (...) {
        FAIL() << "open threw an unknown exception";
        return;
    }
    ASSERT_TRUE(facade) << (facade ? "" : facade.error().message);
    core::Result<LoadSummary> loaded;
    try {
        loaded = (*facade)->load();
    } catch (const std::exception& error) {
        FAIL() << "load threw: " << error.what();
    } catch (...) {
        FAIL() << "load threw an unknown exception";
        return;
    }
    if (!loaded) {
        ADD_FAILURE() << loaded.error().message;
        return;
    }
    EXPECT_GT(loaded->memory_regions, 0U);
    EXPECT_GT(loaded->decoded_instructions, 0U);
    // Generated-source initialization may commit type records after PE load;
    // analysis must recapture the event-log revision before its start marker.
    core::DataTypeDescriptor revision_marker;
    revision_marker.id = "type.analysis_revision_marker";
    revision_marker.name = "AnalysisRevisionMarker";
    revision_marker.kind = core::DataTypeKind::structure;
    revision_marker.size = 1;
    revision_marker.alignment = 1;
    const auto marker_revision = (*facade)->upsert_data_type(revision_marker);
    ASSERT_TRUE(marker_revision) << (marker_revision ? "" : marker_revision.error().message);
    core::Result<AnalysisSummary> analyzed;
    try {
        analyzed = (*facade)->analyze();
    } catch (const std::exception& error) {
        FAIL() << "analyze threw: " << error.what();
        return;
    } catch (...) {
        FAIL() << "analyze threw an unknown exception";
        return;
    }
    if (!analyzed) {
        ADD_FAILURE() << analyzed.error().message;
        return;
    }
    const auto functions = (*facade)->query()->functions();
    ASSERT_FALSE(functions.empty());
    const auto function_instructions = (*facade)->query()->instructions_in(functions.front().body);
    ASSERT_FALSE(function_instructions.empty());
    EXPECT_TRUE(std::ranges::all_of(function_instructions, [&](const auto& instruction) {
        return functions.front().body.contains(instruction.key.address);
    }));
    const auto revision_before_rename = (*facade)->state().revision;
    const core::contracts::CommandRequest rename{
        core::CommandId{"rename-command"},
        config.id,
        core::CorrelationId{"rename-correlation"},
        std::nullopt,
        revision_before_rename,
        core::contracts::ExecutionMode::inline_mode,
        core::contracts::WorkPriority::interactive,
        core::contracts::RenameFunction{functions.front().key, "entry_renamed", "user"}};
    const auto renamed = (*facade)->execute(rename);
    ASSERT_TRUE(renamed) << (renamed ? "" : renamed.error().message);
    ASSERT_TRUE((*facade)->query()->function_at(functions.front().key.entry));
    EXPECT_EQ((*facade)->query()->function_at(functions.front().key.entry)->name, "entry_renamed");
    core::contracts::Task<core::Result<core::Decompilation>> decompiled;
    try {
        decompiled = (*facade)->decompile(functions.front().key);
    } catch (const std::exception& error) {
        FAIL() << "decompile submit threw: " << error.what();
        return;
    } catch (...) {
        FAIL() << "decompile submit threw an unknown exception";
        return;
    }
    core::Result<core::Decompilation> result;
    try {
        result = decompiled.get();
    } catch (const std::exception& error) {
        FAIL() << "decompile task threw: " << error.what();
        return;
    } catch (...) {
        FAIL() << "decompile task threw an unknown exception";
        return;
    }
    if (!result) {
        ADD_FAILURE() << result.error().message;
        return;
    }
    EXPECT_EQ(result->status, core::DecompilationStatus::complete);
    EXPECT_FALSE(result->c_source.empty());
    // RPC-facing decompilation preserves the Clang markup graph so source maps
    // can resolve a C token back to one or more machine instructions.
    EXPECT_FALSE(result->markup_nodes.empty());
    EXPECT_FALSE(result->instruction_provenance.empty());
    std::vector<core::FunctionKey> batch_keys;
    const auto batch_count = std::min<std::size_t>(5, functions.size());
    batch_keys.reserve(batch_count);
    for (std::size_t index = 0; index < batch_count; ++index)
        batch_keys.push_back(functions[index].key);
    std::vector<std::size_t> wave_sizes;
    std::vector<core::EntityId> batched_functions;
    // The two-worker runtime must emit bounded waves and retain request order across wave boundaries.
    const auto batch =
        (*facade)->decompile_batch(batch_keys, [&](std::size_t offset, std::span<const core::Decompilation> wave) {
            EXPECT_EQ(offset, batched_functions.size());
            wave_sizes.push_back(wave.size());
            for (const auto& decompilation : wave) {
                EXPECT_FALSE(decompilation.c_source.empty());
                batched_functions.push_back(decompilation.function.entity);
            }
            return core::Result<void>{};
        });
    ASSERT_TRUE(batch) << (batch ? "" : batch.error().message);
    ASSERT_EQ(batched_functions.size(), batch_keys.size());
    ASSERT_EQ(wave_sizes, (std::vector<std::size_t>{2, 2, 1}));
    for (std::size_t index = 0; index < batch_keys.size(); ++index)
        EXPECT_EQ(batched_functions[index], batch_keys[index].entity);
    (*facade)->close();
    runtime->shutdown();
    std::error_code error;
    std::filesystem::remove_all(config.directory, error);
}

} // namespace
} // namespace recode::runtime::project::tests
