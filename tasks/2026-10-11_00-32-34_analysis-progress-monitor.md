# Analysis Progress Monitor

## Task Statement

Replace the uninformative “Preparing analysis pipeline...” status and stationary 0% progress display in the Analyze Project dialog with a clear progress monitor suitable for analyses that take several minutes. Show which analyzers have completed, which analyzer is currently running, and which selected analyzers remain. Provide an overall 0–100% progress indicator when the available backend signals support a defensible estimate, and show per-analyzer progress where available. Keep secondary diagnostic details collapsed by default. Design and review the implementation plan in Markdown before implementing it. Work in the existing paired `onboarding-analysis` worktree. Do not run or add E2E tests; focused unit and integration checks are allowed.

The user attached a screenshot of the Analyze Project dialog showing a long analyzer list, a progress bar at 0%, and the status “Preparing analysis pipeline...”. The analyzer settings occupy most of the dialog, while the progress area provides no useful stage or completion information.

## Execution Timeline

- 2026-10-11 00:32:34 UTC — Created this report at task start in the existing paired worktree. Beginning backend/frontend progress-flow investigation before drafting the implementation plan.
- 2026-10-11 00:34–00:36 UTC — Traced the synchronous `analysis/start` request and event-driven analyzer scheduler. Confirmed analyzer-local fractions are unavailable and that one analyzer may be invoked more than once. Wrote and reviewed the [implementation plan](analysis-progress-monitor-plan.md) before coding.
- 2026-10-11 00:36–00:52 UTC — Implemented the C++ analyzer lifecycle snapshot, propagated it through the project analysis call chain, and added sequenced `analysis/progress` JSON-RPC notifications. Added focused backend integration assertions.
- 2026-10-11 00:43–00:56 UTC — Added the TypeScript contract, extension-host validation and routing, retained/replayed Webview state, the monitor component, and focused frontend tests. Kept the analyzer configuration hidden after submission while retaining the monitor independently of dialog visibility.
- 2026-10-11 00:52–00:57 UTC — Built the analyzer and RPC targets with focused integration filters. Corrected an operation-ID conversion compile error, rebuilt RPC, and passed the selected cases.
- 2026-10-11 00:56–00:59 UTC — Added terminal progress recovery from host-observed RPC outcomes so a closed/reloaded Webview does not remain on a stale finalizing snapshot. Re-ran focused unit tests, typechecks, production builds, and both staged/unstaged whitespace checks.

## Implementation Details

- Added analyzer progress phases, per-analyzer lifecycle states, invocation counts, skipped/disabled outcomes, and observer callbacks in [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) and [`analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm). The manager reports aggregate lifecycle transitions only; it does not claim an internal percentage that analyzers cannot provide. Observer failures are isolated from analysis correctness.
- Threaded progress through [`legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm), [`analysis_coordinator.cppm`](../runtime/project/analysis/analysis_coordinator.cppm), [`project_session.cppm`](../runtime/project/project_session.cppm), and [`project_facade.cppm`](../runtime/api/project_facade.cppm). Added preparing, validation, result publication, and commit stages around the actual scheduler work.
- Added a sequenced `analysis/progress` notification to [`analysis.cppm`](../runtime/rpc/service/analysis.cppm), wired its publisher through [`backend_service.cppm`](../runtime/rpc/backend_service.cppm) and [`main.cpp`](../runtime/rpc/main.cpp), and documented the payload in [`API.md`](../runtime/rpc/API.md). The final `analysis/start` response now reflects actual terminal analyzer states instead of synthesizing completion for every selected ID.
- Defined the shared notification and Webview message in the frontend [contracts](../../re-vscode/contracts/src/index.ts). [`backendClient.ts`](../../re-vscode/extension/src/backendClient.ts) validates bounded notification fields, while [`globalSearchView.ts`](../../re-vscode/extension/src/globalSearchView.ts) routes updates to lifecycle Webviews, replays the latest snapshot after readiness, and derives terminal recovery from the matching host RPC outcome.
- Added validated host-message handling and operation-scoped state in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts) and [`store.ts`](../../re-vscode/webview/src/state/store.ts). Ordinary RPCs retain their existing timeout; `analysis/start` has a bounded 60-minute deadline so the Webview can await multi-minute runs.
- Added the self-contained [`AnalysisProgressMonitor.tsx`](../../re-vscode/webview/src/components/AnalysisProgressMonitor.tsx) and styles. The compact view shows stage text, estimated overall progress, resolved/remaining counts, and the active/recent analyzer; details stay collapsed. Active analyzer work is indeterminate, and the estimate stays below 100% until RPC success.
- Integrated the monitor with [`WorkspaceGate.tsx`](../../re-vscode/webview/src/components/WorkspaceGate.tsx) and [`App.tsx`](../../re-vscode/webview/src/components/App.tsx), with focused tests in the backend analyzer/RPC integration suites and frontend [`analysisProgressMonitor.test.tsx`](../../re-vscode/webview/tests/analysisProgressMonitor.test.tsx), [`store.test.ts`](../../re-vscode/webview/tests/store.test.ts), [`rpcClient.test.ts`](../../re-vscode/webview/tests/rpcClient.test.ts), and [`backendClient.test.ts`](../../re-vscode/extension/tests/backendClient.test.ts).

