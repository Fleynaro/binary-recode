module;

#include <Windows.h>

export module recode.patch.test_dll;

import recode.patch;
import std;

namespace {

using RuntimePatchTargetFunction = int (*)();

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
int runtime_patch_replacement() noexcept {
    try {
        return recode::patch::original<RuntimePatchTargetFunction>(fixture_target_address())() + 32;
    } catch (...) {
        return -1;
    }
}

} // namespace

/// Registers one executable hook after DLL initialization has left the Windows loader lock.
extern "C" __declspec(dllexport) std::int32_t ReCodePatchInitialize() noexcept {
    try {
        static const recode::patch::HookRegistration registration{fixture_target_address(), &runtime_patch_replacement};
        static_cast<void>(registration);
        return static_cast<std::int32_t>(recode::patch::initialize_registered_hooks());
    } catch (...) {
        return static_cast<std::int32_t>(recode::patch::PatchInitializationStatus::internal_failure);
    }
}
