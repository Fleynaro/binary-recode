// Module purpose: This module verifies core contract value ownership, validation, and result behavior. The checks
// protect the shared core contracts that runtime persistence and analysis depend on.
module;

#include <gtest/gtest.h>

export module recode.core.tests.contracts;

import recode.core;
import std;

namespace recode::core::tests {
namespace {

/// Verifies a synchronous service can observe a runtime cancellation request without owning scheduler state.
TEST(CoreContractTest, OperationCancellationQueryObservesRuntimeState) {
    bool runtime_cancelled{};
    const contracts::CancellationQuery query{[&runtime_cancelled] { return runtime_cancelled; }};
    EXPECT_FALSE(query.stop_requested());
    runtime_cancelled = true;
    EXPECT_TRUE(query.stop_requested());
}

/// Verifies runtime library requests and outcomes contain portable process/session values and initializer policy.
TEST(CoreContractTest, RuntimeLibraryLoadContractKeepsPortableIdentityAndInitializationValues) {
    const RuntimeLibraryLoadRequest request{
        .session_id = debugger::SessionId{7U},
        .process_id = debugger::ProcessId{"1234"},
        .library_path = std::filesystem::path{"patches/ReCodePatch.dll"},
        .initialization = RuntimeLibraryInitializationPolicy::exported_symbol,
        .initializer_symbol = "ReCodePatchInitialize",
    };
    const RuntimeLibraryLoadResult result{
        .session_id = request.session_id,
        .process_id = request.process_id,
        .module_base = 0x7ff700000000ULL,
        .already_loaded = false,
        .initialized = true,
        .initializer_status = 1,
    };
    const RuntimeLibraryLoadFailure failure{
        .code = RuntimeLibraryLoadErrorCode::architecture_mismatch,
        .message = "The library and target architectures do not match",
        .remediation = "Build the patch DLL for the target architecture.",
    };

    EXPECT_EQ(request.session_id.value, 7U);
    EXPECT_EQ(request.process_id.value, "1234");
    EXPECT_EQ(request.initializer_symbol, "ReCodePatchInitialize");
    EXPECT_EQ(request.library_path.filename(), "ReCodePatch.dll");
    EXPECT_EQ(result.module_base, 0x7ff700000000ULL);
    EXPECT_TRUE(result.initialized);
    EXPECT_EQ(failure.code, RuntimeLibraryLoadErrorCode::architecture_mismatch);
    EXPECT_FALSE(failure.remediation.empty());
}

} // namespace
} // namespace recode::core::tests
