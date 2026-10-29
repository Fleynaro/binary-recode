# Manual Bulk Decompilation and Persistent Task Lifecycle

## Task Statement

Implement a unified, durable task lifecycle for project-wide function decompilation and expose it through the VS Code status bar, command palette, and Task Queue view. Opening or migrating a project must no longer automatically enqueue broad function decompilation. Instead, the user can start the operation manually, pause it, resume it, stop it, or restart it. The same logical task must be reusable after completion; restarting it should create a new execution run and decompile the functions again without adding another permanent task row. Workers must continue to claim and execute eligible work after resume/restart. Bulk work should be bounded and limited to internal functions, with progress visible to the user.

Model a permanent logical task separately from its execution history. Reuse an existing task when the queue, task kind, and explicit task parameters match. **Task parameters are not the task's complete execution input:** project/global state, revisions, fingerprints, payloads, cursors, and other mutable inputs can differ between executions and must not affect stable task identity. Run metadata tracks execution fingerprint/revision, while the current handler payload remains separate from explicit parameters. A changed input can create another run under the same stable task ID. Keep task/run history bounded and avoid automatic full-project walks during open.

The attached screenshot showed the VS Code bottom status bar with `ReCode: Ready`; the requested behavior is to show an opening/loading state while the project is initializing and, when internal functions remain incomplete, provide a play/pause style entry point for project-wide decompilation.

Constraints: work in the main paired backend/frontend checkouts; keep SQLite/RPC work bounded; preserve existing interactive per-function queue behavior; run focused validation only. The user explicitly said not to run the full backend suite in this stage. After frontend changes and focused checks, launch `pnpm run dev:extension:real:ready` from the frontend checkout.

## Execution Timeline

- **2026-10-29 17:29:24 UTC** - Started implementation in the main checkout and created this report. Reviewed the queue, dispatcher, project-open/decompilation setup, RPC contracts, frontend status item, and Task Queue UI.
- **2026-10-29, implementation phase** - Added stable task identity and run history, persistent lifecycle transitions, a bounded parent coordinator that pages eligible internal functions, and frontend status/queue controls. Removed startup automatic decompilation admission and the `RECODE_AUTO_FUNCTION_GENERATION_LIMIT` setting.
- **2026-10-29, focused validation** - Fixed compile, schema-upgrade, SQL binding, and integration expectation failures as they surfaced. Focused runtime, project, RPC protocol, and backend service integration tests passed. Focused frontend typecheck and task queue/client tests passed.
- **2026-10-29, integrated launch** - `pnpm run dev:extension:real:ready` completed successfully in the frontend main checkout. The main backend launched successfully; a separate worktree instance was left running and untouched.
- **2026-10-29 19:11 UTC** - Rechecked the explicit distinction between stable task parameters and mutable execution input after the user clarified that global state can vary. Existing code and focused tests implement the separation. Found and corrected one stale frontend README sentence that still described the removed environment variable and startup auto-generation.
- **2026-10-29 19:12 UTC** - Tightened the task request field documentation and made the focused regression payload explicitly model changing global state while retaining identical task parameters.
- **2026-10-29 19:14 UTC** - Reran the focused queue suite after that clarification (**21/21 passed**), checked both worktrees for whitespace errors, and confirmed the removed environment variable has no active source/config references.

## Implementation Details

