// Provides the Windows test DLL for the RPC runtime-patch launch case. It registers a hook at the analyzed PE
// fixture's `filler_engine_a` RVA, writes a marker in the target working directory, then calls the original function
// through the Patch SDK trampoline so the integration test can prove both injection and preserved behavior.
module;

#include <Windows.h>
#include <recode/patch.hpp>

export module recode.runtime.rpc.runtime_patch_analyzer_test_dll;

import recode.patch;
import std;

namespace {

/// Matches the x64 calling convention and return type of the fixture's original filler_engine_a function.
using AnalyzerFunction = void (*)();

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
        recode::patch::original<AnalyzerFunction>(recode::patch::TargetAddress::main_executable(0x1000ULL))();
    } catch (...) {
        // The marker remains useful evidence if trampoline resolution fails during this integration scenario.
    }
}

RECODE_REGISTER_HOOK_OFFSET(filler_engine_a_patch, 0x1000ULL);

} // namespace

/// Initializes the registered analyzer-fixture hook after the backend starts the exported initializer remotely.
/// @return The Patch SDK initialization status consumed by the runtime-library loader.
extern "C" __declspec(dllexport) std::int32_t ReCodePatchInitialize() noexcept {
    return static_cast<std::int32_t>(recode::patch::initialize_registered_hooks());
}
