// Module purpose: Exercises P-Code snapshot capture, oracle execution, and debugger-session adoption through the real
// BackendService RPC dispatcher. The test uses the checked-in PE/PDB and TTD trace so generated paths, trace replay,
// VM state reconstruction, and the shared debugger registry are covered as one user-visible workflow.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.pcode_snapshot_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.json;
import std;

namespace recode::runtime::rpc::tests {
namespace {

/// Captures a fixture-local copy of the checked-in analyzer trace so the production RPC accepts it as project-owned.
/// @param project_root Temporary project root that owns the staged trace artifact.
/// @return The absolute `.run` path under the current temporary project's `recode/traces` directory.
/// @throws std::runtime_error If the fixture is absent or cannot be copied into the project.
[[nodiscard]] std::filesystem::path project_snapshot_trace(const std::filesystem::path& project_root) {
    const auto source = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
                        "services/analyzers/tests/data/test_analyzers_integration.run";
    if (!std::filesystem::is_regular_file(source))
        throw std::runtime_error("The checked-in snapshot TTD fixture is missing: " + source.string());
    const auto directory = project_root / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error)
        throw std::runtime_error("Unable to create the project trace directory: " + error.message());
    const auto destination = directory / source.filename();
    std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error);
    if (error)
        throw std::runtime_error("Unable to stage the snapshot TTD fixture: " + error.message());
    return destination;
}

/// Verifies the user-reported function can be captured through RPC, matched by the P-Code VM, and opened as a debug session.
/// The debugger's full body-range memory read must return the original instruction bytes used to build those P-Code groups.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationAndPcodeVmExecutesAndStartsDebugSession) {
// The checked-in trace requires Microsoft's Windows-only TTD replay API; other builds retain the suite with a skip.
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 1> target_names{"filler_engine_a"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_names)) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001000");
    const auto tests_directory = test_directory_for_function(function_id);
    std::error_code error;
    std::filesystem::create_directories(tests_directory, error);
    ASSERT_FALSE(error) << error.message();

    const auto trace_path = project_snapshot_trace(project_root_);
    const auto capture = service().handle(
        "traceTestSnapshot/create",
        object({{"tracePath", trace_path.string()}, {"functionId", function_id}, {"limit", std::int64_t{1}}}));
    ASSERT_EQ(capture.at("targets").array().size(), 1U) << capture.stringify();
    const auto& target = capture.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), 1) << target.stringify();
    ASSERT_EQ(target.at("snapshotFiles").array().size(), 1U) << target.stringify();

    auto snapshot_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
    // The production RPC may return a project-relative filename, so resolve it from the function's test folder.
    if (!snapshot_path.is_absolute())
        snapshot_path = tests_directory / "snapshots" / snapshot_path;
    ASSERT_TRUE(std::filesystem::is_regular_file(snapshot_path)) << snapshot_path.string();
    const auto request = object({{"functionId", function_id}, {"snapshotPath", snapshot_path.string()}});
    const auto execution = service().handle("pcodeSnapshot/test", request);
    EXPECT_TRUE(execution.at("passed").boolean()) << execution.stringify();
    EXPECT_EQ(execution.at("mismatchCount").integer(), 0) << execution.stringify();
    EXPECT_GT(execution.at("operationsExecuted").integer(), 0) << execution.stringify();

    DebugSessionCleanup cleanup{service()};
    const auto launched = service().handle("debug/pcodeSnapshot/launch", request);
    const auto session_id = launched.at("session").at("sessionId").string();
    ASSERT_FALSE(session_id.empty()) << launched.stringify();
    cleanup.track(session_id);
    EXPECT_EQ(launched.at("session").at("kind").string(), "live") << launched.stringify();
    const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_EQ(state.at("instructionPointer").string(), "0x140001000") << state.stringify();
    const auto code = service().handle(
        "debug/session/memory/read",
        object({{"sessionId", session_id}, {"address", "0x140001000"}, {"size", std::int64_t{16}}}));
    EXPECT_EQ(code.at("requestedSize").integer(), 16) << code.stringify();
    EXPECT_EQ(code.at("transferredSize").integer(), 16) << code.stringify();
    EXPECT_TRUE(code.at("complete").boolean()) << code.stringify();
    EXPECT_EQ(code.at("hexBytes").string(), "0x8b05ae6a010083c0118905a56a0100c3") << code.stringify();
#endif
}

/// Verifies the P-Code oracle executes the recorded nested call on the non-base mutual-recursion path.
/// The call-bearing invocation must come from RPC capture so this covers analyzed function code, TTD call facts,
/// snapshot hook installation, and VM control flow together.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationAndPcodeVmExecutesMutualRecursion) {
// The checked-in trace requires Microsoft's Windows-only TTD replay API; other builds retain the suite with a skip.
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 1> target_names{"mutual_alpha"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_names)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("mutual_alpha");
    const auto tests_directory = test_directory_for_function(function_id);
    std::error_code error;
    std::filesystem::create_directories(tests_directory, error);
    ASSERT_FALSE(error) << error.message();

    const auto trace_path = project_snapshot_trace(project_root_);
    const auto capture = service().handle(
        "traceTestSnapshot/create",
        object({{"tracePath", trace_path.string()}, {"functionId", function_id}, {"limit", std::int64_t{64}}}));
    ASSERT_EQ(capture.at("targets").array().size(), 1U) << capture.stringify();
    const auto& target = capture.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.stringify();
    ASSERT_GT(target.at("snapshotsCreated").integer(), 0) << target.stringify();

    std::filesystem::path recursive_snapshot_path;
    for (const auto& file : target.at("snapshotFiles").array()) {
        auto candidate = std::filesystem::path{file.string()};
        // The production RPC may return a project-relative filename, so resolve it from the function's test folder.
        if (!candidate.is_absolute())
            candidate = tests_directory / "snapshots" / candidate;
        ASSERT_TRUE(std::filesystem::is_regular_file(candidate)) << candidate.string();
        std::ifstream input{candidate, std::ios::binary};
        ASSERT_TRUE(input.is_open()) << candidate.string();
        const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(contents);
        // A non-base mutual_alpha invocation records its mutual_beta child in `calls`; base-case captures do not.
        if (!snapshot.at("calls").array().empty()) {
            recursive_snapshot_path = std::move(candidate);
            break;
        }
    }
    ASSERT_FALSE(recursive_snapshot_path.empty())
        << "The TTD trace did not produce a call-bearing mutual_alpha snapshot: " << target.stringify();

    const auto request = object({{"functionId", function_id}, {"snapshotPath", recursive_snapshot_path.string()}});
    const auto execution = service().handle("pcodeSnapshot/test", request);
    EXPECT_TRUE(execution.at("passed").boolean()) << execution.stringify();
    EXPECT_EQ(execution.at("mismatchCount").integer(), 0) << execution.stringify();
    EXPECT_GT(execution.at("operationsExecuted").integer(), 0) << execution.stringify();
#endif
}

} // namespace
} // namespace recode::runtime::rpc::tests
