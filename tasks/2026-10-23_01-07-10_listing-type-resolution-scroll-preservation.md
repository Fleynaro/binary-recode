# Execution Report: Listing Type Resolution and Scroll Preservation

## Task Statement

Resolve three remaining ReCode Listing issues. First, fix type assignment failures reported for some locations; investigate operation `op_dc86c2da-254f-4640-8ff9-1bbf4568ffba` to identify the failing address/type path. Second, show known data types for address-backed globals in the Listing, and resolve overlapping symbol cases so the type and symbol name are both rendered instead of a bare `data` label. Third, changing a Listing data type must not reset the entire Listing or lose the cursor/scroll position; update affected rows incrementally where practical, or preserve and restore the current position if a broader refresh is needed.

The user attached a screenshot showing Listing addresses around `0x140017AA0` onward. `snapshot_heap_published_object` is displayed as `SnapshotFileTime*`, but `snapshot_heap_graph_published`, `engine_state`, and `snapshot_output_only_global` appear as bare `data` rows with their names in the value column. Red arrows point to those `data` labels. The user also reports type assignment failures at some locations and that each successful type change fully reloads the Listing and loses the cursor position.

## Execution Timeline

- 2026-10-23 01:07:10 UTC — Started the task and created this report before implementation.
- Inspected the supplied operation in Grafana Tempo. Operation `op_dc86c2da-254f-4640-8ff9-1bbf4568ffba` failed in `rpc.listing.data_type_set` because background analysis advanced the project revision after the write pinned its snapshot.
- Added bounded retry for that specific stale-revision conflict, and resolved generated global symbol types from the existing address-keyed source catalog when canonical project symbols have no type fact.
- Replaced the broad post-write Listing reload with an update of the selected 512-row page. Follow-up inspection showed that a typed object can move the selected row index, so the refresh now captures the selected address, resolves its new position, and keeps the same address selected.
- Added focused backend and webview regression coverage. The first webview assertion compared fresh object references; changed it to structural comparison, then reran the test successfully.
- The first unfiltered RPC test run spent about 156.6 seconds in an unrelated PDB integration case. Stopped that run and used the repository-supported GoogleTest filter to run the changed Listing integration case.
- The first integrated real-extension launch hit Windows `EPERM` while clearing a partially staged package tree. Rebuilt the package after stopping only the task-owned temporary development host, then reran the prescribed `pnpm run dev:extension:real:ready` command successfully.
- 2026-10-23 01:30:40 UTC — Verified the final real backend RPC instance was still live and both repository diffs passed `git diff --check` and `git diff --check --cached`.
- 2026-10-23 01:31:03 UTC — Completed the final report update.

## Implementation Details

