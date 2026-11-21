# Qsort Snapshot Follow-up Failure

## Task Statement

Diagnose and fix the new failure creating a function snapshot for qsort, using Tempo operation `op_271c5063-3a24-42f2-b04f-e0de8f91976a`. Then launch the `dev:extension:migration` profile and validate snapshot creation. The work continues in the isolated `snapshot-qsort-source-error` worktree. The repository prohibits computer-use/UI automation, so validation must use source-level, CLI, test, or RPC paths rather than UI interaction.

## Execution Timeline

- 2026-11-20 23:20:17 UTC — Began follow-up, set goal, and created this report in the existing isolated worktree.
- 2026-11-20 23:20–23:30 UTC — Queried Tempo using `recode.operation_id`; found trace `699a7513ab0c0719bfd72c8488ad467a` and correlated the partial snapshot failure with delayed target/callee decompilation and TTD image identity.
- 2026-11-20 23:30–23:42 UTC — Added migration-source module matching, extension-side bounded waits/retries for queued target/callee decompilations, and a focused module-resolution regression test. Frontend test, typecheck, lint, and formatting checks passed.
- 2026-11-20 23:42–23:48 UTC — Built the RPC backend and focused test target. The first test compile exposed missing module imports; after adding them, the focused CTest command passed all seven registered tests/shards.
- 2026-11-20 23:48–23:52 UTC — Launched `pnpm run dev:extension:migration`. The launch rebuilt the profile and created a fresh temporary migration workspace and TTD trace.
- 2026-11-20 23:52–2026-11-21 00:00 UTC — Used the profile's authenticated local RPC bridge to migrate the bundled fixture, create the qsort editable copy and test adapter, and reproduce the remaining schema-module mismatch. Added rebinding of generated same-image selectors to the module proven to contain the resolved TTD runtime entry.
- 2026-11-21 00:00–00:04 UTC — Rebuilt the backend, revalidated the frontend, relaunched the migration profile, and repeated the qsort capture over local RPC. The final capture created one snapshot from one invocation with no target failures.

## Implementation Details

Tempo operation `op_271c5063-3a24-42f2-b04f-e0de8f91976a` resolved to trace `699a7513ab0c0719bfd72c8488ad467a`. The backend `rpc.trace_test_snapshot` span ended in `partial_failure` before opening TTD, while child spans showed asynchronous target/callee decompilation tasks. Repeating the capture after the task completed exposed the first concrete error: the project module was `migration-primary.exe`, while the TTD trace kept the imported executable basename `test_analyzers_integration.exe`.

The fix has three related pieces:

- [snapshot_targets.cppm](../runtime/rpc/service/snapshot_targets.cppm) resolves the executable by the analyzed module basename first, then by the original migrated project/source basename, accepting only a unique module and validating its RVA against the loaded image range.
- [trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) finds the actual loaded module that owns the resolved runtime entry and rewrites only same-image selectors in the target recording request. This includes target/callee identities, call/return locations, and schema object roots; imports in other modules remain unchanged. [backend_service.cppm](../runtime/rpc/backend_service.cppm) supplies the project/source name.
- [functionSnapshotCommands.ts](../../re-vscode/extension/src/functionSnapshotCommands.ts) now waits for either the selected target's queued decompilation or queued callee graphs using bounded indexed task-history requests, then retries capture under the same operation ID. The existing eight-function, 120-second, and three-capture bounds remain in effect. [functionSnapshotCommands.test.ts](../../re-vscode/extension/tests/functionSnapshotCommands.test.ts) covers the target-then-callee sequence as well as queued callees alone.
- [backend_service_pcode_snapshot_tests.cppm](../runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm) covers resolving a staged executable identity against a uniquely loaded original-source module.

The real profile was tested using its local authenticated RPC bridge because the repository's AGENTS.md explicitly disables UI automation. In the fresh profile project, `runtimePatch/editFunction` created the qsort copy, `runtimePatch/createTests` created its test runner/adapter, and `traceTestSnapshot/create` produced one snapshot for `FUN_140002200` from the bundled `test_analyzers_integration.run` trace.

## Problems and Resolutions

- The operation ID was not a Tempo trace ID. Searched the `recode.operation_id` span attribute and found the corresponding trace. This exposed queued decompilation before the initial TTD replay.
- Migration stages the PE as `migration-primary.exe`, but the trace records `test_analyzers_integration.exe`. Added an explicit unique source-name fallback for entry resolution.
- After entry resolution worked, the recorder still rejected schema selectors naming `migration-primary.exe` with `Selected module is not loaded.` The schema request now rebinds same-image selectors to the actual module containing the resolved trace entry. The final RPC capture succeeded.
- Frontend test dispatch from the repository root failed because `tsx` is installed in the `extension` package; rerunning from `re-vscode/extension` passed. A first lint process ran longer than the default 30-second command window; waiting once returned success.
- The focused native test initially failed compilation because the new test had not imported `recode.core.debugger`, `recode.core.address`, and `recode.core.address_space`; adding those imports fixed the compile. The next build/test run passed.
- Running `build.bat rpc` while the migration profile backend was still using the worktree executable failed with Windows `Access is denied`. Verified the process was the profile-owned backend, stopped it, and the build then succeeded.
- An extra `pcodeSnapshot/test` probe returned `An instruction in the selected function has no executable Low P-Code`. This is separate from trace snapshot creation; the TTD snapshot itself was created successfully. It was not changed in this task.

