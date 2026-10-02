/// @file
/// Verifies public ReCode Patch SDK address resolution, typed access, and registration contracts.
/// These tests run inside the test executable so their function and global RVAs exercise the same
/// current-image lookup used by generated patch DLLs without relying on an external debuggee.
module;

#ifdef _WIN32
#include <windows.h>
#endif
#include <gtest/gtest.h>

export module recode.sdk.patch.tests;

import recode.patch;
import std;

namespace recode::patch::tests {
namespace {

/// Supplies a stable private replacement function for static descriptor-registration tests.
/// @param value Input integer whose increment is observable by a resolved function pointer.
/// @return value plus one, making function-address resolution easy to verify.
std::int32_t registration_probe(std::int32_t value) {
    return value + 1;
}

/// Returns a stable result from a zero-argument target used to exercise stale declared prototypes.
std::int32_t zero_argument_probe() {
    return 73;
}

/// Supplies an initialized object whose address is resolved through the public typed data helper.
std::int32_t data_probe = 17;

/// Calculates a current-process RVA for a function or object used by deterministic SDK resolution tests.
/// @tparam Pointer Function or object pointer type accepted by reinterpret_cast.
/// @param address In-process function or object whose offset from the executable base is needed.
/// @return The unsigned RVA of address from the current main executable's mapped base.
template <class Pointer> [[nodiscard]] std::uint64_t executable_rva(Pointer address) {
    const auto base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto value = reinterpret_cast<std::uintptr_t>(address);
    return static_cast<std::uint64_t>(value - base);
}

/// Verifies main executable offsets remain RVA values until runtime resolution.
TEST(PatchSdkTargetAddressTests, MainExecutableStoresAnRva) {
    constexpr auto target = TargetAddress::main_executable(0x1234U);

    EXPECT_EQ(target.kind(), TargetAddressKind::main_executable);
    EXPECT_EQ(target.rva(), 0x1234U);
    EXPECT_TRUE(target.module_name().empty());
}

/// Verifies named module targets retain their stable module identity and RVA.
TEST(PatchSdkTargetAddressTests, NamedModuleStoresModuleAndRva) {
    constexpr auto target = TargetAddress::named_module(L"GTA5.exe", 0xabcU);

    EXPECT_EQ(target.kind(), TargetAddressKind::named_module);
    EXPECT_EQ(target.module_name(), L"GTA5.exe");
    EXPECT_EQ(target.rva(), 0xabcU);
}

/// Verifies executable module lookup produces a current-process address only on Windows.
TEST(PatchSdkTargetAddressTests, MainExecutableRvaResolvesAgainstCurrentImage) {
#ifdef _WIN32
    const auto* address = resolve_target_address(TargetAddress::main_executable(0U));
    ASSERT_NE(address, nullptr);
    EXPECT_EQ(address, GetModuleHandleW(nullptr));
#else
    GTEST_SKIP() << "Current-process module resolution requires Windows";
#endif
}

/// Verifies unresolved names fail explicitly rather than becoming a guessed address.
TEST(PatchSdkTargetAddressTests, MissingNamedModuleReturnsNull) {
    EXPECT_EQ(resolve_target_address(TargetAddress::named_module(L"recode_missing_module.dll", 0x100U)), nullptr);
}

/// Verifies typed function references resolve to callable code at the current executable RVA.
TEST(PatchSdkTargetAddressTests, FunctionHelperPreservesTheGeneratedFunctionPointerType) {
    const auto target = TargetAddress::main_executable(executable_rva(&registration_probe));
    const auto resolved = function<decltype(&registration_probe)>(target);

    EXPECT_EQ(resolved(41), 42);
}

/// Verifies a bare main-image RVA selects the convenience overload and remains callable after ASLR resolution.
TEST(PatchSdkTargetAddressTests, FunctionHelperResolvesMainExecutableRvaDirectly) {
    const auto resolved = function<decltype(&registration_probe)>(executable_rva(&registration_probe));

    EXPECT_EQ(resolved(41), 42);
}

/// Verifies a call-site alias can invoke a target with fewer arguments than its recovered declaration.
TEST(PatchSdkTargetAddressTests, FunctionReferenceAdaptsToTheArgumentsPresentAtTheCallSite) {
    const auto resolved = function_reference<decltype(&registration_probe)>(executable_rva(&zero_argument_probe));

    EXPECT_EQ(resolved(), 73);
}

/// Verifies typed data references preserve lvalue identity for writable generated globals.
TEST(PatchSdkTargetAddressTests, DataHelperReturnsTheTargetGlobalLvalue) {
    const auto target = TargetAddress::main_executable(executable_rva(&data_probe));
    auto& resolved = data<std::int32_t>(target);

    EXPECT_EQ(&resolved, &data_probe);
    EXPECT_EQ(resolved, 17);
}

/// Verifies a bare main-image RVA returns the original writable global through the convenience overload.
TEST(PatchSdkTargetAddressTests, DataHelperResolvesMainExecutableRvaDirectly) {
    auto& resolved = data<std::int32_t>(executable_rva(&data_probe));

    EXPECT_EQ(&resolved, &data_probe);
    EXPECT_EQ(resolved, 17);
}

/// Verifies lazy global aliases preserve reads, writes, compound operators, and address-taking.
TEST(PatchSdkTargetAddressTests, DataReferenceForwardsOrdinaryLvalueOperations) {
    auto resolved = data_reference<std::int32_t>(executable_rva(&data_probe));

    EXPECT_EQ(resolved++, 17);
    resolved += 3;
    resolved &= 0x1f;
    resolved <<= 1;
    resolved -= 2;
    resolved /= 2;
    resolved %= 7;
    resolved |= 8;
    resolved ^= 2;
    resolved *= 2;
    resolved >>= 1;
    --resolved;

    EXPECT_EQ(static_cast<std::int32_t&>(resolved), 11);
    EXPECT_EQ(&resolved, &data_probe);
    resolved = 17;
    EXPECT_EQ(data_probe, 17);
}

/// Verifies named-module resolution uses the loaded module base rather than a preferred image address.
TEST(PatchSdkTargetAddressTests, NamedModuleRvaResolvesAgainstTheCurrentModuleBase) {
    const auto target = TargetAddress::named_module(L"kernel32.dll", 0U);

    EXPECT_EQ(resolve_target_address(target), GetModuleHandleW(L"kernel32.dll"));
}

/// Verifies private replacements register one persistent descriptor without invoking the installer.
TEST(PatchSdkRegistrationTests, StaticRegistrationAddsOneDescriptorWithoutInstallingHooks) {
    const auto count_before = registered_hook_count();
    static const HookRegistration registration{TargetAddress::main_executable(0x987U), &registration_probe};

    EXPECT_EQ(registered_hook_count(), count_before + 1U);
    static_cast<void>(registration);
}

/// Verifies duplicate target addresses are rejected before the SDK mutates executable code.
TEST(PatchSdkRegistrationTests, DuplicateTargetsAreDetectedBeforeMinHookInstallation) {
    static const HookRegistration first{TargetAddress::main_executable(0xdeadU), &registration_probe};
    static const HookRegistration second{TargetAddress::main_executable(0xdeadU), &registration_probe};

    EXPECT_EQ(validate_registered_hook_targets(), PatchInitializationStatus::duplicate_target);
    static_cast<void>(first);
    static_cast<void>(second);
}

/// Verifies an original trampoline cannot be requested before a hook target has been installed.
TEST(PatchSdkRegistrationTests, OriginalHelperReportsAnUnavailableTrampoline) {
    const auto target = TargetAddress::main_executable(0x123U);
    const auto original_function = original_reference<decltype(&registration_probe)>(target.rva());

    EXPECT_EQ(original_trampoline(target), nullptr);
    EXPECT_THROW((static_cast<void>(original<decltype(&registration_probe)>(target))), std::runtime_error);
    EXPECT_THROW((static_cast<void>(original_function(2))), std::runtime_error);
}

} // namespace
} // namespace recode::patch::tests
