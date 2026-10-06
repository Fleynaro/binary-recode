# TTD Snapshot Consumer Fixes

## Task Statement

Implement focused fixes and regression tests in the authorized paired worktree: backend `C:\RE\wt\ttd-snapshot-tests\re`, paired frontend `C:\RE\wt\ttd-snapshot-tests\re-vscode`. Do not modify the frontend. Read the backend `AGENTS.md` and `services/debugger/win_ttd/analysis/review/2026-10-06_10-49-21_ttd-function-snapshot-deep-review.md`. Coordinate only SDK/runtime tests owned by this worktree.

Fix M03 in `sdk/patch/snapshot_test_runtime.cppm` so a known recorded empty argument vector rejects non-empty edited arguments while preserving the intentional edited-empty stale-argument case; add regressions to `sdk/patch/tests/patch_sdk_tests.cppm`.

For M02, inspect the generic indirect-dispatch callback API and existing metadata. Make dispatch identity-aware when the edited expression can provide an identity, preserve normal-mode behavior, and do not trust the omitted deferred call in snapshot mode. Transform and test files may be changed only if essential. At minimum, reject or explicitly fail closed when generic callee identity cannot be verified rather than silently consuming an ordered mock for another destination; avoid rejecting legitimate same-destination cases without a plan.

For H01, do not make absolute effects unconditional expectations or reject legitimate overwritten inputs. Investigate whether the schema can safely encode consumed mock-boundary preconditions. Add producer and consumer tests only if implementable compatibly within this scope. Otherwise leave H01 unresolved, document the exact limitation in this report, and send the coordinator evidence.

Edit only implementation files within the authorized scope and this execution report. Run `build.bat patch --test` (or focused SDK tests followed by normal full patch mode) with a finite timeout. Do not edit the coordinator report or unrelated agent files. Do not commit. Report changed files, tests, timing, and unresolved H01 status.

## Execution Timeline

- 2026-10-06 11:13:38 UTC: Began in the authorized backend worktree; read `AGENTS.md` and the requested deep-review report. Confirmed branch `re/ttd-snapshot-tests` and observed a pre-existing untracked task report, which is outside this task and will remain untouched.
- 2026-10-06 11:14-11:15 UTC (approx.): Inspected the SDK callback/context API, runtime argument checks, snapshot core model/JSON writer, and mock-call entry/return capture. Confirmed the explicit `TargetAddress` callback overload already routes through stable identity validation and preserves normal-mode deferred invocation.
- 2026-10-06 11:15 UTC (approx.): Changed the concrete runtime to fail closed on generic indirect dispatch with no supplied identity; narrowed the stale-argument exception to edited-empty calls; added SDK runtime and routing regressions.
- 2026-10-06 11:15-11:17 UTC (approx.): Formatted the SDK patch module, ran `build.bat patch --test`, read-only `tidy.bat patch --check`, and `git diff --check`. Sent the coordinator exact H01 schema/producer evidence and unresolved status.

## Implementation Details

