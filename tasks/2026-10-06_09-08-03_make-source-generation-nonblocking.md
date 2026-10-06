# Make Source Generation Non-Blocking

## Task Statement

The user reports that opening the project now appears frozen, potentially because decompilation takes too long or never completes. Diagnose the startup path and make project opening responsive without abandoning eventual generated function files under `recode/functions`. Preserve the existing no-duplicate-decompilation and graph-publication error handling, and add regression coverage for prompt source-tree response plus eventual file materialization.

## Execution Timeline

- 2026-10-06 09:08:03 UTC: Started investigation and created this report before repository exploration.
- 2026-10-06 ~09:20 UTC: Traced workspace open through `ProjectRpcService::workspace_initialize`, `GeneratedSourceController.initialize()`, and `GeneratedSourceTreeService.publish`. Confirmed both workspace initialization and the controller awaited a project-wide source tree whose eager symbol collection could trigger native decompilation while `BackendService::handle` held its serialized request lock.
- 2026-10-06 ~10:05 UTC: Added a background source-generation worker, low-priority decompile submissions in pairs, progress/status API, source-version manifest, and frontend polling/materialized-file state. The first async run still found hidden synchronous global collection and a final cache-miss branch; both were isolated through integration failures.
- 2026-10-06 ~10:55 UTC: Made global-symbol lookup cache-only on background and source-map paths, stabilized per-function artifact keys, added materialized state plus one bounded repair for a lost artifact, and fixed the final-tree condition so already-cached/materialized files are not reported missing.
- 2026-10-06 11:14 UTC: Final source-tree integration test passed in 4.37 seconds, including sub-two-second initial response, concurrent RPC, physical incremental function files, and manifest reuse.
- 2026-10-06 11:38:57 UTC: Final combined workspace/source-generation integration tests, frontend checks, runtime tidy, documentation, diff checks, and this report completed.

## Implementation Details

Workspace open invokes both `ProjectRpcService::workspace_initialize` and the VS Code `GeneratedSourceController`. Both previously routed through synchronous source-tree preparation. The backend RPC loop serializes `BackendService::handle`, and `GeneratedSourceTreeService.publish` waited for `ProjectFacade::decompile_batch` before writing `recode/functions`. The first measured source-tree request took about 43 seconds before returning; earlier synchronous integration coverage took about 271 seconds for the full function inventory. In addition, `collect_generated_global_symbols()` called `generated_function_artifact()` for every uncached function, so even a nominally deferred tree could synchronously decompile the whole project.

`ProjectRpcContext` now provides a background source-tree callback used by `workspace/initialize`. `BackendService` returns the file inventory immediately, creates `recode/functions`, and starts a background worker which schedules at most two low-priority `decompile(FunctionKey)` tasks at a time. Native work runs outside the serialized RPC handler; the worker briefly acquires the backend state lock to build/cache/write each completed function source/header and refresh global declarations. `source/tree/status` exposes progress/failures. The VS Code controller consumes the initial tree response, polls only the status endpoint, and marks function files materialized as filesystem notifications arrive. The generated inventory lists pending function paths but marks them unmaterialized so code lenses do not run before the corresponding file exists.

The source-tree background path now collects global symbols only from cached function artifacts, and source-map global lookup never triggers unrelated function decompilation. Source artifact cache keys are stable per function identity; explicit source mutation invalidation removes the affected artifacts. The repository persists a source-versioned function manifest and validates every source/header path, allowing a completed tree to be reused on later opens. If one artifact cache entry is absent at final reconciliation, a single bounded repair is allowed; after that, the source tree reports a partial status instead of repeatedly decompiling or blocking open.

The portable RPC contract adds generation status/errors and a per-file `materialized` flag. The extension passes the background tree returned by `workspace/initialize` directly into `GeneratedSourceController`, polls progress asynchronously, reports per-function failures, and avoids a duplicate initial `source/tree` request. The test covers prompt first response, a concurrent `workspace/load`, immediate directory creation, eventual physical files, materialized flags, progress completion, and manifest-backed refresh.

## Problems and Resolutions

