# Task Execution Report: Audit Listing Change Scope and SQLite Boundaries

## Task Statement

Audit the current Listing restoration changes for unrelated regressions. Specifically, verify that Global Search entity searches were not changed by this cleanup and that it did not reintroduce broad in-memory loading for data that was recently moved to SQLite. Compare the paired worktree changes with their baseline, inspect the relevant query and storage paths, and report any finding with supporting references.

## Execution Timeline

- 2026-10-21 13:32:35 UTC — Started this read-only audit in the existing paired backend/frontend worktree and created this report before inspection.
- Compared the current uncommitted file lists with each repository's current commit. The backend cleanup changes only Listing projection/RPC/storage/tests/docs; the frontend cleanup changes only Listing DTOs, Listing state, Listing rendering/docs/tests.
- Compared Global Search with the feature commit and inspected its frontend request paging, backend RPC limits, SQLite entity-query paging, generated-global cache, and Listing snapshot ownership.
- Recorded the existing Listing RAM snapshot as a pre-existing limitation, then ran final `git diff --check` in both worktrees.

## Implementation Details

- This audit made no application-code changes. It created this report only.
- The current backend working diff contains no changes to `runtime/rpc/service/search.cppm`, `runtime/storage/sqlite_entity_query.cppm`, `runtime/task_queue/dependency_index.cppm`, or `runtime/task_queue/sqlite_task_queue.cppm`. The current frontend working diff does not touch `GlobalEntitySearch.tsx` or `DependentFunctionsViewer.tsx`; its `store.ts`, `rpcClient.ts`, and `contracts/src/index.ts` changes are Listing-only.
- The previous feature commit did modify [GlobalEntitySearch.tsx](../../re-vscode/webview/src/components/GlobalEntitySearch.tsx), as the user had requested: it added the “Show dependent functions” context-menu item and maps each result kind to a dependency entity kind. It did not change the search request or result query algorithm. The component still calls `search/global` with an initial limit of 5 and subsequent page limit of 30. [SearchRpcService](../runtime/rpc/service/search.cppm) enforces a maximum of 30; function, symbol, type, and string search are delegated to SQLite-backed page queries. [SqliteEntityQuery](../runtime/storage/sqlite_entity_query.cppm) uses SQL `LIMIT` for the result pages rather than loading all matching entities into a process-wide vector.
- The dependent-functions viewer resolves a typed name with at most 20 Global Search candidates, requests dependent functions in pages of 100, and caps its accumulated UI list at 2,000. The generated-global-symbol lookup used by Global Search is an existing derived cache with a 16 MiB category budget; the shared process cache has a 256 MiB resident budget. These behaviors were unchanged by the Listing cleanup.
- Important memory boundary: [BackendQueryState](../runtime/rpc/service/backend_state.cppm) still owns `functions`, `instructions`, `symbols`, and `listing_rows` vectors, and [BackendService::refresh_model](../runtime/rpc/backend_service.cppm) fills them from a pinned SQLite-backed `IProjectQuery` snapshot. The same full `instructions()` compatibility materialization existed in `HEAD^` before this cleanup: it read SQLite entity pages and listing-candidate pages into an address map, then returned a full instruction vector. The current change replaces repeated 512-row chunk-group reloads with a callback traversal that keeps one chunk scope group active at a time, but it still accumulates the same whole compatibility instruction set in the existing map/vector. This snapshot is not charged to the shared cache budget, so its memory use can grow with project size. The cleanup removed the additional long-lived candidate map and the added refresh-on-every-revision path; it did not make Listing fully SQLite-paged. Removing the remaining compatibility snapshot would require a broader Listing RPC/index design change.

## Problems and Resolutions

- Several exploratory `rg` probes used guessed paths or the wrong checkout: `core/contracts/project_model.cppm` instead of `project_query.cppm`, nonexistent `runtime/storage/tests`, and a frontend `webview/...` path while the command was in the backend checkout. They returned no-match/path errors; the actual files were then inspected in their proper locations. A final no-match probe for the removed Listing scan helpers also returned `rg`'s expected exit code 1. These command issues took under 30 seconds total and did not affect files.
- The audit found the pre-existing unbudgeted Listing compatibility snapshot described above. It is not an unrelated regression introduced by the cleanup, but it remains a scalability limit that should be addressed before claiming every Listing row stays in SQLite.

## Validation

- Passed `git diff --check` in `C:\RE\wt\dependency-index-task-queue-plan\re` and `C:\RE\wt\dependency-index-task-queue-plan\re-vscode`.
- Read-only source inspection confirmed the current diff has no Global Search query or SQLite entity-query changes and that the pre-existing snapshot flow is present in `HEAD^`.
- No builds or tests were run for this read-only audit. The earlier implementation turn already ran the focused Listing tests, typechecks, UI tests, and ready-mode build recorded in [the implementation report](2026-10-21_13-00-14_restore-listing-materialization.md).

## Performance and Process Reflection

- Elapsed time was about 5 minutes from the recorded start to completion. Roughly 4 minutes were spent inspecting diffs and tracing source paths; about 1 minute was spent recording findings and checking worktree state. These are estimates from tool-call timestamps.
- No builds or tests were repeated because this request was a read-only scope audit and the prior turn had already completed focused validation. No agents, parallel edits, or worktree conflicts were involved.
- Two initial `rg` probes used incorrect guessed paths; correcting them took under 30 seconds. For similar audits, first use `rg --files` to confirm contract/test paths before building multi-path source queries.

## Final Outcome

The Listing cleanup did not change the Global Search query path or task-queue/dependency-index implementation. The earlier feature commit did add the specifically requested dependent-functions menu action, while Global Search itself remains bounded and SQLite-paged for indexed entity families. The current Listing restoration continues the old in-memory compatibility snapshot, whose full instruction vector is unbudgeted and scales with the project; this is pre-existing behavior, not a new broader Global Search/RAM regression from this cleanup. A fully SQLite-paged Listing would require a separate architectural change.
