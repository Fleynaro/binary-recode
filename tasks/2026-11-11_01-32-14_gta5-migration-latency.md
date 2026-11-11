# GTA5 Migration, Opening, and Large-Project Latency

## Task Statement

In the paired backend/frontend worktree, measure the GTA5 real-migration profile and keep a clean migration within 15 minutes. Use Grafana and Tempo to identify and fix slow paths, including project-wide walks, N+1 queries, repeated index work, or source-publication regressions. Study the RPC API and exercise it against the GTA5-sized project, including Global Search and recent unique-name behavior. Rename and move a type under generated types and a global under generated globals, verify the generated source, restore the original names and paths, close and reopen the project, confirm the existing migration is reused, and repeat representative RPC and mutation checks. Keep project opening, type opening, source generation, and RPC operations responsive. Do not decompile every function. After the fixes, do not rerun a migration without a reason. The follow-up also asks to inspect operation ID op_72ac8a44-7dac-4034-8ae1-f4edb9f36e46 for slow type opening.

The required paired worktree is C:\RE\wt\gta5-migration-latency\re and C:\RE\wt\gta5-migration-latency\re-vscode.

## Execution Timeline

- 2026-11-11 01:32:14 UTC: Started the task and created this report in the paired backend worktree. Created the paired checkout with the repository worktree scripts.
- 01:38 UTC: pnpm install --frozen-lockfile completed in 44.9 seconds.
- 01:45 UTC: The first GTA5 migration started. The backend migration RPC completed in 36:29.903, exceeding the 15-minute limit. Tempo and Loki showed repeated broad SQLite projection finalization during migration.
- 02:41 UTC: A GTA5 global rename took 24.61 seconds. Tempo showed full-project type/global metadata hydration and collision queries that did not start from the requested symbol candidate index.
- 03:22 UTC: Reopened the existing project. The initial open was 184 ms and workspace/initialize was 868 ms, but the background header publisher repeated broad work and failed when a persisted source-file revision was newer than the restarted process revision.
- 09:46-10:10 UTC: A migration attempt after earlier fixes still exceeded the limit. Tempo/Loki isolated a 511-second projection commit: NamespaceCreated in the same batch made 1,899 listing chunks fall back to per-event persistence.
- Subsequent clean migration after the bulk-projection fix completed in 895.998 seconds (14:55.998), within the 15-minute limit. No fresh migration was run after later source-index and RPC fixes.
- 11:54 UTC: Fixed startup reuse to trust current generated manifests when the indexed source-file watermark is newer, provided the source index is complete, has no pending publications, and renderer/schema/ABI identities still match. Also bounded type-location responses and reduced source-dependency insert batch count.
- 12:24 UTC: The exact GTA5 profile reopened the existing project. Tempo measured project.open at 92.841 ms, workspace/initialize at 620.540 ms, and source-header reuse at 25.882 ms. History replay was zero.
- Latest backend optimization: unchanged large per-file dependency edges are compared to the existing SQLite rows and retained without delete/reinsert. A real GTA5 global rename compared 16,243 edges in about 14.9 ms and skipped the previous 97 SQL insert batches.
- Final GTA5 profile build/launch succeeded in about 2 minutes 35 seconds and explicitly reused C:\RE\projects\gta5; it did not run a migration.
- Final RPC validation: type/get cold read 270 ms and warm read 27 ms; search/global for CPed completed in 307 ms on the server and reported 5,431 matches; workspace/load completed in 508 ms on the server with zero function rows returned.
- The supplied op_72ac... value was not retrievable as a Tempo trace ID and did not match a span operation_id or Loki log entry in the searched Tempo and Loki windows. Related type/get traces were inspected; the generic history lookup they exposed has been replaced by a type-qualified batched lookup.

## Implementation Details

