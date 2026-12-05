# RPC Full Source Regeneration

## Task Statement

Add an RPC operation that regenerates all materialized `.h`, `.cpp`, `.asm`, and `.inc` files for the currently open project. It must use already persisted analysis/decompilation results and must not trigger decompilation. The work must be durable, bounded, and observable through the existing task queue; full regeneration must include function-owned source files and MASM companions as well as PE-section MASM/include artifacts. Expose the operation through the RPC-agent Python client and document the wire/API behavior.

## Execution Timeline

- 2026-12-05 02:13:32 UTC — Started by inspecting existing staged and unstaged changes, task coordinator behavior, and RPC method registration.
- 02:14–02:20 UTC — Replaced the attempted `forceAll` extension to `taskQueue/startDecompileAll` with a separate source-only coordinator and `taskQueue/regenerateAllSources`. Preserved ordinary decompile-all semantics.
- 02:20–02:24 UTC — Added bounded regeneration of `types/` and `globals/` headers to the same parent task. Added regeneration watermarks and parent/child links so completed artifacts cannot be incorrectly reused and the parent remains active until shared headers and PE-section jobs settle.
- 02:24–02:27 UTC — Added the wire method to the RPC registry/dispatcher and TypeScript contract, regenerated the Python RPC schema/client, and exposed `client.tasks.regenerate_all_sources()`.
- 02:27–02:31 UTC — Fixed C++ designated-initializer ordering and registered missing project-header callbacks in the focused test harness. Re-ran project and RPC builds, TypeScript checks, and generated-contract checks. Added an assertion that the shared-header task is a completed child of the source-regeneration task.

## Implementation Details

- Added `ProjectSession::start_full_source_regeneration()` and its `ProjectFacade` forwarding method. It validates that the bounded function index is ready, then schedules a durable `source_refresh` run with a distinct `all_source_artifacts` identity and a `sourceOnly` mode. It does not enqueue `decompile_function` tasks.
- Reused the existing bounded function-owner/file coordinator to regenerate all owner `.h`/`.cpp` files from persisted analysis artifacts, then their `.asm` companions. Added a project-header child coordinator for shared generated `types/` and `globals/` headers, and forced PE-section regeneration for `.asm`/`.inc` outputs. The shared-header and section tasks are linked to the full-regeneration parent; the parent waits for their completion.
- Added a per-run generation watermark to shared-header and PE-section work so a full regeneration starts fresh file fingerprints even if project revision and file content inputs have not changed. The in-memory work remains paginated; the RPC itself only admits the durable task.
- Added RPC method `taskQueue/regenerateAllSources` in [backend_service.cppm](../runtime/rpc/backend_service.cppm), [methods.cppm](../runtime/rpc/protocol/methods.cppm), and [task_queue.cppm](../runtime/rpc/service/task_queue.cppm). The existing `taskQueue/startDecompileAll` remains a no-parameter operation for missing/stale native artifacts.
- Added the method to the shared contract in the frontend checkout (`C:\RE\re-vscode\contracts\src\index.ts`), generated Python schema/models/docs, and added the Python convenience method in [tasks.py](../runtime/rpc/python/src/recode_rpc_client/resources/tasks.py). The generic `rpc-agent.bat call <instance-id> taskQueue/regenerateAllSources {}` can also invoke it.
- Updated [API.md](../runtime/rpc/API.md), Python SDK docs, module documentation in [project/README.md](../runtime/project/README.md), [task_queue/README.md](../runtime/task_queue/README.md), and [rpc/README.md](../runtime/rpc/README.md), plus [project_tests.cppm](../runtime/project/tests/project_tests.cppm). The focused test asserts that output publishers run, shared-header work is linked and complete, and no `decompile_function` rows are created.

Relevant implementation files: [project_session.cppm](../runtime/project/project_session.cppm), [project_facade.cppm](../runtime/api/project_facade.cppm), and [rpc_contract.json](../runtime/rpc/python/schema/rpc_contract.json).

## Problems and Resolutions

