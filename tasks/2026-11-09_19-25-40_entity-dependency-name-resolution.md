# Entity Dependency Name Resolution

## Task Statement

Update the frontend Entity Dependencies component and its RPC contract so callers can identify namespaces by their current names (for example, `eng` or `eng::physics`) and can also identify functions, types, and globals by their current names. Resolve names to stable entity IDs on the backend through RPC rather than adding frontend-only lookup requests. Analyze the existing model and choose a sound resolution contract, including behavior for ambiguous names.

## Execution Timeline

- 2026-11-09 19:25:40 UTC — Started repository and RPC contract investigation; created this execution report.
- 2026-11-09 19:30 UTC — Confirmed direct input currently triggers a separate `search/global` call and then the existing function/source dependency RPCs. Namespace lookup accepts only stable IDs. Found indexed exact-name queries for functions, symbols, types, and current namespace paths.
- 2026-11-09 19:30 UTC — Chose an explicit `entityName` request selector alongside stable `entityId`. The existing dependency RPCs will resolve exact current names server-side, return the canonical dependency identity, and report not-found/ambiguous names clearly. The UI will send names directly and retain an explicit stable-ID option; it will not perform a preliminary search RPC.
- 2026-11-09 19:50 UTC — Implemented backend resolution for namespaces, functions, globals, and data types; added exact-name index access and canonical IDs to both dependency RPC responses. Simplified source dependency lookup to resolve a name once against one pinned project snapshot.
- 2026-11-09 19:55 UTC — Updated the Entity Dependencies panel and request types to send current names directly, added current-name/stable-ID selection, and added focused frontend and backend regression coverage. Added the stable namespace ID to the symbol projection and bumped SQLite projection schema to 18 so an older disposable SQL layout is rebuilt rather than failing on open.
- 2026-11-09 19:59 UTC — Static review found the symbol batch bind slice still used 13 values per row after the new `namespace_id` column made it 14; corrected the stride before validation.
- 2026-11-09 20:03–20:08 UTC — Frontend contracts build, the focused component test, TypeScript checking, targeted ESLint, Prettier, and whitespace checks passed. No frontend E2E was run.
- 2026-11-09 20:09 UTC — The first direct CMake build lacked the Visual Studio developer environment (`cl.exe` could not find `<cstdint>`). Inspected the repository wrapper and switched to `build.bat`, which initializes MSVC and supports the requested exact GoogleTest filter.
- 2026-11-09 20:15 UTC — The first filtered RPC build exposed a compile error: a data-type descriptor already provided a string `id`, so calling `.value()` on it was invalid. Changed the resolver to use the string directly.
- 2026-11-09 20:16–20:22 UTC — Rebuilt the RPC and integration-test targets. CMake printed non-fatal module-BMI path disagreement diagnostics for two existing analyzer modules, but Ninja continued and linked the RPC test executable. The wrapper then selected six CTest executables despite the GoogleTest case filter; interrupted that broad CTest phase immediately and switched to a direct executable invocation.
- 2026-11-09 20:23 UTC — Ran only `BackendServiceIntegrationTest.EntityDependencyRpcResolvesCurrentNamesToStableIds` directly; it passed (2.191 s test time, 7.316 s process time).
- 2026-11-09 20:24–20:27 UTC — `pnpm run dev:extension:real:migration` completed the production frontend/backend build and started the VS Code Extension Development Host in migration mode. No frontend E2E was run.
- 2026-11-09 20:27–20:30 UTC — Rechecked both repository diffs, test-process cleanup, and this report. One source line-number lookup used the backend checkout for a frontend-relative path; reran it from the frontend checkout successfully. Both `git diff --check` commands passed.

## Implementation Details

Exact name resolution uses the pinned project query and SQLite current-name indexes. Namespace-qualified names resolve through stable namespace identities so a reused path cannot redirect to a former owner. Function names use `function_current_by_name_namespace`; type names use the existing namespace-ID and unqualified-name indexes; namespace paths use the unique current-path index. Global names use the new `symbols_by_current_name(name,namespace_id,entity_id)` index. Other dependency categories continue to use stable IDs. The SQLite projection schema is now 18. Older disposable SQL layouts are rebuilt from event history without a SQL migration; development projects whose histories do not satisfy the active storage contract may need recreation.

## Problems and Resolutions

The symbols projection stored a namespace path but not its stable namespace ID, so symbol names could not be matched against the current path after a namespace rename. Adding the ID required updating every symbol projection writer, its bind width, and the active SQLite schema version. Static review caught one stale 13-column bind stride after the schema gained its 14th parameter; it was corrected before validation. The first RPC build caught an invalid `.value()` call on an already-string type ID; it was fixed to use the string directly. The CMake wrapper's `rpc --test` mode starts all registered RPC-mode CTest executables even when a GoogleTest case filter is supplied, so its broad CTest phase was interrupted and the exact binary/test was run directly. A clang-format dry run on whole changed C++ modules reported many existing formatting deviations and emitted excessive output; a subsequent range-format attempt reflowed unrelated code, so those incidental changes were reverted and only intended hunks retained. That formatter attempt's elapsed time was not captured. Old development SQL layouts are discarded and rebuilt under schema 18, with no SQL migration path.

