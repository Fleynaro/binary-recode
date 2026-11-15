# Execution Report: Imported Function Navigation Regressions

## Task Statement

Investigate and fix three regressions in imported function navigation and listing display. First, find why the byte at `0x14000C1AF` is still rendered after the preceding eight-byte IAT pointer row even though it belongs to that pointer, and search prior task reports for the earlier fix to duplicate/uncollapsed byte rows. Second, fix imported declaration navigation so the source mapping selects the declaration itself rather than the closing `</recode-function>` marker. Third, make selecting an imported function declaration navigate to and select its function header in the listing.

The user attached a screenshot showing the `WriteFile` import listing at `0x14000C1A0`, followed by `GetConsoleOutputCP` at `0x14000C1A8` and an extra `0x14000C1AF` byte row that falls within the eight-byte pointer. In generated `kernel32.h`, clicking the declaration selected the closing marker line beneath it; the user also reported that clicking the declaration did not select/navigate in the listing.

Use focused validation and `dev:extension:migration`; do not run the full backend suite. Do not use UI automation; project instructions prohibit it.

## Execution Timeline

- 2026-11-15 20:23:57 UTC — Started investigation and created this report.
- 2026-11-15 20:25 UTC — Found the earlier pointer-collapse work in [`2026-11-15_19-31-32_import-listing-navigation.md`](2026-11-15_19-31-32_import-listing-navigation.md) and the original typed-data row-collapse implementation in [`2026-10-22_22-44-45_real-listing-data-types.md`](2026-10-22_22-44-45_real-listing-data-types.md). The migration-profile RPC already marked all seven pointer continuation bytes as covered; the remaining visual duplication was on the frontend rendering path.
- 2026-11-15 20:29–20:34 UTC — Inspected the live migration project with `rpc-agent.bat`; confirmed `WriteFile` metadata points to IAT entry `0x14000C1A0`, and `GetConsoleOutputCP` at `0x14000C1A8` is an eight-byte `void_t *`. The backend prototype map points at the closing-marker line in the generated header; the local marker helper resolves the actual declaration token.
- 2026-11-15 20:35 UTC — Changed covered continuation rendering to omit the row from the DOM, fixed imported declaration reveal to select the exact declaration name token, and implemented source-editor-to-listing selection for imported declarations. Source-driven selection now resolves the import header after loading its bounded listing window.
- 2026-11-15 20:38 UTC — Added a store regression test for source selection of an imported declaration. Its first run exposed an incorrect store field name (`entries`); changed it to `listingEntries`, and the focused rerun passed.
- 2026-11-15 20:39 UTC — Rebuilt/launched `pnpm run dev:extension:migration` with final frontend changes. The generated migration project opened with `analysisStatus: ready`; final bounded listing RPC again returned `byteLength: 8` and `coveredByDataType: true` for `0x14000C1A9` through `0x14000C1AF`.
- 2026-11-15 20:41 UTC — Full focused Webview files passed (107 tests across `store.test.ts` and `codeDataListing.test.tsx`); extension typecheck, source-mapping tests, and `git diff --check` passed. No full backend suite was run.

## Implementation Details

- In [`generatedSource.ts`](../../re-vscode/extension/src/generatedSource.ts), imported declaration navigation now locates the function name in its owning `recode-function` marker block and uses that exact zero-based token range. This avoids the mapped prototype range landing on the following `// </recode-function>` line. The source-inventory fallback and normal library-header path share the exact-range helper.
- The active-editor selection path recognizes generated files under `types/libs/`, resolves the marker-owned imported function, and requests its entry address through the existing bounded `function/get` RPC. Concurrent requests are shared and successful entries are cached in a 128-function bounded map; the cache clears when the generated-source root changes. This enables declaration-to-listing navigation through the existing source-selection channel without loading CFG or decompiler artifacts.
- In [`store.ts`](../../re-vscode/webview/src/state/store.ts), source selection still resolves the IAT address with the existing batched `listing/resolvePositions` call and loads the same bounded 512-row listing window. If that window contains a synthetic header with the requested imported `functionId`, it selects that header position rather than the aliased IAT data row.
- In [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx), `ListingRow` now returns no element for a continuation row already represented by its typed parent. Backend coverage flags and sparse virtual geometry still preserve canonical listing positions while removing hidden rows from visible scroll layout.
- Added a focused imported-header source-selection regression in [`store.test.ts`](../../re-vscode/webview/tests/store.test.ts). The existing continuation-byte test in [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) covers removal of covered rows from the DOM and scroll geometry.

## Problems and Resolutions

