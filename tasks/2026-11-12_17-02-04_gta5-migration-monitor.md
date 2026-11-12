# GTA5 Migration Monitoring

## Task Statement

In the main backend and frontend checkouts, run `pnpm run dev:extension:gta5`, monitor the GTA5 migration in Grafana/Tempo, and keep a successful migration at or below 15 minutes. Diagnose and fix the encountered migration failure, including investigating the recent source-materialization unification and entity-to-file membership changes. Delete the old `C:\RE\projects\gta5` project directory before rerunning. After a successful in-limit migration, exercise key RPC requests and confirm they work. Report measured bottlenecks and validation results.

## Execution Timeline

- 2026-11-12 17:19:56–17:19:58 UTC — The first migration failed during header publication after 12m33s: Loki recorded `generated_source_files_by_identity` returning `invalid_argument`, followed by `publish_project_headers` failure.
- 2026-11-12 — Located the related task [`2026-11-11_18-22-48_unify_materialized_source_files.md`](2026-11-11_18-22-48_unify_materialized_source_files.md). Confirmed the old `C:\RE\projects\gta5` directory was absent; added adaptive splitting for overloaded generated-file membership hydration batches.
- 2026-11-12 17:32–17:34 UTC — Reran `pnpm run dev:extension:gta5`; the incremental frontend/backend build succeeded (69 Ninja actions), and the profile launched a fresh GTA5 migration.
- 2026-11-12 17:34:05.998 UTC — Second migration started, operation `op_3f5a1f40-a48a-4d85-8d8e-217cc920c8e4`, Tempo trace `803178e61aae4b595c8e78bdcee0c0b9`.
- 2026-11-12 17:39–17:40 UTC — Tempo showed 6,047 spans. Completed-stage totals so far: 429 normalize batches / 49.5 s cumulative, 745 listing chunk publishes / 46.5 s, source index / 39.9 s, 21 commits / 1.04 s cumulative, reference count / 15.68 s. Spans overlap where work is concurrent; no unbounded per-entity commit pattern is visible. Extraction progress reached 75.8%; no errors; disk remained above 46 GB free.
- 2026-11-12 17:44:17 UTC — Retry extraction reached 100% after 10m11s from migration start. The indexed source scan of 673,522 symbols took 95.5s; reference counting took 15.7s and source-index staging 39.9s.
- 2026-11-12 17:46:23.767 UTC — Second run failed in `publish_project_headers` after 12m17.8s. SQLite had 252 generated-source files / 126,365 membership rows, with the largest file at 1,000 members. The new metadata helper split the oversized all-file batch; another source-dependency helper still used fixed batches and generated the final `invalid_argument`. Added matching adaptive splitting to that helper.
- 2026-11-12 — Stopped only the isolated GTA5 profile backend/Extension Host, verified `C:\RE\projects\gta5` resolved to the authorized target, then removed that directory. C: had 50.5 GB free afterward.
- Pending — Build and launch the third profile run; monitor the header path, then test RPCs on success.
- 2026-11-12 17:53:35.805 UTC — Third migration started, operation `op_0297a1c7-d6bc-4c09-9478-41a816b9228f`, Tempo trace `f4d134b383fa019d35b4e87680314ed9`. The full profile build succeeded (7 incremental Ninja actions); fresh destination confirmed. At 17:54:50 UTC the run was processing instruction chunks with no logged failures.

- 2026-11-12 17:02:04 UTC — Started in the main backend checkout and confirmed the paired frontend checkout through `scripts/show_project_paths.bat`.
- 2026-11-12 17:02 UTC — Both main checkouts were clean on `main`; `rpc-agent.bat discover` found no active backend; `C:\RE\projects\gta5` did not exist; the configured GZF archive was present (226,845,847 bytes); C: had 44,428,099,584 bytes free. The launcher switches to ready mode only for an existing valid project, so this run will perform a new migration.
- 2026-11-12 — Ran `pnpm run dev:extension:gta5` from `C:\RE\re-vscode`. Frontend and real backend builds succeeded (547 Ninja actions); MSVC emitted C4251 warnings. The launcher prepared the empty GTA5 destination and started an isolated migration Extension Development Host.
- 2026-11-12 17:07:25.170 UTC — Tempo trace `e069768776af3c185a31158d07feca0f` confirms migration start (`project/migrate` operation `op_6f3d98f6-e51b-4f9e-af31-3a0f55676636`). At 17:14:27 UTC migration had been running for about 7m02s.
- 2026-11-12 — Tempo showed GZF unpack 2.2 s; reference counting 15.0 s for 2,950,980 scanned rows / 2,975,777 references; source index staging 40.6 s for 1,287,836 rows across 23 tables; then normalization spans for 434 batches (latest completed batch index 434 by 17:09:12 UTC). RPC `project/status` calls during migration were canceled after 30 seconds. The backend remained live and CPU-active; `.recode/runtime/projection.sqlite` grew from 815,955,968 bytes at 17:08:13 to 2,644,426,752 bytes by 17:14:27, while `events.log` remained around 187 MB. The ongoing SQLite/event projection phase is not emitting newer completed migration spans yet.
- Pending — Continue monitoring the active migration; then test key RPCs if it completes within the 15-minute limit.

