# Derive Migration Executable Name From Project

## Task Statement

Investigate why migrated projects use `migration-primary.exe` while their TTD traces identify the primary executable as `test_analyzers_integration.exe`. Change the implementation so a migrated primary executable preserves the imported program basename, rather than applying a one-off rename. Keep the optional `projectName` as the user-facing project name. Re-run migration-profile `recursive_score` Edit Source, snapshot creation from the prepared trace, compilation, and snapshot tests; confirm the recursion rewrite still works and the replay passes.

## Execution Timeline

- 2026-11-21 01:43:46 UTC — Started investigation and created this report.
- 2026-11-21 — Traced the fixed filename to `BackendService` migration staging and found the snapshot code already used the imported name as a TTD alias.
- 2026-11-21 — Changed migration staging to use the imported Program basename, updated the GZF integration test and documentation, and corrected the reopen test to use the returned `binaryPath`.
- 2026-11-21 — Rebuilt the RPC backend and ran the filtered GZF migration test; all seven RPC CTest entries passed.
- 2026-11-21 — Rebuilt and launched `dev:extension:migration`; confirmed the live project path uses `test_analyzers_integration.exe`.
- 2026-11-21 — Ran Edit Source, Create Tests, and created a `recursive_score` snapshot from the migration TTD trace. Verified source and runner identities, compiled both, and passed snapshot replay.
- 2026-11-21 02:01:14 UTC — Reviewed diff, ran `git diff --check`, and completed this report.

## Implementation Details

- In [backend_service.cppm](../runtime/rpc/backend_service.cppm), derive the staged primary executable filename from `source_program_name`, which is populated from GZF Program metadata. Use only the basename, preventing source metadata paths from selecting a location outside `.recode/runtime`. If file bytes are present but the basename is empty, `.` or `..`, migration returns a bounded error. An explicit `projectName` remains a display name and does not affect the binary or trace module identity.
- In [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), assert the returned executable basename equals the manifest's imported `sourceName`, even though the test supplies a distinct display `projectName`. Reopen using the returned `binaryPath` rather than a fixed staging filename.
- Updated [API.md](../runtime/rpc/API.md) to document the staged-name behavior and corrected migration-alias comments in [trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) and [snapshot_targets.cppm](../runtime/rpc/service/snapshot_targets.cppm).

## Problems and Resolutions

- The first backend build attempt still found the migration backend process holding `abseil_dll.dll`; `project/close` closes project state but does not terminate the backend. Verified PID 72648 and its executable path belonged to this task worktree, stopped that process, then the retry built successfully.
- During profile startup, the first RPC discovery ran before the backend had published its manifest. A subsequent discovery found it; no code change was needed.
- An initial CMake workflow invocation ran from the frontend checkout and failed because it had no `CMakePresets.json`. Re-ran from the generated project's `recode/build` directory.
- An exploratory trace-directory listing used the launcher's temporary trace staging path instead of the project-owned copied trace path. Located the trace under the active project at `recode/traces/test_analyzers_integration.run` and snapshot creation succeeded.
- No remaining failures.

## Validation

- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — first invocation failed before compilation because the previous migration backend still held build DLLs. After stopping the verified process, the retry passed. CTest reported all 7 registered RPC checks passing; the main RPC test took 75.48 seconds, total CTest time 75.95 seconds.
- `pnpm run dev:extension:migration` in the paired frontend worktree — completed the frontend/backend build and launched the migration Extension Development Host.
- `rpc-agent.bat project/status` — ready migration project returned `binaryPath` ending in `.recode/runtime/test_analyzers_integration.exe`.
- `decompiler/get`, `runtimePatch/editFunction`, and `runtimePatch/createTests` for `FUN_140001150` succeeded. The generated editable source defines `recursive_score_reference` as an SDK `function_reference` and calls `recursive_score_reference(param_1 + -1)`.
- `traceTestSnapshot/create` using the active migration TTD trace — created 1 snapshot for `recursive_score`, scanned 1 invocation, and reported 0 target failures. Its schema identity module was `test_analyzers_integration.exe`.
- `VCPKG_ROOT=C:\dev\vcpkg cmake --workflow --preset recode-runtime-patch-tests`, run from the generated project's `recode/build` — generated editable source, runner, and adapter compiled; CTest passed `ReCodePatchSnapshotTests` (1/1, 0.12 seconds total).
- `git diff --check` passed. Final diff contains the migration staging change, its integration-test assertion, two comment updates, API documentation, and this report.

## Performance and Process Reflection

- Wall-clock task duration: approximately 17 minutes 28 seconds (01:43:46–02:01:14 UTC).
- Investigation and edits took approximately 4 minutes. The RPC rebuild/test took about 5 minutes including the lock retry; the migration profile rebuild/launch took about 4 minutes; the generated-project configure/build/test took about 1 minute; report and final review took about 3 minutes. These phase values are estimates based on command sequence; measured CTest timings are stated above.
- The RPC build/test command ran twice: one immediate process-lock failure and one successful build/test. The migration profile command ran once. The CMake workflow was run twice: one wrong-working-directory failure, followed by a successful configure/build/test. Snapshot creation was run once successfully.
- Process/tooling overhead was about 2 minutes for backend lock handling, initial RPC discovery, and correcting the CMake working directory and trace path. No parallel-agent or worktree conflicts occurred.
- For similar work, check the active backend executable path before building and run generated-project CMake commands from the generated `recode/build` directory.

## Final Outcome

Migration now stages the imported primary PE under its original program basename, keeping the analyzed project, TTD trace, generated snapshot runner, and snapshot schema module identities aligned. The custom project display name remains independent. The new migration integration assertion passed, and `recursive_score` Edit Source, compilation, snapshot creation, and replay all passed. The earlier runtime module mismatch is resolved by the persistent migration staging behavior change.
