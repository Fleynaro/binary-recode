# Investigate Missing Global Dependency Source Files

## Task Statement

Investigate and fix the issue where the Entity Dependencies view shows an empty red warning banner for global variables and omits source files that use a global variable even though the generated source file exists at `recode/globals/default.h`. Determine whether the global variable's source-file association is missing from the dependency index, trace the relevant indexing and query paths, and use available OpenTelemetry/Tempo telemetry to understand the behavior. The user ran `dev:extension:real:migration`. Work in a separate project worktree.

The user attached a screenshot of the ReCode Global Search and Entity Dependencies views. It shows the selected global symbol `global.ram.0x140017AB4` (`engine_state`), a blank red banner, `unknown coverage`, `16 loaded`, index revision `11,828`, a populated function list, an empty “Source files using this entity” section, and an editor tab for `recode/globals/default.h`.

## Execution Timeline

- 2026-11-09 12:48:44 UTC — Began task and inspected worktree setup. Checked free space (36.05 GB), created the backend/frontend worktree pair with `scripts/create_agent_worktree.bat global-dependency-files`, and created this report before substantive investigation.
- ~2026-11-09 13:05 UTC — Traced address-backed global IDs through Global Search, the function and source-file reverse indexes, global-header materialization, and manifest currentness. Tempo queries found committed generated-layout source snapshots; no live RPC instance was available to reproduce the user request.
- ~2026-11-09 13:12 UTC — Added memory-region edges for generated global declarations, bumped the global-header manifest version, fixed alias-query SQL ordering, added an empty-error fallback, and added materializer, runtime-index, RPC, and webview regression coverage.
- 2026-11-09 13:15 UTC — Focused webview test passed (7/7). First-run pnpm setup linked all 1,513 packages from the local store in 23.3 s; Vitest took 3.04 s.
- 2026-11-09 13:16 UTC — Focused materializer build/test passed in 52.4 s, including clean CMake/vcpkg setup and 237 build steps.
- ~2026-11-09 13:20 UTC — Runtime-index test first failed with SQLite `no such column: d.source_kind` (89.2 s including build). Fixed the derived-table ordering and reran successfully in 15.2 s.
- ~2026-11-09 13:30–13:50 UTC — Built RPC integration targets. CTest's per-shard environment replaced the requested `GTEST_FILTER` and launched all four RPC shards; stopped those broad runs and used the test binary directly. The first direct run confirmed the header was returned but exposed an overly strict test assertion about project-wide incomplete-file count; removed that assertion. A production-only CMake reconfiguration left a stale test binary once; re-enabled tests and rebuilt before the final direct run.
- ~2026-11-09 13:53 UTC — Exact RPC integration test passed and confirmed `source/dependents` returns `globals/default.h` for `engine_state`.
- 2026-11-09 13:54–13:58 UTC — `pnpm run dev:extension:real:migration` built the frontend and backend, packaged the extension, and launched the VS Code Extension Development Host in migration mode.
- 2026-11-09 14:02 UTC — Focused Prettier, ESLint, and final whitespace checks completed.
- ~2026-11-09 14:03 UTC — Found and updated an existing GZF migration integration expectation from global-header manifest version 10 to 11. Its attempted rebuild stopped immediately because the running migration-profile backend had locked `abseil_dll.dll`; the exact migration test was not rerun.
- ~2026-11-09 14:10 UTC — Completed the final worktree and report checks.

## Implementation Details

The source materializer records a `memory_region` edge for each address-backed global declaration, alongside its canonical project-symbol and data-type edges ([materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm)). The source-file query already expands the address-backed global key to a memory-region alias and uses the existing indexed reverse lookup. Its alias UNION branch then failed because the final GROUP BY/ORDER BY referred to inner alias `d` outside the derived table; it now orders by the derived table's `source_kind` and `source_id` columns ([dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm)).

The generated-global manifest version is now 11. Existing headers generated under the old dependency semantics are considered stale and republished through the current refresh path ([backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm)). This changes no SQLite schema or stored-data contract.

The webview now replaces empty or whitespace-only `Error.message` values with the operation-specific fallback, preventing the icon-only red banner ([DependentFunctionsViewer.tsx](../../re-vscode/webview/src/components/DependentFunctionsViewer.tsx)). Regression coverage exercises the generated edge, SQLite alias lookup, `source/dependents` returning `globals/default.h`, an empty-message RPC rejection, and the updated migration-manifest version expectation ([materialization_service_tests.cppm](../services/source_materialization/tests/materialization_service_tests.cppm), [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm), [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm), [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), [dependentFunctionsViewer.test.tsx](../../re-vscode/webview/tests/dependentFunctionsViewer.test.tsx)).

Tempo was queried for `recode-backend` over 2026-11-09 06:00–12:58 UTC. Two `dependency_index.source_file.snapshot_commit` traces (12:42 and 12:50 UTC) reported `committed`, `identity_kind=generated_layout`, two dependency edges, zero include edges, and about 3.5 ms each. The traces had no source path attribute, so they could not establish that those commits were for `globals/default.h`. No `rpc.source.dependents` trace appeared in that query window, and `runtime/rpc/rpc-agent.bat discover` found no running ReCode RPC instance. A narrow Loki query for 12:40–12:55 UTC returned no entries. Telemetry therefore supported that source snapshots were being committed but could not identify the user's failing request; the concrete SQL error was reproduced by the focused runtime test.

