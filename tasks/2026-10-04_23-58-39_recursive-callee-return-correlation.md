# Recursive Callee Return Correlation Investigation

## Task Statement

Investigate and fix why the `FUN_140001180` snapshot records mock callee `FUN_1400011B0` with argument `2` and result `3`, even though the result for that dynamic callee frame should be `6`. The caller snapshot's `expectedReturn` is `7`. The user suspects recursive frame association but asks to determine whether recursion is actually the cause.

The user supplied these function bodies: `FUN_140001180(n)` returns `2` for `n < 1`, otherwise returns `FUN_1400011B0(n - 1) + 1`; `FUN_1400011B0(n)` returns `3` for `n < 1`, otherwise returns `FUN_140001180(n - 1) + 2`.

The supplied snapshot identifies target RVA `4480` (`0x1180`), invocation argument `3`, and one mock call to callee RVA `4528` (`0x11B0`) with argument `2`, result `3`, `callOrdinal` 0 and `calleeOccurrence` 0. Its `expectedReturn` is `7`. Evaluating the shown call tree gives beta(0)=3, alpha(1)=4, beta(2)=6, alpha(3)=7. The recorded mock result therefore resembles the deepest beta frame's result instead of the beta(2) frame's result. Preserve this as a hypothesis until callback and pairing evidence confirms the root cause.

Add focused regression coverage. Do not create or run VS Code E2E tests. Continue in the existing isolated worktree.

## Execution Timeline

- 2026-10-04 23:58:39 UTC - Began the follow-up task in the existing worktree after confirming the branch and clean working tree. Created this report and the plan before source inspection.
- 2026-10-05 00:00:26 UTC - Reviewed the replay callback, SDK contract, current pending-mock frame model, recursive Step Over implementation, and the existing production RPC regression test. Confirmed the failure mechanism before editing production code.
- 2026-10-05 00:03:52 UTC - Added exact recursive return assertions to the production RPC integration test so the known incorrect `3` result is observable before changing replay behavior.
- 2026-10-05 00:10:47 UTC - Ran the focused RPC regression once before the fix. `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame` failed as expected: serialized `mockCalls[0].result` was `3` instead of `6`. The first build was cold and took about 76 seconds including configure/build; CTest took 23.68 seconds, with the two related patch SDK test executables also passing.
- 2026-10-05 00:10:47 UTC - Implemented per-mock nested CALL depth in the replay model and callback, added fail-closed overflow handling, and documented the recursive return-pairing contract in the analysis README.
- 2026-10-05 00:18:43 UTC - The first post-fix run passed the alpha mock-result and expected-return checks, then exposed a related selected-target pairing defect when the same test separately extracted `FUN_1400011B0`: inner beta(0) returned to the same PC as the outer selected beta(2) frame, leaving the invocation unsupported. Plan review addendum extended frame-depth tracking to selected target and audit stacks.
- 2026-10-05 00:24:03 UTC - Added nested CALL-depth tracking to selected invocation and mutation-audit frames. The RPC regression now checks beta(2)'s selected-target return is 6; recursive beta(0) is intentionally not emitted as a separate root snapshot.
- 2026-10-05 00:26:17 UTC - The third focused `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame` run passed all three selected CTest executables. The RPC GoogleTest passed in 24.59 seconds and covered both target extractions. Read-only tidy checks passed, with MSVC module consumers skipped by the repository wrapper.
- 2026-10-05 00:28:48 UTC - The compile-only `build.bat all` integration check failed in an unrelated decompiler link step with MSVC LNK1227 (`AddrSpace` weak destructor defaults conflict between `sleigh_runtime` and `recode.decompiler`). No E2E tests were run. Final diff/status review found only the intended replay model, replay implementation, RPC regression, analysis README, and the two task documents.
- 2026-10-05 00:34:21 UTC - Rechecked the final source diff, task plan/review, repository status, and whitespace validation. Confirmed no independent Step Over or non-recursive snapshot test was run in this task; the focused regression covers recursive snapshot extraction through the production RPC path.

## Implementation Details

