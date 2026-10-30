# GTA5 Project Launch Diagnosis

## Task Statement

The user reported that `dev:extension:real:migration:gta5` no longer found or opened the GTA5 project. Reproduce the command from the main checkout, determine whether the project data is missing or opening fails, diagnose the cause using runtime evidence, fix the issue, and relaunch the project. Preserve the existing project and its data; do not delete or recreate the large migration artifacts merely to make the command run.

## Execution Timeline

- **2026-10-29 21:46:39 UTC — Start.** Confirmed the main checkout and paired frontend checkout using `scripts/show_project_paths.bat`. Checked for existing Extension Development Host and RPC sessions before launching; none were active.
- **21:46–21:47 UTC — Project and launcher inspection.** Confirmed `C:\RE\projects\gta5` existed, with a valid `.recode/project.json`, runtime binary, event log (591,832,089 bytes), SQLite projection (7,581,138,944 bytes), runtime sidecar (867,610,624 bytes), and source GZF archive. The launcher checks the project marker and reuses the existing project in ready mode; it does not rerun migration when the project is already initialized.
- **21:47 UTC — First reproduction.** Ran `pnpm run dev:extension:real:migration:gta5` from the paired frontend checkout. It exited successfully in 20.15 seconds and launched the existing project in ready mode, but `workspace/initialize` failed. Grafana trace `6bf15b2757c242c6501904d80d9b7915` showed `project.open.failure_stage=runtime_task_queue_open` and SQLite error `no such column: parent_task_id`.
- **21:48 UTC — Root cause and fix.** Found that runtime task-queue initialization attempted to create an index referencing `runtime_tasks.parent_task_id` before the compatibility migration added that column to older sidecars. Moved index creation to the post-column-migration batch and added a v4-sidecar regression test that checks an existing task survives the in-place upgrade.
- **21:49–21:50 UTC — Focused validation.** The first PowerShell invocation omitted `.` before `build.bat` and failed command resolution in about 0.65 seconds. Corrected invocation: `\.\build.bat runtime --test --gtest_filter=RuntimeTaskQueue.LegacyV4SidecarMigratesTaskHierarchyColumnsInPlace`. The focused build/test completed successfully in about 58.3 seconds.
- **21:50–21:53 UTC — Relaunch after fix.** Closed only the isolated failed test host, then reran `pnpm run dev:extension:real:migration:gta5`. It rebuilt the changed backend and frontend package and launched an Extension Development Host for the existing project. Total command time was about 95.2 seconds, including roughly 13 seconds of package setup.
- **21:53–21:55 UTC — Runtime verification and report.** RPC confirmed the project is open and ready. Verified the upgraded task-queue schema version is 6 and the parent-child index exists. Inspected the successful open trace and recorded a separate cold-open latency issue below.

## Implementation Details