- [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm) stores permanent task rows separately from bounded run history. Stable identity hashes queue, handler kind, and explicit parameters (using a stable resource key for legacy callers with no parameter object); it excludes mutable input fingerprint, execution payload, project revision, priority, and tracing context. The current run captures its own input fingerprint/revision. New input can advance/restart work without changing the logical task ID.
- [`runtime/task_queue/dispatcher.cppm`](../runtime/task_queue/dispatcher.cppm) fences completion/publication by run identity and preserves worker claim behavior across lifecycle transitions.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) no longer automatically admits project-wide work on open. It exposes a stable all-internal-functions coordinator, records project revision as execution input, and emits bounded child pages from the indexed internal-function set. Function-specific tasks use the function identity as stable parameters and keep generation options/fingerprints in execution input.
- [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm) provides indexed eligibility/progress queries used to avoid broad source-tree generation just to determine whether work remains.
- [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm), [`runtime/rpc/API.md`](../runtime/rpc/API.md), and the RPC method contracts expose start, task control, run history, bounded task listing, and project decompilation progress.
- [`runtime/tests/task_queue_runtime_tests.cppm`](../runtime/tests/task_queue_runtime_tests.cppm) covers stable identity, changed mutable input under a stable task, restarts, fencing, migrations, and lifecycle behavior. [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) covers the start/status RPC behavior.
- Frontend changes in [`../../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) show project-opening state and expose start/pause/resume/stop/restart actions from the status bar and command palette. [`../../re-vscode/webview/src/components/TaskQueueViewer.tsx`](../../re-vscode/webview/src/components/TaskQueueViewer.tsx) shows persistent tasks with run history and lifecycle controls; the RPC client/contracts were updated alongside it.
- [`../../re-vscode/README.md`](../../re-vscode/README.md) now describes manual project-wide decompilation and does not claim that a removed environment variable gates startup generation.

The manual parent task uses stable explicit parameters such as `{"scope":"all_internal_functions"}`. Its execution payload contains mutable progress/cursor state, while its run fingerprint/revision tracks the project snapshot. Therefore different global/project inputs are represented by new runs beneath the same logical task when appropriate; they are not folded into task parameters. Child function tasks likewise identify the target function in parameters, while project revision, input fingerprint, and publication options remain execution inputs. The focused regression test changes a `globalState` payload and project fingerprint while holding `functionIdentity` constant, then verifies the stable task ID is reused and a new run is created.

## Problems and Resolutions

- **Obsolete decompilation-index test call signatures:** the stable queue/run change added run fencing to publication checks. Updated affected focused test callers to provide the active run ID.
- **Existing task database missing the new retry column:** schema migration assumed a current column before upgrading old sidecars. Migration now adds required columns before creating indexes that reference them; a focused schema compatibility test covers the old layout.
- **Task completion SQL bind-count mismatch:** an update had seven placeholders but only six bound values. Corrected the parameter set and reran the focused runtime queue suite.
- **C++ module compile error:** `DurableTaskOptions` was referenced without its `project_session_detail` namespace in one RPC/project path. Qualified the type and rebuilt the RPC target.
- **Coordinator integration assertion:** a bounded parent coordinator may legitimately be in `retry_wait` between pages. Updated the test to accept that lifecycle state while retaining the progress and task assertions.
- **Broad build cost:** the first RPC build had to compile a large module graph and then a retry rebuilt additional targets. This was required to validate the changed RPC/service boundary; subsequent iteration used focused test filters.
- **Stale frontend documentation:** a README still described `RECODE_AUTO_FUNCTION_GENERATION_LIMIT` and automatic startup generation after those behaviors were removed. Replaced that description with the manual durable task flow.

## Validation

Focused checks completed successfully:

- `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.*` — **21/21 passed** (runtime test execution about 6.15 s; full command/build about 14.9 s).
- After the user clarified that global execution input can differ independently of task parameters, updated the focused test's execution payload to use changing `globalState` snapshots and reran `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.*` — **21/21 passed** (test execution 6.26 s; full command/build 25.97 s, including CMake reconfiguration and incremental compilation).
- `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.BackfillIndexesFunctionsWithoutAutomaticDecompilationAdmission:ProjectRuntimeTest.DeferredBackfillRequiresExplicitBulkDecompilationStart` — **passed** (CTest about 2.05 s).
- `cmd /c build.bat rpc --test --gtest_filter=RuntimeRpcServer.ClassifiesAllWriteMethods:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` — **passed** after the namespace fix; build included a broad dependency graph.
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization:BackendServiceIntegrationTest.TaskQueueRpcExposesBoundedStatusAndHistory` — after adjusting the valid coordinator state expectation, the focused project lifecycle rerun `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectLifecycleAndWorkspaceInitialization` **passed** (test execution about 3.54 s; retry command about 35 s).
- In the frontend main checkout, `pnpm typecheck` — **passed** (about 9.0 s).
- `pnpm --filter @recode/webview exec vitest run tests/taskQueueViewer.test.tsx tests/rpcClient.test.ts` — **31 tests passed** (about 3.0 s).
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts tests/writeOperationNotifications.test.ts tests/taskQueueStatusPresentation.test.ts` — **36 tests passed** (about 1.1 s).
- `pnpm run dev:extension:real:ready` from the frontend main checkout — **successful**; frontend build, backend build, packaging, and Extension Development Host launch completed. Total launch/build time was about 2m02s, dominated by rebuilding the backend graph.
- Active source/config search for `RECODE_AUTO_FUNCTION_GENERATION_LIMIT` was repeated in both repositories excluding historical `tasks/` reports and build outputs. Backend had no current source/config matches; frontend revealed the stale README line described above and now has no current-source match. Neither repository's active `.env` configures this removed variable.
- `git diff --check` passed in both main checkouts.

The full backend suite and real end-to-end tests were intentionally not run: the user explicitly constrained this stage to focused backend tests. The integrated frontend host was launched, but no GUI-based lifecycle acceptance sequence was performed after launch.

## Performance and Process Reflection

- **Elapsed wall time:** approximately 1 hour 45 minutes from the recorded start at 17:29:24 UTC to the final report update (estimate; clock timestamps were recorded during the task).
- **Investigation and editing:** approximately 30–40 minutes of code/schema/test review and edits, including the run/task model, dispatcher, project coordinator, RPC contract, and UI. These are estimates from the timeline rather than per-command instrumentation.
- **Build and test time:** focused local suite commands ranged from roughly 1 to 35 seconds after compilation. One RPC dependency build took about 2m24s; a later integrated frontend launch rebuilt the backend in about 2m02s. The broader build was repeated only after compile errors and schema fixes required executable validation.
- **Waiting/tooling:** most remaining wall time was tool/build iteration and inspecting the shared main-session state; no asynchronous command polling loop was used. A report edit attempt accidentally left the report absent, discovered during final review; it was restored under its original task-start timestamp and updated before completion.
- **Parallel work/worktree conflicts:** none were used for this task. A separate live worktree backend was deliberately left untouched while the main extension session launched.
- **Efficiency improvements for similar work:** keep task-queue unit tests as the first feedback loop, run project coordinator tests next, and only then build/test the RPC boundary and frontend. Confirm generated build configuration before an integrated launch to avoid surprise recompilation of hundreds of backend targets. Keep the “parameters vs execution input” invariant explicit in type comments, schema docs, and a same-task/new-run regression test.

## Final Outcome

Implemented the durable task/run model, reusable task identity, bounded internal-function bulk-decompilation coordinator, lifecycle controls, status-bar/command-palette entry points, Task Queue run history, opening-state presentation, and removal of automatic project-wide decompilation admission. Stable explicit parameters are separated from mutable/global execution input. Focused backend and frontend checks passed, and the integrated `dev:extension:real:ready` session launched successfully.

The complete backend suite and real E2E suite remain unverified because the user requested focused checks only at this stage. No commit was made: the broader acceptance suites were not run, and the prior request to commit was conditional on full backend success. No known implementation failure remains from the focused checks.