The provided values evaluate as `beta(0) = 3`, `alpha(1) = 4`, `beta(2) = 6`, and `alpha(3) = 7`. In [`services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm), `finish_mock_call` currently pairs a pending mock only by its caller return address. TTD can report the same return address for recursive activations, so the deepest `beta(0)` RET matches and consumes the still-open outer `beta(2)` frame. The SDK callback contract has no per-activation identifier; replay must account for nested CALL/RET depth.

The implementation counts nested calls on active target and mock frames and in the mutation-audit frame stack. A matching return closes a frame only if its depth was zero before that RET; overflow leaves the frame fail-closed. The RPC regression checks alpha argument `3`, mock argument `2`, mock result `6`, and expected return `7`; it also extracts `FUN_1400011B0` and checks beta(2)'s selected-target return is 6 rather than the inner beta(0) value 3.

## Problems and Resolutions

Confirmed root cause: return-address equality alone is ambiguous when recursive instances share static callsites. The pre-fix regression reproduced result `3`; the initial mock-only fix corrected the alpha snapshot but a second target extraction revealed the same ambiguity in selected invocation completion. Dynamic-depth correlation now covers mock, target, and audit frames. Two unrelated observations were handled: the formatter wrappers reflowed purpose comments in sibling RPC modules, and those unintended changes were reverted; the repository-wide compile-only check fails at the unrelated LNK1227 decompiler link step.

## Validation

The analyzer `.run` trace is available through `TTD_TEST_TRACE`.

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame` was run three times: the pre-fix run failed on result `3` vs `6` (about 75.7 seconds total; CTest 23.68 seconds), the mock-only run failed on the selected beta target being unsupported (about 60.6 seconds; CTest 25.15 seconds), and the final run passed (about 62.2 seconds; CTest 24.72 seconds). Each CTest selection also started the two patch SDK test executables; both passed on all three runs.
- Compile-only `build.bat all` ran once and failed after about 11.7 seconds at the unrelated decompiler/sleigh LNK1227 link error described above. No CTest/E2E tests ran in this command.
- `format.bat debugger` and `format.bat rpc` were each run twice; all four commands succeeded. The RPC subtree wrapper reformatted module-purpose comments in sibling modules, so those unrelated source diffs were reverted.
- `tidy.bat debugger --check` succeeded in about 1.3 seconds, processing 0 files and skipping 35 module consumers. `tidy.bat rpc --check` succeeded in about 4.8 seconds, processing 2 non-module files and skipping 86 module consumers because clang-tidy cannot parse the MSVC `.ifc` consumers.
- `git diff --check` passed. VS Code E2E tests and the full CTest suite were not run, following the user's explicit restriction.
- No standalone Step Over test or separate non-recursive snapshot test was run; the RPC regression was scoped to the supplied mutual recursion defect. The Step Over implementation was not modified.

## Performance and Process Reflection

Total wall-clock duration was 0 hours 35 minutes 42 seconds (2026-10-04 23:58:39 to 2026-10-05 00:34:21 UTC). Based on milestone intervals, investigation and plan review took about 7 minutes, implementation/code review/report work about 23 minutes, and command/build/test/tidy/format waiting about 4 minutes (measured command wall time was about 4 minutes). Three focused RPC build/test runs were used: one intentionally red baseline, one red run exposing selected-target return pairing, and one passing regression. The final CTest pass took 24.72 seconds; no test suite was rerun after it. The full compile-only integration check was attempted once and failed for an unrelated LNK1227 conflict.

The broad `format.bat rpc` wrapper touched 88 files per invocation to reflow existing module-purpose comments; unrelated edits were reverted. Restoring those files updated their timestamps and caused two avoidable incremental rebuilds of the RPC dependency graph (164 Ninja steps each, roughly one minute apiece). A file-scoped formatter wrapper would prevent this churn. Clang-tidy's current MSVC module limitation means changed `.cppm` sources were validated by compilation and runtime integration rather than tidy. No agents, worktree conflicts, or duplicated parallel implementation work occurred.

## Final Outcome

Completed: recursive CALL/RET depth now associates a RET with the correct dynamic mock or target frame, and the production RPC regression proves beta(2) returns `6` while alpha(3) returns `7`. Formatting, focused build/tests, read-only tidy, and diff checks completed. No standalone Step Over or non-recursive snapshot regression was run. The unrelated repository-wide decompiler LNK1227 failure remains outside this task. No E2E/full CTest execution was performed, per the user's restriction.
