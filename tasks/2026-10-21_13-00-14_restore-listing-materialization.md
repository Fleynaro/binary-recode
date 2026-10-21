# Task Execution Report: Restore Reliable Listing Materialization

## Task Statement

Remove the Listing additions that made the experience substantially worse. Keep the previous single-snapshot Listing flow while making sure machine instructions appear reliably. Remove incremental candidate scanning, duplicate retained candidate state, and progress UI/polling. Preserve unrelated dependency-index, durable task-queue, Global Search, and dependent-function behavior.

The user also provided Listing screenshots earlier in this task thread. One screenshot showed a yellow `Loading instruction index: 8,345 of 12,156 candidates indexed.` banner above the Listing and a list that had been reported as not loading. Another showed the Dependent Functions view for global variable `engine_state` (`global.ram.0x140017AB4`) reporting `unknown coverage`, `0 loaded`, and no indexed dependent functions. Those screenshots explain the reported regressions; this task focused on restoring Listing behavior and did not change the dependent-function feature.

## Execution Timeline

- 2026-10-21 13:00:14 UTC — Started in the existing paired backend/frontend worktree and created this report before investigation or edits.
- Investigated the current and pre-change Listing flows. A correlated runtime trace showed `listing/info` spending about 519 ms in repeated candidate materialization and reading the same two approximately 7 MB chunk objects 16 times. The bounded UI scan also retained another candidate map and rebuilt the Listing index after each batch.
- Removed the candidate-scan state, repeated scan, response coverage fields, frontend polling, and progress banner. Restored direct `listing/info` and `listing/range` service calls.
- Changed compatibility snapshot construction to visit each active chunk scope once via a callback, retaining no second project-wide candidate vector. Added a focused runtime regression test with 600 instructions in one scope, crossing the prior 512-row page boundary.
- The first RPC build attempt stopped at an MSVC IFC output error in an unrelated patch SDK module. A subsequent build progressed. Its first integration test run failed because the new test itself called `listing/candidatePage` before checking the Listing; under fixture cache pressure that service request failed. Removed that unrelated prerequisite and reran the focused test successfully.
- Ran frontend typechecking and the focused `CodeDataListing` suite, then ran the required `pnpm run dev:extension:real:ready` workflow. It built the frontend and backend and started the VS Code Extension Development Host successfully.
- Final status and `git diff --check` inspections passed in both paired worktrees.

## Implementation Details

- [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) no longer performs a bounded candidate scan from `listing/info`, `listing/range`, or related Listing handlers. Removed the candidate progress attachment and the additional revision-triggered Listing snapshot refresh.
- [runtime/rpc/service/backend_state.cppm](../runtime/rpc/service/backend_state.cppm) no longer retains the candidate scan cursor, candidate-address map, or scan progress state.
- [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) rebuilds the existing compatibility instruction snapshot using one complete candidate traversal and retains the existing publication-sequence selection behavior.
- [runtime/storage/sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm) adds `for_each_candidate`, which loads and releases one active scope group at a time. This prevents the former 512-row paging loop from reloading the same dense group for every page. Sequential cache admission has a cancellation-aware two-second retry bound for transient decompiler contention; interactive page reads keep their shorter bound.
- [webview/src/components/CodeDataListing.tsx](../../re-vscode/webview/src/components/CodeDataListing.tsx), [webview/src/state/store.ts](../../re-vscode/webview/src/state/store.ts), [webview/src/lib/rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts), and [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) remove the partial-index banner, timer-driven refresh path, and progress-only DTO fields. Existing range-cache version handling remains.
- [runtime/rpc/tests/integration/backend_service_query_tests.cppm](../runtime/rpc/tests/integration/backend_service_query_tests.cppm) checks that dense instruction rows appear and `listing/info` does not launch the candidate materialization span. [runtime/tests/event_projection_runtime_tests.cppm](../runtime/tests/event_projection_runtime_tests.cppm) verifies 600 instructions are read with one chunk deserialization.
- Updated [runtime/rpc/API.md](../runtime/rpc/API.md), [runtime/storage/README.md](../runtime/storage/README.md), [runtime/tests/README.md](../runtime/tests/README.md), and [webview/src/components/README.md](../../re-vscode/webview/src/components/README.md) to match the restored flow.

## Problems and Resolutions

