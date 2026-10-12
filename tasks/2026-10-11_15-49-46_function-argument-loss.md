# Function Argument Recovery

## Task Statement

Resolve the function-argument loss documented in [`2026-10-11_12-47-44_analyzer-report-discrepancies.md`](2026-10-11_12-47-44_analyzer-report-discrepancies.md), prioritizing the confirmed missing arguments and other argument-interface defects described there. Use focused tests first; when they pass, run the full backend test suite, address relevant failures, and commit the completed fix separately. Do not work on `update_packet_control_flags` or unrelated discrepancy findings during this task.

## Execution Timeline

- **2026-10-11 15:49:46 UTC** - Began the follow-up task after the PDB integration commit. Confirmed the current backend worktree and reviewed H-02/H-03 findings in the discrepancy report.
- **2026-10-11 16:xx UTC (estimated)** - Recovered missing PDB procedure signatures and exact parameter/return type graphs, then added verified fixed prototypes for imported Windows APIs. Focused parser, project, analyzer, decompiler, and RPC signature tests passed. The first full backend run exposed three stale expectations for 32-bit `Fls*`/critical-section parameters; these were corrected to match the PDB's 32-bit `unsigned long` records.
- **2026-10-11 17:xx UTC (estimated)** - A full backend suite passed after those expectation updates: all 59 CTest targets and all 155 RPC test cases passed. Follow-up report inspection found two internal CRT terminal `BRANCHIND` transfers still losing imported API targets and arguments.
- **2026-10-11 17:xx UTC (estimated)** - The first focused RPC regression run failed because stored listing rows did not retain p-code for the multi-instruction CRT jump sites. Updated the matcher to decode candidate jumps through the same p-code provider used by decompilation and expanded its unit test to cover an empty persisted p-code snapshot.
- **2026-10-11 18:03 UTC** - Focused decompiler tests passed (6/6 CTest targets). The focused RPC regression test passed, then the full-report-generation RPC test passed and regenerated its checked-in Markdown baselines. Reports now retain all six `MultiByteToWideChar` and all eight `WideCharToMultiByte` arguments; `_invoke_watson` resolves `TerminateProcess` as in the Ghidra oracle.
- **2026-10-11 18:10 UTC (approximate)** - The first final full-suite run passed 58/59 targets. `win_dbg_eng_tests.DebuggerFixture.EnumeratesModulesAndStackFrames` timed out while the resource-intensive RPC suite was running in parallel. That same debugger case passed by itself in 0.39 seconds.
- **2026-10-11 18:15 UTC (approximate)** - Reran the full suite with `CTEST_PARALLEL_LEVEL=1` to avoid debugger/RPC resource contention. All 59/59 CTest targets passed in 548.69 seconds, including the complete RPC suite in 446.98 seconds.
- **2026-10-11 18:24:32 UTC** - Reviewed changed source and generated report files; `git diff --check` passed. Preparing the required commit.

## Implementation Details

The argument-loss findings traced to two connected gaps. First, CodeView primitive-index decoding conflated 32-bit `unsigned long` with 64-bit `unsigned __int64`, and PDB procedure records were not consistently promoted into canonical project function signatures. The PDB analyzer now preserves the procedure's parameter and return type graph, including stack-passed parameters, while the project projection retains exact PDB structure layouts. The native decompiler consumes those signatures and preserves non-void results from terminal calls.

Second, several multi-instruction CRT routines finish one control-flow arm with `JMP [IAT]`. Their listing snapshots may not contain p-code, so import resolution now decodes candidate unconditional jumps, maps only exact `BRANCHIND` operands to imported symbols, applies verified Windows API prototypes, and models the edge as a returning call for argument/result recovery. This restores all six operands for `MultiByteToWideChar`, all eight for `WideCharToMultiByte`, and the `TerminateProcess` name in `_invoke_watson`. For the conversion wrappers, the recovered call passes more arguments than the Ghidra oracle renders, following the complete PDB wrapper signature and Windows API ABI.

The owning RPC report-generation test regenerated 178 Markdown files (function reports and summary) under [`runtime/rpc/tests/reports/native-function-report-generation/`](../runtime/rpc/tests/reports/native-function-report-generation/). No typedef cleanup was performed. `update_packet_control_flags`, the H-01 packed-field expression, and the separate stack-probe finding were not changed.

