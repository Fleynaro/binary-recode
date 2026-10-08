# Hypothesis Full Layout and Backend Simplifier Review

## Task Statement

In the paired worktree, determine whether backend `runtime/rpc/high_pcode_simplifier.cppm` participates in the build or runtime. Remove it only if it is unused because simplification is implemented elsewhere. Fix the poor Full-mode layout of the hypothesis DFG and stop hypothesis DFG nodes from jumping to unrelated positions when dragged. Native High P-Code currently appears to lay out correctly when switching modes.

The user attached a screenshot of a hypothesis DFG in Full mode. It reports 7 nodes and 6 edges. Visible COPY, arithmetic, and return operations sit among `DAT_14000302c` and `0x0` value nodes that partially overlap, with long crossing routes. The adjacent decompiled function shows `DAT_14000302c = DAT_14000302c + 0x11; return;`.

## Execution Timeline

- 2026-10-08 10:19:52 UTC - Started the investigation in the existing paired worktree and created this report before implementation.
- 2026-10-08 10:21 UTC - Traced the backend simplifier through RPC dispatch, module build registration, and unit/integration tests. Confirmed it is live and must remain.
- 2026-10-08 10:23 UTC - Found that DfgViewer reused absolute manual node positions and viewport transforms across Full/Simplified projections; hypothesis Full also selected an adaptive orientation unlike native.
- 2026-10-08 10:25 UTC - Updated the viewer to isolate drag coordinates by graph/revision/reload/mode, reset the camera and cancel an in-flight gesture on mode changes, and use the native vertical orientation for hypothesis Full mode.
- 2026-10-08 10:27 UTC - Added regression coverage for mode-switch drag/camera reset and hypothesis Full direction.
- 2026-10-08 10:30 UTC - Found that temporary edge routes during drag assumed top-to-bottom orientation even when Simplified hypothesis layouts select left-to-right.
- 2026-10-08 10:31 UTC - Preserved each edge's rank direction and lane index in the layout model, reused its route helper during pointer movement, and added a horizontal-route regression assertion.
- 2026-10-08 10:32 UTC - Ran the route/layout regression selection, webview typecheck, and production build; all passed.
- 2026-10-08 10:33 UTC - Re-ran the final selected regressions after the last comment/test-name review; all passed.

## Implementation Details

- Kept [`high_pcode_simplifier.cppm`](../runtime/rpc/high_pcode_simplifier.cppm). It is listed in [`runtime/rpc/CMakeLists.txt`](../runtime/rpc/CMakeLists.txt), imported by [`service/functions.cppm`](../runtime/rpc/service/functions.cppm), and called by `high_pcode_get()` for the RPC `mode=simplified` path. It is also covered by [`debugger_pcode_tests.cppm`](../runtime/rpc/tests/debugger_pcode_tests.cppm) and backend integration/snapshot tests. The webview currently derives its display projection locally from the full graph, but that does not retire the backend RPC contract.
- In [`DfgViewer.tsx`](../../re-vscode/webview/src/components/DfgViewer.tsx), manual positions now carry a scope key for the graph identity, graph version, reload generation, and display mode. A mode transition immediately derives an empty position map for the new projection, clears an active pointer gesture, cancels queued pan animation work, and resets zoom/pan before paint. A stale pointer-up is ignored so it cannot write coordinates from the replaced projection.
- Hypothesis Full mode now uses the same stable top-to-bottom layout direction as native High P-Code. Hypothesis Simplified retains adaptive orientation. The viewer exposes the computed direction on the canvas for UI regression inspection.
- In [`highPcode.ts`](../../re-vscode/webview/src/lib/highPcode.ts), each edge now retains its original rank direction and route index. Repositioning uses those values, and the same route helper runs during pointer movement, preserving horizontal/vertical ports and back-edge lanes.
- Added a mode-switch drag/camera regression to [`ui.test.tsx`](../../re-vscode/webview/tests/ui.test.tsx), a hypothesis Full-direction assertion to [`hypothesisGraphViewers.test.tsx`](../../re-vscode/webview/tests/hypothesisGraphViewers.test.tsx), and a left-to-right route-preservation assertion to [`highPcode.test.ts`](../../re-vscode/webview/tests/highPcode.test.ts).

## Problems and Resolutions

