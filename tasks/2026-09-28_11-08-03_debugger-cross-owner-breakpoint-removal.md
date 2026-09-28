# Cross-Owner Breakpoint Removal Synchronization

## Task Statement

Complete bidirectional synchronization when a breakpoint is removed through a different surface from the one that added it. Specifically, removing from the Code/Data Listing a breakpoint originally created in the decompiled C++ editor must also remove the native editor gutter marker, after the backend breakpoint is physically removed. Conversely, removing in the C++ editor a breakpoint originally created in the listing must remove the listing marker and physically remove the backend/DAP breakpoint. Keep the already working add directions and matching-surface removal behavior intact. Add focused regression tests for both cross-removal cases and any ownership behavior needed to avoid deleting breakpoints that still have another owner. The user explicitly states real breakpoints are currently removed in the first scenario while a red editor marker remains; in the reverse scenario the listing marker remains and the physical breakpoint is not removed. Do not run real frontend E2E, in accordance with the earlier explicit constraint.

The user attached two screenshots. The first shows a red gutter breakpoint on line 25 of `FUN_140001750.cpp`, a selected listing instruction at `0x140001756`, a Global Search result for the same breakpoint, and a “Breakpoint updated” notification after removal through the listing; the red editor marker remains. The second shows a red listing marker at `0x140001756` after the breakpoint was removed in the C++ editor, while the listing/global-search state remains stale. The user reports the first breakpoint was physically removed (operation `op_f161171e-ff1e-4f45-89ed-505892b73b85`), but the cross-surface marker updates are incomplete.

## Execution Timeline

- 2026-09-28 11:08 UTC - Began investigating cross-owner breakpoint removal in the existing paired debugger worktree and created this report before source inspection.
- 2026-09-28 11:08-11:20 UTC (approx.) - Traced listing writes, native VS Code gutter events, DAP routing, and the editor/listing ownership maps. Confirmed that listing removal only released extension-owned gutters, while a projected gutter removal was filtered before it could reach the listing synchronizer.
- 2026-09-28 11:20-11:33 UTC (approx.) - Updated the shared source synchronizer and DAP row ownership cleanup, added pure projection/removal helpers and regression cases, then fixed an initially incorrect test fixture and an import-order lint failure.
- 2026-09-28 11:33-11:43 UTC (approx.) - Reviewed the cross-surface lifecycle and found that programmatically removing a source-created gutter could leave its source-owner key cached. Added explicit owner cleanup and a re-add regression case.
- 2026-09-28 11:43-11:55 UTC - Ran final extension tests, typecheck, focused ESLint, Prettier, and whitespace validation; all passed. Completed a module-local self-review and audited both worktrees/reports. No GUI or real frontend E2E was run, following the existing user constraint.

## Implementation Details