## Implementation Details

In the main checkout:

- 2026-11-12 17:19:56.220 UTC — Loki shows SQLite rejected a `generated_source_files_by_identity` request with `invalid_argument`; migration then failed in `publish_project_headers` at 17:19:58.544 UTC. Elapsed migration time was 12m33s from 17:07:25.170 UTC.
- 2026-11-12 — Confirmed `C:\RE\projects\gta5` was absent before retry. Applied a targeted adaptive split for oversized generated-source file hydration batches.
- 2026-11-12 17:32–17:34 UTC — Second `pnpm run dev:extension:gta5` built and linked the backend RPC target successfully (69 Ninja steps, about 51 seconds for backend/profile preparation) and launched the real migration host. It prepared a fresh empty destination.
- 2026-11-12 17:34:05.998 UTC — Loki and Tempo confirm retry start, operation `op_3f5a1f40-a48a-4d85-8d8e-217cc920c8e4`, trace `803178e61aae4b595c8e78bdcee0c0b9`.
- 2026-11-12 17:38 UTC — Retry passed source unpack (2.983 s) and reference counting (15.680 s for 2,950,980 rows / 2,975,777 references). At 17:38:03 UTC normalization/extraction was approximately 62.6% complete; latest sampled `projection.sqlite` was 531 MB, `events.log` 94 MB, and C: had 47.8 GB free. No errors had appeared. A `project/status` request was issued during migration and remained pending beyond 10 seconds; its client process was stopped to avoid holding up the migration.
- Pending — Continue monitoring to completion and run the key RPC checks.

Added targeted recursive batch splitting to [`runtime/rpc/service/source/project_metadata.cppm`](../runtime/rpc/service/source/project_metadata.cppm). Normal hydration still uses batches of up to 250 files; only a batch that receives the exact 50,000-member hydration-bound error is split. This retains set-oriented reads and limits retries to the affected range. The profile is defined in the frontend checkout's `package.json` as `dev:extension:gta5`; it builds the frontend and real backend and launches the GTA5 source archive against `C:\RE\projects\gta5`.

## Problems and Resolutions

- The first profile run was under the time limit but failed during header publication. The source-level log contains the diagnostic code but not the error message, so the precise bound is inferred from the implementation's relevant `invalid_argument` path and the large unification membership data. The retry will validate this diagnosis; if a single file alone exceeds the cap, the current API still rejects that file and needs a separate bounded hydration design.

## Validation

- `scripts/show_project_paths.bat` — passed; identified `C:\RE\re` and `C:\RE\re-vscode` as the paired checkouts.
- `git status --short --branch` in both checkouts — clean `main` branches tracking `origin/main`.
- Profile definition inspected with `rg` in `C:\RE\re-vscode\package.json`.
- Preflight: no live runtime RPC instances; GTA5 destination absent; configured source archive present; 44.4 GB free on C:.
- `pnpm run dev:extension:gta5` — build and profile launch succeeded; the migration is still running and its 15-minute timing gate remains open.
- Grafana/Tempo migration trace inspected; see the execution timeline for the measured stages and current span gap.
- RPC checks pending migration completion.

## Performance and Process Reflection

- Investigation started at 2026-11-12 17:02:04 UTC. Editing, build, migration, and RPC durations will be recorded as measured; no timings are available yet.
- No tests or builds have been run yet. The profile's own build and launch are required for this task.

## Final Outcome

Pending compile and rerun. Completion requires a successful migration within 15 minutes and successful key RPC checks.