- In [`../runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), `listing/data/setType` re-pins a project snapshot before each of at most three command attempts. It retries only a `conflict` diagnostic whose message identifies a revision change before commit. The spans record the bounded attempt and retry counts; other failures remain errors. The selected type is revalidated against the fresh snapshot on every attempt.
- Listing decoration pins the existing generated-global catalog once per page and performs exact stable-ID lookups. Persisted data objects and canonical symbol type facts retain precedence; generated declaration type/name facts fill the gap when those rows have no type. This avoids scanning the catalog per row and removes the misleading generic `data` display for typed generated globals. True import/external symbols continue through the existing import-specific path.
- In [`../../re-vscode/webview/src/state/store.ts`](../../re-vscode/webview/src/state/store.ts), `listing/data/setType` refreshes Listing metadata and only the page containing the selected address. It patches refreshed rows into the existing cache, retains page coverage, scroll/virtualizer state, Listing settings, and unrelated selection state, and refreshes runtime overlays only if that page has an overlay. The selected address is resolved again after the edit so a changed row index does not move the cursor to a different address. Requests reuse the original write operation and trace IDs.
- Added the focused page/cache/cursor regression test in [`../../re-vscode/webview/tests/store.test.ts`](../../re-vscode/webview/tests/store.test.ts). Strengthened [`../runtime/rpc/tests/integration/backend_service_query_tests.cppm`](../runtime/rpc/tests/integration/backend_service_query_tests.cppm) to assert that `engine_state` is displayed with its resolved type and name after generated source-tree recovery.
- No new persistent cache or schema was introduced. Backend lookup uses the existing generated-global symbol catalog, whose data lifecycle and budget remain unchanged.

## Problems and Resolutions

- Tempo evidence identified a race rather than an invalid type: the project revision changed between snapshot pinning and command commit. A three-attempt, stale-conflict-only retry now revalidates the type against a fresh snapshot. If analysis continues changing through all attempts, the RPC returns a clear retry diagnostic.
- An initial filtered webview test failed because the new test used reference equality against a separately constructed object. The application behavior was correct; the test now uses structural equality and passes.
- The first `build.bat rpc --test` attempt encountered MSVC `C3474` output-file errors while creating IFC files under the patch test runtime target. A retry with `CMAKE_BUILD_PARALLEL_LEVEL=4` compiled the changed backend and RPC tests. CMake also printed target-location disagreement messages for two analyzer targets, but Ninja completed the required targets.
- The unfiltered RPC CTest run entered a long, unrelated `PdbUniversalResolvesFixtureFunctionAndGlobalNames` case and generated heavy telemetry output. It was stopped after approximately 156.6 seconds; the focused Listing test then passed. This was an intentionally narrowed final check, not a failure in the changed Listing assertion.
- The first required extension launch failed at package cleanup with `EPERM` on `extension/.package/node_modules/@opentelemetry/semantic-conventions/.../trace`. The stage tree had been partly removed. Re-ran package preparation successfully after stopping the task-owned temporary Extension Development Host, and then reran the complete required launch command successfully.
- An initial combined frontend command used `&&`, which the configured PowerShell shell rejected. The constituent commands were rerun separately.

## Validation

- Passed: `pnpm --filter @recode/webview exec vitest run tests/store.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — 19/19 tests, final run wall time 5.49 s (Vitest reported 2.68 s). An earlier run of the same command passed 19/19 in 2.08 s before the cursor-address refinement.
- Failed, then fixed: the same focused Vitest command first failed at the new reference-equality assertion (about 2 s; exact duration was not retained). Replacing identity comparison with structural comparison fixed the test.
- Passed: `pnpm --filter @recode/webview typecheck` — final run 15.50 s; an earlier run passed in 13.30 s.
- Passed: `pnpm build:contracts` — 4.40 s.
- Passed: `pnpm build:frontend` — final run 16.96 s, including contracts, webview production bundle, and extension TypeScript build. Vite emitted its existing large-chunk advisory; compilation succeeded.
- Passed: `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData` — changed integration test plus two runtime RPC patch tests passed, 3/3 CTest entries in 12.40 s.
- Failed, then superseded by a focused pass: `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; .\build.bat rpc --test` — the first attempt took about 30.2 s through its completion wait before MSVC `C3474` IFC output errors. With parallelism set to 4, the retry compiled the changed backend and RPC tests, but the unfiltered runtime RPC executable was stopped after approximately 156.6 s in the unrelated PDB case. Two of three CTest entries had passed at that point.
- Passed: `git diff --check` and `git diff --check --cached` in both `C:\RE\re` and `C:\RE\re-vscode` — no whitespace errors.
- Passed: `$env:CMAKE_BUILD_PARALLEL_LEVEL='4'; pnpm run dev:extension:real:ready` in the frontend checkout — final run 20.39 s, reused the already-built backend, prepared the package, and launched a ready-mode VS Code Extension Development Host. The first attempt failed after about 60 s at package cleanup; package recovery took about 31 s. `runtime\rpc\rpc-agent.bat discover` reported the final backend as live.
- No full project build or full test suite was run. Repository instructions call for focused feature validation, and the unfiltered RPC run exposed an unrelated long-running PDB case.
- Failed immediately: the initial combined PowerShell command beginning `pnpm build:contracts && ...` exited in about 0.18 s because the configured PowerShell shell rejected `&&`; the contract build and subsequent checks were rerun separately.

## Performance and Process Reflection

- Total wall-clock duration through final validation and report update: approximately 23 minutes 53 seconds (01:07:10–01:31:03 UTC).
- Estimated phase time: investigation about 4 minutes; editing and review about 7 minutes; command execution and build/test work about 8 minutes; waits, setup, and retries about 5 minutes. These estimates are based on tool timings and milestone timestamps, and command time is separated from idle orchestration time.
- Frontend validation was focused on the edited Zustand store: the 19-test store suite, its typecheck, then one production frontend build. The test suite was run twice after meaningful code changes; the first failed only because its new assertion used object identity. Typecheck was run twice. The final frontend build took 16.96 seconds.
- The RPC build/test mode was run twice unfiltered during diagnosis and once with a GoogleTest filter. IFC file creation failed during the first build attempt; the retry compiled the required targets, while the broad test run spent 156.6 seconds in an unrelated PDB test. The filtered command completed in 12.40 seconds and passed all three selected CTest entries.
- The prescribed integrated extension command was attempted twice. Its first attempt spent about 60 seconds building and then failed in Windows package-tree cleanup; manual package recovery took about 31 seconds. The final full command completed in 20.39 seconds. Only the task-owned temporary VS Code profile was stopped before that final run; there were no parallel agents, worktrees, rebases, or code conflicts.
- No expensive full-project build was run. Future workflow improvements would be to preserve the first command's complete stdout/stderr in a bounded log and use the focused GoogleTest filter immediately after the first IFC retry so an unrelated PDB case does not consume another 156 seconds.

## Final Outcome

- Fixed revision-race failures for Listing type assignment with bounded retries and a clear diagnostic when concurrent analysis prevents commit.
- Listing now resolves generated-global type/name metadata when canonical symbols lack type facts, and the targeted backend test verifies that `engine_state` is not rendered as generic `data`.
- A successful type edit refreshes the selected page in place, retains cached Listing state and viewport position, and resolves the selected address again before restoring the cursor.
- Focused frontend and backend checks passed, and the final integrated real-backend Extension Development Host is running in ready mode.
- The full unfiltered runtime RPC suite remains unverified because the run was stopped in an unrelated long PDB integration case. The first extension launch also required recovery from a transient Windows package-tree `EPERM`; the final prescribed launch succeeded.
