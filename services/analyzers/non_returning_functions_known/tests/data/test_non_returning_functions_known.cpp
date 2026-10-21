// MSVC x64 PE integration fixture for NoReturnFunctionAnalyzer.java.
//
// Authoritative Java sources:
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NoReturnFunctionAnalyzer.java,
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/NonReturningFunctionNames.java, and
// Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/FindNoReturnFunctionsAnalyzer.java.
//
// This CRT-free PE exports local catalog names and includes an imported ExitProcess caller with observable code after
// its IAT call. The Known analyzer marks the imported symbol no-return, while Ghidra retains a READ-only slot
// reference and keeps the caller continuation. The fixture runner never executes this binary.
extern "C" volatile unsigned int non_returning_known_sink = 0;

/// Declares the imported API without a noreturn annotation so its post-call continuation remains in the PE.
/// @param exit_code Value passed to the Windows process-exit API; the fixture never executes this call.
extern "C" __declspec(dllimport) void __stdcall ExitProcess(unsigned int exit_code);

// The exact exported name is the authoritative PE no-return database match.
extern "C" __declspec(dllexport) __declspec(noinline) void abort() {
    non_returning_known_sink = 0xab;
}

// Case: a leading-underscore spelling of a known no-return name.
// Purpose: exercise NonReturningFunctionNames' decoration normalization while
// retaining a separate exact-name negative control below.
// Expected Ghidra behavior: `_abort` is normalized to `abort` and marked too.
// This catches: ports that compare only the literal exported spelling.
extern "C" __declspec(dllexport) __declspec(noinline) void _abort() {
    non_returning_known_sink = 0xae;
}

// A differently named export is the negative control for exact-name matching.
extern "C" __declspec(dllexport) __declspec(noinline) void returning_control() {
    non_returning_known_sink = 0xcd;
}

// An imported IAT call is known not to return by name, but Ghidra has only a READ reference to its slot and does not
// attach a call flow reference. Preserve an observable continuation to test that the native port keeps that boundary.
extern "C" __declspec(dllexport) __declspec(noinline) void exit_process_import_caller() {
    ExitProcess(0U);
    non_returning_known_sink += 1U;
}

// References all fixture functions so the standalone executable retains their code and import slot.
extern "C" __declspec(noinline) void fixture_entry() {
    abort();
    _abort();
    returning_control();
    exit_process_import_caller();
}
