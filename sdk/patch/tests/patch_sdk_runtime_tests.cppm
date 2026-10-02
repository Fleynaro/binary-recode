module;

#ifdef _WIN32
#include <Windows.h>
#endif
#include <gtest/gtest.h>

export module recode.sdk.patch.runtime.tests;

import recode.patch;
import std;

namespace recode::patch::runtime_tests {
namespace {

/// Provides the real function body whose entry is replaced by the runtime hook integration case.
std::int32_t runtime_hook_target(std::int32_t value) {
    return value + 10;
}

/// Resolves the test function into an executable-relative address after ASLR has selected its base.
[[nodiscard]] TargetAddress runtime_hook_target_address() noexcept {
#ifdef _WIN32
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto target = reinterpret_cast<std::uintptr_t>(&runtime_hook_target);
    return TargetAddress::main_executable(static_cast<std::uint64_t>(target - base));
#else
    return TargetAddress::main_executable(0U);
#endif
}

/// Calls the MinHook trampoline and adds a visible patch result to the target's original value.
std::int32_t runtime_hook_replacement(std::int32_t value) noexcept {
    try {
        return original_reference<decltype(&runtime_hook_target)>(runtime_hook_target_address().rva())(value) + 32;
    } catch (...) {
        return -1;
    }
}

/// Registers exactly one valid hook so this executable can exercise a complete SDK install/uninstall cycle.
HookRegistration runtime_hook_registration{runtime_hook_target_address(), &runtime_hook_replacement};

} // namespace

/// Verifies MinHook installs a typed trampoline, reports repeated initialization, and restores the original target.
TEST(PatchSdkRuntimeTests, InstallsCallsAndRemovesAnOriginalFunctionHook) {
#ifdef _WIN32
    EXPECT_EQ(runtime_hook_target(0), 10);
    EXPECT_EQ(initialize_registered_hooks(), PatchInitializationStatus::success);
    EXPECT_EQ(runtime_hook_target(0), 42);
    EXPECT_EQ(initialize_registered_hooks(), PatchInitializationStatus::already_initialized);
    uninitialize_registered_hooks();
    EXPECT_EQ(runtime_hook_target(0), 10);
#else
    GTEST_SKIP() << "MinHook runtime integration requires Windows";
#endif
}

} // namespace recode::patch::runtime_tests
