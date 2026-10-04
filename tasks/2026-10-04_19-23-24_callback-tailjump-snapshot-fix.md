# Indirect Tail-Jump Function Snapshot Support

## Task Statement

Ensure `callback_mask` receives a generated function snapshot from `recode\traces\test_analyzers_integration.run`. The user confirms that the trace records this function and that a breakpoint at its first instruction fires; snapshot replay must therefore recognize its invocation even when control enters through an optimized indirect tail jump. Add focused regression tests and run the relevant C++ validation. Do not create or run VS Code end-to-end tests, preserving the user's earlier explicit E2E restriction. This follows Tempo operation `op_2c2da2ea-a493-448d-b180-8fa6051bf649`, which reported no matched invocations for `callback_mask`.

## Execution Timeline

- 2026-10-04 19:23:24 UTC - Started implementation in the existing isolated worktree; the primary checkout remained untouched.
- 19:25 UTC - Confirmed the TTD API exposes `IndirectJumpCallback` separately from `CallReturnCallback`. The existing replay registered only call/return events, explaining the zero matched entries for an indirect tail jump.
- 19:28 UTC - Extended the optimized TTD fixture with a callback wrapper and a second invocation using an indirect tail jump.
- 19:30 UTC - The first fixture build attempt from the repository root failed because `tests/data/build.bat` expects its own directory as the working directory. Re-running it from `services/debugger/win_ttd/tests/data` succeeded.
- 19:31 UTC - Disassembled the rebuilt fixture and verified `snapshot_callback_tail_jump` ends in `jmpq *%rax`, leaving the original caller return PC on the Windows x64 stack.
- 19:33-19:41 UTC - Added indirect-jump entry/return pairing to extraction and mutation audit, expanded the real TTD regression assertions, updated model and analysis documentation, and formatted the debugger module.
- 19:38-19:46 UTC - Ran the TTD analysis integration target repeatedly during implementation. The focused snapshot case passed after each final source revision. A later unfiltered run used the restored, stale tracked fixture and failed before reaching snapshot assertions; rebuilding the fixture and rerunning the full focused target fixed the setup issue.
- 19:48 UTC - The final full `ttd_analysis` run passed, generated fixture artifacts were restored, and the final diff check completed.
- 19:53 UTC - Completed the execution report and confirmed the original trace file was not present at either repository-relative path.

## Implementation Details

- [`services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm) now registers TTD's indirect-jump callback in both replay passes. For a selected target entry, it reads the Windows x64 caller return PC from `[RSP]`, captures the entry arguments through the existing snapshot path, and pairs completion with the original return event. Ordinary call handling uses the same frame-creation helper. Unpairable entries fail closed with an `ambiguous_call` diagnostic, and a selected caller whose frame is replaced by an unmodeled tail call is marked unsupported rather than emitted as a misleading snapshot.
- [`services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm`](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm) asserts that the callback target is scanned twice and produces two snapshots: one for a normal indirect `CALL`, and one for the optimized indirect tail `JMP`. It checks the exact little-endian argument and return bytes for each invocation.
- [`services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp`](../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp) adds the separately optimized noinline tail-call wrapper. [`debugger_debuggee.cpp`](../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp) invokes it with a distinct value and keeps its return observable so TTD records the behavior.
- [`trace_test_snapshot_model.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm) documents that active and audit intervals can begin at indirect tail-jump entries. [`analysis/README.md`](../services/debugger/win_ttd/analysis/README.md) documents the pairing contract and regression coverage.
- No per-jump telemetry was added because indirect-jump callbacks run at instruction-event frequency. Existing extraction operation telemetry reports aggregate invocations, created snapshots, and unsupported outcomes for the newly recognized entry.

## Problems and Resolutions