- Migration batching: runtime/storage/sqlite_projection_store.cppm keeps an explicit bulk-projection lease authoritative across correction events with different correlation IDs. The listing-chunk fast path now accepts a compatible NamespaceCreated event in the same migration batch; namespace projection still uses the standard reducer.
- Persistent source-index state: runtime/decompilation_index/dependency_index.cppm adds an indexed latest source-file revision lookup and trigger-maintained O(1) source-index health counts. The revision index adds one maintained B-tree entry per source file; at 200,000 files this is expected to cost a few MiB of disk and no project-wide RAM cache.
- Startup and source publication: runtime/rpc/service/backend_source_rpc.cppm reuses current generated manifests when the indexed source-file state proves they are valid. Per-file source publication is bounded. For large files with 256-20,000 dependency/include edges and at most 4 MiB of edge-key bytes, it compares the sorted expected keys against the selected file's existing indexed rows. If identical, it leaves those rows in place. The comparison has a conservative transient working-set bound of about 12 MiB per file at the configured caps, adds no persistent RAM or disk cache, and falls back to replacement for smaller, larger, or over-budget snapshots. The added index and fallback behavior are documented in runtime/decompilation_index/README.md.
- Type RPC and editor: runtime/rpc/service/types.cppm bounds type catalog reads to pages of 64 or exact typeIds batches of at most 128. type/get obtains last-modified timestamps with last_modified_at_batch scoped to types, avoiding unrelated event-history scans. The location-only type mutation response no longer hydrates and serializes the full file-binding DTO. The frontend DataTypeEditor, TypePicker, and FunctionPrototypeEditor fetch only the selected and directly related types needed by the editor instead of loading the entire catalog; unchanged expressions reuse the existing editor values.
- Global rename: runtime/rpc/service/backend_source_rpc.cppm recovers the changed symbol and its assigned shard instead of loading every type and global. runtime/storage/sqlite_entity_query.cppm starts collision checks from the requested indexed candidates.
- RPC contract and regressions are documented in runtime/rpc/API.md and covered by focused tests in runtime/rpc/tests/integration and runtime/tests.
- Frontend references: ../../re-vscode/webview/src/components/DataTypeEditor.tsx, ../../re-vscode/webview/src/components/TypePicker.tsx, ../../re-vscode/webview/src/components/TypeEditorTables.tsx, and ../../re-vscode/webview/tests.
- This work creates no new C++ module. It adds source-index metadata to the SQLite projection; no legacy compatibility layer was introduced solely for older development project schemas. The current GTA5 project opened and was reused with the updated code. Generated GTA5 data was preserved.

## Problems and Resolutions

- The first migration exceeded the time limit because distinct entity-name correction correlations ended the migration bulk-build scope early and caused repeated broad index finalization. The explicit lease fixes the scope boundary. A later slow attempt exposed the separate NamespaceCreated/listing-chunk eligibility issue; allowing that event through the bounded listing fast path fixed the repeated per-event persistence. A subsequent clean migration completed in 14:55.998.
- The initial global rename took 24.61 seconds because it loaded project-wide source metadata and ran candidate-insensitive collision queries. Selected-shard source recovery and candidate-first indexed SQL reduced the final GTA5 rename and restore to 1.062 and 0.828 seconds server-side.
- Startup once spent about 182 seconds rebuilding shared headers and failed during concurrent mutation because a restarted backend lost its source revision watermark. The indexed persisted watermark, O(1) source-index summary, safe manifest reuse, and serialized startup gate removed that broad open-path work. Final observed project open and initialize were 92.8 and 620.5 ms.
- The earlier slow type/get path spent about 2.46 seconds in a generic last-modified lookup over unrelated project history. Type-qualified batched lookup reduced the measured cold call to 270 ms and the warm call to 27 ms.
- A source-header rename previously rewrote thousands of unchanged dependency rows. The current bounded comparison reuses those rows. On the GTA5 global header, 16,243 unchanged edges took 14.9 ms to compare.
- One combined RPC test run had a transient stale dependency-index revision after type/create. The handler rejected the stale operation safely; the exact bounded-location test passed on rerun across all seven CTest shards.
- The first parallel MSVC module build hit an IFC collision. Serializing native compilation with CMAKE_BUILD_PARALLEL_LEVEL=1 completed successfully.
- Two earlier recursive-delete attempts against the GTA5 directory were rejected by command policy. The later successful migration already exists, and after the user clarified that another run was unnecessary, the project was preserved and no further migration was started.
- VS Code displayed a sign-in welcome overlay during GUI inspection, so direct editor click-through was unavailable. The backend type RPCs, generated files, and editor unit tests were validated instead.
- The supplied operation ID contains a UUID-formatted value rather than a Tempo hex trace ID. Direct Tempo retrieval rejected the hyphenated value; exact TraceQL and Loki searches returned no match. Related type/get traces and the code path were still inspected, but correlating that exact external operation requires its Tempo trace ID or a matching recorded span attribute.

## Validation

