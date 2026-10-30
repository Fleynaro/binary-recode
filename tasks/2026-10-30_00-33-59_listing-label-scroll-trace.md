# Execution Report: Migrated Listing Labels and Scroll Stability

## Task Statement

Make the real migration extension behave like the ready extension after project migration. Preserve the existing fixes that let users navigate with F12 to human-readable type definitions, including function parameter types, and ensure imported types are fully rendered in the Code/Data Listing instead of exposing internal Ghidra type IDs. Preserve the imported project's behavior and data.

In the migrated Listing, show the global name `c_exit_complete` alongside its decoded type and value. Fix the black Listing view/component disposal reported when scrolling upward from this variable. Investigate the failure using the migration host's traces, run the exact `pnpm run dev:extension:real:migration` command, validate the migration fixture and focused frontend behavior, and leave the corrected migration host available.

The user attached screenshots showing (1) `SnapshotFileTime*` displayed as a readable type in generated C++ and (2) a migrated Listing with internal `ghidra.type.*` IDs in the Code/Data track while a neighboring source row identifies `c_exit_complete`. A later screenshot shows the row at `0x140017AF8` with type `bool` and decoded value `false`, but without the symbol name. The user also reports that scrolling upward from this row turns the Listing black.

## Execution Timeline

- **2026-10-30 00:33:59 UTC** — Started the task and created this report.
- **00:34 UTC** — Ran `pnpm run dev:extension:real:migration`; it completed in 13.9 seconds and opened the bundled 70,792-row migration fixture.
- **00:36–00:38 UTC** — Inspected correlated Grafana Tempo spans and the host logs. Listing requests around position 59,584 returned successfully; the backend range span took 1.7 ms and the frontend visible-load span took about 74 ms. No renderer exception or failed Listing span was found.
- **About 00:40 UTC** — Reproduced the scroll geometry drift in a focused virtualizer regression: when 990 preceding byte rows become hidden, the old scroll offset was interpreted using the new layout and moved the anchor from row 59,584 to row 60,574. Updated the virtualizer to retain the prior hidden-row geometry while moving the anchor.
- **About 00:46–00:49 UTC** — Added the symbol-name contract/rendering path and focused frontend coverage. The first combined focused run passed 77 tests. Fixed a `never[]` inference in the new test and confirmed frontend type checking.
- **About 00:50–00:54 UTC** — Built the RPC integration target and ran the GZF migration case. Its first run failed on the new `symbolName` assertion, exposing the actual source of the missing name: the raw Listing row already carried it in `value`, which typed-data decoration then replaced with `false`. Preserved that raw name before decoding.
- **About 00:54–00:56 UTC** — Rebuilt and reran the focused GZF migration integration case. It passed along with the two companion CTest executables.
- **About 00:57–00:59 UTC** — Reran the exact migration command. It rebuilt the frontend/backend and successfully opened the corrected host in an isolated migration workspace.
- **About 01:00 UTC** — Updated the `listing/range` API reference for `symbolName`, ran final diff checks, and confirmed the new migration host process remained open.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now captures the original data-symbol label from the bounded Listing row before typed-data decoding replaces `value`. It returns that label as optional `symbolName`; the decoded value remains `false`, and the imported type remains `bool`. This uses data already present in the requested Listing page and adds no project-wide lookup.
- [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) now checks that the migrated row at `0x140017AF8` returns `dataTypeName == "bool"`, `symbolName == "c_exit_complete"`, and `value == "false"`.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents the optional `symbolName` field in `listing/range`, alongside the TypeScript `DataEntry` contract.
- [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts) adds optional `DataEntry.symbolName`. [`CodeDataListing.tsx`](../../re-vscode/webview/src/components/CodeDataListing.tsx) renders it beside the type spelling and suppresses the duplicate end-of-line comment when it is the same symbol name.
- [`virtualizer.ts`](../../re-vscode/webview/src/listing/virtualizer.ts) keeps the geometry snapshot that produced the current scroll offset until a layout change is committed. It finds the old logical anchor against that snapshot, then maps the anchor into the new hidden-row geometry. If the old anchor is newly hidden, it selects the next visible row (or previous row at the end).
- Frontend regressions are in [`codeDataListing.test.tsx`](../../re-vscode/webview/tests/codeDataListing.test.tsx) and [`virtualizer.test.ts`](../../re-vscode/webview/tests/virtualizer.test.ts). The symbol test asserts `bool`, `c_exit_complete`, and `false`; the geometry test asserts that hiding 990 byte rows preserves row 59,584 at the top of the viewport.
- The earlier F12/type-name implementation remains intact; its prior report is [`2026-10-29_22-58-00_listing-migrated-type-names.md`](2026-10-29_22-58-00_listing-migrated-type-names.md).

## Problems and Resolutions