- In [`runtime/task_queue/sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm), defer creation of `runtime_tasks_parent_children` until after missing task hierarchy columns have been added to an existing sidecar. New databases retain the same index; legacy databases can now reach the migration that supplies its referenced column.
- In [`runtime/tests/task_queue_runtime_tests.cppm`](../runtime/tests/task_queue_runtime_tests.cppm), add `RuntimeTaskQueue.LegacyV4SidecarMigratesTaskHierarchyColumnsInPlace`. It constructs a v4-format sidecar, inserts a completed task, opens the queue, and verifies that the task remains queryable, `parent_task_id` is present, and the schema reaches version 6.
- The launch script in the paired frontend checkout (`C:\RE\re-vscode`, `tools/launch-real-extension.mjs`) intentionally reuses a valid project marker. Therefore this command opened the existing GTA5 project instead of re-importing the GZF archive. This is expected and avoids unnecessary migration and disk growth.

## Problems and Resolutions

- **The project appeared missing but was present.** Its project marker, runtime image, event log, and projection were all present. The launcher reused it; opening then failed while upgrading the runtime task-queue sidecar.
- **Legacy SQLite schema upgrade failed before it could run.** The initial DDL batch created an index on `parent_task_id` before the later `ALTER TABLE` migration. Moved the dependent index after the column migration. The focused legacy-sidecar test and real GTA5 reopen both pass.
- **The repaired project still has a slower-than-required cold open.** Successful initialization trace `4b131fbf71c1457836cb09df42bf9104` reports `workspace/initialize` at 15,472.5 ms (`project.open` at 14,471 ms), exceeding the repository's 10-second open target. It is separate from the failure fixed here. The trace attributes include event-log recovery at 5,818.4 ms, runtime-sidecar open at 8,599.9 ms, and a 7,348.8 ms `function_artifacts` update that uses a correlated `MAX(run_id)` lookup. Source header publication took 6,715.1 ms and project metadata snapshot took 4,477.7 ms, with cache reuse disabled. These spans overlap; their durations must not be summed. The project is usable, but this performance issue remains for a follow-up optimization task.
- **Shell quoting/working-directory mistakes during final verification.** Commands were first issued from `C:\RE` instead of the repository root `C:\RE\re`; git could not find a repository (about 0.5 s). A PowerShell JSON argument also required single quotes; the corrected RPC calls succeeded. No source changes resulted from these failed checks.

## Validation

- `pnpm run dev:extension:real:migration:gta5` — first reproduction exited 0 in 20.15 s; launcher reused the existing project, but initialization failed with the legacy schema error.
- Grafana Tempo failed-open trace `6bf15b2757c242c6501904d80d9b7915` — 59 spans; confirms the failure at `runtime_task_queue_open`, schema version 4, and `no such column: parent_task_id`. Event log recovery completed for 956,136 events / 591,832,089 bytes in 5,900.6 ms before the open failure.
- `\.\build.bat runtime --test --gtest_filter=RuntimeTaskQueue.LegacyV4SidecarMigratesTaskHierarchyColumnsInPlace` — focused runtime build and CTest passed; about 58.3 s. No full backend suite was run because the defect was isolated to the SQLite task-queue schema migration.
- `pnpm run dev:extension:real:migration:gta5` — rerun exited 0 in about 95.2 s after rebuilding. The corrected host remains running (VS Code PID 15568, backend PID 42632); its RPC instance is `op_899107bbaa426e38e4483c4f8df81dab`.
- `runtime\\rpc\\rpc-agent.bat call op_899107bbaa426e38e4483c4f8df81dab project/status '{}'` — successful; reports `state=open`, `analysisStatus=ready`, project `GTA5.exe` at `C:\RE\projects\gta5`.
- `runtime\\rpc\\rpc-agent.bat call op_899107bbaa426e38e4483c4f8df81dab taskQueue/status '{}'` — successful; task queue responds. No pending or running work; no project-wide decompilation task was auto-started. The index reports 169,485 eligible internal functions and 168,986 still pending generated source.
- Read-only SQLite check after reopen — task-queue schema version 6, `parent_task_id` column present, and `runtime_tasks_parent_children` index present.
- `git diff --check` — passed.
- Grafana Tempo successful-open trace `4b131fbf71c1457836cb09df42bf9104` — confirms the repaired project open completed; also exposes the separate 15.47-second cold-open issue described above.

## Performance and Process Reflection

- Total elapsed time from the recorded start to final verification was approximately **8 minutes 29 seconds** (21:46:39–21:55:08 UTC).
- Build/test time: focused runtime build and test about **58.3 seconds**, run once successfully after one **0.65-second** PowerShell command-resolution error. Real migration launcher command ran twice: **20.15 seconds** for the first reproduction and about **95.2 seconds** for the rebuilt successful relaunch.
- Investigation and implementation took approximately **4–5 minutes**; package/build wait was about **2 minutes 35 seconds** across the focused test and final launcher build. Grafana inspection and RPC verification accounted for most of the remaining elapsed time. Estimates are based on command durations and the UTC timeline.
- No full backend test suite was run; a focused regression test was the narrowest useful validation for this schema-upgrade defect. No parallel agents or worktrees were used. The first final git check used the parent directory rather than the repository root and cost about 0.5 seconds; subsequent checks used `C:\RE\re`.
- A future performance task should profile the successful open trace first, beginning with the 7.35-second artifact source-run update and cache misses in source header/metadata publication. Keep this distinct from the now-fixed launch failure.

## Final Outcome

- The GTA5 project data was not missing. The project was already migrated; the launcher correctly reused it rather than importing the GZF again.
- Fixed the backward-compatible task-queue sidecar migration ordering, added a focused regression test, rebuilt, and relaunched GTA5 successfully. The running Extension Development Host can be used without recreating the project or deleting its data.
- The task queue is responsive and idle; automatic bulk decompilation did not start. The project still has 168,986 eligible internal functions without current generated source.
- Remaining follow-up: bring cold project initialization below the 10-second target. Current successful trace measured 15.47 seconds and identified high-cost runtime-sidecar/artifact and source-cache work.
