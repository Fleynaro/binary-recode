// Module purpose: Exercises P-Code snapshot capture, oracle execution, and debugger-session adoption through the real
// BackendService RPC dispatcher. The test uses the checked-in PE/PDB and TTD trace so generated paths, trace replay,
// VM state reconstruction, and the shared debugger registry are covered as one user-visible workflow.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.pcode_snapshot_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.snapshot_targets;
import recode.core.debugger;
import recode.core.address;
import recode.core.address_space;
import std;

namespace recode::runtime::rpc::tests {
namespace {

/// Confirms migrated staging names can resolve the unique original executable module retained by a TTD trace.
TEST(SnapshotRuntimeEntryResolutionTest, AcceptsTheUniqueOriginalInputModuleNameForStagedBinary) {
    const std::array modules{recode::core::debugger::Module{
        .name = "test_analyzers_integration.exe",
        .path = R"(C:\capture\test_analyzers_integration.exe)",
        .base = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x7ff600000000ULL},
        .size = 0x10000U,
    }};

    const auto entry = recode::runtime::rpc::service::snapshot_targets::resolve_snapshot_runtime_entry(
        std::span<const recode::core::debugger::Module>{modules}, "migration-primary.exe",
        "test_analyzers_integration.exe", 0x2200U);

    ASSERT_TRUE(entry);
    EXPECT_EQ(*entry, (recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x7ff600002200ULL}));
}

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
    const std::array<std::string_view, 2> target_names{"filler_engine_a", "filler_engine_b"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_names)) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001000");
    const auto tests_directory = test_directory_for_function(function_id);
    std::error_code error;
    std::filesystem::create_directories(tests_directory, error);
    ASSERT_FALSE(error) << error.message();

    const auto trace_path = project_snapshot_trace(project_root_);
    const auto capture = trace_test_snapshot_create_when_ready(
        service(), object({{"tracePath", trace_path.string()}, {"functionId", function_id}, {"limit", std::int64_t{1}}}));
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
    EXPECT_EQ(code.at("hexBytes").string(), "0x8b05be8a010083c0118905b58a0100c3") << code.stringify();

    // The adjacent analyzed function is outside the selected VM body, so its zero-filled VM view must preserve its PE decode.
    const auto image = image_id();
    const auto zero_code = object({{"imageId", image}, {"address", "0x140001020"}});
    const auto zero_position = service().handle("listing/resolvePosition", zero_code).at("position").integer();
    const auto offline_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", zero_position}, {"count", std::int64_t{1}}}));
    ASSERT_EQ(offline_page.at("entries").array().size(), 1U) << offline_page.stringify();
    const auto& offline_instruction = offline_page.at("entries").array().front();
    ASSERT_EQ(offline_instruction.at("kind").string(), "instruction") << offline_instruction.stringify();
    ASSERT_TRUE(offline_instruction.at("mnemonic").string() != "ADD" &&
                offline_instruction.at("mnemonic").string() != "add") << offline_instruction.stringify();

    const auto runtime_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", zero_position},
                                  {"count", std::int64_t{1}}, {"debugSessionId", session_id}}));
    ASSERT_EQ(runtime_page.at("entries").array().size(), 1U) << runtime_page.stringify();
    const auto& zero_memory_instruction = runtime_page.at("entries").array().front();
    EXPECT_TRUE(zero_memory_instruction.at("zeroMemoryFallback").boolean()) << zero_memory_instruction.stringify();
    EXPECT_TRUE(zero_memory_instruction.at("runtimeOverlay").boolean()) << zero_memory_instruction.stringify();
    EXPECT_EQ(zero_memory_instruction.at("bytes").string(), offline_instruction.at("bytes").string());
    EXPECT_EQ(zero_memory_instruction.at("mnemonic").string(), offline_instruction.at("mnemonic").string());
    EXPECT_EQ(zero_memory_instruction.at("operands").string(), offline_instruction.at("operands").string());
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
    const auto capture = trace_test_snapshot_create_when_ready(
        service(), object({{"tracePath", trace_path.string()}, {"functionId", function_id}, {"limit", std::int64_t{64}}}));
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

/// Verifies that the RPC-captured `scale` invocation executes its LEA-derived Low P-Code and matches TTD state.
/// This specifically protects the scaled-index `INT_MULT` followed by `INT_ADD` sequence emitted for `param_1 * 3`.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationAndPcodeVmExecutesScaleLea) {
// The checked-in trace requires Microsoft's Windows-only TTD replay API; other builds retain the suite with a skip.
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    // The PDB fixture stores this static method under its qualified owner name even though its rendered listing name is `scale`.
    const std::array<std::string_view, 1> target_names{"demangle_fixture::Calculator::scale"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_names)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("demangle_fixture::Calculator::scale");
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    const auto tests_directory = test_directory_for_function(function_id);
    std::error_code error;
    std::filesystem::create_directories(tests_directory, error);
    ASSERT_FALSE(error) << error.message();

    const auto trace_path = project_snapshot_trace(project_root_);
    const auto capture = trace_test_snapshot_create_when_ready(
        service(), object({{"tracePath", trace_path.string()}, {"functionId", function_id}, {"limit", std::int64_t{64}}}));
    ASSERT_EQ(capture.at("targets").array().size(), 1U) << capture.stringify();
    const auto& target = capture.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.stringify();
    ASSERT_GT(target.at("snapshotsCreated").integer(), 0) << target.stringify();
    ASSERT_FALSE(target.at("snapshotFiles").array().empty()) << target.stringify();

    auto snapshot_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
    // Resolve project-relative snapshot names from the only generated function folder this scenario materializes.
    if (!snapshot_path.is_absolute())
        snapshot_path = tests_directory / "snapshots" / snapshot_path;
    ASSERT_TRUE(std::filesystem::is_regular_file(snapshot_path)) << snapshot_path.string();
    const auto request = object({{"functionId", function_id}, {"snapshotPath", snapshot_path.string()}});
    const auto execution = service().handle("pcodeSnapshot/test", request);
    EXPECT_TRUE(execution.at("passed").boolean()) << execution.stringify();
    EXPECT_EQ(execution.at("mismatchCount").integer(), 0) << execution.stringify();
    EXPECT_GT(execution.at("operationsExecuted").integer(), 0) << execution.stringify();
#endif
}

} // namespace
} // namespace recode::runtime::rpc::tests