## Problems and Resolutions

The source-file omission had two backend causes: generated global-header snapshots lacked the address alias, and the address-alias query failed on its invalid outer SQL alias. The runtime regression reproduced and then verified the SQL fix. The red alert text now falls back to an operation-specific message when an RPC rejects with an empty or whitespace-only `Error.message`. The integration page reported three incomplete source snapshots elsewhere in the fixture, so the regression asserts the requested header and zero pending publications without requiring the whole project index to have zero incomplete files. No live RPC instance was available to confirm the exact original request.

The RPC build script's external `--gtest_filter` was overridden by CTest's per-shard `GTEST_FILTER` property, launching the four registered RPC shards. Those broad runs were interrupted after detection; the exact test was run directly from the rebuilt GoogleTest executable instead. A `build.bat rpc` invocation without `--test` set `BUILD_TESTING=OFF`; a subsequent direct execution used the old test binary. Re-enabling tests and rebuilding resolved that setup issue.

After the required migration-profile launch, the attempted `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` failed in 0.37 s with Windows `Access is denied` while replacing `recode-backend.exe` and `abseil_dll.dll`. The launched backend held the build outputs open. The manifest assertion was changed to 11, but that existing GZF migration test was not rerun; the direct global-dependency RPC integration test had already passed against the v11 backend.

## Validation

Passed:

- `git diff --check` in both backend and frontend worktrees.
- `pnpm --filter @recode/webview exec vitest run tests/dependentFunctionsViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — 7/7 passed once (27.9 s including setup; Vitest 3.04 s).
- `build.bat source_materialization --test --gtest_filter=SourceMaterializationService.ComposesMixedDeclarationsWithNamespacesIncludesAndGenerationPinnedMaps` — focused materializer test passed once (52.4 s clean build and test).
- `build.bat runtime --test --gtest_filter=RuntimeDependencyIndex.SourceFileIndexReplacesTypedEntityAndIncludeEdgesIncrementally` — first run failed after 89.2 s with the reproduced SQLite alias error; corrected run passed after 15.2 s and 10 incremental build steps.
- From `build/runtime/rpc/tests`, `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` — direct integration test passed once (25.4 s; 1/1). It verifies the RPC response includes `globals/default.h`; the process also printed one OTel SDK error-level diagnostic while the test passed.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — not run to completion: after the migration-profile launch it failed in 0.37 s because Windows denied replacement of backend files still loaded by the running profile. The test's expected manifest version was updated to 11, but this specific GZF migration test remains unverified.
- `pnpm run dev:extension:real:migration` — frontend build, real backend build, packaging, and migration-profile VS Code launch all succeeded (about 4 minutes). The launcher created an empty migration destination because no archive path was configured.
- `pnpm exec prettier --check webview/src/components/DependentFunctionsViewer.tsx webview/tests/dependentFunctionsViewer.test.tsx` — passed (1.1 s). Focused ESLint passed with two existing exhaustive-deps warnings in the component and no errors (37.5 s).

The CTest-enabled `build.bat rpc --test --gtest_filter=...` attempts did not complete the broad shard suite: CTest's test-level filter overrode the requested filter, so the shards were interrupted and the one desired case was run directly.

## Performance and Process Reflection

The task ran from 2026-11-09 12:48:44 UTC to about 14:10 UTC (about 1 h 21 min). By estimate, about 22 minutes went to source/telemetry investigation, 8 minutes to edits and review, 29 minutes to builds, and 22 minutes to command setup, CTest filter diagnosis, failed assertions, reruns, and reporting. The fastest check was the 7-test webview file; the RPC integration test was retained because it crosses materialization, SQLite, and RPC boundaries. No full CTest suite was run.

Measured focused command durations and run counts are above. The clean materializer build took 52.4 s (237 steps); runtime index compiled in 89.2 s on its first, failing run and 15.2 s on the corrected incremental run (10 steps). RPC integration required a large clean C++ module graph; two CTest launches accidentally selected the four shards because the test-level environment overrode `GTEST_FILTER`. One production-only reconfiguration then disabled test targets and caused a stale-binary run. These harness/configuration retries were the main time loss; the final direct RPC test passed in 25.4 s. The migration profile rebuilt 351 backend steps and launched successfully in about 4 minutes. Prettier took 1.1 s and ESLint 37.5 s. No parallel agents, worktree conflicts, rebases, or duplicate edits occurred.

Available C: drive space went from 36.05 GB before worktree builds to 22.06 GB at final checks, about 14 GB used by ignored build/package outputs. The build output remains in the worktree because it backs the launched profile and supports immediate review/retesting. No source or user project files were deleted. The migration launch used its empty destination; the user's original archive was not configured.

## Final Outcome

The fix and focused regression coverage are complete. Address-backed global dependency requests now query successfully, generated global declarations publish the reverse-index alias, and older generated-header manifests are republished under version 11. Empty backend errors show a readable fallback. Materializer, SQLite runtime-index, the focused global-dependency RPC integration, webview unit, formatting, lint, and the migration-profile launch were validated. The separate GZF migration test's version-11 assertion was updated but could not be rerun while the launched backend held build DLLs open. The user's exact migration archive was not configured for the launch, so manual verification against that archived project remains follow-up. The separate worktree pair is retained for review.