## Validation

Frontend validation passed:

- `pnpm --filter @recode/contracts build` — passed (2.82 s).
- `pnpm --filter @recode/webview exec vitest run tests/dependentFunctionsViewer.test.tsx --pool=forks --maxWorkers=1 --minWorkers=1` — passed, 9 tests (23.79 s wall-clock).
- `pnpm --filter @recode/webview typecheck` — passed (8.73 s).
- `pnpm exec eslint contracts/src/index.ts webview/src/components/DependentFunctionsViewer.tsx webview/tests/dependentFunctionsViewer.test.tsx` — passed with two React Hook dependency warnings in unchanged effects.
- `pnpm exec prettier --write webview/src/components/DependentFunctionsViewer.tsx` — completed.
- `pnpm exec prettier --check contracts/src/index.ts webview/src/components/DependentFunctionsViewer.tsx webview/tests/dependentFunctionsViewer.test.tsx webview/src/components/README.md` — passed.
- `git diff --check` — passed in both the backend and frontend repositories.
- Frontend E2E was not run, as requested.

Backend validation:

- First `cmake --build build --target recode_runtime_rpc_tests --parallel 2` attempt — failed in 0.326 s because the stale build tree had no test target (`BUILD_TESTING=OFF`).
- `cmake -S . -B build -DBUILD_TESTING=ON` — passed (6.06 s).
- Second direct `cmake --build build --target recode_runtime_rpc_tests --parallel 2` attempt — failed in about 0.5 s before source compilation because `cl.exe` ran outside the Visual Studio developer environment and could not find `<cstdint>`.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.EntityDependencyRpcResolvesCurrentNamesToStableIds` — invoked twice. The first cold build stopped on the resolver `.value()` compile error; after fixing it, the RPC library and test executable built. The wrapper's CTest selection still started six executables (the RPC executable and shards plus patch SDK executables). I interrupted that phase; one unrelated `recode_patch_sdk_tests` executable reported pass before cancellation. No test processes remained afterward.
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.EntityDependencyRpcResolvesCurrentNamesToStableIds` — passed exactly one test from one suite; test duration 2.191 s, total process duration 7.316 s.
- `pnpm run dev:extension:real:migration` — passed; prepared the extension development package, built the real backend, and started the VS Code Extension Development Host in migration mode.
- No full backend suite or frontend E2E was run. The backend name-resolution latency was not benchmarked against the 200,000-function planning baseline; the implementation uses exact indexed lookups and requests at most two candidates for ambiguity detection, but baseline latency remains unmeasured.

## Performance and Process Reflection

Total wall-clock duration was approximately 65 minutes, from 2026-11-09 19:25:40 UTC to about 20:31 UTC. Roughly 9 minutes were spent waiting on RPC builds and the integrated migration-profile build; the remaining time covered model/RPC investigation, implementation, review, focused frontend checks, and reporting. The main measured frontend checks took 2.82 s (contracts build), 23.79 s (9 focused Vitest cases), and 8.73 s (webview typecheck); the focused backend test took 7.316 s overall. Targeted ESLint ran once with two warnings in unchanged React effects; targeted Prettier and whitespace checks passed. Backend CMake configuration took 6.06 s, while the two failed direct build commands each exited in under one second. The first cold RPC wrapper build ran about 2 minutes 25 seconds before reaching the compile error; the corrected RPC build ran about 5 minutes before its wrapper entered CTest. The migration-profile command ran about 75 seconds. These build durations include waiting; exact editing-versus-investigation time was not separately instrumented. The clang-format attempt duration was not recorded. The final line-number lookup from the wrong checkout failed in about 0.3 s; rerunning from the frontend checkout succeeded and both whitespace checks passed. No agents or extra worktrees were used, and there were no repository conflicts. The avoidable delays were the first direct build outside the developer environment, the cold test-target compile, and the RPC wrapper's broad CTest selection. For a similar check, initialize MSVC first, build the RPC test executable without `--test`, and invoke it directly with the exact GoogleTest filter. A full test suite was intentionally skipped per the user's focused-test instruction; frontend E2E was explicitly excluded.

## Final Outcome

Implemented the entity dependency name selector across frontend and backend. The RPCs accept exactly one of `entityId` or `entityName`; current namespace paths resolve to stable namespace IDs, and exact current function, global, and type names resolve to canonical stable dependency identities. Unqualified cross-namespace names must be unique; ambiguity requires a qualified name or stable ID. The frontend sends the name to the existing dependency RPCs without a preliminary Global Search call, and switches subsequent pagination to the returned stable ID. The SQLite projection schema is now 18 and older disposable projection layouts are discarded and rebuilt from event history; no old development-project compatibility layer was added.

Focused frontend and backend validation passed, and the migration profile opened successfully. No representative large-binary latency measurement was performed; indexed candidate resolution is implemented, but the 200,000-function latency budget still needs measured evidence. The wrapper briefly started its broader CTest selection after the focused executable had built; that phase was stopped, then the one requested RPC test was run directly and passed.
