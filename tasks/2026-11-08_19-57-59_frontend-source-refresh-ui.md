# Frontend Source Refresh UI Updates

## Task Statement

Update the task-kind filter in the VS Code task queue to match the current task types. Update the dependent-functions view so it can display dependent source files as well as dependent functions. Add namespace and include-file entity choices. Let users enter namespaces by readable name and include files by project-relative path, with clear examples or helper text. Keep the UI and backend RPC contracts aligned.

Work in the main backend and paired frontend checkouts. The repository requires focused behavior coverage, an English execution report, and a successful integrated ready-profile launch after frontend changes.

## Execution Timeline

- 2026-11-08 19:57:59 UTC — Started the task and created this report before repository investigation.
- 2026-11-08 — Confirmed the main checkout pair with `scripts/show_project_paths.bat`. Ran `scripts/setup_multi_workspace.bat`; it reported that the existing workspace differed from its template and preserved it when no replacement choice was given.
- 2026-11-08 — Traced `function/dependents`, task queue DTOs, source-file reverse-index queries, and frontend RPC validation. The source index already had bounded semantic/include reverse queries, but no RPC endpoint exposed dependent files.
- 2026-11-08 — Added `source/dependents`, typed source-owner path resolution, method metadata, contracts, frontend validation, and both result lists. Added namespace and include examples.
- 2026-11-08 — A first webview typecheck found stale built contracts plus a missing fallback in the source-owner label helper. Rebuilt contracts, fixed the helper, and reran typecheck successfully.
- 2026-11-08 — Focused webview run passed 13/14 tests; one existing task-history modal test exceeded its 5-second timeout. Re-ran that test alone; it passed.
- 2026-11-08 — Ran the source-index reverse lookup test, then added an `EXPLAIN QUERY PLAN` assertion for the exact-path index and reran it successfully.
- 2026-11-08 — Ran `pnpm run dev:extension:real:ready`. Frontend and backend builds passed, the extension was packaged, and the VS Code ready-profile session launched.

- 2026-11-08 20:42:40 UTC - Completed this report and ran final `git diff --check` in both checkouts; both passed.

## Implementation Details

- The task queue filter now offers `decompile_function`, `source_refresh`, and `regenerate_source_file`. Coordinator progress text describes work items and source refresh.
- The dependent-entity view now shows two bounded, virtualized result lists: dependent functions and dependent source paths. Paths are deduplicated by physical relative path during refresh and paging.
- Added `Namespace` and `Include file` choices. Namespace input accepts a readable name such as `engine::render`; include input accepts an exact project-relative path such as `types/game_types.h`.
- Added the `source/dependents` RPC to the central method catalog and backend dispatcher. Semantic lookups use the existing entity-to-source reverse index. Include lookups resolve an exact path to all typed owners, then issue one bounded set-oriented reverse lookup. The response fetches at most 500 path snapshots in one SQL batch; there is no query per file.
- Added `source_file_state_path_lookup`, an SQLite B-tree on `(project_id, relative_path, source_kind, source_id)`. It makes path resolution an indexed seek instead of scanning source snapshots. It retains no RAM map. At 200,000 materialized owners, an order-of-magnitude estimate is tens of megabytes on disk (roughly 30–60 MB for typical path and identity lengths); this is an estimate, not a measured database size. Updates add normal incremental index writes per published source owner.
- Updated the RPC contracts and validators in [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), [backendClient.ts](../../re-vscode/extension/src/backendClient.ts), and [rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts). Documented query shape and index cost in [API.md](../runtime/rpc/API.md), [dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm), and the module READMEs.
- Added UI coverage for namespace and include lookups and current task filter options in [dependentFunctionsViewer.test.tsx](../../re-vscode/webview/tests/dependentFunctionsViewer.test.tsx) and [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx). Extended the source-index test to cover multiple typed owners at one path and assert that SQLite uses the path index in [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm).

## Problems and Resolutions

