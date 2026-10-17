// MSVC x64 PE integration fixture for FindNoReturnFunctionsAnalyzer.java.
//
// Authoritative implementation:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java,
// especially added(), detectNoReturn(), and
// checkNonReturningIndicators(). On x86-family processors an INT3 immediately
// after a call is evidence that the called function does not return; the default
// threshold is three indications.
//
// Artifact rationale and expected observable result:
// __debugbreak() is the MSVC intrinsic that emits a real INT3 instruction. Each
// exported caller invokes the same exported target and then executes that
// instruction, giving the analyzer three independent call references to count.
// The script disassembles bytes and seeds only exported function starts, then
// extracts the target's no-return flag, caller flow overrides, and bookmarks
// after analysis. It never marks or repairs these locations itself.

#include <intrin.h>

extern "C" volatile unsigned int discovered_sink = 0;
// A volatile destination keeps the returning import result observable in its exported wrapper.
extern "C" volatile void* discovered_module = nullptr;
extern "C" __declspec(dllimport) void* __stdcall GetModuleHandleA(const char* module_name);

// The common target is the function whose evidence count must reach three.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_target() {
    discovered_sink = 0x10;
}

// Each caller retains a call with a fall-through INT3 indication. The code after
// the breakpoint is unreachable at runtime but remains in the PE for analysis.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_caller_one() {
    discovered_target();
    __debugbreak();
    discovered_sink += 1;
}

// Independent second evidence instance for the same target.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_caller_two() {
    discovered_target();
    __debugbreak();
    discovered_sink += 2;
}

// Independent third evidence instance reaches the default threshold exactly.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_caller_three() {
    discovered_target();
    __debugbreak();
    discovered_sink += 3;
}

// Case: a fourth caller reaches the same target but has an ordinary
// fall-through path and no breakpoint evidence of its own.
// Purpose: verify the threshold counts distinct evidence callers, while the
// eventual no-return decision still repairs every call site to that target.
// This catches: counting all callers as evidence or repairing only callers
// that directly supplied the threshold evidence.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_returning_caller() {
    discovered_target();
    discovered_sink += 4;
}

// These import-call callers deliberately place INT3 after an indirect IAT call. Ghidra cannot resolve the slot to a
// function flow target, so these instructions must not vote to classify GetModuleHandleA as non-returning.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_import_caller_one() {
    GetModuleHandleA(nullptr);
    __debugbreak();
    discovered_sink += 5;
}

// The second import caller supplies an independent IAT call site to reach the discovered-analyzer threshold.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_import_caller_two() {
    GetModuleHandleA(nullptr);
    __debugbreak();
    discovered_sink += 6;
}

// The third import caller completes three suspicious sites that should still be ignored without a resolved function.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_import_caller_three() {
    GetModuleHandleA(nullptr);
    __debugbreak();
    discovered_sink += 7;
}

// One suspicious caller forces the below-threshold target-only proof to inspect this function's real return path.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_returning_import_wrapper() {
    discovered_module = GetModuleHandleA(nullptr);
    if (discovered_module != nullptr) {
        discovered_sink += 8;
    }
}

// The wrapper calls a returning imported API and reaches an ordinary return, so one downstream INT3 must not classify it.
extern "C" __declspec(dllexport) __declspec(noinline) void discovered_returning_import_single_evidence_caller() {
    discovered_returning_import_wrapper();
    __debugbreak();
    discovered_sink += 9;
}

// Keeps all callers and the target reachable without adding another evidence
// site that would make the threshold less explicit.
extern "C" __declspec(noinline) void fixture_entry() {
    discovered_caller_one();
    discovered_caller_two();
    discovered_caller_three();
    discovered_returning_caller();
    discovered_import_caller_one();
    discovered_import_caller_two();
    discovered_import_caller_three();
    discovered_returning_import_wrapper();
    discovered_returning_import_single_evidence_caller();
}