- [`sdk/patch/snapshot_test_runtime.cppm`](../sdk/patch/snapshot_test_runtime.cppm): `verify_call_arguments` now permits only the intentional edited-empty stale-prototype case; a non-empty edited vector is compared against a recorded empty vector and rejected by the count check. The concrete snapshot runtime now rejects generic ordered indirect dispatch because its API provides no identity and snapshot mode deliberately omits the deferred call body. The existing identity-aware `invoke_indirect_call(TargetAddress, ...)` continues through `invoke_function`, which compares the recorded stable module/RVA.
- [`sdk/patch/tests/patch_sdk_tests.cppm`](../sdk/patch/tests/patch_sdk_tests.cppm): Added regressions for recorded-empty/edited-nonempty rejection, generic identity-unavailable rejection, valid same-destination identity-aware dispatch, changed destination rejection, and normal-mode deferred invocation. The pre-existing `ReplaysZeroArgumentCallAgainstRecoveredCalleePrototype` remains the positive stale-argument case (recorded nonempty, edited empty).
- H01 remains unresolved by design. [`core/domain/function_test_snapshot.cppm`](../core/domain/function_test_snapshot.cppm#L236) models each mock with arguments, result, completion, and post-call effects, but no consumed-memory preconditions. [`trace_test_snapshot_json.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_json.cppm#L216) serializes only those fields. [`trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm#L1247) captures scalar/pointer arguments at callee entry, while [`trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm#L1505) captures caller-observed effects at return. Safe H01 support therefore needs coordinated core/schema, provenance/capture, serialization, and consumer changes plus byte-version/overlap semantics. Treating absolute effects as preconditions would reject legitimate target-owned writes that the callee overwrites. Coordinator evidence was sent on the shared board.
- No frontend files, transforms, coordinator reports, unrelated agent files, or commits were touched.

## Problems and Resolutions

- M02 cannot safely infer a stable trace identity from the generic deferred lambda: snapshot mode intentionally never evaluates it. Resolution: fail closed in the concrete snapshot runtime and keep the existing explicit identity-taking SDK overload as the verified route; the normal-mode lambda execution path is unchanged and regression-tested. Generic transformed callsites that cannot provide identity will now report an explicit unsupported failure instead of silently consuming another destination's mock.
- H01 has no schema-compatible consumed-precondition field and the producer does not capture callee-consumed pointee bytes. It is explicitly unresolved; no producer or consumer change was attempted because partial/absolute effect reuse could reject legitimate overwritten inputs or preserve the false pass.
- The first formatting invocation, `format.bat patch`, failed because PowerShell does not resolve a current-directory batch file without `.`-path qualification (under one second). Retried successfully as `.\format.bat patch`.
- A `Get-Date -AsUTC` timing probe failed because Windows PowerShell 5.1 lacks that parameter (under one second); UTC time was obtained with `(Get-Date).ToUniversalTime()` instead.
- Concurrent edits appeared in other TTD analysis files and other agents' task reports during the session. They are outside this task; no conflicting lines were edited or reverted.

## Validation

- `.\format.bat patch` (one successful run, 120,000 ms timeout): formatted 22 files in the SDK patch tree. Final tracked implementation diff remained limited to the two authorized SDK source/test files; concurrent TTD edits were not touched.
- `.\build.bat patch --test` (one run, 600,000 ms timeout): succeeded. Both registered tests passed: `recode_patch_sdk_tests` and `recode_patch_sdk_runtime_tests` (2/2 CTests). Reported CTest duration was 0.74 s; CMake configure/generate reported 3.5 s and 1.1 s respectively. Overall command wall time was not captured separately and is estimated at roughly 10-20 s from the synchronous tool run.
- `.\tidy.bat patch --check` (one run, 600,000 ms timeout): exited successfully but clang-tidy processed 0 translation units and skipped 21 because SDK `.cppm`/module consumers cannot be parsed with the MSVC `.ifc` build. This is a tooling limitation, not a clean static-analysis result.
- `git diff --check` (one run): passed with no whitespace errors. Git emitted line-ending conversion warnings for active worktree files; no normalization changes were made by this command.
- No focused-only test run or full-project build was repeated; the requested focused `patch --test` mode covers the changed SDK/runtime tests without the expensive all-project suite.

## Performance and Process Reflection

- Wall-clock elapsed: approximately 4 minutes 50 seconds from 11:13:38 UTC through the 11:18:27 UTC completion-time probe (calculated from timestamps; no process-wide stopwatch was active). Investigation took approximately 2 minutes, edits and report updates approximately 1.5 minutes, formatting/build/static validation approximately 30-45 seconds, and waiting was negligible. Estimates overlap due synchronous tool-call overhead.
- Validation count/duration: formatting succeeded once; `build.bat patch --test` ran once (CTest 0.74 s; overall command estimated 10-20 s); `tidy.bat patch --check` ran once (0 translation units analyzed, 21 skipped; exact elapsed not captured); `git diff --check` ran once. Two trivial command-resolution/time-probe failures took under one second each and were resolved immediately.
- The focused patch build was appropriate because only the SDK test runtime and its tests changed. Full-project validation was intentionally skipped to avoid unrelated build cost; no validation command was repeated expensively.
- Parallel agents used the same paired worktree and added task reports/TTD analysis edits. No source conflict, rebase, blocked file, or duplicated implementation work occurred; all non-owned changes were left intact.
- A future run could be faster with a timer captured around each synchronous validation and by avoiding the initial PowerShell batch-file and `Get-Date` parameter retries. Schema-level H01 work should be assigned as a coordinated producer/consumer change rather than attempted as an SDK-only patch.

## Final Outcome

- M03 is fixed and has a focused regression; the intentional edited-empty stale-argument case remains covered and passing.
- M02 is fail-closed for identity-free generic dispatch in the concrete snapshot runtime. Stable same-destination identity-aware dispatch remains accepted, changed identities are rejected, and normal-mode deferred execution remains unchanged.
- H01 is unresolved with exact model, serialization, and producer limitations recorded above and reported to the coordinator. No unsafe absolute-effect expectation was introduced.
- Only `sdk/patch/snapshot_test_runtime.cppm`, `sdk/patch/tests/patch_sdk_tests.cppm`, and this task report were authored for this task. Frontend untouched; no commit created.
