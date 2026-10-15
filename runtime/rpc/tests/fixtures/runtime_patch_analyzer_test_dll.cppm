// Provides the Windows test DLL for the RPC runtime-patch launch case. It resolves the analyzed PE fixture's
// exported `filler_engine_a` symbol when the explicit initializer runs, writes a marker in the target working
// directory, then calls the original function through the Patch SDK trampoline to prove behavior is preserved.
module;

#include <Windows.h>
#include <recode/patch.hpp>

export module recode.runtime.rpc.runtime_patch_analyzer_test_dll;

import recode.patch;
import std;

namespace {

/// Matches the x64 calling convention and return type of the fixture's original filler_engine_a function.
using AnalyzerFunction = void (*)();

/// Serializes the one-time symbol lookup because the RPC initializer can be retried by a client.
std::once_flag hook_registration_once;
/// Keeps the registered descriptor alive for the entire period that the injected DLL owns its hook.
std::unique_ptr<recode::patch::HookRegistration> hook_registration;
/// Stores the export-derived RVA so the replacement requests the same trampoline identity used at registration.
std::atomic<std::uint64_t> filler_engine_a_rva{};
/// Reports symbol-resolution failure if the fixture executable lacks the export expected by this test DLL.
recode::patch::PatchInitializationStatus hook_registration_status{
    recode::patch::PatchInitializationStatus::target_not_resolved};

/// Appends a stable marker in the target's working directory so the RPC test can observe hook execution. A file
/// creation or write failure leaves the marker absent and is reported by the owning integration assertion.
void append_hook_marker() noexcept {
    HANDLE file = CreateFileW(L"ReCodeRuntimePatch_filler_engine_a.txt", FILE_APPEND_DATA,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    constexpr char marker[] = "hello world\r\n";
    DWORD written{};
    static_cast<void>(WriteFile(file, marker, static_cast<DWORD>(sizeof(marker) - 1U), &written, nullptr));
    static_cast<void>(CloseHandle(file));
}

/// Records that the replacement ran, then preserves the fixture's original global update through its trampoline.
void filler_engine_a_patch() noexcept {
    append_hook_marker();
    try {
        const auto target = recode::patch::TargetAddress::main_executable(
            filler_engine_a_rva.load(std::memory_order_acquire));
        recode::patch::original<AnalyzerFunction>(target)();
    } catch (...) {
        // The marker remains useful evidence if trampoline resolution fails during this integration scenario.
    }
}

} // namespace

/// Resolves the fixture export and initializes its hook after the backend invokes the exported initializer remotely.
/// @return The Patch SDK initialization status consumed by the runtime-library loader.
extern "C" __declspec(dllexport) std::int32_t ReCodePatchInitialize() noexcept {
    try {
        // The export name remains stable as compiler layout changes, while the SDK still registers an image RVA.
        std::call_once(hook_registration_once, [] {
            const auto executable = GetModuleHandleW(nullptr);
            if (executable == nullptr)
                return;
            const auto target = reinterpret_cast<std::uintptr_t>(GetProcAddress(executable, "filler_engine_a"));
            const auto image_base = reinterpret_cast<std::uintptr_t>(executable);
            // An absent or invalid export cannot be represented as the image-relative target required by the SDK.
            if (target == 0U || target <= image_base)
                return;
            const auto rva = static_cast<std::uint64_t>(target - image_base);
            filler_engine_a_rva.store(rva, std::memory_order_release);
            hook_registration = std::make_unique<recode::patch::HookRegistration>(
                recode::patch::TargetAddress::main_executable(rva), &filler_engine_a_patch);
            hook_registration_status = recode::patch::PatchInitializationStatus::success;
        });
    } catch (...) {
        // Initialization runs outside DllMain so allocation and hook registration failures become status results.
        return static_cast<std::int32_t>(recode::patch::PatchInitializationStatus::internal_failure);
    }
    // The once callback leaves the initial error status intact when the executable or named export is unavailable.
    if (hook_registration_status != recode::patch::PatchInitializationStatus::success)
        return static_cast<std::int32_t>(hook_registration_status);
    return static_cast<std::int32_t>(recode::patch::initialize_registered_hooks());
}