- **Missing backend method registration:** The initial endpoint handler and frontend contract existed, but the central RPC method metadata catalog did not include `source/dependents`. Added it to the catalog and dispatcher coverage so normal RPC dispatch can resolve the method.
- **Typed include owner mismatch:** Resolving include paths only through the generated-layout query would miss a `data_type_binding` owner and could miss overlapping typed owners. Added the exact path index and resolve all bounded typed owners before querying includers in one batch.
- **Stale contract build output:** The first webview typecheck read the previous contracts package output. Rebuilt `@recode/contracts`, added a defensive source-kind label fallback, and reran typecheck successfully.
- **One focused test timeout:** In the combined webview run, the existing task-history modal test exceeded the default 5-second limit while 13 other tests passed. Its isolated rerun passed in 1.57 seconds; no code change was needed.
- **Build command invocation:** The first focused backend command omitted PowerShell's `./` prefix and failed immediately because `build.bat` was not resolved. Re-ran it as `.\build.bat`; the test passed.
- The previous implementation report records one deferred source-tree materialization race in the full backend suite. This UI/RPC follow-up did not reproduce or investigate that separate issue, per the user's direction to defer it.

## Validation

- Formatting: `pnpm exec prettier --write ...` on all changed frontend TypeScript/TSX and component documentation — passed, 2.8 seconds.
- Initial typecheck: `pnpm --filter @recode/webview typecheck` — failed in 12.8 seconds because the contracts package output was stale and `sourceFileKindLabel` lacked a fallback.
- Contracts build: `pnpm --filter @recode/contracts build` — passed, 1.4 seconds.
- Typecheck retry: `pnpm --filter @recode/webview typecheck` — passed, 6.2 seconds.
- Focused frontend tests: `pnpm --filter @recode/webview exec vitest run tests/dependentFunctionsViewer.test.tsx tests/taskQueueViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — 13 passed, one existing task-history modal test timed out at 5 seconds; command duration 27.2 seconds.
- Focused timeout retry: `pnpm --filter @recode/webview exec vitest run tests/taskQueueViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 --testNamePattern="shows run history in a modal over the task table"` — passed, 1 test (7 skipped), 1.57 seconds.
- Focused source-index test, run twice after incremental edits: `.\build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceFileReverseLookupPagesFortyThousandTypesWithoutProjectScan` — passed both times (17.5 seconds and 15.2 seconds total command duration). It checks typed path owners, bounded include reverse lookup, and the `source_file_state_path_lookup` query plan.
- Integrated frontend/backend build and launch: `pnpm run dev:extension:real:ready` — passed in about 106 seconds. It compiled the frontend, extension, and real RPC backend; packaged the extension; and started the VS Code ready-profile session. Vite emitted its existing large-chunk advisory, but the build completed.
- `git diff --check` passed in both checkouts.
- The full backend suite was not repeated for this UI/RPC follow-up. The prior implementation report records its full-suite runs and the user-deferred materialization race.

## Performance and Process Reflection

- Wall-clock duration: approximately 44 minutes 41 seconds from the fixed report start to final verification.
- Estimated active time: about 18 minutes investigating existing index and RPC behavior, 14 minutes implementing/documenting, and 6 minutes building/testing; remaining time was tool/setup and review overhead.
- Validation commands were run once for formatting, twice for webview typecheck (one initial failure), twice for the focused webview test set (the second invocation isolated the timed-out case), twice for the runtime source-index test after adding query-plan evidence, and once for the integrated ready-profile build/launch.
- The real-ready build/launch consumed about 106 seconds. The two focused runtime build/test invocations took 17.5 and 15.2 seconds. The combined webview test run took 27.2 seconds; isolating the timed-out case took 2.6 seconds end to end.
- The only setup friction was the initial PowerShell `build.bat` path typo (under one second) and the stale contracts output found by the first typecheck (12.8 seconds before correction). The initial workspace setup preserved the existing workspace instead of replacing it.
- No agents, worktree changes, rebases, blocked files, or duplicated implementation work were involved. The backend and frontend edits stayed in the requested main checkout pair.
- A similar task would be faster if the RPC endpoint, type-index lookup, and UI tests were implemented as one vertical slice before the first typecheck. The existing full backend suite was intentionally not repeated because the prior implementation had already run it and the current changes had focused index coverage plus the required integrated build.

## Final Outcome

The task-kind filter now matches the current handlers, and the dependent-entity panel supports both dependent functions and physical source files. Namespace and include lookups use readable input examples. The backend exposes bounded indexed source-file results, including include-path resolution across typed file owners. Focused UI and SQLite checks passed after one isolated timeout retry, and the integrated real-ready build and VS Code launch succeeded.

No full backend suite was run for this follow-up. The previously reported source-tree materialization race remains deferred and unchanged.