- In [`../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts), listing-side disable now resolves and removes a matching user-created editor gutter when it was not created by the listing projection. Reconciliation of externally changed listing rows uses the same final-owner removal path. Projected gutter removals are translated back to enabled listing entry IDs and sent through the existing breakpoint RPC/session routing path, so backend, DAP sessions, listing views, and source gutters converge on the disabled state.
- Added [`../re-vscode/extension/src/listingBreakpointEditorSync.ts`](../../re-vscode/extension/src/listingBreakpointEditorSync.ts) to isolate the identity and ownership rules: removed projected gutters map to all currently active tracked listing rows, and a gutter is released only after its last row owner is removed.
- In [`../re-vscode/extension/src/debuggerSourceBreakpoints.ts`](../../re-vscode/extension/src/debuggerSourceBreakpoints.ts), editor breakpoints now share the listing row's active state. Removing the last editor owner disables a pre-existing listing marker too, matching the requested cross-surface semantics. The new `forget` method clears cached source ownership when the listing surface itself removes the editor gutter, preventing stale ownership from suppressing a later editor re-add.
- In [`../re-vscode/extension/src/debugAdapter.ts`](../../re-vscode/extension/src/debugAdapter.ts), removal of the last source owner disables the shared listing row even if it was initially created from the listing; duplicate source owners still keep the row enabled until the final owner is gone.
- Added focused regression coverage in [`../re-vscode/extension/tests/listingBreakpointEditorSync.test.ts`](../../re-vscode/extension/tests/listingBreakpointEditorSync.test.ts), [`../re-vscode/extension/tests/debuggerSourceBreakpoints.test.ts`](../../re-vscode/extension/tests/debuggerSourceBreakpoints.test.ts), and [`../re-vscode/extension/tests/debuggerBreakpointRouting.test.ts`](../../re-vscode/extension/tests/debuggerBreakpointRouting.test.ts). Registered the new helper test in [`../re-vscode/extension/package.json`](../../re-vscode/extension/package.json).
- No RPC contract, backend service, telemetry schema, or C++ source changed. Runtime behavior remains on the established extension/backend write and DAP routing boundaries.

## Problems and Resolutions

- **Listing deletion left a native editor marker.** The synchronization code only removed gutters tracked as extension-owned. A gutter first created by the source editor was tracked as an existing user breakpoint, so deleting its listing row disabled the backend row but preserved the red marker. The release path now permits explicit listing deletion to remove that shared gutter, while still retaining it when another listing row references it.
- **Editor deletion of a listing-created marker did not reach the backend.** The source-breakpoint event converter filtered listing-projected gutters, so their removal never produced a listing disable request. The removal event now maps projected gutter identities back to active entry IDs and disables each matching row through the standard route.
- **Cached source ownership could survive a listing-side gutter removal.** The programmatic gutter removal is intentionally suppressed from ordinary source-event synchronization; without additional cleanup, its source-owner key could make a subsequent editor re-add look already owned. The listing release path now forgets the corresponding source key, covered by a regression test.
- **Initial focused test fixture failed.** The first helper test included a disabled entry among the expected active disable requests. Corrected the fixture to make the intended tracked entries active and assert that the disabled entry is ignored.
- **Initial ESLint run rejected import ordering.** Moved the helper import into the required order and reran focused lint successfully.
- **No manual GUI/live backend reproduction was performed.** Real frontend E2E/GUI testing remains intentionally excluded by the earlier explicit user instruction; test and static validation cover the synchronization logic without that run.

## Validation

- Final command `pnpm --filter recode-vscode test` - passed in 2.80 seconds of command wall time: 9/9 source-address tests and 40/40 Node unit tests. This includes the two cross-removal mappings, last-owner behavior, DAP session routing, and source-owner re-add regression.
- A separate focused breakpoint regression run passed 20/20 tests after the initial fixture correction.
- Final command `pnpm --filter recode-vscode typecheck` - passed in 2.56 seconds. A prior typecheck also passed before the final owner-cleanup addition.
- Final focused command `pnpm --filter recode-vscode exec eslint src/debugAdapter.ts src/debuggerSourceBreakpoints.ts src/extension.ts src/listingBreakpointEditorSync.ts tests/debuggerBreakpointRouting.test.ts tests/debuggerSourceBreakpoints.test.ts tests/listingBreakpointEditorSync.test.ts` - passed in 4.91 seconds. An earlier lint attempt failed on import ordering, which was fixed; an intermediate focused lint also passed.
- Final command `pnpm --filter recode-vscode exec prettier --check package.json src/debugAdapter.ts src/debuggerSourceBreakpoints.ts src/extension.ts src/listingBreakpointEditorSync.ts tests/debuggerBreakpointRouting.test.ts tests/debuggerSourceBreakpoints.test.ts tests/listingBreakpointEditorSync.test.ts` - passed in 1.15 seconds.
- Final `git diff --check` - passed in 0.14 seconds.
- The full extension test suite ran twice: the prior pass reported 9 source-address and 39 Node tests, and the final pass reported 9 source-address and 40 Node tests after the owner-cleanup regression was added. The focused breakpoint regression group passed 20/20 after one earlier helper-fixture failure. Earlier failures were limited to an expected-request fixture containing a disabled row and an import-order lint issue; exact failure durations were not retained in the compacted command log (estimated under 3 seconds and under 5 seconds respectively based on the final focused runs).
- No native build was needed because the change is confined to the VS Code TypeScript extension. No GUI session, real frontend E2E, or live RPC/backend test was run.

## Performance and Process Reflection

- Total wall-clock duration: approximately 47 minutes 30 seconds, from report creation at 11:08:03 UTC to final validation/reporting at 11:55 UTC.
- Approximate time allocation: 12 minutes investigation, 17 minutes implementation and focused test work, 9 minutes validation/review, and 9 minutes report and final diff work. The estimates are reconstructed from milestone timestamps; some analysis and command time overlapped.
- Final validation command durations: tests 2.80 seconds, typecheck 2.56 seconds, focused ESLint 4.91 seconds, Prettier 1.15 seconds, and `git diff --check` 0.14 seconds. These independent checks were run concurrently, with about five seconds of wall time for the validation batch.
- The full extension suite ran twice (39 Node tests, then 40 after the final regression was added); a separate focused breakpoint run passed 20/20 after an earlier fixture-failure attempt. Typecheck ran three times overall (two earlier passes and the final pass). ESLint ran three times overall (one import-order failure and two passes). Prettier and `git diff --check` ran twice, both final recorded runs passed.
- No builds or real E2E checks were run. The implementation touched only the extension, and the earlier task instruction excludes real frontend E2E.
- No parallel agents or worktree conflicts occurred. The pre-existing untracked backend `build-debugger/` directory was left untouched.
- The first helper test would have converged faster if the enabled/disabled fixture distinction had been checked before writing its expected request list. Reviewing the full ownership lifecycle once more before final validation exposed the stale-key case early enough to add a targeted re-add test.

## Final Outcome

- Both requested cross-removal directions are implemented: listing removal clears the corresponding editor gutter after backend/DAP removal, and editor removal of a listing-projected gutter disables the listing row through the existing backend and all matching live DAP sessions.
- Shared rows remain enabled while another tracked source/row owner still refers to the same gutter; final-owner removal clears the row. Listing-side removal also clears cached source ownership so a later editor re-add is applied.
- Focused regression tests, the complete extension unit suite, typecheck, ESLint, Prettier, and diff whitespace validation all pass.
- Remaining validation limitation: native VS Code GUI and real frontend E2E were not exercised, as explicitly requested earlier. No critical, high, or medium self-review findings remain open.
