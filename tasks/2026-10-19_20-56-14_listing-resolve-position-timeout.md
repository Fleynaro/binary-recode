# Listing Position Timeout Investigation and Fix

## Task Statement

Investigate and fix the `listing/resolvePosition` RPC timeout and application freeze that occurred after the user selected a global variable in Global Search. Inspect long spans and logs, identify the cause, and validate the correction.

## Execution Timeline

- 2026-10-19 20:56:14 UTC - Created this report at task start.
- 2026-10-19 20:59 UTC (approx.) - `rpc-agent.bat discover` found no live instance; inspected retained Grafana traces and followed the frontend navigation path.
- 2026-10-19 21:02 UTC (approx.) - Confirmed the Global Search global path called `symbol/references`, which builds source maps across the shared global header, all type files, and function files.
- 2026-10-19 21:04 UTC (approx.) - Replaced the global navigation fallback with an exact stable-ID lookup in the shared global-header source map and added focused regression coverage.
- 2026-10-19 21:04-21:09 UTC (approx.) - Ran the first `dev:extension:real:ready`; it reconfigured and rebuilt the existing backend build tree before opening the real Extension Development Host.
- 2026-10-19 21:09-21:12 UTC (approx.) - Used the explicit RPC manifest ID to query project status, bounded Global Search, one global source map, and listing position resolution; inspected correlated Tempo and Loki data.
- 2026-10-19 21:12 UTC (approx.) - Changed the no-generated-declaration case to leave the listing open quietly instead of showing a warning or invoking broad reference resolution.
- 2026-10-19 21:12-21:13 UTC (approx.) - Re-ran the focused test and type-check, then launched the final ready-mode session against the updated extension package.
- 2026-10-19 21:15:04 UTC - Reviewed the final diff and completed this report.

## Implementation Details

The slow resolver was not slow inside its backend handler. In retained trace `bae5d1b615f4bccc32eeb37035c2e031`, operation `op_95119734-c4be-40a2-9cd2-d0dcc2ed5007`, the `listing/resolvePosition` client span lasted 2,596.7 ms while the backend server span lasted 0.076 ms. The client send timestamp showed about 2,595 ms before backend dispatch; the resolver span itself lasted 0.019 ms. This points to queued/delivery delay before the resolver, not expensive resolver SQL.

The Global Search navigation trace `193878b7dc34fd582f5c52b6c30392df`, operation `op_90b745da10f24435a1929ab63967d721`, included `symbol/references` and 12,933 spans. It contained 15 nested `rpc.source.map` spans (448 ms total), 611 SQLite projection snapshots (578 ms total), and 611 PRAGMA spans (477 ms total). The implementation of `symbol/references` scans the global header, each type file, and every function source/header. It calls `generated_function_artifact` for functions; on a cache miss that helper requests native decompilation. The retained trace proves the broad map and SQLite work, but does not itself show a decompiler cache miss in that particular capture. The code path nevertheless allows one Global Search click to trigger decompilation of uncached functions, regardless of the automatic background-generation limit.

Global search now routes a global result through `GeneratedSourceController.openGlobalEntityInColumn`. It reads the single shared global-header map and selects only an exact `global` entry with the requested stable ID and `editTarget: name`. If the generated header has no mapped declaration, it leaves the listing active and does not call `symbol/references`. Function navigation is unchanged. The source-map cache continues to deduplicate concurrent requests, and the new `global_search.global_declaration.open` span records this stage.

Changed frontend files:

- [`generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts) - targeted global declaration navigation and child-span instrumentation.
- [`globalSearchView.ts`](../../re-vscode/extension/src/globalSearchView.ts) - routes global results through the targeted path.
- [`sourceMapping.ts`](../../re-vscode/extension/src/sourceMapping.ts) - exact stable-ID and name-token lookup.
- [`sourceMapping.test.ts`](../../re-vscode/extension/tests/sourceMapping.test.ts) - regression coverage for selecting a global name rather than its type token, and for a missing ID.

## Problems and Resolutions

The first `rpc-agent.bat discover` call reported no instances even though a live backend manifest and process existed. Its exact duration was not retained because it ran in a parallel diagnostic batch; it returned immediately. Selecting the manifest's explicit instance ID worked: `project/status` returned an open, analyzed project. A direct PowerShell health request failed with `NullReferenceException`; the combined health and RPC diagnostic command completed in 1.17 s, and the RPC call succeeded. Subsequent checks used `rpc-agent.bat` and Grafana.

The ready-mode fixture's `globals/default.h` contains only its generated preamble and has no mapped declaration for the selected PDB global. Its generated `functions` directory also contains no source files. The corrected behavior therefore keeps the listing open without trying to generate all source files to find a declaration. This is intentional under the current on-demand source-generation behavior.

One investigation command looked for `contracts/src/index.ts` in the backend checkout; the contracts live in the paired frontend checkout. The failed lookup was part of a 0.5 s parallel diagnostic batch, was corrected immediately, and did not affect implementation.

## Validation

Focused frontend checks passed:

- `pnpm --filter recode-vscode exec tsx tests/sourceMapping.test.ts` - passed twice: 14.13 s on the initial run and 1.73 s after the final behavior adjustment.
- `pnpm --filter recode-vscode typecheck` - passed twice: 8.97 s and 2.50 s.
- `git diff --check` - passed; final run took 0.94 s.

The required integrated real-ready workflow passed twice:

- First `pnpm run dev:extension:real:ready` - passed in about 170.2 s. The existing `build` tree was reused, but CMake reconfigured and rebuilt the 372-task RPC build graph; VS Code launched with the real ready PE project.
- Final `pnpm run dev:extension:real:ready` - passed in 22.48 s. Frontend assets were rebuilt, backend build reuse was confirmed, the extension package was prepared, and a ready-mode VS Code Extension Development Host launched.

Runtime validation against the ready PE project:

- `project/status` returned `state: open`, `analysisStatus: ready`.
- Bounded `search/global` (empty query, `filter: globals`, `limit: 10`) returned 10 results; RPC-agent wall time was 0.78 s, including the command wrapper. Tempo was used for backend timings rather than treating wrapper time as handler time.
- `source/map` for `globals/default.h` returned zero entries for the selected PDB global. Its backend handler took 34.76 ms (server span 34.93 ms). The trace had 412 spans total; the source-map span reported `entry_count: 0`.
- `listing/resolvePosition` for the selected global address returned position 11843. Its backend server span took 0.141 ms, handler span 0.066 ms, and resolver span 0.025 ms. The RPC-agent wrapper stopwatch was 0.51 s.
- The latest backend startup log confirmed `RECODE_LOG_LEVEL=TRACE` and component TRACE overrides were loaded from `dotenv`.

No backend code changed, so no backend build-specific test was required. Full backend/frontend suites and UI E2E were not run; focused frontend regression/type checks, the real-ready launch, live RPC calls, and trace inspection covered this fix without adding a broad RAM-heavy test run. The Global Search click itself was not automated through native UI; the navigation branch was compiled and its exact source-map and listing RPC paths were exercised independently.

Build output had existing MSVC C4251 warnings, a Vite large-chunk advisory, and npm configuration/TLS warnings; the build and ready launch still completed successfully.

## Performance and Process Reflection

Total wall-clock task duration was 18 min 50 s (20:56:14-21:15:04 UTC).

Approximate effort breakdown: 8 min investigating traces and call paths, 2 min editing and regression coverage, 3 min 13 s waiting on the two ready build/launch commands, about 30 s running the focused checks, and the remaining time on RPC/Grafana inspection, source review, and report updates. The first ready command yielded at the command runner's 30 s limit and required five continuation calls; this was one long synchronous build/launch, not a retry. The second ready command reused the backend build and completed in one call.

Focused tests ran twice each because one behavior adjustment followed the first checks. The full suites were intentionally skipped because this was a narrow extension routing fix, the repo instructions prefer focused feedback, and backend code was unchanged. No formatting or static-analysis tool was run. There were no parallel-agent or worktree conflicts. One wrong-checkout file lookup and the RPC discovery/health tooling mismatch cost under a minute; explicit manifest selection resolved the latter. For future work, a short command or test that exercises the Global Search navigation callback directly would avoid relying on separate helper and RPC-path validation.

## Final Outcome

Global variable clicks no longer enter the broad `symbol/references` scan that maps every generated type and function source and may decompile uncached functions. They resolve only against the shared global header; when that header does not contain a generated declaration, the listing stays open without starting source generation. Focused checks, live RPC measurements, and the final `dev:extension:real:ready` launch passed. No commit was requested or created. The remaining validation gap is an automated native UI click through Global Search.
