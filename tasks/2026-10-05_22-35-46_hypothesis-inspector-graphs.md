# Hypothesis Inspector and Native Graph Actions

## Task Statement

The user reports that the hypothesis list now opens, but the inspector still displays `Malformed response for hypothesis/explain: required fields are missing` and support recipes remain stuck loading. Fix the response/inspection path so support recipes load correctly. Add actions for CFG and DFG hypothesis rows that open the actual CFG or DFG graph, distinct from the existing hypothesis relationship graph action. Preserve the current hypothesis graph action and validate both fixes.

The user attached a screenshot of the ReCode Hypotheses List. It shows four rows (Function Data Flow Graph, Function Name, High Control Flow Graph, and Function Body), with a DFG selected. The inspector shows `1` support recipe in the row but remains at “Loading proof alternatives...”; a red banner states `Malformed response for hypothesis/explain: required fields are missing`. The canonical payload is visible, and an existing `Open graph` button is present. Red arrows point at the error banner and the stuck support-recipes section.

## Execution Timeline

- 2026-10-05 22:35 UTC — Started follow-up from the user's screenshot and checked paired worktree status. The original staged list implementation and the prior response-validator fix are present.
- 2026-10-05 22:36 UTC — Confirmed `hypothesis/explain` was missing from the Webview RPC result switch, while the Extension Host already validates the method. Because inspector requests share `Promise.all`, that rejection prevented the support-recipes detail from rendering.
- 2026-10-05 22:37 UTC — Added the Webview explanation/optional expansion validators and removed the unused `maxDepth: 0` request, which asked for recursive proof data the inspector never renders.
- 2026-10-05 22:38 UTC — Added conditional native CFG/DFG buttons through the existing `openHypothesisDerivedGraph` API, retaining the separate hypothesis relationship-graph button; added RPC and component regression tests.
- 2026-10-05 22:39 UTC — Focused tests passed. The first typecheck caught a widened test-fixture dependency mode (`string`); narrowed it to the contract literals and reran typecheck successfully.
- 2026-10-05 22:40 UTC — Focused tests, final typecheck, lint, formatting, production build, and whitespace checks passed. Reviewed paired worktree status and confirmed staged work was preserved.

## Implementation Details