## Problems and Resolutions

- The first internal-branch RPC regression test failed because its unit fixture supplied p-code directly while real project instruction snapshots omit it. The production matcher now requests the existing p-code decode for candidate jumps; the unit fixture verifies this missing-snapshot case, and the RPC regression passes.
- Two `_invoke_watson` assertions expected an unresolved `DAT_14000c080` call. The Ghidra oracle names this call `TerminateProcess`, and exact import resolution now does too, so both assertions were updated to enforce the oracle-visible name.
- The first final full-suite run had one debugger timeout while the 534-second RPC test ran concurrently. The debugger test passed when rerun alone; a serialized full-suite run then passed every target, confirming a resource-contention flake rather than a code regression.
- CMake's dyndep scanner printed module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during RPC builds. Ninja continued compiling/linking successfully; no target build failed from these messages.

## Validation

- Focused decompiler prototype/layout/tail-call tests were run twice during the final implementation, each through `build.bat decompiler --test --gtest_filter=...`; both runs passed all 6 selected CTest targets. The final run took about 18.1 seconds.
- Focused RPC wrapper/signature regression test `BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls` was run three times: the initial run exposed missing decoded p-code; the next exposed stale expectations after the corrected output matched Ghidra; the final run passed all 3 selected CTest targets. Final RPC case time was 29.56 seconds, plus about 72 seconds for rebuild/link.
- Focused full report regeneration test `BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles` passed twice during the task; the final run passed all 3 selected CTest targets, took 194.68 seconds for RPC execution plus about 60 seconds for rebuild/link, and regenerated the report corpus.
- An earlier full backend run first failed only on three stale `uint8` expectations for 32-bit imported parameters. After updating them to `uint4`, the full suite passed 59/59 CTest targets and 155/155 RPC cases before the final branch-call follow-up.
- After the final branch-call follow-up, the parallel `build.bat all --test` run passed 58/59 targets in 546.37 seconds; its only failure was the debugger timeout during RPC load. `build.bat debugger --test --gtest_filter=DebuggerFixture.EnumeratesModulesAndStackFrames` then passed 1/1 in 0.39 seconds.
- Final authoritative validation: `$env:CTEST_PARALLEL_LEVEL = '1'; .\build.bat all --test` passed 59/59 CTest targets in 548.69 seconds; the RPC target passed in 446.98 seconds. The serial run avoids the observed resource contention.
- `git diff --check` passed with exit code 0. Git emitted only expected LF-to-CRLF conversion warnings for generated Markdown files.
- No formatting or static-analysis tools were run.

## Performance and Process Reflection

- Total wall-clock duration through 18:24:32 UTC: about 2 hours 35 minutes from the recorded 15:49:46 UTC task start.
- Time was not separately instrumented by category. Activity timestamps and command durations estimate about 65 minutes of investigation, 40 minutes of implementation/report review, 20 minutes of builds, and 30 minutes of test execution/waiting; the remaining time was RPC setup, test diagnosis, reporting, and coordination.
- The final focused decompiler build/test took about 18 seconds. The final focused RPC regression took about 72 seconds to rebuild/link and 30 seconds to execute. The final all-report RPC test took about 60 seconds to rebuild/link and 195 seconds to execute.
- One RPC regression failure cost about 2 minutes including build and its 30-second test; it exposed the missing persisted-p-code case. One full-suite parallel run took 546 seconds and failed a debugger timeout; the isolated debugger rerun took 0.39 seconds, and the serialized suite passed in 549 seconds.
- Earlier full-suite validation also required one retry after stale 32-bit PDB expectations were corrected. CMake module-location diagnostics recurred during RPC builds but did not block Ninja; no clean build was needed.
- No parallel agents or worktree conflicts occurred. For a similar task, add missing-p-code cases to the helper test before the first RPC end-to-end run, and serialize the final suite when RPC and native debugger tests share a constrained Windows host.

## Final Outcome

The H-02/H-03 argument and return-value recovery fixes are implemented, report baselines regenerated, focused tests pass, and the final full backend suite passes 59/59 targets. `update_packet_control_flags` and unrelated findings remain untouched. The code, tests, report baselines, and this execution report are ready for commit.
