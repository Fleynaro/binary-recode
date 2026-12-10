# Runtime RPC Native Test Fixtures

This directory contains small native programs and patch DLL module sources used by Windows RPC integration tests. They are test inputs, not production runtime components. CMake owns their target definitions, debug settings, dependency wiring, and build-tree staging in the parent [`../CMakeLists.txt`](../CMakeLists.txt).

## Fixture sources

- [`program_analysis_call_flow_fixture.cpp`](program_analysis_call_flow_fixture.cpp) builds a small exported Windows x64 caller/callee image used to verify durable direct-call traversal and relocation-backed `CALLIND` dispatch after a project reopen.
- [`debugger_attach_debuggee.cpp`](debugger_attach_debuggee.cpp) builds the independent process used to verify debugger attach and control behavior.
- [`runtime_patch_debuggee.cpp`](runtime_patch_debuggee.cpp) builds the debuggee used for runtime patch launch, symbol, and source-stepping scenarios.
- [`runtime_patch_test_dll.cppm`](runtime_patch_test_dll.cppm) defines the patch SDK test DLL loaded by runtime-patch integration scenarios.
- [`runtime_patch_analyzer_test_dll.cppm`](runtime_patch_analyzer_test_dll.cppm) defines a patch SDK test DLL with analyzer hooks for analyzer-injection scenarios.

The main RPC integration target supplies the program-analysis PE, runtime-patch DLL, and debuggee paths through compile definitions. The program-analysis executable is intentionally separate from the suite's large shared analyzer fixture so its caller/callee Low P-code, relocation-backed read-only callback table, and indirect call remain easy to inspect. The target keeps debug information and disables optimization/inlining so the test has stable function boundaries and explicit memory operations. The RPC target also depends on the attach executable and both patch DLL targets. The patch-test DLLs link `ReCode::PatchSDK`; the Windows debuggee DLL flow uses the imported MinHook target where configured. Debug symbols are enabled for fixtures whose integration scenarios inspect native execution.

## Build and test dependencies

The fixtures are registered in the existing `recode_runtime_rpc_tests` build, not exposed as a separate user-facing feature. The RPC target combines them with [`../integration/`](../integration/README.md) scenarios and the checked-in PE/PDB and debugger assets described in [`../README.md`](../README.md). The parent source registration and compile definitions are in [`../CMakeLists.txt`](../CMakeLists.txt), and the repository build entry point is [`../../../../build.bat`](../../../../build.bat).

Build the fixture targets and RPC executable without executing tests with `build.bat rpc` from the repository root. `build.bat rpc --test` builds and runs the focused RPC suite plus its patch SDK companion tests.

- Parent test package: [`../README.md`](../README.md).
- Parent RPC package: [`../../README.md`](../../README.md).
- Child directories: none.
