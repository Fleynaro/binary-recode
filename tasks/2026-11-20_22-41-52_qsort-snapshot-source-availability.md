# Qsort Snapshot Source Availability

## Task Statement

In a separate backend/frontend worktree, investigate and fix the failure when creating a snapshot for `qsort` in the `dev:extension:migration` profile: “Could not create function snapshots: The selected function does not have a generated C++ source and header.” Determine whether the error comes from the extension or backend, and inspect Grafana/Tempo for the user operation if telemetry is available. Validate the corrected workflow in the requested profile.

The user attached a screenshot showing the qsort listing (`FUN_140002200`), its generated `FUN_140002200.cpp` and `.h`, a `build/tests/snapshots` folder with generated test artifacts, and a context-menu “ReCode: Create Snapshot” action. A VS Code notification reports the source/header availability error.

## Execution Timeline

- 2026-11-20 22:41:52 UTC — Started task, created the goal, and recorded the requested isolated-worktree constraint.
- 2026-11-20 22:42 UTC — Created backend/frontend worktree pair `snapshot-qsort-source-error` with `scripts/create_agent_worktree.bat`; confirmed both worktrees derive from their current `main` commits. Creating the report before source investigation.
- 2026-11-20 22:42–22:44 UTC — Traced the error from the UI command through snapshot source-path resolution and compared the function metadata/file lookup RPCs. Queried the configured Tempo datasource for `trace_test_snapshot.create`; no matching trace was returned.
- 2026-11-20 22:44 UTC — Implemented selected-function metadata and exact missing-file resolution in the frontend, with a bounded per-function cache. Added a regression case for a canonical header omitted from the initial source tree.
- 2026-11-20 22:44–22:46 UTC — Focused TypeScript tests, extension typecheck, formatting, and lint completed. The root typecheck exposed unrelated existing webview errors; the first profile launch hit a locked executable in the main checkout.
- 2026-11-20 22:46–22:52 UTC (estimated) — Built the RPC backend in the isolated backend worktree. This was the first full native build in the worktree and took about six minutes.
- 2026-11-20 22:52–22:54 UTC (estimated) — Re-ran the focused snapshot tests and launched `pnpm run dev:extension:migration` from the paired frontend worktree. Frontend/backend build and Extension Development Host launch succeeded.

## Implementation Details

The message is raised locally by the VS Code extension. In [`functionSnapshotCommands.ts`](../../re-vscode/extension/src/functionSnapshotCommands.ts), `pickSnapshotSchema()` and `createOne()` call `snapshotPathsFor()` before sending the snapshot RPC. If the selected function has no implementation/header pair in the extension's in-memory source tree, the extension throws the exact reported message; no snapshot operation ID is started and `traceTestSnapshot/create` is not sent. Tempo query `{ name = "trace_test_snapshot.create" }` against the configured ReCode Tempo datasource returned no traces for the checked time window, consistent with that early frontend exit. The root cause was therefore in the extension's view of generated source availability, not a backend rejection.

The migration project contains 4,835 data types, 414 functions, and 1,309 generated source file records. The backend intentionally defers a complete initial source-tree inventory above its 4,096-type synchronous limit. Qsort's canonical `.cpp` and `.h` remain indexed and available by exact path/file ID, and `function/get` returns those canonical `sourceFiles`; however, the opened `.cpp` was lazily remembered by the extension without also loading the matching header. The snapshot code then incorrectly treated the incomplete tree as proof that no pair existed.

The frontend now resolves the selected function's metadata and fetches only missing canonical implementation/header layouts through `source/file/get`, composing a temporary tree for snapshot-path validation. It does not enumerate the project's source inventory. Successful results use a bounded cache of at most 64 function entries keyed by project root, source version, and function ID. The regression test in [`functionSnapshotCommands.test.ts`](../../re-vscode/extension/tests/functionSnapshotCommands.test.ts) removes the header from the initial tree and asserts that the exact missing header is requested and snapshot RPC proceeds. No backend code was changed because the backend already exposes the needed metadata and exact-file lookup.