- Running `services/debugger/win_ttd/tests/data/build.bat` from the repository root failed after 1.31 seconds because the batch file invokes `cl.exe` with source filenames relative to `tests/data`. Running `build.bat` with `services/debugger/win_ttd/tests/data` as the working directory succeeded in about 2.15 seconds.
- A full `build.bat ttd_analysis` run took 8.45 seconds and failed at an earlier fixture-symbol assertion because the tracked debuggee executable had already been restored after a successful test run. The root build wrapper intentionally does not rebuild this fixture. Rebuilding it from `tests/data` and rerunning the full analysis target passed.
- `tidy.bat debugger --check` completed successfully but processed zero files and skipped 35 module consumers because the wrapper cannot pass MSVC `.ifc` module consumers to clang-tidy. The production `.cppm` sources were compiled by the CMake/MSVC build instead.
- The original `recode\traces\test_analyzers_integration.run` file was not present in either checked-out repository path, so it could not be replayed directly. The regression reproduces the confirmed indirect-tail-jump shape in the service's real TTD fixture and verifies the generated invocation data.

## Validation

- `services/debugger/win_ttd/tests/data/build.bat` - succeeded three times when run from its own directory; the initial invocation from the repository root failed as described above.
- `& 'C:\Program Files\LLVM\bin\llvm-objdump.exe' --disassemble --demangle services/debugger/win_ttd/tests/data/debugger_debuggee.exe | Select-String -Pattern 'snapshot_callback_tail_jump' -Context 2,14` - confirmed that the fixture wrapper reaches `snapshot_callback_mask` using `jmpq *%rax` and has no separate CALL fallthrough at that entry.
- `build.bat ttd_analysis` - run six times. The first full run passed; three focused `--gtest_filter=WinTtdFunctionTestSnapshot.CapturesRecoveredAddAbiAndReportsUnsupportedTargetInOnePass` runs passed after successive source revisions; one later full run failed only because it used the restored stale fixture; the final full run passed after fixture rebuild. The final `ttd_recorder_tests` passed in 0.53 seconds and the final `win_ttd_analysis_tests` passed in 1.52 seconds. The snapshot integration case asserts two callback snapshots and their exact argument/return bytes.
- `format.bat debugger` - run four times; each completed successfully and formatted 44 files. The final diff contains only the intended implementation, fixture, test, documentation, and task reports.
- `tidy.bat debugger --check` - run twice; both wrapper runs exited successfully, but each reported zero processed files and 35 skipped C++ module consumers.
- `ctest --test-dir build -N -R 'win_ttd_analysis_tests|ttd_recorder_tests'` - confirmed both focused CTest registrations.
- `git diff --check` - passed after formatting and at final review.
- No VS Code E2E tests were created or run.

## Performance and Process Reflection

- Wall-clock duration was approximately 30 minutes, from 19:23:24 to the final report update at 19:53:02 UTC.
- Estimated time split, rounded from activity windows and command-reported durations: about 8 minutes investigating the callback contract and reviewing replay state, 9 minutes editing and documenting, 2 minutes running format/build/test/tidy commands, 4 minutes on fixture setup and recovery, and 7 minutes on diff review and reporting.
- The six `ttd_analysis` wrapper invocations consumed approximately 110 seconds total. The repeated focused runs followed two small implementation refinements and ensured the real replay test exercised the final callback logic. The final full suite was rerun only after the fixture was correctly rebuilt. The test binary was not rebuilt by the root wrapper, so future runs must build `tests/data` first if its tracked fixture executable has been restored.
- The initial wrong-directory fixture build and the stale-fixture full test were avoidable setup delays. Running fixture preparation from its own directory and keeping the rebuilt executable until all final tests finish would reduce repeat work.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. The main limitation is that clang-tidy currently skips all MSVC module consumers through the mandated wrapper.

## Final Outcome

- Implemented snapshot entry and return pairing for selected functions reached by an optimized indirect tail jump. The callback regression now expects two snapshots for `callback_mask`, covering both the pre-existing indirect `CALL` and the newly supported tail `JMP`.
- The focused TTD analysis build and full registered C++ test target pass after rebuilding the real debuggee fixture. Formatting and diff checks pass. No VS Code E2E tests were created or run.
- The exact user `.run` trace was unavailable in the checkout, so verification used a real recorded TTD fixture reproducing the trace's indirect tail-jump entry shape. Read-only clang-tidy coverage of C++ modules remains unavailable through the current repository wrapper.