- The pre-existing staged changes tried to put `forceAll` on `taskQueue/startDecompileAll`, conflating decompilation with full source regeneration. Replaced that API shape with a separate method; normal decompile-all remains limited to missing/stale native artifacts.
- The first C++ compile failed with MSVC C7560 because newly added `TaskRequest::parent_task_id` designators followed later fields. Moved them to declaration order; RPC and project targets then compiled.
- The first focused runtime test remained in `retry_wait` because its test session had no project-header layout/finalizer callbacks. Registered no-op test callbacks, matching the callback contract that production backend composition provides; the task then completed.
- A proposed “reject source-only regeneration when `pending_functions != 0`” precondition did not match the test fixture's work-summary semantics. Removed it rather than add a special-case condition. The operation itself stays source-only, and the test checks that it never schedules decompilation.
- `pytest` is absent from the default Python interpreter. Direct `unittest` with Python 3.11 failed because the package requires Python 3.12 syntax; Python 3.12 is available but the package's `httpx` dependency is not installed. The generated-contract checks and TypeScript/C++ validation ran successfully without installing dependencies.
- One command was initially run from the wrong working directory and one PowerShell invocation used unsupported `&&` syntax; reran both checks from the correct checkout using `cmd /c`.

## Validation

- `cmd /c "build.bat project --test --gtest_filter=ProjectRuntimeTest.DeferredBackfillRequiresExplicitFullSourceRegeneration"` — final run passed; focused project test passed in 4.98 s, total build/test command 22.3 s. The test verifies source publication, MASM companion and PE-section work, completed shared-header child linkage, and absence of `decompile_function` tasks.
- `cmd /c "build.bat rpc_compile"` — passed; RPC library compiled and linked. Final run took about 66.6 s across the command runner's 30-second output windows.
- `cmd /c "pnpm --filter @recode/contracts build && pnpm --filter recode-vscode typecheck && pnpm --filter @recode/webview typecheck"` in `C:\RE\re-vscode` — passed in 14.1 s.
- `cmd /c "pnpm --filter @recode/contracts typecheck && pnpm --filter @recode/contracts python:check"` — passed in 2.25 s; the Python schema is synchronized across 135 RPC methods.
- `cmd /c "python tools\\generate_contract.py --check"` in `runtime/rpc/python` — passed in 0.27 s; generated Python facade/models and API reference are current.
- `git diff --check` — passed. It reports only Git's LF-to-CRLF conversion notices for generated text files.
- Failed validation attempts, retained here for completeness: initial project compile (9.7 s) failed on C7560 and was fixed; two project test runs timed out at the 31.5 s test deadline due to missing test callbacks and were fixed; a later project test attempt failed after 1.1 s due to an invalid extra precondition, which was removed; `python -m pytest ...` failed in 0.35 s because pytest is not installed; Python 3.12 `unittest` failed in 0.33 s because `httpx` is not installed. The Python contract generator check remains green.
- No end-to-end live RPC call was made against an open project. Backend dispatch compilation, the durable project coordinator test, and shared RPC contract checks cover the new path, but an actual RPC-agent invocation remains a useful follow-up.

## Performance and Process Reflection

- Wall-clock task duration was about 17 minutes (02:13–02:30 UTC). Most elapsed time was spent understanding coordinator state/child task boundaries and waiting for C++ rebuilds; no full repository build was run.
- Focused project validation was run six times: one initial C++ compile failure, two test-harness callback failures, one test failure from a discarded precondition, and two passing runs. The final focused case itself ran in 4.98 s. RPC compilation was run three times; all completed successfully, with the final incremental run taking about 66.6 s. Contract/type checks were run after wiring the method and passed.
- Python test execution was attempted three ways; pytest and SDK runtime tests could not run because the available default interpreter is Blender Python 3.11 and the Python 3.12 environment lacks `httpx` (and pytest is unavailable). These were environment/dependency limits, not code failures.
- The first implementation pass reused one coordinator for source-only regeneration, but a failed test exposed its required header callbacks. Adding those callbacks to the test fixture was the right repair; removing the unsupported `pending_functions` precondition kept behavior general.
- A similar task would be faster if the Python SDK test environment dependencies were installed and if the task-queue coordinator's shared-header callback contract had an existing lightweight fixture helper.

## Final Outcome

- Implemented the RPC and Python SDK entry point for full `.h`, `.cpp`, `.asm`, and `.inc` regeneration from existing project artifacts, without scheduling decompilation.
- The generated contract, frontend type checks, focused coordinator test, and RPC C++ compilation pass.
- No migration/regeneration was started against a user project in this implementation task. Existing older development task payloads serialized before the internal coordinator schema version bump may need their durable tasks restarted or the development project recreated if parsing rejects an in-flight legacy task; no compatibility reader was added.
- A live `rpc-agent.bat` request against an open backend remains unverified because no project RPC instance was selected/open for this task.
