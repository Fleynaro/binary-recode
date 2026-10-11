# Analysis Completion Summary

## Task Statement

Keep the Analyze Project dialog open after analysis completes and replace its live progress view with a useful completion report. Show a total duration and a per-analyzer summary with elapsed time, status, and truthful work measures such as processed addresses/events and created or removed entities where the backend can measure them. Extend backend progress reporting and RPC contracts as needed. Implement the work in the paired `onboarding-analysis` worktree. Do not run E2E tests; focused unit and integration checks are allowed.

## Execution Timeline

- 2026-10-11 01:16:01 UTC — Created this report before implementation; inspected the analysis lifecycle and progress contract.
- 2026-10-11 01:20 UTC (approx.) — Chose callback timings plus distinct input-address/event counts and signed per-collection cardinality deltas as measurable summary data.
- 2026-10-11 01:24 UTC (approx.) — Added native progress fields, RPC serialization, contract validation, and the terminal summary component; kept the dialog mounted at completion.
- 2026-10-11 01:26 UTC (approx.) — Frontend type checks passed; fixed an ambiguous UI assertion after the first focused test run.
- 2026-10-11 01:28 UTC (approx.) — Analyzer integration build passed. RPC build first encountered locked publication files; redirected the build and publication paths into the task worktree's ignored `.build` directory.
- 2026-10-11 01:34 UTC (approx.) — Isolated RPC compilation completed; attached the read-only SLEIGH specification directory to its test resource root and passed the targeted RPC integration tests.
- 2026-10-11 01:36 UTC (approx.) — Re-ran the four affected Webview test files; all 79 tests passed.
- 2026-10-11 01:38 UTC (approx.) — Tightened callback timing capture on failure paths; rebuilt analyzer and RPC targets and reran their integration checks successfully.
- 2026-10-11 01:41 UTC — Completed diff checks, worktree status review, and verification that the original build's locked executables and DLLs remained present.

## Implementation Details

- Added signed collection-size deltas and per-analyzer elapsed time, input event/address counts, and emitted event counts to [analyzer_types.cppm](../services/analyzers/shared/src/analyzer_types.cppm). The measurements deliberately distinguish collection growth/shrinkage from in-place record refinement.
- Timed scheduled analyzer callbacks and lifecycle finalization, and accumulated work counts in [analyzer_manager.cppm](../services/analyzers/shared/src/analyzer_manager.cppm). Error-path timestamps are captured before artifact accounting; finalization failures preserve whether the analyzer was disabled before changing the displayed state.
- Serialized a full elapsed-time and per-analyzer ledger snapshot in [analysis.cppm](../runtime/rpc/service/analysis.cppm), with sparse `entityDelta` objects. Updated [API.md](../runtime/rpc/API.md), the shared analyzer README, and analyzer/RPC integration assertions.
- Extended frontend contracts and validation at both RPC boundaries in the paired `re-vscode` worktree. Added [AnalysisCompletionSummary.tsx](../../re-vscode/webview/src/components/AnalysisCompletionSummary.tsx) for aggregate and per-analyzer outcome metrics, and integrated it with the progress monitor. The summary shows total time, summed analyzer callback time, input traffic, net entity changes, stage outcomes, analyzer status/time, and per-family changes. Details and caveats remain available in the dialog.
- Kept the final backend snapshot available for the completion view and retained the dialog after submission. Before Analyze is pressed, the dialog continues to show analyzer settings; a prior run's terminal snapshot does not force the settings view into summary mode.

## Problems and Resolutions

- The first UI test run failed because `1.15 s` correctly appears both in aggregate timing and in the analyzer row. Scoped the assertion to the summary container; the new completion-flow UI test then passed.
- A broader UI test-file run had one unrelated graph-focus test exceed its default 5-second timeout while running alongside a native build; the completion-flow assertion passed in that run. Re-ran the exact completion-flow test without build contention and it passed. This is recorded as validation noise, not hidden.
- The RPC build first failed before compilation because `build.bat rpc` tried to refresh backend files in the default build directory while a backend process held them. Overriding only `RECODE_BUILD_DIR` still let the script clear its default publication directory. Redirected both roots under ignored `.build`, leaving the running process and its files untouched.
- The isolated RPC executable initially could not find `x86-64.sla` because the build's resource root also followed the temporary publication root. Added a junction in the ignored build output to the repository's existing SLEIGH specifications, then reran the target tests successfully. The default build's backend executable and DLLs were checked afterward and remained present.
- CMake emitted existing module-location disagreement diagnostics during Ninja dyndep generation for the PDB Universal and Microsoft Demangler modules. Ninja continued, linked the changed targets, and the filtered RPC tests passed; this did not block the build.
- One read-only PowerShell artifact check initially failed to parse because the pipeline followed a `foreach` statement directly (0.08 seconds). Rewrote it as a pipeline over the filename list; the corrected check succeeded and confirmed every inspected default-build artifact still existed.
- One code review found the finalization failure path checked whether a row was disabled only after setting it to failed. Captured the prior disabled state before changing the row so disabled-stage cleanup time is not misattributed. Failure-path callback time is also captured before result-accounting work.