- The first backend search included a top-level `features` directory that does not exist in the backend checkout. Re-ran the search against `runtime/rpc`, where the RPC call, build registration, and tests were found.
- Initial frontend file reads assumed a `src/webview` layout and returned file-not-found. Located the actual files under `webview/src` and continued there.
- An initial Windows file-inventory regex returned no matches because it assumed Unix-style path separators. A direct directory listing and root-correct searches identified the files.
- One PowerShell search command had a mismatched quote and failed parsing. Reissued it as separate simple `rg` searches. These were inspection-command mistakes; no source changes or validation results were lost.
- A first regression-test patch hunk failed context matching. Re-read the exact test body and applied the change against the current lines; the failed attempt made no edits.
- One patch attempt used a duplicated `webview` path segment and failed to locate the source file. Corrected the path immediately; no file was changed by the failed attempt.
- No implementation, test, typecheck, or build failures occurred. The production build warned that the generated JavaScript chunk exceeds 500 kB.

## Validation

- Backend call/build/test trace: `rg -n "high_pcode_simplifier|simplify_high_pcode_graph" runtime/rpc` - confirmed the runtime call, CMake registration, and unit/integration test references.
- Initial focused test run: `pnpm --filter @recode/webview exec vitest run tests/ui.test.tsx tests/hypothesisGraphViewers.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - 2 files passed, 36 tests passed, 54.55 seconds.
- Final regression-focused test run: `pnpm --filter @recode/webview exec vitest run tests/ui.test.tsx tests/hypothesisGraphViewers.test.tsx -t "resets dragged positions|renders a hypothesis DFG" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - 2 selected tests passed, 34 unrelated tests skipped, 4.26 seconds.
- Route/layout regression run: `pnpm --filter @recode/webview exec vitest run tests/highPcode.test.ts tests/ui.test.tsx tests/hypothesisGraphViewers.test.tsx -t "auto-orients shallow|resets dragged positions|renders a hypothesis DFG" --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - 3 selected tests passed, 63 unrelated tests skipped, 6.51 seconds.
- Final repeat of that route/layout regression command - 3 selected tests passed, 63 unrelated tests skipped, 5.83 seconds.
- `pnpm --filter @recode/webview typecheck` - passed three times (6.60, 6.21, and 7.76 seconds); the last run included the shared route helper and metadata changes.
- `pnpm --filter @recode/webview build` - passed three times (1.16, 1.17, and 1.42 seconds); the last run included the shared route helper and metadata changes. Vite reported the JavaScript chunk-size warning noted above.
- `git diff --check` - passed in both worktrees during final review.
- No backend build was run because no backend code changed; the backend question was answered by tracing its build/runtime/test references. No formatter or linter was run.

## Performance and Process Reflection

- Total elapsed time was approximately 14 minutes 4 seconds, from the report timestamp to final review.
- Estimated phase time: about 4 minutes investigating, 4 minutes editing/reviewing, 1 minute 35 seconds in test/typecheck/build commands, and the remaining time on report maintenance and tool transitions. Test command durations were 54.55, 4.26, 6.51, and 5.83 seconds; the first command returned after 30 seconds and needed one 21.85-second completion wait while other work continued.
- Validation counts: four focused test commands (one full run of the two affected UI files, then three filtered regression runs), three webview typechecks, three webview builds, and multiple clean `git diff --check` calls. The broader project suite was intentionally skipped because only the webview graph renderer/layout model changed and directly affected suites passed.
- The paired worktree already existed, so setup time was negligible. No dependencies were installed, no parallel agents were used, and there were no worktree conflicts or duplicated edits. Initial path assumptions, one PowerShell quoting error, and two corrected patch attempts together added less than a minute of tooling overhead.
- For a similar task, listing repository paths before opening files and using one root-correct search command would avoid the small inspection retry cost. Keeping the first test run to the affected files and the final run name-filtered gave broad local coverage followed by fast final feedback.

## Final Outcome

- Backend simplification remains in place because the backend module is actively built and used by the RPC simplified-mode contract.
- Hypothesis Full mode now shares native top-to-bottom layout, changing projection modes clears stale manual positions and viewport transforms, and node-drag edge routes preserve the active orientation, ports, rank direction, and back-edge lanes. Regression coverage, typecheck, and production build pass.
- No backend source changes or protocol changes were needed. The only build notice is Vite's chunk-size warning; the backend simplifier remains intentionally in use.