- **Black Listing view:** Backend and frontend Listing-load spans for the affected scroll window succeeded, and the renderer log had no Listing exception. The sparse virtualizer used new hidden-row geometry to interpret the old scroll offset during a layout change. A regression test reproduced a 990-row anchor drift; the old-geometry snapshot fixes that mismatch.
- **First symbol-name approach was insufficient:** Address/symbol snapshots and generated-global fallbacks did not contain the migrated label for this `DataObject` row. The migration integration test failed with `symbolName` absent. Inspection of `listing.cppm` showed the canonical Listing row already returned the label in its original `value`; preserving that bounded row field fixed the issue without another query.
- **PowerShell command resolution:** `build.bat ...` was not found when invoked without a relative prefix. Reran it as ` .\build.bat ...`; the corrected command built and tested successfully.
- **Process-close verification:** The exact isolated host process tree was stopped, but the first follow-up check matched its own PowerShell command line and returned a false failure. Excluding the current PowerShell PID confirmed that the migration host tree was closed.
- **Frontend test typing/formatting:** The first type check inferred the empty initial hidden-range list as `never[]`; the test now has an explicit range type. Prettier formatted the virtualizer changes, after which formatting checks passed.
- **Runtime discovery/UI tooling:** `rpc-agent.bat discover` found no HTTP-discovery instance because this host used the extension's stdio backend. Two `node_repl` UI setup attempts also failed before issuing UI input (`failed to write kernel assets: The system cannot find the path specified`). The user's scroll was correlated through Grafana Tempo and local logs instead.
- **Build tooling:** The focused C++ build emitted CMake module-location disagreement diagnostics for two analyzer modules during its first full rescan, but Ninja linked the backend/test executable and CTest ran. The first GZF test failed on the newly added missing-name assertion, not compilation. The corrected incremental build and test passed.

## Validation

- `pnpm run dev:extension:real:migration` — first launch succeeded in **13.9 s**. The final rerun also exited successfully, rebuilt the frontend/backend, and opened the migration host at `re-real-migration-ahRsjM`; the command spent about **95 s**, mainly rebuilding native modules.
- Grafana Tempo migration-host traces — `listing/range` for positions **59,584–59,647** returned 64 rows; trace ID `068e93ae1324628c69c32ab9b40ef736`, operation ID `op_213b95b9-4305-402d-9fac-bb860b94eddd`. Backend span: **1.7 ms**. `listing.viewport.load_visible`: **74 ms**, status OK. Neighboring scroll pages also returned successfully. Checked renderer/backend logs had no corresponding render exception; an earlier invalid sentinel `listing/resolvePosition` was unrelated.
- `pnpm --filter @recode/contracts build` — passed in **1.09 s**.
- `pnpm --filter @recode/webview test -- codeDataListing.test.tsx virtualizer.test.ts` — **77/77 tests passed** across 2 files. Vitest reported **69.80 s** total (66.19 s in the Listing test file; 29 ms in the virtualizer file). This was a focused run, not the full frontend suite.
- During regression development, the virtualizer test first failed as intended (expected row 59,584, received 60,574 after 990 rows were hidden); after the geometry change, `pnpm --filter @recode/webview test -- virtualizer.test.ts` passed **8/8** in **1.77 s**.
- `pnpm typecheck` — passed in **9.66 s** for contracts, webview, and extension. An earlier webview-only type check failed once on the test's `never[]` inference; it passed after the explicit test type was added.
- `pnpm exec prettier --check contracts/src/index.ts webview/src/components/CodeDataListing.tsx webview/src/listing/virtualizer.ts webview/tests/codeDataListing.test.tsx webview/tests/virtualizer.test.ts` — passed. `git diff --check` passed in both checkouts.
- ` .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — first build/test run took about **172 s** and the GZF case failed because `symbolName` was missing; after preserving the original Listing label, the incremental rerun took about **93 s** and passed. CTest: migration test **11.94 s**, all 3 selected/required entries passed, total **11.98 s**. The migration assertion also retained the imported `bool` type and `false` value.
- No full repository test suite or post-fix manual scroll trace was run. The host is left running for the user; scroll behavior is covered by the focused regression, and the successful migration integration case validates the actual imported fixture.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately **27 minutes**, from 00:33:59 UTC to the final report/check pass around 01:01 UTC.
- **Timed native build/wait work:** approximately **6 minutes** across the first RPC build/test attempt (~172 s), corrected RPC build/test (~93 s), and final migration launcher rebuild (~95 s). The first RPC run failed at the intended new assertion; the next passed. The launcher repeated a 337-step native build after the focused RPC build; the reason for that repeat was not established. Keeping the launcher and test build paths on the same CMake build configuration/tool invocation could avoid this cost.
- **Frontend checks:** focused Vitest reported 69.80 s; contracts build 1.09 s; final type check 9.66 s; formatting write/check about 3.3 s. One webview typecheck failure (10.3 s) was fixed without rerunning the expensive focused suite, since the fix changed only test typing.
- **Investigation and editing:** about 9 minutes combined by milestone estimates; most source investigation was tracing the raw Listing `value` and correlating the virtualizer layout with successful traces. Remaining wall time included tool calls, build output handling, and report updates; those activities were not independently timed.
- **Command counts:** migration launch ran twice (initial successful launch and final successful rebuild/relaunch); focused frontend combined test ran once (77 passed), in addition to the earlier red/green virtualizer regression iterations; focused C++ migration build/test ran twice (first expected assertion failure, second pass); `pnpm typecheck` ran twice (one test-typing failure, one pass); targeted prettier validation passed after one formatting write.
- **Process efficiency:** no agents or extra worktrees were used. The focused tests avoided the full suites. Two quick command/tool setup retries (PowerShell relative path and host self-match check) were corrected immediately. Future work would be faster with concise build logs and a shared incremental CMake invocation between `build.bat` and `build-real-backend.mjs`.

## Final Outcome

The migrated Listing preserves and displays the global name `c_exit_complete`, its human-readable `bool` type, and decoded `false` value. The scroll-anchor regression that could blank the Listing after typed rows hid preceding bytes is fixed and covered by a focused test. Migration traces showed successful bounded loads; the corrected exact migration command now builds and leaves a new migration host running. The migration RPC integration test, focused frontend tests, type checking, formatting, and diff checks pass. No migration data was rewritten; the change affects Listing presentation and virtualizer geometry only.
