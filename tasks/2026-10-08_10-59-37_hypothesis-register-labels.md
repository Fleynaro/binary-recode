# Hypothesis DFG Register Label Readability

## Task Statement

Fix register naming in the hypothesis DFG so values stored in a processor register display a readable register name such as `RAX`, consistent with native High P-Code. The user explicitly identifies the register as RAX. The attached screenshot shows the Simplified hypothesis DFG for `FUN_140001C20`: the arithmetic result and return value are displayed as `Register storage at 0x0 (4 bytes)`, while the matching native High P-Code graph identifies the register correctly. The graph also shows intermediate `tmp_*` values; this follow-up is specifically to correct the missing register label and improve readability of the register presentation.

## Execution Timeline

- 2026-10-08 10:59:37 UTC - Started the paired-worktree investigation and created this report before making implementation changes.
- 2026-10-08 11:00 UTC - Traced DFG loading and found it requests native High P-Code labels for unnamed or opaque register values; the adapter required an exact storage width to reuse a native name.
- 2026-10-08 11:01 UTC - Changed the regression fixture to model a 4-byte hypothesis value at offset zero and an 8-byte native `RAX` at the same offset. The focused test failed with the screenshot's exact fallback text, confirming the cause.
- 2026-10-08 11:02 UTC - Updated register alias resolution to preserve exact-width preference and use a unique readable same-offset native alias if no exact-width label exists. Added an exact-width `EAX` precedence assertion.
- 2026-10-08 11:03 UTC - Focused adapter/viewer/owner tests passed; TypeScript checking, production build, and diff whitespace validation passed.
- 2026-10-08 11:04 UTC - Reviewed the final source/test diff, confirmed the worktree contains only the two intended frontend modifications, and completed this report.

## Implementation Details

- Updated [hypothesisGraphViewerAdapters.ts](../re-vscode/webview/src/lib/hypothesisGraphViewerAdapters.ts) to match unnamed hypothesis register values to native values by address space and canonical offset, then prefer exact-width labels. If the exact-width set has no readable label, the adapter now uses a wider or narrower alias only when all readable candidates collapse to one label. Ambiguous aliases retain the storage fallback.
- Updated [hypothesisGraphViewerAdapters.test.ts](../re-vscode/webview/tests/hypothesisGraphViewerAdapters.test.ts) with the 4-byte hypothesis / 8-byte native RAX regression case and a precedence check proving a same-offset exact-width EAX wins when both aliases are available.
- Kept the work in the existing paired worktree on `re/hypothesis-dfg-layout` and `re-vscode/hypothesis-dfg-layout`; pre-existing worktree changes were preserved. No backend change was needed because native High P-Code already supplies the readable register name.

## Problems and Resolutions

- The new regression test initially failed as expected: the adapter returned `Register storage at 0x0 (4 bytes)` because its native candidate filter excluded the 8-byte RAX value. Relaxing only the initial storage match and retaining exact-width precedence resolved the mismatch.
- One diagnostic `rg` search targeted the nonexistent `webview/tests/contracts/` path and exited with code 1. The valid test tree is `webview/tests/`; the search was redirected there. The failed search took less than a second; exact duration was not retained.
- The production build succeeds but reports the bundle-size threshold warning for the 873 kB minified JavaScript chunk. The emitted JavaScript chunk size was unchanged between both validation builds.

## Validation

- Regression confirmation (expected red): `pnpm --filter @recode/webview exec vitest run tests/hypothesisGraphViewerAdapters.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - 9 passed, 1 failed on the expected RAX-vs-storage-label assertion; Vitest reported 14.47 s.
- Focused validation (green, run twice): `pnpm --filter @recode/webview exec vitest run tests/hypothesisGraphViewerAdapters.test.ts tests/hypothesisGraphViewers.test.tsx tests/hypothesisDfgOwnerApp.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` - 3 files and 18 tests passed. The final run took 7.85 s by command timing (6.66 s Vitest duration); the earlier green run took 7.98 s by command timing (7.17 s Vitest duration).
- TypeScript check (run twice): `pnpm --filter @recode/webview typecheck` - passed both times; command durations were 8.05 s and 6.23 s.
- Production build (run twice): `pnpm --filter @recode/webview build` - passed both times; command durations were 1.53 s and 1.43 s. The build emitted a 873.11 kB JavaScript chunk and the same >500 kB advisory on both runs.
- `git diff --check` - passed once with no whitespace errors.
- The full webview test suite was not run; validation stayed on the adapter, viewer, and owner-resolution suites directly affected by the label-loading path.

## Performance and Process Reflection

- Total elapsed wall-clock time from report creation through final review: approximately 4 minutes 43 seconds (2026-10-08 10:59:37-11:04:20 UTC).
- Validation used about 47 seconds of measured command time across three focused-test invocations (one expected failure, two passes), two type checks, two builds, and one diff check. The first test command briefly returned a session after 10 seconds; one completion read added 3.7 seconds. Other validation calls completed synchronously.
- Estimated active investigation time was about 2 minutes and code/test editing about 1 minute; report writing, final diff review, and command orchestration took the remaining roughly 56 seconds. Editing time was estimated from the milestone timestamps rather than instrumented directly. No dependency setup, parallel-agent work, worktree conflict, or rebase occurred.
- Using a width-mismatch fixture first gave fast feedback and reproduced the user's display exactly. Limiting final validation to the three directly related suites avoided an unnecessary full webview run; the production build and type check still covered the frontend integration.

## Final Outcome

- The hypothesis DFG now displays `RAX` when its 4-byte value aliases the unique native 8-byte register at the same offset; a matching exact-width alias such as `EAX` remains preferred. This changes only frontend labeling and leaves native High P-Code and backend data untouched.
- Regression, viewer integration, owner-resolution, typecheck, build, and diff checks passed. Ambiguous same-offset aliases intentionally keep the explicit storage fallback because selecting one would be unreliable.