## Validation

- Tempo: searched `span.recode.operation_id = "op_271c5063-3a24-42f2-b04f-e0de8f91976a"`; found trace `699a7513ab0c0719bfd72c8488ad467a`, with a backend `partial_failure` and queued decompilation spans.
- Frontend focused test: from `C:\RE\wt\snapshot-qsort-source-error\re-vscode\extension`, `pnpm exec tsx --test tests/functionSnapshotCommands.test.ts` — **15/15 passed**, 0.44 seconds test-reported duration (1.9 seconds command wall time).
- Frontend typecheck: from `re-vscode`, `pnpm --filter recode-vscode typecheck` — passed, 29.6 seconds on the final run.
- Frontend lint: from `re-vscode`, `pnpm exec eslint extension/src/functionSnapshotCommands.ts extension/tests/functionSnapshotCommands.test.ts` — passed, approximately 47.7 seconds on the final run.
- Formatting: `pnpm exec prettier --check extension/src/functionSnapshotCommands.ts extension/tests/functionSnapshotCommands.test.ts` — passed, 15.6 seconds during concurrent final checks; the package-local Prettier write completed successfully.
- Backend build: `cmd /c "build.bat rpc"` — passed after the final backend change, 58.6 seconds including one wait for the finite command session.
- Backend focused integration build/test: `cmd /c "build.bat rpc --test --gtest_filter=SnapshotRuntimeEntryResolutionTest.*"` — passed, all 7 registered CTest entries/shards green in 0.80 seconds total test time; build/test command took 21.5 seconds.
- Required profile: `pnpm run dev:extension:migration` from `re-vscode` — passed twice; the final launch built frontend/backend and opened the migration Extension Development Host in 26.3 seconds.
- End-to-end RPC checks against the final profile: `project/status` reported the migrated project open; `runtimePatch/editFunction` created qsort's editable copy; `runtimePatch/createTests` created the adapter and runner; `traceTestSnapshot/create` against the profile-installed `recode/traces/test_analyzers_integration.run` reported `invocationsScanned=1`, `snapshotsCreated=1`, `targetFailures=0`, and target status `created`. The canonical JSON snapshot file was verified to exist.
- Extra VM check: `pcodeSnapshot/test` on the new JSON snapshot returned `An instruction in the selected function has no executable Low P-Code`; this does not invalidate the successful TTD capture and remains outside the requested snapshot-creation repair.
- `git diff --check` passed in both worktrees. No repository-wide test suite was run; focused frontend tests and the relevant RPC integration target were chosen.

## Performance and Process Reflection

Total elapsed wall time was approximately 43 minutes 46 seconds from the report start to the final verification (2026-11-20 23:20:17–2026-11-21 00:04 UTC). Estimated active time: 12 minutes Tempo/source investigation, 14 minutes implementation and review, 5 minutes frontend validation, 6 minutes native/profile builds, and 6 minutes RPC reproduction/verification; most remaining time was native compilation and profile startup. The two profile launches took 100.0 seconds and 26.3 seconds respectively; the first was a clean 375-step backend rebuild. The final incremental RPC backend build took about 58.6 seconds. Focused frontend testing took 1.9 seconds, with the native CTest test phase taking 0.8 seconds. One ESLint run exceeded 30 seconds and needed a single wait; this was not a repeated polling loop. The profile lock required one failed build attempt and a controlled stop of only the worktree-owned backend before retry. A too-large `source/tree` RPC response was truncated during inspection; no repeated whole-tree request was made. No multi-agent/worktree conflicts occurred. A similar follow-up would be faster by querying the source project alias and TTD module inventory together at the first concrete failure, and by adding an end-to-end migration fixture that asserts selector rebinding in CI.

## Final Outcome

The migration-profile qsort snapshot failure is fixed and was validated on the actual TTD fixture through the profile's RPC bridge. The build now maps the migrated primary executable to its original trace module for both entry resolution and all generated same-image schema selectors. Create Snapshot waits for the selected function and bounded callee decompilation tasks before retrying automatically. One snapshot was generated successfully for qsort. The optional P-Code VM probe is still limited by missing executable Low P-Code for this migrated fixture; snapshot creation itself passed. No UI click was performed because UI automation is explicitly prohibited by repository instructions.
