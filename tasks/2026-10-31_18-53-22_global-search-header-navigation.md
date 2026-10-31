# Execution Report: Global Search Listing Header Navigation

## Task Statement

Make Listing navigation from Global Search reveal the selected global variable on the first click when its address is in an unloaded region. The result must remain visible below the yellow pinned section header. The fix should cover the complete Global Search navigation path and account consistently for section-header layout.

The user attached a screenshot showing Global Search selecting `c_exit_complete` at address `0x140017AF8` while the Listing shows the `.data` header and begins its visible rows at `0x140017AF9`; the selected variable is hidden behind the header.

## Execution Timeline

- **2026-10-31 18:53:22 UTC** - Started investigation and created this report before source changes.
- **18:53-18:56 UTC (approx.)** - Traced the recent Global Search flow in Grafana. Address resolution and bounded row loading completed successfully for target position 59738; there was no post-render alignment event. `rpc-agent discover` found no live backend instance. Changed the regression geometry to represent an overlapping pinned header and confirmed the old alignment failed.
- **18:56-18:59 UTC (approx.)** - Added shared viewport alignment that measures pinned-header overlap, accounts for compressed scroll ranges, aligns all reveal modes, and retries until the virtualizer mounts the target. Added component and helper tests.
- **18:59-19:00 UTC (approx.)** - Fixed an ESLint import-order error, reran focused checks, and launched the real migration development host.
- **19:00-19:02 UTC (approx.)** - Extended the regression to assert the completed alignment trace. An initial assertion ran before asynchronous navigation had finished and its generic mock lacked type annotations; waited for the navigation request to clear and typed the mock, then reran focused tests, typecheck, and ESLint successfully.
- **19:02 UTC** - Rechecked the final worktree and `git diff --check`; updated this report with the final validation outcomes.

## Implementation Details

Updated [CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx) to align destinations from Global Search, Go To, history, function navigation, and other calls through the same post-load routine. It waits up to six animation frames for virtualization to mount the destination, then aligns its rendered row against the actually visible viewport. Alignment accounts for overlapping pinned section/function headers and converts CSS pixel corrections into logical Listing pixels using the virtualizer scale. Global Search trace operations now remain open through alignment and record whether the row mounted, its remaining offset, measured header overlap, scale, and retry count.

Added [viewportAlignment.ts](../../re-vscode/webview/src/listing/viewportAlignment.ts) as the shared geometry helper. Updated [codeDataListing.test.tsx](../../re-vscode/webview/tests/codeDataListing.test.tsx) to reproduce the unloaded Global Search target hidden by an overlapping `.rdata` header. Added [viewportAlignment.test.ts](../../re-vscode/webview/tests/viewportAlignment.test.ts) to cover overlapping section and function headers, scroll compression, and the normal non-overlapping layout.

## Problems and Resolutions

- The first Grafana Tempo search by span name returned no traces. A bounded Loki query for `{service_name="recode-vscode"} |= "listing.navigation"` found the events. Trace `7496102e261bb57fa6f1c58e12c4eb33` shows Global Search resolving position 59738 and completing row loading, but the prior code emitted no alignment result. The new alignment event is recorded before the operation ends.
- The revised regression test failed against the previous viewport-top-only calculation in 4.54 seconds, reproducing the hidden-row condition. It passed after the shared header-aware alignment was implemented.
- When adding the trace assertion, the first focused validation failed (6.74 seconds): the test checked the trace before async navigation completed, and TypeScript/ESLint also rejected implicit generic callback parameter types. The test now waits for `listingNavigationRequest` to clear and the mock callback has explicit generics and parameter types; all follow-up checks pass.
- The first ESLint run after extracting the helper failed on import ordering in `CodeDataListing.tsx` (12.43 seconds). Imports were reordered; the follow-up exited successfully.
- Runtime RPC discovery reported no live backend instance, so this investigation used the configured Grafana logs and spans rather than issuing a live RPC.

## Validation

From `C:\RE\re-vscode\webview`:

- `pnpm exec vitest run tests/viewportAlignment.test.ts tests/codeDataListing.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1 -t "listing viewport alignment|navigates a global-search target|keeps an unloaded global-search destination|pins the current function header"` - passed: 7 tests, 68 skipped; Vitest duration 5.28 seconds.
- After extending the regression to validate telemetry, `pnpm exec vitest run tests/viewportAlignment.test.ts tests/codeDataListing.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1 -t "listing viewport alignment|keeps an unloaded global-search destination below its pinned section header"` - passed: 5 tests, 70 skipped; Vitest duration 4.54 seconds.
- `pnpm run typecheck` - passed in 9.28 seconds.
- Final `pnpm run typecheck` after the telemetry assertion change - passed in 9.30 seconds.
- `pnpm exec eslint src/components/CodeDataListing.tsx src/listing/viewportAlignment.ts tests/codeDataListing.test.tsx tests/viewportAlignment.test.ts` - passed in 9.78 seconds with four existing React Hook dependency warnings in `CodeDataListing.tsx` and no errors.
- Final ESLint run after the telemetry assertion change - passed in 12.53 seconds with the same four existing React Hook dependency warnings and no errors.
- `git diff --check` - passed.
- Final `git diff --check` - passed; working tree contains the intended component/test modifications and the new alignment helper/test files.
- `pnpm run dev:extension:real:migration` from `C:\RE\re-vscode` - exited successfully in 13.41 seconds. It built the frontend, reused the unchanged backend build, and started the VS Code Extension Development Host in migration mode. The launcher created an empty migration destination because no archive path was supplied. Vite also printed its existing large-chunk advisory; the build succeeded.

The regression was first run against the old code and failed as expected (4.54 seconds). An earlier ESLint run failed only on import order and was corrected. No full component suite was run; focused tests cover the changed navigation and alignment paths.

## Performance and Process Reflection

Elapsed wall time was about 9 minutes 32 seconds from 18:53:22 to 19:02:54 UTC. Investigation took about 3 minutes, implementation and test setup about 4 minutes, and focused validation/build launch about 2 minutes. The initial failing regression took 4.54 seconds; the earlier focused suite took 6.50 seconds wall time (Vitest reported 5.28 seconds); the final focused suite took about 5.88 seconds wall time (Vitest reported 4.54 seconds); typecheck took 9.28 seconds initially and 9.30 seconds after the telemetry assertion; the failed ESLint import-order attempt took 12.43 seconds; the final ESLint run took 12.53 seconds; migration launch took 13.41 seconds. A later failed focused validation took 6.74 seconds because the assertion raced async navigation, and was corrected without broadening the suite. The test scope stayed focused rather than starting the full component file. C: had about 18.2 GB free before the build. No agents or worktrees were used. A reusable helper made header geometry and large-scroll scaling independently testable.

## Final Outcome

Global Search and other Listing reveal paths now settle against measured visible geometry, keeping destinations below any pinned header even when the target page was unloaded. The targeted regression and scale/header geometry tests pass, and the requested migration development host is running. The migration host uses the default empty destination because no archive path was configured; the user's archive was not loaded in this launch.
