# Hypothesis Dependency Response Validation

## Task Statement

The user reports that the hypothesis-list inspector still displays `Malformed response for hypothesis/dependencies: required fields are missing`, and support recipes remain stuck loading. Diagnose and fix the dependency response validation so inspector detail requests can complete and recipes render, then run focused validation.

The user attached a screenshot of the ReCode Hypotheses List showing four hypotheses and the selected Function Name row. A red alert states `Malformed response for hypothesis/dependencies: required fields are missing`; the inspector remains at “Loading the canonical payload...” and “Loading proof alternatives...”.

## Execution Timeline

- 2026-10-05 22:46 UTC — Started follow-up from the new screenshot and checked both paired worktree states. The existing list, explanation validator, and graph-action changes are present.
- 2026-10-05 22:47 UTC — Compared the backend contract and Extension Host's `hypothesis/dependencies` validation against the Webview RPC switch. Confirmed the Webview has no case for dependency responses, even though the inspector issues both ownership and dependent requests.
- 2026-10-05 22:47 UTC — Added a bounded validator for ownership, premise, and dependent pages, including row discriminator and cursor/offset checks; added direct RPC tests for all modes and a mismatched-row failure.
- 2026-10-05 22:48 UTC — Focused RPC/inspector tests, typecheck, ESLint, Prettier, whitespace check, and production Webview build passed. Reviewed the frontend worktree and confirmed staged feature work remains staged.

## Implementation Details

- Added the `hypothesis/dependencies` branch in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L645) and `isHypothesisDependencyPage`. It accepts the three contract modes (`ownership`, `premises`, and `dependents`), validates their respective discriminated row identities, and checks the 64-row limit, snapshot metadata, safe offsets, totals, and continuation consistency. The validator mirrors the Extension Host and backend contract.
- Added regression coverage for valid pages in all three modes and rejection of a `premiseRecipe` row in an ownership page in [`rpcClient.test.ts`](../../re-vscode/webview/tests/rpcClient.test.ts).
- No change to the inspector's `Promise.all` error behavior was necessary: this missing method case caused valid dependency responses to be rejected, and accepting them lets its existing inspector detail transaction finish and render the explanation recipes.
- No backend or public contract changes were required.

## Problems and Resolutions

- Paired frontend/backend worktrees contain staged hypothesis-list implementation plus unstaged follow-up changes. Preserve all existing work and keep this fix scoped to the missing dependency response contract and focused tests.
- No code or validation failures occurred during this follow-up. The build completed with the existing large JavaScript chunk advisory (>500 kB).

## Validation

- `pnpm --filter @recode/webview exec prettier --write src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed in 0.66 seconds; both files were already formatted after writing.
- `pnpm --filter @recode/webview test -- rpcClient.test.ts hypothesisListViewer.test.tsx` — passed, 21 tests across 2 files, 4.72 seconds elapsed.
- `pnpm --filter @recode/webview typecheck` — passed in 7.24 seconds.
- `pnpm --filter @recode/webview exec eslint src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed in 6.44 seconds.
- `pnpm --filter @recode/webview exec prettier --check src/lib/rpcClient.ts tests/rpcClient.test.ts` — passed.
- `git diff --check` — passed.
- `pnpm --filter @recode/webview build` — passed in 1.41 seconds; emitted the non-failing >500 kB JavaScript chunk advisory.
- Existing staged changes were not staged, reset, or modified by this fix. No C++ or full frontend suite was run because this was a focused Webview result-guard correction; the RPC and inspector tests, package typecheck, lint, and production build cover the changed boundary.

## Performance and Process Reflection

- The report was created at 2026-10-05 22:46:37 UTC and final verification completed at 22:48:16 UTC, approximately 99 seconds wall-clock.
- Estimated phase split based on the timeline: about 25 seconds investigating contracts, 35 seconds implementing and formatting, 8 seconds of validation wall wait with parallel checks, and 31 seconds of diff review and report maintenance. Individual measured command times are listed above.
- The change was narrow, so only the affected RPC and inspector tests were run rather than the full suite. No retries, environment setup, duplicated work, or worktree conflicts occurred.

## Final Outcome

- Fixed the remaining `hypothesis/dependencies` malformed-response error by validating all three supported dependency page modes at the Webview boundary.
- The combined inspector RPC requests can now accept the dependency responses required to display support recipes. Regression tests cover the three valid modes and malformed discriminator rejection.
- Focused tests (21), typecheck, ESLint, Prettier, whitespace check, and production build pass. The existing large-bundle advisory remains; full Webview suite was intentionally not run.