- Added the missing `hypothesis/explain` response case in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts#L643). The method-specific validator checks direct recipe contents, revision/snapshot metadata, pagination consistency, and the optional bounded recursive expansion contract, matching the Extension Host validator.
- The inspector only renders direct support recipes. Removed its unused `maxDepth: 0` argument in [`HypothesisListViewer.tsx`](../../re-vscode/webview/src/components/HypothesisListViewer.tsx#L110), avoiding a recursive expansion request and its additional bounded payload.
- Added a kind-to-view mapping and conditional `Open CFG graph` / `Open DFG graph` action in [`HypothesisListViewer.tsx`](../../re-vscode/webview/src/components/HypothesisListViewer.tsx#L332). These call the existing `openHypothesisDerivedGraph` navigation route, which opens the native CFG/DFG hypothesis-backed panels. The `Open hypothesis graph` action remains distinct and available.
- Added response and pagination tests in [`rpcClient.test.ts`](../../re-vscode/webview/tests/rpcClient.test.ts), plus a list-inspector test that opens both native graph kinds and verifies the hypothesis-graph action remains present in [`hypothesisListViewer.test.tsx`](../../re-vscode/webview/tests/hypothesisListViewer.test.tsx#L165).
- No Extension Host, RPC contract, backend, or public API changes were needed; the CFG/DFG panel route already existed.

## Problems and Resolutions

- Both paired worktrees contain pre-existing staged hypothesis-list feature changes, and the prior task's Webview validator patch is now staged. Preserve those changes and avoid broad restaging or reverting.
- The first `pnpm --filter @recode/webview typecheck` run failed in the new component test fixture: its mode property widened to `string`, which is not a valid `HypothesisDependencyMode`. Narrowing the test cast to the contract's literal mode union resolved the error; the next typecheck passed.
- Prettier normalized the previously compressed staged hypothesis-list component and its test while formatting the edited files. Those changes remain unstaged and separate from the original staged feature; the source diff was reviewed to confirm it consists of the new behavior plus formatting, with no accidental files.
- Production build emitted the existing large-chunk advisory; it completed successfully.

## Validation

- `pnpm --filter @recode/webview test -- rpcClient.test.ts` — passed, 18 tests, 1.92 seconds elapsed.
- `pnpm --filter @recode/webview test -- hypothesisListViewer.test.tsx` — passed, 2 tests, 2.22 seconds elapsed.
- Final combined `pnpm --filter @recode/webview test -- rpcClient.test.ts hypothesisListViewer.test.tsx` — passed, 20 tests across 2 files, 3.43 seconds elapsed. Thus each focused test file was run twice, once alone and once in the final combined run.
- First `pnpm --filter @recode/webview typecheck` — failed in 7.66 seconds on the test-fixture literal type described above; rerun passed in 5.12 seconds.
- `pnpm --filter @recode/webview exec eslint src/lib/rpcClient.ts src/components/HypothesisListViewer.tsx tests/rpcClient.test.ts tests/hypothesisListViewer.test.tsx` — passed twice, in 9.82 and 6.48 seconds.
- `pnpm --filter @recode/webview build` — passed in 1.79 seconds; Vite reported a 791.50 kB minified JS chunk advisory (>500 kB).
- `pnpm --filter @recode/webview exec prettier --write src/lib/rpcClient.ts src/components/HypothesisListViewer.tsx tests/rpcClient.test.ts tests/hypothesisListViewer.test.tsx` — passed in 0.75 seconds.
- `pnpm --filter @recode/webview exec prettier --check src/lib/rpcClient.ts src/components/HypothesisListViewer.tsx tests/rpcClient.test.ts tests/hypothesisListViewer.test.tsx` — passed in both the initial and final checks.
- `git diff --check` — passed in all three checks. Final status review confirmed the existing staged changes remain staged; task changes remain unstaged.
- No backend/C++ build was run because no backend or RPC contract code changed. The full Webview suite was not run; focused RPC/component tests plus package typecheck, lint, and production build covered this change.

## Performance and Process Reflection

- The report was created at 2026-10-05 22:35:46 UTC and final checks completed at 22:40:44 UTC: approximately 4 minutes 58 seconds total wall-clock.
- Estimated activity split from the milestone timeline: about 95 seconds investigating contracts/navigation, 100 seconds implementing and formatting, 35 seconds of command execution/waiting after accounting for parallel overlap, and 68 seconds reviewing diffs and maintaining the report. These phase estimates are approximate; individual command durations below are measured by Stopwatch/Vitest output.
- Focused test invocations took 1.92, 2.22, and 3.43 seconds; typecheck took 7.66 seconds on its failed first run and 5.12 seconds on the passing run; ESLint took 9.82 and 6.48 seconds; build took 1.79 seconds; formatting took 0.75 seconds. These checks were run at milestone boundaries rather than repeatedly after each small edit.
- One test fixture typing failure cost 7.66 seconds and was immediately resolved by constraining a string union. No dependency setup, environment delay, or multi-worktree conflict occurred.
- The focused suite was used instead of the full Webview suite because only one RPC response guard and one inspector action surface changed. The package typecheck and production bundle provided broader integration coverage. Formatting also normalized two previously compressed feature files; the diff was reviewed and no unrelated files were changed.

## Final Outcome

- Fixed `hypothesis/explain` validation so direct support recipes pass the Webview boundary and the inspector no longer fails all detail requests. Removed an unused recursive-expansion request.
- Added distinct selected-item actions for opening the actual CFG or DFG graph while preserving the separate hypothesis relationship graph action.
- Focused tests (20), final typecheck, ESLint, Prettier, whitespace checks, and production build pass. The only remaining note is the non-failing large JavaScript chunk advisory; full Webview suite was intentionally not run.
