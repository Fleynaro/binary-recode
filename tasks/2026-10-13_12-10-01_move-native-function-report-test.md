# Move Native Function Report Generation into End-to-End Tests

## Task Statement

Move the runtime RPC integration test that generates reports in `runtime/rpc/tests/reports/native-function-report-generation` into `tests/integration/end_to_end_tests.cppm` and place the reports under `tests/integration/reports/native-function-report-generation`. Integrate the test carefully into `architecture_end_to_end_tests`, preserving access to runtime behavior from the integration-test layer. Run the test so that the reports are regenerated, and ensure their contents do not change.

## Execution Timeline

- 2026-10-13 12:10:01 UTC: Started the task; checked the worktree and located `FunctionReportGenerationWritesAllOracleStyleFiles` plus its 357 report files.
- 2026-10-13 12:14 UTC (approx.): Moved the test body and report directory, added a local production `BackendService` fixture to the architecture test module, and updated target linkage and documentation.
- First focused build: CMake regenerated the target graph and compiled 609 Ninja steps. The target linked, but CTest could not load the executable because the integration output directory lacked TTD runtime DLLs.
- Follow-up: Added conditional staging for `TTDReplay.dll` and `TTDReplayCPU.dll`; the focused target then built and its report-generation test passed.
- Final review: Compared SHA-256 manifests before and after report generation, checked the moved test body against the original, and ran `git diff --check`.

## Implementation Details

- Moved the complete `FunctionReportGenerationWritesAllOracleStyleFiles` scenario from [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) to [`tests/integration/end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm). The body was preserved except for its fixture name and report output path.
- Added an isolated integration fixture that creates the same full PE project profile and uses the production `BackendService` and JSON RPC endpoint. Linked `architecture_end_to_end_tests` against `ReCode::RuntimeRpc`, and defined RuntimeRpc before the test subdirectory in the root CMake file so its module interface is available.
- Added optional post-build staging for the TTD runtime beside the architecture test executable and a 30-minute CTest timeout for the full-fixture analysis and report generation.
- Moved all 356 function reports and `SUMMARY.md` to [`tests/integration/reports/native-function-report-generation`](../tests/integration/reports/native-function-report-generation). Updated [`tests/integration/README.md`](../tests/integration/README.md) and [`runtime/rpc/README.md`](../runtime/rpc/README.md).

## Problems and Resolutions

- PowerShell did not resolve `build.bat` from the current directory when invoked without a path; rerunning it as `.\build.bat` started the intended build.
- The first CTest process exited with Windows status `0xc0000135` before GoogleTest started. `dumpbin /dependents` showed the RuntimeRpc-linked executable imports TTDReplay, which was absent from the integration target directory. Added the same conditional runtime-DLL staging used by the RPC tests; the next execution passed.
- The initial focused build emitted existing MSVC `C4251` warnings in analyzer modules, but no compilation errors.

## Validation

- `.\build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — invoked successfully twice after correcting the PowerShell path. The first CTest launch failed at process startup after 6.93 seconds due to the missing TTD runtime; the second passed 1/1 CTest target, with 49.34 seconds test time.
- SHA-256 comparison of the pre-move 357-file manifest against the regenerated directory — 357 files on both sides and zero differences.
- Automated source-block comparison — passed; the moved test body is identical after the fixture-name and output-directory substitutions.
- `git diff --check` — passed after preserving the repository's CRLF working-tree line endings.
- The full integration executable suite was not run; the requested report-generation case was selected with the GoogleTest filter.
- After the passing run, only documentation, a module-purpose comment, and CMake line wrapping changed; final diff and report-hash checks were repeated.

## Performance and Process Reflection

- Wall-clock duration was about 15 minutes 28 seconds at final report update. Investigation and implementation took about 4 minutes 23 seconds before the first build, with the remaining non-build time spent diagnosing the loader failure, reviewing the move, and checking the report hashes.
- Two focused build/test attempts consumed about 3 minutes 41 seconds of wall-clock tool time in total. The first CMake configure took about 7 seconds and built 609 Ninja steps; the follow-up configure took about 5 seconds and built 155 steps. The test process itself took 6.93 seconds on the failed startup and 49.34 seconds on the successful run.
- One additional shell invocation failed immediately because the current directory was not prefixed in the PowerShell command; retry cost was under one second. The first CTest launch exposed a missing runtime DLL and required one CMake staging change and one rebuild.
- No parallel agents, worktrees, rebases, file conflicts, or duplicated implementation work were involved. The focused filter avoided running unrelated integration tests.
- For a similar move, inspecting the linked executable's runtime dependencies before the first test launch would avoid the loader retry. A shared CMake helper for staging optional runtime DLLs would also keep future integration targets consistent.

## Final Outcome

- The report-generation test now runs under `architecture_end_to_end_tests` while calling the production RuntimeRpc implementation.
- The original report directory has been relocated, the test regenerated all 357 files, and every file is byte-for-byte identical to its pre-run baseline.
- No requested work remains. The focused test passed; unrelated architecture integration cases were intentionally not run.