## Validation

- Passed: `pnpm build:contracts` — 2.28 seconds.
- Passed twice: `pnpm --filter @recode/webview typecheck` — 9.41 and 13.45 seconds.
- Passed: `pnpm --filter recode-vscode typecheck` — 4.87 seconds.
- Passed: `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` — 38 tests, 1.55 seconds test duration (2.51 seconds command wall time).
- Initial focused Webview batch: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/analysisProgressMonitor.test.tsx tests/ui.test.tsx tests/store.test.ts tests/rpcClient.test.ts` — 78 passed, 1 failed due to the duplicate-text query described above; the monitor, RPC-client, and store files passed.
- Follow-up UI file run: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/ui.test.tsx` — completion flow passed; one unrelated graph-focus test timed out at 5 seconds during concurrent native compilation. Full run took 78.55 seconds.
- Passed focused completion-flow test: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/ui.test.tsx -t "keeps the analyzer dialog open and shows the completion summary after success"` — 1 passed, 3.37 seconds test duration (4.26 seconds command wall time).
- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 --testTimeout=15000 tests/analysisProgressMonitor.test.tsx tests/ui.test.tsx tests/store.test.ts tests/rpcClient.test.ts` — 79/79 tests, 34.67 seconds total.
- Passed twice: `build.bat analyzer --test --gtest_filter=AnalyzerGlobalIntegrationTest.RunsCompleteBuiltinPipelineAndRemainsStable` — both builds completed and CTest reported 31/31 registered analyzer test executables passed; CTest durations were 2.17 and 1.52 seconds. The final incremental build, after the callback timestamp adjustment, took about 54 seconds overall.
- Passed twice after isolated setup: `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination:BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution`, with `RECODE_BUILD_DIR` and `RECODE_SOURCE_ROOT` redirected under ignored `.build/analysis-summary-*`. The filtered RPC integration cases passed; each run also passed the two selected patch SDK test executables, for CTest 3/3. The initial isolated compile/test attempt used only `BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution` and failed at fixture setup because the temporary resource root did not yet link the `.sla` file. The final rebuild after the callback timestamp adjustment took about 132 seconds overall.
- Two RPC build attempts failed immediately before compilation (0.33 and 0.37 seconds) while the build script tried to replace locked files in its default publication path. The isolated full RPC compile took about 238 seconds before reaching the `.sla` fixture issue; the resource-linked retry took 9.56 seconds. No user process was stopped.
- Passed: `git diff --check` in both paired worktrees. The corrected read-only build-artifact check took 0.13 seconds and confirmed the backend executable and inspected DLLs remained present; its initial syntax error took 0.08 seconds.
- No E2E tests were added or run.

## Performance and Process Reflection

- Total wall time: about 25 minutes 34 seconds from report creation. Estimated active investigation took 7 minutes, editing and review took 6 minutes, builds and test processes took roughly 11 minutes, and the remainder was output waiting/tool overhead. The categories are approximate and based on UTC timestamps plus reported command durations.
- Frontend validation stayed focused on contracts, type checks, the monitor/store/RPC tests, and the new terminal dialog flow. One 78.55-second UI-file run overlapped a native build and produced a timeout in an unrelated graph test; the exact new flow test passed separately.
- Analyzer validation used the narrow analyzer build target and one GoogleTest filter. The runner still discovered and launched the target's 31 registered analyzer test executables; this was not an E2E suite.
- The default RPC publication step attempted to replace files held by a running backend. Two immediate retries failed (about 0.33 and 0.37 seconds); redirecting both the CMake build and publication roots into ignored `.build` isolated the task. A fresh RPC configuration made the first native compile expensive (about 238 seconds); later runs reused it. No user process was stopped.
- No agent/worktree conflicts occurred. No formatting or static-analysis tools were run. No E2E tests were run, as requested.

## Final Outcome

- The dialog now remains open after terminal success or failure and shows a reviewable per-analyzer completion report with measured durations, status, invocation/event/address counts, emitted events, and signed collection changes. The RPC contract, both frontend validation boundaries, unit/integration coverage, and API/module documentation are updated.
- The summary's record counts are signed collection-size changes around callbacks, not unique entity identities; changes that preserve collection size are not counted. Input addresses and event counts can repeat across invocations. Running-analyzer percentage remains indeterminate where the analyzer contract does not expose internal work fractions.
- Final checks passed in both worktrees; no E2E tests were run. No further implementation work is pending.