## Problems and Resolutions

 - The source-tree listing is intentionally incomplete for this migration project's size. Treating missing members in that listing as missing generated files caused the false error. Resolved by querying only the selected function and its missing canonical files.
 - The first `pnpm run dev:extension:migration` attempt from the new worktree tried to rebuild the main checkout backend because the isolated backend had no build directory. The main backend executable was held by the already-running migration profile. Left that process and project untouched, built the `rpc` target in the isolated backend, and retried successfully.
 - A root `pnpm run typecheck` failed on pre-existing webview errors: TS2367 in `webview/src/components/CodeDataListing.tsx` and TS2741 for missing `ListingFunctionMetadata.isImport` in `webview/tests/codeDataListing.test.tsx`. The extension-only typecheck passed. These unrelated files were not changed.
 - The first focused test command in the fresh frontend worktree spent about 27 seconds installing/resolving cached workspace packages. Subsequent run took about 1.5 seconds.

## Validation

- `pnpm exec tsx --test tests/functionSnapshotCommands.test.ts` from `re-vscode/extension`: passed twice; latest run 13/13, 0 failures, 0.83 seconds test duration (1.52 seconds command wall time). Includes `snapshot creation resolves a deferred canonical header by exact backend file lookup`.
- `pnpm --filter recode-vscode typecheck` from the frontend root: passed (about 2.5 seconds).
- `pnpm exec prettier --check extension/src/functionSnapshotCommands.ts extension/tests/functionSnapshotCommands.test.ts`: passed.
- `pnpm exec eslint extension/src/functionSnapshotCommands.ts extension/tests/functionSnapshotCommands.test.ts`: passed (about 3.9 seconds).
- Combined extension typecheck, Prettier check, and ESLint rerun: passed (about 6.9 seconds).
- Root `pnpm run typecheck`: failed in unrelated webview sources/tests as described above; not a failure in the changed extension files.
- `cmd /c build.bat rpc` in the isolated backend worktree: passed; RelWithDebInfo RPC backend built successfully in about six minutes. The profile's incremental backend rebuild also passed.
- `pnpm run dev:extension:migration` from the paired frontend worktree: passed; built contracts, webview, extension, packaged Python runner, launched the isolated backend and a new Extension Development Host with a fresh empty migration destination and staged TTD trace.
- Tempo: queried datasource `tempo` for `{ name = "trace_test_snapshot.create" }` over the available incident window; no matching trace. Source inspection confirms the failed path exits before the request/operation is created.
- `git diff --check` passed in the frontend worktree; backend changes consist only of this execution report.
- The user-facing action was not manually clicked in the launched VS Code host because this project explicitly disables computer-use/UI automation. The targeted regression test exercises the same missing-header condition and verifies the snapshot RPC path; the profile launch validates the real packaged extension/backend startup.

## Performance and Process Reflection

Total wall-clock time through profile launch was about 12 minutes from the recorded start (22:41:52 to approximately 22:54 UTC). Investigation/source inspection and Tempo lookup took about two minutes; frontend implementation and regression coverage about two minutes; the isolated native build about six minutes; profile build/setup/launch about one minute. Focused snapshot tests ran twice (first command about 27 seconds including fresh-worktree package setup, second about 1.5 seconds); extension typecheck ran twice (one failed root-level check is counted separately); Prettier/ESLint were each run and then included in one combined focused rerun. The first profile attempt failed in about 7.5 seconds because the main checkout's backend executable was locked; no retries or cleanup of the active process were attempted. The native build was not repeated after success. One full root typecheck was tried and failed on unrelated webview diagnostics; further full typechecks were intentionally skipped in favor of the passing extension-only check and required profile build. No parallel agents or worktree conflicts occurred. A future run can be faster by building the native `rpc` target in the isolated backend before the first profile launch, then running the focused frontend checks while it builds.

## Final Outcome

Fixed the false “no generated C++ source and header” failure by resolving the selected function's missing canonical source files on demand. The issue is confirmed to originate in the extension before the backend snapshot RPC; Tempo had no matching create trace. Focused tests, extension typecheck/lint/format checks, isolated backend build, and the requested migration profile launch passed. The extension regression test verifies the source lookup and snapshot RPC dispatch. Direct UI clicking and snapshot creation against the user's already-open migration project were not performed because UI automation is disabled for this project; no backend fix was necessary. The root workspace typecheck remains red due the unrelated webview diagnostics noted above.