## Problems and Resolutions

- The first Webview typecheck ran before rebuilding the generated contracts package and failed because its declarations did not include the new progress types. Rebuilt `@recode/contracts`, then corrected the missing event type import and optional operation-ID narrowing exposed by the next check.
- The first focused RPC build failed because `telemetry::current_operation_id()` returns a strong identifier, while the serializer takes a string. Passed the identifier's `.value()` and rebuilt successfully.
- Ninja emitted `CMake Error: Disagreement of location of the analyzer_pdb_universal/analyzer_demangler_microsoft module` during RPC dependency scanning. The wrapper continued through linking and the selected tests passed; the generator message was non-fatal and its cause remains an environment/tooling risk.
- `git diff --cached --check` found one extra blank line at the end of the plan. Removed it and reran staged and unstaged checks successfully.
- Several initial source/documentation searches used paths from the wrong checkout, and one initial plan-write attempt had a JavaScript template-string parse error. These failed before changing project files and were corrected immediately.

## Validation

- Backend analyzer integration: `.\build.bat analyzer --test --gtest_filter=AnalyzerGlobalIntegrationTest.RunsCompleteBuiltinPipelineAndRemainsStable` — passed. The wrapper reported 31/31 CTest entries successful; the filter selected the named analyzer integration case, while nonmatching GoogleTest binaries can start with zero matching cases. Total build/test command took about 102 seconds; selected case took 1.82 seconds.
- Backend RPC integration: `.\build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination:BackendServiceIntegrationTest.NativeAnalysisCatalogAndExecution` — passed after the identifier conversion fix. Two selected cases ran and passed (2.712s and 0.129s); CTest took 4.52s. The first invocation failed at C++ compilation before running tests; the successful rebuild took about 117 seconds.
- Frontend contracts: `pnpm build:contracts` — passed in 1.595 seconds.
- Frontend typechecks: `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck` — both passed in the final run (7.90s and 3.04s). The Webview typecheck had two earlier failures while generated declarations and imports were being corrected; the initial stale-declaration failure took 13.019s, and the post-contract source errors were corrected before the passing check.
- Webview unit tests: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/analysisProgressMonitor.test.tsx tests/store.test.ts tests/rpcClient.test.ts` — final run passed all 47 tests across 3 files in 3.08s. The focused suite was run twice; an earlier run passed 46 tests before the Webview replay test was added.
- Extension unit tests: `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts` — passed all 38 tests in 0.97s test time (about 1.0s command time on the final run).
- Production builds: `pnpm --filter @recode/webview build` and `pnpm --filter recode-vscode build` — passed in 1.94s and 3.23s. Vite retained the existing warning that the main minified JavaScript chunk is larger than 500 kB (925.15 kB).
- `git diff --cached --check` and `git diff --check` — passed in both backend and frontend worktrees after the plan whitespace correction.
- No E2E tests were added or run. Formatting and static-analysis tools were not run.

## Performance and Process Reflection

- Wall-clock duration was about 27 minutes, from 00:32:34 UTC through the final checks near 00:59 UTC. No additional worktree or parallel agent was used; work stayed in the requested paired `onboarding-analysis` worktree.
- Approximate effort: 5 minutes architecture/source investigation, 16 minutes implementation and focused review, and 6 minutes builds, tests, and their waits. These are estimates from the recorded milestones; tool invocations and edits overlapped slightly.
- The longest waits were the two native builds: analyzer about 102 seconds and successful RPC about 117 seconds, plus one failed RPC compile/retry of about 120 seconds. Rebuilding RPC was necessary after correcting the strong identifier conversion. The selected C++ filters kept test execution itself under five seconds.
- Frontend checks were fast after generated contracts were refreshed. The first stale-contract typecheck and one follow-up source error check cost roughly 20 seconds combined; both failures identified concrete fixes. Focused unit tests were rerun after adding snapshot rehydration coverage rather than running the full frontend suite.
- A similar change can be faster by building the shared contracts package immediately after editing its exported types and by checking strong-ID serialization signatures before the first native compile. The CMake module-location diagnostic may need a separate toolchain investigation if it recurs.

## Final Outcome

- The plan was written and reviewed before implementation. Backend snapshots now flow through standard RPC notifications to a dedicated, accessible frontend monitor. The monitor communicates real analyzer states, estimated overall progress, collapsed detail, and completion/failure; closing the dialog leaves analysis running and the host can restore its last terminal or in-flight snapshot after Webview reload.
- User-requested unit/integration checks and production builds passed. No E2E tests were run. Remaining limitations are truthful: the overall ratio is an estimate over unique enabled analyzer stages, and an active analyzer is indeterminate until native analyzers expose internal fractions. The non-fatal Ninja module-location diagnostic should be watched if it returns.
