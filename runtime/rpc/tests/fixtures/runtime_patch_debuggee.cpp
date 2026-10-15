#include <Windows.h>

/// Keeps nested scalar members in the PDB so native Variables expansion can be checked deterministically.
struct RuntimePatchTargetValues final {
    /// Input value supplied by the executable's entrypoint and forwarded through the patched call.
    int input;
    /// Constant contribution used by the original executable implementation.
    int increment;
};

/// Exposes one stable target whose baseline and hooked results prove the injected DLL changed execution.
extern "C" __declspec(dllexport) __declspec(noinline) int RuntimePatchTarget(int seed) noexcept {
    const RuntimePatchTargetValues details{.input = seed, .increment = 9};
    volatile int result = details.input + details.increment;
    return result;
}

/// Compares a process argument to a known option without allocating or depending on the standard library.
[[nodiscard]] bool matches_argument(const wchar_t* argument, const wchar_t* expected) noexcept {
    if (argument == nullptr || expected == nullptr)
        return false;
    while (*argument != L'\0' && *expected != L'\0') {
        if (*argument++ != *expected++)
            return false;
    }
    return *argument == L'\0' && *expected == L'\0';
}

/// Signals readiness, waits for an attach test to finish injection, and returns the target function's result.
int wmain(int argument_count, wchar_t** arguments) {
    if (argument_count == 1)
        return RuntimePatchTarget(1);
    if (argument_count != 4 || !matches_argument(arguments[1], L"--wait"))
        return 90;

    HANDLE ready_event = OpenEventW(EVENT_MODIFY_STATE, FALSE, arguments[2]);
    HANDLE release_event = OpenEventW(SYNCHRONIZE, FALSE, arguments[3]);
    if (ready_event == nullptr || release_event == nullptr) {
        if (ready_event != nullptr)
            CloseHandle(ready_event);
        if (release_event != nullptr)
            CloseHandle(release_event);
        return 91;
    }

    const BOOL signaled = SetEvent(ready_event);
    const DWORD wait_result = signaled ? WaitForSingleObject(release_event, 30'000U) : WAIT_FAILED;
    CloseHandle(ready_event);
    CloseHandle(release_event);
    if (wait_result != WAIT_OBJECT_0)
        return 92;
    return RuntimePatchTarget(1);
}