- The first RPC build attempt failed with MSVC `C3474` while opening `sdk/patch/CMakeFiles/recode_patch_test_runtime.dir/recode.patch.snapshot_schema_adapter.ifc`. The target directory existed, and the failure did not recur on the next build; the cause was not established. The build regenerated a large MSVC module graph.
- The first RPC integration run failed after the test directly called `listing/candidatePage`; that request hit `The shared runtime cache budget cannot admit this listing scope` and produced a large burst of telemetry SDK warning output. This did not exercise the restored canonical Listing path. Removed the candidate-page prerequisite; the focused integration test then passed.
- CMake reported analyzer module IFC location disagreements during dependency regeneration. It continued, compiled the affected modules, linked the test executable, and the focused RPC test passed on the corrected run.
- A process probe returned a nonzero result because no `cl.exe` process matched while other worktrees had active CMake/Ninja work. A process inventory clarified that those commands were in separate worktrees. No shared-worktree file conflict was found.
- One inspection attempted to read the task report under the frontend checkout and returned file-not-found; reports are stored only in the backend worktree as required. The correct report path was used thereafter.

## Validation

- Passed: `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ListingCompatibilityScanLoadsEachScopeOnlyOnce` — focused runtime regression. The command took about 124 seconds while rebuilding the runtime graph; the selected GoogleTest case took 0.65 seconds and CTest completed in 1.74 seconds.
- First RPC attempt: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingMaterializesDenseInstructionsFromChunkCandidates` — build stopped at the MSVC IFC output error above before the test ran.
- First RPC test run after the build resumed: the target built, but the selected test failed in 20.41 seconds due to its unnecessary `listing/candidatePage` prerequisite. The overall focused CTest selection ran three registered test executables and returned failure.
- Passed after correcting the test: same `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ListingMaterializesDenseInstructionsFromChunkCandidates` command — all three selected CTest executables passed; the RPC test executable completed in 45.87 seconds and CTest reported 46.07 seconds total. Dependency regeneration emitted the analyzer-module location diagnostics described above but completed.
- Passed: `pnpm typecheck` — contracts build, webview TypeScript, and extension TypeScript; 20.91 seconds.
- Passed: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/codeDataListing.test.tsx` — 48 tests passed; Vitest reported 67.99 seconds.
- Passed: `pnpm run dev:extension:real:ready` — frontend and backend builds, extension packaging, ready fixture setup, and VS Code Extension Development Host launch. The command took about 171 seconds including dependency setup. It emitted a Vite chunk-size advisory and package/TLS warnings, but exited successfully.
- Passed: `git diff --check` in both backend and frontend worktrees.
- The complete project test suite was not run. Formatting and static-analysis tools were not run because repository instructions prohibit them unless explicitly requested.

## Performance and Process Reflection

- Total elapsed time was approximately 31 minutes from the recorded UTC start to final report update. Investigation, implementation, builds, test runs, tool waits, and the ready-mode launch were sequential; category times below are estimates from command output and elapsed tool waits, so they do not sum exactly.
- Estimated time: about 9 minutes investigating the old/new paths and correlated trace; about 5 minutes editing and reviewing the paired changes; about 13 minutes in builds and tests; about 4 minutes in build setup, lock waits, and tool orchestration.
- The runtime build/test command ran once and took about 124 seconds. The RPC build/test command ran three times: once stopped on the IFC output error, once failed the test due to the candidate-page prerequisite, and once passed after the test correction. The successful RPC run took roughly 60 seconds end to end after its incremental build, including the 46.07-second CTest run. The failed RPC build/test attempts were expensive because the configured MSVC module graph required broad regeneration and compilation.
- `pnpm typecheck` ran once (20.91 seconds), the focused Listing Vitest file ran once (67.99 seconds), and the required ready-mode workflow ran once (about 171 seconds). Only focused C++ tests were used; the full project suite was intentionally skipped.
- No parallel agents or worktree edits conflicted. Other build activity was visible in separate worktrees. The first RPC IFC failure and CMake module-location diagnostics cost time; the exact cause of the transient IFC failure remains unknown.
- For a similar task, first run the narrow runtime regression, avoid querying the separate candidate-page API from a canonical Listing integration test, and use the paired ready-mode command only after focused backend/frontend checks pass. This would avoid one expensive failed RPC test cycle.

## Final Outcome

The new incremental Listing scan, extra retained candidate map, scan-progress API fields, periodic frontend refresh, and loading banner have been removed. Listing metadata and pages again use the existing snapshot-backed flow. Snapshot materialization now reads each dense chunk scope once, and focused runtime/RPC tests confirm that dense machine-instruction rows are present without a scan on `listing/info`. The frontend and backend build checks pass, and a ready-mode VS Code session is running from the paired worktree.

Remaining limitations: when a scope remains unavailable beyond the bounded sequential retry window, snapshot materialization reports the storage failure; it does not show partial progress in the Listing. A later read-only audit confirmed that the restored compatibility path still accumulates the complete instruction inventory in the existing backend `instructions` vector, as the pre-task snapshot flow did; this vector is not covered by the shared cache budget. The change removes repeated chunk reads and the extra candidate map, but does not convert Listing to fully SQLite-paged responses. The focused integration and ready-mode checks passed under the available fixture, but no full-suite run was performed.
