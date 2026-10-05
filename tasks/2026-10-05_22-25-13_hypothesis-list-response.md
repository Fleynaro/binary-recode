# Hypothesis List Response Validation

## Task Statement

The user is adding a hypotheses list alongside the graph in the frontend and encounters `Malformed response for hypothesis/list: required fields are missing` when opening the list. Diagnose and fix the response-contract mismatch so the list opens, and validate the affected behavior.

## Execution Timeline

- 2026-10-05 22:24 UTC — Started investigation; checked the backend and paired frontend worktree status and located the `hypothesis/list` implementation and response validators.
- 2026-10-05 22:25 UTC — Confirmed the backend and frontend have existing staged changes for the hypothesis list feature; these are pre-existing work and must be preserved.
- 2026-10-05 22:26 UTC — Compared the backend response serializer and Extension Host validator with the Webview RPC result switch. The list method had no Webview validator case, unlike the related hypothesis methods.
- 2026-10-05 22:26 UTC — Added Webview validation for list scope, bounded rows, Base64 preview sizes, graph stats, and snapshot pagination, with direct RPC regression coverage.
- 2026-10-05 22:27 UTC — Ran focused list/RPC tests, Webview typecheck, lint, and production build; confirmed only the intended frontend files are unstaged and existing staged changes remain unchanged.

## Implementation Details

- Confirmed the backend emits the `scope`, `revision`, `snapshotId`, `offset`, `totalItems`, `items`, `nextCursor`, and `scopeTruncated` fields defined by `HypothesisListPage`; the Extension Host already accepts that DTO. The rejection occurred later, at the Webview RPC trust boundary.
- Added the missing `hypothesis/list` branch and `isHypothesisListPage` in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts). It validates function/subject scope, the 48-row limit, item identities and required fields, bounded Base64 previews, safe counters, optional graph statistics, and consistency between offsets, totals, and continuation cursors.
- Added regression coverage in [`rpcClient.test.ts`](../../re-vscode/webview/tests/rpcClient.test.ts) for a valid first page with a cursor, a valid final page, and rejection of an inconsistent cursor/page boundary.
- No backend or public API contract change was required. Existing staged backend and frontend hypothesis-list implementation was not modified or restaged.

## Problems and Resolutions

- The paired backend and frontend worktrees contain staged feature changes that predate this task. They were preserved; only `webview/src/lib/rpcClient.ts` and `webview/tests/rpcClient.test.ts` have task-specific unstaged changes in the frontend, and this execution report is newly untracked in the backend.
- No implementation or validation failures occurred. The production build retains its existing advisory that the minified JavaScript chunk exceeds 500 kB; the build completes successfully.

## Validation

- `pnpm --filter @recode/webview exec prettier --write src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed; completed in 1.97 seconds.
- `pnpm --filter @recode/webview test -- rpcClient.test.ts hypothesisListViewer.test.tsx` — passed; 2 test files and 18 tests, 29.80 seconds elapsed including Vitest setup.
- `pnpm --filter @recode/webview typecheck` — passed in 15.17 seconds.
- `pnpm --filter @recode/webview exec eslint src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed in 28.97 seconds.
- `pnpm --filter @recode/webview build` — passed in 3.22 seconds; emitted the existing large-chunk advisory (>500 kB).
- `pnpm --filter @recode/webview exec prettier --check src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed.
- `git diff --check` in the frontend worktree — passed; no whitespace errors in this task's unstaged changes.
- Final status review confirmed all pre-existing staged changes remain staged and untouched. No C++ build was run because this fix only changes Webview response validation and tests.

## Performance and Process Reflection

- The report was created at 2026-10-05 22:25:13 UTC; final verification was recorded at 22:27:53 UTC, approximately 2 minutes 40 seconds total wall-clock. Investigation and implementation occupied the initial portion; exact split was not separately instrumented.
- Formatting took 1.97 seconds. The focused tests, typecheck, ESLint, and production build ran concurrently; their individual elapsed times were 29.80, 15.17, 28.97, and 3.22 seconds respectively, so the combined validation wait was about 30 seconds rather than their sum. Prettier check and diff review completed without delay worth measuring.
- One focused test invocation exercised both the direct RPC boundary and list viewer, alongside a full Webview typecheck, focused lint, and production bundle. The full Webview suite was not run because the regression is isolated to one response validator and these checks cover its response paths and package integration.
- No retries, dependency setup, or parallel-worktree conflicts occurred. Existing staged changes were explicitly reviewed and kept separate from this fix.

## Final Outcome

- Fixed the error by validating `hypothesis/list` responses at the Webview message boundary instead of rejecting the method for lacking a validator case.
- Added tests for valid paged responses and inconsistent cursor metadata. Focused tests, typecheck, lint, formatting, and production build pass.
- No backend changes or public API changes were needed. The existing production chunk-size warning remains unrelated; the complete Webview test suite was intentionally not rerun.
