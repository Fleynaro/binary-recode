# Migration Function Pointer Global Resolution

## Task Statement

Fix the migration-profile decompilation of `__acrt_FlsGetValue2` so its reference to the `function_pointers` table is emitted by name instead of as `DAT_14001a018`. Reproduce and verify the actual migration project through `rpc-agent.bat`, trace the project data and symbol-resolution path, implement a durable fix with regression tests, and rerun focused checks plus the RPC verification.

## Execution Timeline

- 2026-11-16 17:27 UTC: Began investigating the user's report that the previous change did not fix `__acrt_FlsGetValue2`.
- 17:29 UTC: `rpc-agent.bat discover` found one live backend, but `project/status` showed it was an unrelated analysis project. Inspected the migration project's marker and confirmed the generated source still contained `DAT_14001a018`.
- 17:31 UTC: Launched the existing migration project with `pnpm run dev:extension:migration -- --project-dir <migration-root>`. The launcher reused its existing `.recode` project and started a live backend from the current checkout.
- 17:33 UTC: Used RPC to inspect `Symbols:960` and its type. The global is `function_pointers_2` at `0x14001A000`, with an array type of 32 elements and `computedSize: 0`; the referenced slot is at `0x14001A018`.
- 17:37 UTC: Added bounded range lookup for data objects covering referenced addresses and connected it to access-scoped symbol recovery.
- 17:42 UTC: Added array-extent recovery from element count, recursively resolved element type, and target pointer width. A first focused test exposed an early-return bug; removed the early return and reran the focused tests successfully.
- 17:55–18:05 UTC: Rebuilt the backend with `dev:extension:migration`, reconnected to the same project through `rpc-agent.bat`, forced decompilation of `FUN_140003C94`, and observed the corrected native source.
- 18:08 UTC: Queued generated-source republication through RPC and confirmed the on-disk `.cpp` no longer contains `DAT_14001a018`.

## Implementation Details

- [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm) adds a bounded batch query for selected data objects covering requested addresses.
- [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) implements the batch as a set of indexed predecessor seeks using `data_objects_selected_by_start`; it does not enumerate all project data objects. [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm) exposes the query to decompiler clients and keeps a deterministic in-memory fallback for tests.
- [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) uses covering-object roots to query names at the actual global start. It also computes missing array extents from `element_count × element extent`; zero-sized pointer descriptors use the active target architecture's pointer width. Recursion is capped at 32 levels and computed sizes use the existing 4,096-entry bounded cache.
- [`services/decompiler/tests/decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm) covers a 32-entry imported pointer array whose descriptors omit computed sizes and whose storage object is absent. [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) covers bounded lookup of a data object from an interior address.
- The previous attempt only enlarged a symbol from a matching `DataObject`. RPC inspection showed the actual migration has a zero-sized 32-element array descriptor, and Listing had no selected `DataObject` at the slot. Resolving the imported type's declared count and pointer element width addresses the actual source of the `DAT_` fallback.

## Problems and Resolutions

- Goal creation was rejected because an older, unrelated goal remains paused in this thread. The goal tool cannot replace or resume that goal. The requested work proceeded; the task report records this limitation.
- The first live instance found by `rpc-agent.bat discover` was an analysis project in another worktree. It was not modified. The migration project was opened using the frontend migration launcher with its existing project directory, then all validation RPCs explicitly selected the new live instance.
- First SQL test run failed with SQLite `no query solution`: a parameterized selection predicate prevented SQLite from using the partial selected-object index. Changed it to the index's literal `selection=1`; the focused project test then passed.
- The first decompiler test run failed with calculated extent `0` instead of `256` because cached descriptors returned early before missing extents were computed. Removed that early return; the regression and neighboring provider test then passed.
- After the first corrected `decompiler/get` response, the physical generated `.cpp` still had stale text. Queued `taskQueue/enqueueFunctions` with `republishGeneratedSource: true`; the on-disk source then matched the corrected RPC artifact.

## Validation

- `cmd /c .\build.bat project --test --gtest_filter=ProjectRuntimeTest.LegacyAnalyzerEntitiesArePromotedAndStable` — first run failed at the new assertion with SQLite `no query solution` (about 11 seconds of test time); after changing the partial-index predicate, rerun passed (19.27 seconds of test time).
- `cmd /c .\build.bat decompiler --test --gtest_filter=DecompilerServiceSymbolProvider.PreservesTypedImportedArrayGlobalExtent:DecompilerServiceSymbolProvider.ScopesProjectGlobalsToOverlappingPcodeAccesses` — first run failed because the test observed size 0 instead of 256; after removing the early return, rerun passed, including the other five CTest targets selected by the wrapper. The focused decompiler test binary ran the two requested cases.
- `pnpm run dev:extension:migration -- --project-dir C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-aC9dQL` — passed twice, building the extension and native backend and opening the existing migration project. The first build verified the covering-object logic; the second built the final type-extent change.
- `rpc-agent.bat discover` — selected the live final backend for worktree `C:\RE\re`, whose status reported project `migration-project-245874091304800` at the existing migration root.
- `rpc-agent.bat call-base64 ... taskQueue/enqueueFunctions` with `forceNativeDecompilation: true`, followed by `decompiler/get` for `FUN_140003C94` — completed with task status `completed`; returned source contains `(*function_pointers_2[3])()` and no `DAT_14001a018`.
- `rpc-agent.bat call-base64 ... taskQueue/enqueueFunctions` with `republishGeneratedSource: true` — completed; checked `recode/functions/FUN_140003C94/FUN_140003C94.cpp`, which now contains `(*function_pointers_2[3])()` and no `DAT_14001a018`.
- `git diff --check` — passed.

## Performance and Process Reflection

- Total elapsed time was about 44 minutes (17:27–18:11 UTC). Approximately 20 minutes were source/RPC investigation and implementation; roughly 15 minutes were builds and focused tests; about 7 minutes were profile startup, RPC queue completion, and report/diff review. Timing is estimated from command start/completion timestamps.
- The project test command ran twice: one failure and one focused pass. The decompiler command ran twice: one regression failure and one focused pass. The migration profile launcher ran twice: the first validated the project before the final array extent change; the second built and validated the final fix. No full backend suite was run because the change is confined to project type extent and decompiler symbol lookup.
- Long build commands were synchronous with a 30-second tool yield and a small number of continuation reads. The first SQL failure and first array-size test failure exposed real defects rather than infrastructure problems. No retries were needed for dependencies or setup.
- No agents or worktrees were created. An unrelated live analysis backend was left untouched; the task-owned obsolete migration backend was stopped before starting the final build. The final migration backend remains live on the test project for inspection.
- The initial failed fix could have been caught earlier by querying the exact migration `global/get`, `type/get`, and `listing/range` RPC data before making a code change. That would have shown immediately that the array descriptor had zero computed size and that no selected Listing object covered the slot.

## Final Outcome

`__acrt_FlsGetValue2` now decompiles and materializes the call as `(*function_pointers_2[3])()` in the existing migration project. RPC output and the generated `.cpp` on disk were both checked after rebuilding the native backend and republishing the function source. The focused project and decompiler tests pass. Unrelated globals, other functions, and full-project compilation remain outside this correction.
