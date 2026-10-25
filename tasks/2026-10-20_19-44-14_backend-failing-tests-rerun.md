# Backend Failure Regression Rerun

## Task Statement

Rerun the backend test or tests that failed during the beginning of the listing investigation. Keep validation focused and do not run the complete backend test suite.

## Execution Timeline

- 2026-10-20 19:44:14 UTC - Started this focused regression rerun and created the execution report.
- 2026-10-20 19:44:15 UTC - The requested `build.bat` rerun stopped before compiling or launching tests because the ready-mode backend held `build/abseil_dll.dll` open (`Access is denied`).
- 2026-10-20, approximately 19:44 UTC - Reused the existing build without replacing files: the three RPC-mode CTest entries passed, and direct GoogleTest output confirmed the exact previously failing case ran and passed.
- 2026-10-20 19:45:25 UTC - Final process/discovery check found no running backend or published RPC instance. The focused tests had already completed successfully; the reason the earlier ready-mode process ended is unknown.

## Implementation Details

No implementation changes were made. This task only reran previously failing backend coverage. The prior investigation report is [Listing Operation Diagnostic](2026-10-20_18-42-25_listing-operation-diagnostic.md).

## Problems and Resolutions

The standard `build.bat rpc --test ...` wrapper could not start because it first refreshes runtime DLLs and the live backend held `abseil_dll.dll` open. To avoid interrupting the user-facing ready session, reused the already-built RPC test binary. CTest completed successfully, then the exact GoogleTest case was run directly and passed. The final backend process was no longer present; its exit cause was not established.

## Validation

- `ctest --test-dir build -R '^(recode_runtime_rpc_tests|recode_patch_sdk_tests|recode_patch_sdk_runtime_tests)$' --output-on-failure`, with `GTEST_FILTER=RuntimeRpcListing.EdgesReturnEmptyPageWhenReferenceBatchUnavailable` and `CTEST_OUTPUT_ON_FAILURE=1` - passed all 3 selected CTest entries; total CTest time was 0.61 seconds.
- From `build/runtime/rpc/tests`: `recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcListing.EdgesReturnEmptyPageWhenReferenceBatchUnavailable` - passed the exact GoogleTest case (1/1, test body 2 ms; process wall time 0.14 seconds).
- `rpc-agent.bat discover` and a process check at task end - no live backend instance or `recode-backend.exe` was present. This does not affect the test result.

## Performance and Process Reflection

Total task wall time was about 1 minute 11 seconds (19:44:14-19:45:25 UTC). The failed build-wrapper attempt took 0.76 seconds and stopped during DLL refresh; CTest took 0.61 seconds, and the direct filtered test took 0.14 seconds. The focused prebuilt-binary route avoided replacing a DLL held by the running backend. No full backend suite was run, and no code or build configuration changed.

## Final Outcome

The backend test that previously failed on its assertion was rerun and passed. The three RPC-mode CTest entries passed, and direct GoogleTest output confirmed the intended case executed. The ready-mode backend was no longer running at the final check; its exit cause is unknown.
