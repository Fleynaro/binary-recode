module;

#include <Windows.h>

export module recode.patch.test_dll;

import recode.patch;
import std;

namespace {

using RuntimePatchTargetFunction = int (*)(int);

/// Caches MinHook's original trampoline once registration succeeds so replacement stepping reaches the EXE directly.
RuntimePatchTargetFunction original_target_function{};

/// Preserves both operands in the replacement PDB for inspection at native source breakpoints.
struct RuntimePatchResult final {
    /// Value returned by the executable function through its MinHook trampoline.
    int original_value;
    /// Patch-owned adjustment applied to the original result.
    int patch_bias;
};

/// Resolves the fixture export into the target executable's current RVA after LoadLibraryW returns.
[[nodiscard]] recode::patch::TargetAddress fixture_target_address() noexcept {
    const HMODULE image = GetModuleHandleW(nullptr);
    const FARPROC target = image == nullptr ? nullptr : GetProcAddress(image, "RuntimePatchTarget");
    if (target == nullptr)
        return recode::patch::TargetAddress::main_executable((std::numeric_limits<std::uint64_t>::max)());
    const auto base = reinterpret_cast<std::uintptr_t>(image);
    const auto address = reinterpret_cast<std::uintptr_t>(target);
    return recode::patch::TargetAddress::main_executable(static_cast<std::uint64_t>(address - base));
}

/// Replaces the fixture target with its original result plus 32 and contains trampoline lookup failures.
int runtime_patch_replacement(int seed) noexcept {
    try {
        volatile int patch_bias = 32;
        if (original_target_function == nullptr)
            return -1;
        const int original_value = original_target_function(seed);
        const RuntimePatchResult result{original_value, patch_bias};
        return result.original_value + result.patch_bias;
    } catch (...) {
        return -1;
    }
}

} // namespace

/// Registers one executable hook after DLL initialization has left the Windows loader lock.
extern "C" __declspec(dllexport) std::int32_t ReCodePatchInitialize() noexcept {
    try {
        const auto target_address = fixture_target_address();
        static const recode::patch::HookRegistration registration{target_address, &runtime_patch_replacement};
        static_cast<void>(registration);
        const auto status = recode::patch::initialize_registered_hooks();
        original_target_function = recode::patch::original<RuntimePatchTargetFunction>(target_address);
        return static_cast<std::int32_t>(status);
    } catch (...) {
        return static_cast<std::int32_t>(recode::patch::PatchInitializationStatus::internal_failure);
    }
}