- **The byte remained visible despite correct backend coverage.** Live `listing/range` showed `coveredByDataType: true` at all seven continuation addresses, including `0x14000C1AF`, and the pointer row had `byteLength: 8`. The earlier implementation only styled covered rows with `display: none`, leaving a duplicate absolutely positioned row in React's rendered component tree. `ListingRow` now returns `null` for covered rows. The focused component test and complete changed-component test file pass.
- **Imported prototype source mapping selected the closing marker.** In generated `kernel32.h`, `WriteFile` is on one-based line 312 and its closing marker is on line 313. The source-map range was interpreted one line lower by VS Code. Declaration reveal now derives the token range directly from the stable marker block, falling back to the backend prototype map only when the marker is absent.
- **Declaration selection previously only synchronized implementation instructions.** The editor-selection handler required an implementation file, so library headers cleared selection. It now resolves the imported entry address; the store uses the matching loaded import header as the selection target. A focused store test exercises the IAT-row-to-import-header resolution.
- **The first added store regression failed because of a mistaken state property name.** `get().entries` was undefined; the actual store state is `listingEntries`. Corrected the reference and reran the regression successfully.
- **Initial RPC setup had harmless command mistakes.** Two wrong helper paths, a quote-stripped JSON call, and a request using project ID where `listing/info` expects image ID were corrected by locating `runtime/rpc/rpc-agent.bat`, using base64 params, and reading `imageId` from `workspace/load`.
- **The migration backend locks its executable while running.** Before each final profile rebuild, verified the manifest PID executable path was exactly `C:\RE\re\build\recode-backend.exe` and stopped only that task-owned backend process. Both migration-profile launches then completed successfully.

## Validation

- `pnpm --filter recode-vscode typecheck` — passed twice, including final frontend edits.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/store.test.ts tests/codeDataListing.test.tsx` — passed: 2 files, 107 tests, 85.86 seconds.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/store.test.ts -t "selects an imported function header"` — passed after correcting `entries` to `listingEntries`. The first run failed with `Cannot convert undefined or null to object`; the failed attempt is recorded rather than hidden.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/codeDataListing.test.tsx -t "removes continuation byte rows from scroll geometry"` — passed.
- `pnpm --filter recode-vscode exec tsx --test tests/sourceMapping.test.ts` — passed.
- `pnpm run dev:extension:migration` — passed twice; the second launch included all final source and Webview changes and started the Extension Development Host for the migration profile. Build output contained the existing Vite large-chunk advisory; builds and launch succeeded. The backend build was reused because no backend files changed.
- Live `runtime/rpc/rpc-agent.bat` validation against the final migration backend: `workspace/load` reported the fixture ready; `function/get` for `FUN_14000C1A0` reported imported `WriteFile`, entry `0x14000C1A0`, and declaration path `types/libs/kernel32.h`; `listing/resolvePosition` resolved that IAT address; `listing/range` at `0x14000C1A8` returned pointer size eight and all continuation bytes `0x14000C1A9` through `0x14000C1AF` flagged `coveredByDataType: true`.
- `git diff --check` — passed. Full backend tests were not run, per the user's focused-validation constraint. UI automation was not used because project instructions prohibit it.

## Performance and Process Reflection

- Total wall-clock time: approximately 17 minutes 10 seconds (20:23:57–20:41:07 UTC). Investigation took about six minutes, implementation and regression coverage about seven minutes, validation/profile launch about four minutes. These category splits are estimates from the timeline; the combined focused component-file run was directly timed at 85.86 seconds.
- Validation counts: extension typecheck twice, both passed; focused imported-header store regression once after the correction, passed, with one preceding failed attempt; focused continuation-row test once, passed; combined affected Webview files once, passed (107 tests); source-mapping tests once, passed. An earlier typed-data filtered component invocation passed but did not exercise the continuation-row test; the exact test and full relevant files later covered it.
- The migration profile was launched twice, once before and once after the final store/header selection refinement. Each completed in roughly nine seconds as reported by the command runner. C++ backend sources were unchanged, so both runs reused the current backend build. No full backend suite was run.
- Early RPC setup mistakes cost roughly two minutes. The first added store test failed and was fixed in about one minute. No parallel agents, worktree conflicts, or duplicated implementation occurred. A faster approach would have started with the correct RPC helper path, image ID discovery, and base64 parameter passing.
- No broad data scans or persistent indexes were introduced. Imported-entry lookups are per selected function, concurrent requests are deduplicated, and only a 128-entry frontend cache is retained. Listing navigation uses the existing bounded 512-row window and indexed address resolution.

## Final Outcome

- Covered continuation-byte rows are excluded from the DOM while retaining canonical listing positions; imported declaration reveal selects the declaration token; and selecting an imported declaration selects its import header in the listing.
- Focused frontend tests, source-mapping tests, TypeScript checking, migration-profile launch, and live migration RPC checks passed. Full backend tests and interactive UI operation were intentionally omitted under the user's and repository's stated constraints.
- Remaining validation limitation: the VS Code UI itself was not manually operated because project instructions prohibit UI automation. Behavior is covered through focused component/store tests and the launched migration profile; no known implementation failures remain.