1. The first responsive-source attempt still took about 43 seconds and failed the new sub-two-second assertion. The cause was not the decompile batch itself: `prepare_global_source` called `collect_generated_global_symbols`, which recursively requested uncached function artifacts for every function. Background and source-map paths now use cache-only global collection; synchronous maintenance paths retain full collection after artifacts are prepared.
2. A later integration run reached final source-tree reconciliation but reported one function artifact missing (`function-5368713216`). The actual bug was a misplaced branch guard: an already-cached and materialized function fell through to the missing-artifact error because the fallback did not also test `!artifact_available`. Corrected that predicate, retained separate cache/file state, and kept a single bounded repair for a genuine cache miss; the native test then passed.
3. Early C++ builds exposed incorrect JSON API names (`dump` versus `stringify`, `is_bool` versus `is_boolean`), a string-versus-strong-ID assumption for `ProjectDescriptor::id`, and a test call to `JsonValue::dump`. These were corrected; final RPC CMake/MSVC compilation passed.
4. The first frontend typecheck used a stale workspace contract build and reported missing `SourceTreeGenerationStatus`/`source/tree/status`, then reported the new read method missing from the exhaustive write-notification map. Rebuilt `@recode/contracts`, added the explicit read classification, and reran extension typecheck successfully.
5. `tidy.bat runtime --check` succeeds but skips the MSVC module consumers; only two ordinary translation units are analyzed by the configured wrapper. CMake/MSVC builds and focused integration tests provide validation for the changed module sources.

## Validation

Focused validation, run synchronously with bounded timeouts:

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`: invoked 7 times during iteration, including compile failures and regressions for eager global collection/cache/materialization. In the final combined CTest run it passed in 85.344 s; the source-tree request itself and the concurrent RPC each satisfy the two-second assertion. It verifies immediate `recode/functions`, status polling, all physical/materialized function files, and manifest-backed refresh.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization`: invoked twice; the final combined CTest run passed in 68 ms and verifies workspace-open and close behavior.
- Final combined command `build.bat rpc --test "--gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes:BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization"` passed both tests; RPC CTest total was 90.71 s (90.97 s total including two small SDK tests).
- `pnpm --filter @recode/contracts build`: passed after adding progress/status/file-state DTOs.
- `pnpm --filter recode-vscode typecheck`: passed after rebuilding the contract and explicitly classifying `source/tree/status` as read-only; two earlier attempts failed during contract integration and were corrected.
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts`: final run passed all 29 response-validation tests.
- `pnpm exec prettier contracts/src/index.ts extension/src/generatedSource.ts extension/src/extension.ts extension/src/backendClient.ts extension/src/writeOperationNotifications.ts --check`: passed.
- `format.bat runtime` was rerun after late C++ changes and passed.
- `tidy.bat runtime --check`: final run passed, analyzing 2 ordinary translation units and skipping 200 MSVC `.ifc` module consumers.
- `git diff --check` in backend and frontend worktrees: passed with only normal LF-to-CRLF conversion notices.
- No full `build.bat all --test` run was performed; the source-tree and workspace lifecycle integration paths are the focused regressions for this task.

## Performance and Process Reflection

Wall-clock duration was 2 hours 30 minutes 54 seconds, from 2026-10-06 09:08:03 UTC to 11:38:57 UTC. Approximate allocation: 28 minutes tracing the VS Code/backend lifecycle and hidden eager calls; 62 minutes restructuring async generation, caching, manifest, and client status; 50 minutes C++ builds and integration-test waits/retries; 11 minutes formatting, static analysis, documentation, and report updates. These phase estimates overlap slightly and are based on tool/test timestamps.

The prior synchronous generated-source test had taken about 271 seconds. The final combined RPC run took 90.71 seconds end-to-end while performing background function materialization; the initial tree response and an intervening workspace RPC both remained below two seconds. Seven source-tree-filtered build/test invocations and two workspace-lifecycle-filtered invocations were used while iterating through compile errors, the eager global scan, and cache/materialization predicates. The source-tree regression test itself now waits for the asynchronous inventory, while the application-open RPC completes promptly. Frontend contract/client checks, formatting, tidy, and diff checks were repeated after late edits. No agents, worktrees, or rebase/cherry-pick conflicts were involved. The full CTest suite was intentionally skipped after the focused RPC integration regressions passed.

## Final Outcome

Project/workspace initialization now returns a generated-source inventory promptly instead of waiting for every function decompilation. The `recode/functions` directory exists immediately; function C/header files appear incrementally while two low-priority native decompilations run in the background. The VS Code extension remains responsive, tracks materialization state, and receives progress/errors without issuing repeated tree-build requests. Stable per-function caching and a source-version manifest prevent unnecessary repeat decompilation; the global-symbol collector no longer recursively decompiles uncached functions on project open. The generated-source and workspace lifecycle integration tests, contract/client tests, formatting, runtime tidy, and diff checks passed.

Residual limitation: direct RPC callers that explicitly omit `backgroundGeneration: true` retain the synchronous maintenance mode for compatibility. Workspace open and the VS Code generated-source controller both select the non-blocking mode. Actual native decompilation failures are reported per function and can leave a partial `recode/functions` inventory; they no longer freeze project open or suppress all successful function files.