- Passed clean clean-migration run: 895.998 seconds, under the 900-second ceiling. This is the last fresh migration; no migration was rerun after it.
- Passed final paired profile: pnpm run dev:extension:real:migration:gta5. It built and launched successfully, reused the existing GTA5 project, and did not start a migration.
- Passed frontend typecheck: pnpm typecheck, 20.52 seconds.
- Passed focused frontend editor tests: pnpm --filter @recode/webview test -- tests/dataTypeEditor.test.tsx tests/functionPrototypeEditor.test.tsx tests/typePicker.test.tsx. All 58 tests passed across 3 files; command wall time 7.37 seconds.
- Passed dependency-edge reuse regression: .\build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.ReusesUnchangedLargeSourceFileDependencyEdges. One selected case passed; command wall time 22.8 seconds.
- Passed migration listing fast-path regression: .\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SqliteBulkMigrationListingFlowAllowsPriorBootstrapChunk. One selected case passed in 1.77 seconds; command wall time about 76 seconds.
- Passed source-index incremental edge regression: .\build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceFileIndexReplacesTypedEntityAndIncludeEdgesIncrementally. One selected case passed.
- Passed bounded type-location regression on retry: .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TypeLocationMutationKeepsTheResponseBounded. Seven CTest processes passed; selected GoogleTest case took 8.20 seconds and command wall time was about 14.6 seconds. The first combined run passed TypeCatalogReadsBoundedPages but failed this case once on the transient stale-index race.
- Passed migration-import integration regression: .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive. Seven CTest processes passed; selected case took 27.85 seconds.
- Passed both paired git diff --check runs.
- GTA5 RPC checks on the final open: project/status, taskQueue/status, workspace/load with functionLimit 0, search/global, type/get, source rename and move for a type, and source rename and move for a global. Names, namespace, paths, and generated headers were restored and checked. Type rename/restore server times were 324/300 ms; global rename/restore were 1,062/828 ms; type move/restore were 1,522/2,327 ms. The restore RPC client wrapper took 3.135 seconds; the backend server span was 2.327 seconds.
- taskQueue/status showed zero active or pending tasks, no project-decompilation task, and 169,485 functions still pending artifacts. No function decompilation was started.
- Tempo workspace/load trace: backend 508 ms. It served bounded indexed pages, returned zero of 169,884 functions, and used the scope-row cache. The largest span was a 477 ms bounded listing-scope build; event log reads verified 39.98 MB of frame checksums. No project-wide function materialization occurred.
- Tempo search/global trace: backend 307 ms, 5,431 matches, 35 returned results with the tested page size, and function_catalog_scan_count=0.
- Tempo type/get traces: 270 ms cold and 27 ms warm. The cold event-log work was bounded; no full type catalog was loaded by the frontend editor.
- The final source-edge compare took 14.9 ms for 16,243 GTA5 header edges and skipped all semantic/include insert batches. The existing indexed query plan was used for the selected source-file edge lookup.

## Performance and Process Reflection

- Total elapsed wall clock from 2026-11-11 01:32:14 UTC through the final report update at 2026-11-11 14:59:00 UTC: about 13 hours 26 minutes 46 seconds. This elapsed time includes task investigation, code changes, build/test waits, and gaps between user messages.
- Exact time spent editing versus investigating was not separately timed because those activities were interleaved. The recorded long waits were the first 36:29.903 migration, the later 23:27 over-limit attempt, the successful 14:55.998 migration, the initial 4:50 profile build/launch, and the final about 2:35 profile build/launch. Dependency installation was 44.9 seconds.
- Recorded focused validation durations: 22.8 seconds for the source-edge runtime command, about 76 seconds for the migration listing runtime command, about 14.6 seconds for the bounded type-location RPC command, 27.85 seconds for the migration-import RPC case, 7.37 seconds for the three focused frontend test files, and 20.52 seconds for typecheck. These were run once each except for the bounded type-location RPC case, which was retried once after its transient stale-index failure.
- The combined bounded type RPC command was run once and had one failed test shard; the targeted retry was run once and passed all seven shards. This is recorded as a test race, not hidden. The parallel MSVC IFC collision was avoided by serial native compilation for the final profile build.
- Focused runtime and frontend checks were used rather than the full suite because the changed areas were isolated to migration projection, dependency indexing, type RPCs, and type editor components. The large-project GTA5 profile and direct RPC/Tempo measurements supplied representative-scale coverage. No broad decompilation was run, by request.
- The exact op_72ac... correlation could not be searched as a trace ID; the time window was searched with the supplied value in Tempo span attributes and Loki logs. Future handoffs should include the Tempo trace ID alongside any RPC operation identifier.
- No parallel-agent or worktree conflicts occurred. The task report was kept only in the paired backend worktree; a duplicate report under the paired frontend worktree was removed.
- For similar work, build the paired backend before the first real migration, capture exact operation and trace IDs in the RPC helper, and preserve a compact query plan / trace summary from the first slow call. These changes avoid duplicate broad migrations and reduce repeated context reconstruction.

## Final Outcome

- Completed: a clean GTA5 migration finished in 14:55.998; subsequent profile launches reused it without another migration.
- Completed: migration projection, source-index reuse, type reads, global search, source generation, type/global rename, and move paths were optimized and checked at GTA5 scale. Project open and workspace initialization were below one second in Tempo.
- Completed: type/global names and source paths were restored; no functions were decompiled.
- Remaining limitation: the exact op_72ac... value could not be resolved to a Tempo trace in the available telemetry. The related slow type/get behavior was located and fixed; an actual Tempo trace ID is needed to correlate that exact operation if its individual trace must still be reviewed.
- Existing development data remains compatible with the current schema; no schema migration or project reset was added.