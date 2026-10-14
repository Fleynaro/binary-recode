// Module purpose: Exercises the production snapshot RPC from analyzed function metadata through High-Pcode schema
// derivation, Win TTD replay, canonical JSON persistence, and complete reviewed-golden comparison. These cases keep
// one representative array, external-import, and same-image callee-effect path on the runtime boundary.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.backend_service.snapshot_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.json;
import recode.runtime.rpc.snapshot_abi;
import recode.test_report_snapshots;
import recode.core;
import std;

namespace recode::runtime::rpc::tests {
namespace core = recode::core;
namespace snapshot_abi = recode::runtime::rpc::snapshot_abi;
namespace {

/// Resolves the checked-in TTD recording shared by snapshot RPC integration cases.
/// @return The repository fixture path independent of the CTest working directory.
[[nodiscard]] std::filesystem::path snapshot_ttd_fixture_trace_path() {
    return std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
           "services/analyzers/tests/data/test_analyzers_integration.run";
}

/// Reads a complete UTF-8 snapshot document so the test compares the persisted artifact, not a reconstructed DTO.
/// @param path Snapshot file emitted by the production RPC.
/// @return Every byte in the file, including its canonical final newline.
/// @throws std::runtime_error When the file cannot be opened or read completely.
[[nodiscard]] std::string read_snapshot_text(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        throw std::runtime_error("Unable to open generated schema snapshot: " + path.string());
    std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    if (input.bad())
        throw std::runtime_error("Unable to read generated schema snapshot: " + path.string());
    return contents;
}

/// Exposes a single full-text RPC snapshot capture flow to the focused integration cases.
class SchemaSnapshotIntegrationTest : public BackendServiceIntegrationTest {
protected:
    /// Captures the first trace invocation for one named PDB function and compares its full JSON document to a golden.
    /// @param function_name Exact function spelling in the checked-in fixture PDB and its TTD recording.
    /// @param golden_name Stable reviewed filename stem stored beneath the test module's snapshots directory.
    /// @return No value; GoogleTest records RPC, file, JSON, and golden comparison failures directly.
    void capture_and_compare(std::string_view function_name, std::string_view golden_name) {
#if !defined(RECODE_HAS_TTD_REPLAY)
        GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
        const std::array requested_functions{function_name};
        ASSERT_TRUE(ensure_snapshot_functions_analyzed(requested_functions)) << analysis_error_;

        const auto trace_source = snapshot_ttd_fixture_trace_path();
        ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
        const auto trace_directory = project_root_ / "recode" / "traces";
        std::error_code filesystem_error;
        std::filesystem::create_directories(trace_directory, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        const auto project_trace = trace_directory / "test_analyzers_integration.run";
        std::filesystem::copy_file(trace_source, project_trace,
                                   std::filesystem::copy_options::overwrite_existing, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();

        const auto function_id = function_id_for_pdb_name(function_name);
        const JsonValue::Object request{
            {"tracePath", JsonValue{project_trace.string()}},
            {"functionId", JsonValue{function_id}},
            {"limit", JsonValue{std::int64_t{1}}},
        };
        const auto result = service().handle("traceTestSnapshot/create", JsonValue{request});
        ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
        const auto& target = result.at("targets").array().front();
        ASSERT_EQ(target.at("status").string(), "created") << target.stringify();
        ASSERT_EQ(target.at("snapshotsCreated").integer(), 1) << target.stringify();
        ASSERT_EQ(target.at("snapshotFiles").array().size(), 1U) << target.stringify();

        auto emitted_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
        if (!emitted_path.is_absolute())
            emitted_path = test_directory_for_function(function_id) / "snapshots" / emitted_path;
        const auto snapshot_text = read_snapshot_text(emitted_path);
        ASSERT_NO_THROW(static_cast<void>(JsonValue::parse(snapshot_text))) << emitted_path.string();

        const auto generated_path =
            std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_TEST_OUTPUT_DIR} /
            (std::string{golden_name} + ".json");
        const auto golden_path =
            std::filesystem::path{RECODE_RUNTIME_RPC_TEST_SOURCE_DIR} / "snapshots" /
            (std::string{golden_name} + ".json");
        const auto comparison =
            recode::tests::report_snapshots::verify_or_rewrite(generated_path, golden_path, snapshot_text);
        EXPECT_TRUE(comparison.success) << comparison.message;
        if (comparison.snapshot_written)
            std::cout << comparison.message << '\n';
#endif
    }
};

/// Verifies the sorted array recorded after the qsort mock follows the unsorted caller-owned input array.
TEST_F(SchemaSnapshotIntegrationTest, SnapshotCreationQsortSortsCallerArrayAndRecordsItsCallee) {
    capture_and_compare("snapshot_static_qsort", "qsort_static");
}

/// Verifies an imported Kernel32 call preserves the callee boundary and the FILETIME output-pointer effect.
TEST_F(SchemaSnapshotIntegrationTest, SnapshotCreationKernelImportCapturesOutputPointer) {
    capture_and_compare("snapshot_kernel_filetime", "kernel_filetime");
}

/// Verifies a same-image callee's global write appears in the caller's post-call state.
TEST_F(SchemaSnapshotIntegrationTest, SnapshotCreationSameImageCalleeEffectUpdatesGlobalState) {
    capture_and_compare("snapshot_global_write_caller", "global_callee_effect");
}

/// Verifies the RPC-side ABI fallback resolves positional registers and stops inferring volatile inputs at CALL.
TEST(SnapshotAbi, MapsRegistersAndStackAndBoundsMissingPrototypeInference) {
    EXPECT_EQ(snapshot_abi::normalize_windows_x64_calling_convention(64U, "__cdecl", false), "windows-x64");
    EXPECT_EQ(snapshot_abi::normalize_windows_x64_calling_convention(32U, "__cdecl", false), "__cdecl");

    const auto rcx = snapshot_abi::locate_windows_x64_argument(
        0U, false, 8U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(rcx);
    EXPECT_EQ(rcx->kind, snapshot_abi::WindowsX64ArgumentLocationKind::integer_register);
    EXPECT_EQ(rcx->register_space_offset, 8U);

    const auto xmm1 = snapshot_abi::locate_windows_x64_argument(
        1U, true, 4U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(xmm1);
    EXPECT_EQ(xmm1->kind, snapshot_abi::WindowsX64ArgumentLocationKind::floating_point_register);
    EXPECT_EQ(xmm1->register_space_offset, 0x1210U);
    EXPECT_EQ(xmm1->value_size, 4U);

    const auto fifth_argument = snapshot_abi::locate_windows_x64_argument(
        4U, false, 8U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call);
    ASSERT_TRUE(fifth_argument);
    EXPECT_EQ(fifth_argument->kind, snapshot_abi::WindowsX64ArgumentLocationKind::stack_slot);
    EXPECT_EQ(fifth_argument->stack_pointer_displacement, 0x20U);
    EXPECT_FALSE(snapshot_abi::locate_windows_x64_argument(
        0U, false, 0U, snapshot_abi::WindowsX64ArgumentBoundary::pre_call));

    core::Instruction instruction_value;
    instruction_value.key.address = core::Address{core::AddressSpaceId{"ram"}, 0x3000U};
    instruction_value.pcode.instruction = instruction_value.key.address;
    instruction_value.pcode.operations = {
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x20U, 8U},
                      {core::StorageLocation{"register", 8U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x28U, 4U},
                      {core::StorageLocation{"register", 0x1210U, 4U}}},
        core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                      {core::StorageLocation{"const", 0x4000U, 8U}}},
        core::PcodeOp{core::PcodeOpcode::copy, core::StorageLocation{"unique", 0x30U, 8U},
                      {core::StorageLocation{"register", 128U, 8U}}},
    };
    const auto inferred = snapshot_abi::infer_windows_x64_entry_register_parameters({instruction_value});
    ASSERT_TRUE(inferred[0]);
    EXPECT_FALSE(inferred[0]->floating_point);
    EXPECT_EQ(inferred[0]->value_size, 8U);
    ASSERT_TRUE(inferred[1]);
    EXPECT_TRUE(inferred[1]->floating_point);
    EXPECT_EQ(inferred[1]->value_size, 4U);
    EXPECT_FALSE(inferred[2]) << "R8 is read only after CALL, so it is not evidence of a callee entry parameter";
}

} // namespace
} // namespace recode::runtime::rpc::tests
