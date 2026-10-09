# Execution Report: Extension Ready Mode Infinite Loading

## Task Statement

Investigate why starting the VS Code frontend with `dev:extension:real:ready` leaves the application in an endless loading state: `recode/functions/*` and `recode/types/*` do not appear, the UI (including `EventsLogViewer`) does not load, and Global Search hangs. Determine whether loading is merely very slow or whether an error prevents completion. The user authorizes running the ready-mode development workflow and inspecting its traces. The user also authorizes removing old, irrelevant traces from the Grafana database before examining current traces.

## Execution Timeline

- 2026-10-09 10:56:32 UTC — Began the investigation and created this report.
- 2026-10-09 10:57 UTC — Located the paired frontend checkout with `scripts/show_project_paths.bat`. Inspected Compose and confirmed Tempo traces are held in their own `tempo-data` volume, separate from Grafana and Loki.
- 2026-10-09 10:57 UTC — The first Tempo volume deletion failed after stopping Tempo because Docker retained the stopped container's volume reference (3.95 s). Removed only the Tempo container, deleted only `recode-observability_tempo-data`, recreated it, and waited for Tempo health (13.01 s). Grafana and Loki volumes were not changed.
- 2026-10-09 10:58 UTC — Confirmed the frontend checkout was clean and the selected real backend executable existed. Ran `pnpm dev:extension:real:ready` once; it passed in 18.45 s, built the frontend, prepared the TTD fixture, created a fresh ready workspace, and launched an isolated VS Code Extension Development Host.
- 2026-10-09 10:58:52 UTC — The Extension Host sent `workspace.initialize` with trace ID `084e6b2713727278def95fc7932321f0` and operation ID `op_1ccb437e-9377-41d6-9db2-5cbd354150dd`.
- 2026-10-09 10:59–11:06 UTC — Followed the operation in Tempo and Loki, checked the generated workspace, read the Extension Host output channel, and traced the code path. The RPC remained active for at least 7 min 33 s. At the last observation it had no response or correlated RPC error; the trace had grown to 10,482 spans, including 337 `analysis.legacy_analyzer` spans, while `source.tree` had not started. The generated `functions` and `types` directories were still absent.
- 2026-10-09 11:06 UTC — Stopped the isolated VS Code process tree started for this reproduction after preserving the trace evidence, so the full analysis would not continue consuming CPU after the diagnosis.
- 2026-10-09 11:07:12 UTC — Completed this report. Total elapsed time from task start: approximately 10 min 40 s.

## Implementation Details

- No application source code was changed. This task was a diagnosis of the reported startup behavior.
- [`../../re-vscode/tools/launch-real-extension.mjs`](../../re-vscode/tools/launch-real-extension.mjs#L64) creates a new temporary workspace on every ready-mode launch and writes `analysisComplete: true` into its project descriptor at line 88. The temporary project has no persisted backend runtime state.
- [`../runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm#L586) acquires the backend request and state mutexes before dispatching a request. Its `open_descriptor` path at line 3176 calls `run_native_analysis()` synchronously when the descriptor says `analysisComplete` at lines 3227–3228.
- [`../runtime/rpc/service/project.cppm`](../runtime/rpc/service/project.cppm#L120) opens the project before it calls the source-tree callback at line 141. Thus the synchronous analysis runs before `source.tree` can create or return the generated file inventory.
- [`../../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts#L1781) awaits `workspace.initialize` before calling `generated.initialize` (line 1820) and refreshing Global Search (line 1828). The Extension Host output channel showed the initialization request but no response or `rpc.error` when inspected.
- The correlated `project.load` span completed successfully in 8.47 s, loading 46 function seeds. The full analysis then continued for minutes under the same operation. This means the observed wait is synchronous project analysis, rather than the React/WebView bundle simply taking a long time to render. Backend RPC calls share a serialized request gate, so other frontend queries wait while this handler is still running.
- Reset only the local Tempo volume as authorized. Grafana dashboard/account data and Loki logs were retained. The new Tempo traces from this reproduction remain available.

## Problems and Resolutions

- `docker compose ps` initially failed because Compose was invoked without the repository `.env` file. Re-running with `--env-file .env` resolved the environment interpolation error without printing the password.
- Docker refused to remove the Tempo volume while the stopped Tempo container still referenced it. Removing that one container before deleting and recreating the volume resolved the issue; no other service volume was removed.
- The available computer-use inventory returned no apps or browser windows, so screenshot-level inspection of VS Code was unavailable. The running Extension Host's output log, backend RPC telemetry, source code, and filesystem state were inspected instead.
- Loki contained six `Instruction provider returned invalid p-code` error records on separate trace IDs, with function addresses `0` or `-2`, plus an Extension Host summary of one OpenTelemetry SDK stderr error. These records had no operation ID tying them to the blocked initialization trace. The exact `workspace.initialize` trace had no correlated `rpc.error`; these separate analyzer/telemetry errors did not occur before source-tree generation was reached and are not established as the cause of the loading state.

## Validation

- `.\scripts\show_project_paths.bat` — passed; resolved the backend and paired frontend paths (about 0.11 s).
- `docker compose -f observability/compose.yaml ps --all` — failed in about 0.39 s because `GRAFANA_ADMIN_PASSWORD` was not interpolated without `--env-file .env`; the corrected command showed the Grafana, Loki, Collector, and Tempo services.
- Tempo cleanup — first attempt failed in 3.95 s because the stopped container still held the volume; corrected cleanup and health check passed in 13.01 s.
- `pnpm dev:extension:real:ready` — passed once in 18.45 s. The production WebView build itself reported 958 ms. CMake reported no backend-mock work. The script emitted non-fatal Vite large-chunk, npm configuration, and TLS environment warnings.
- Tempo trace search/fetch and Loki log queries — read-only checks; the initialization trace remained active, reported 10,482 spans by 11:06:25 UTC, and had no `source.tree` span or correlated RPC error. The Extension Host output log likewise had neither `rpc.response: workspace/initialize` nor `rpc.error: workspace/initialize`.
- Filesystem check — after more than seven minutes, the ready workspace's `recode/functions` and `recode/types` directories were both still absent.
- No test suite, static analysis, or additional build was run because application code was not changed. The exact ready-mode workflow was the relevant end-to-end reproduction.
- The isolated Extension Host and backend process tree were terminated after evidence collection; the Grafana Tempo trace data was retained.

## Performance and Process Reflection

- Total wall-clock duration was approximately 10 min 40 s, from 10:56:32 to 11:07:12 UTC.
- Application source editing: 0 s. Report creation and updates: approximately 1 min total. Investigation and code/telemetry inspection: approximately 9 min 40 s.
- Build/launch validation ran once and took 18.45 s. The WebView build step reported 958 ms; the backend-mock CMake step was incremental and had no work. No tests or static-analysis commands were run.
- The reproduced backend analysis ran for at least 7 min 33 s before the isolated host was stopped. This was observed runtime work, not agent wait time. Tool calls for source and trace inspection returned in under one second each; the longest useful synchronous commands were the 13.01 s Tempo reset and 18.45 s ready-mode launch. No sleep loop or repeated status polling was used.
- Two cleanup/setup retries cost about 4.34 s: Compose first needed its explicit env file (about 0.39 s), and Docker required removing the stopped Tempo container before volume deletion (3.95 s). No worktree or agent conflicts occurred.
- Running the ready-mode end-to-end workflow once was justified because the symptom depends on the fresh workspace and real backend. A second launch would repeat the same expensive full analysis without improving the diagnosis.
- For similar tasks, query the just-created trace after the first startup window and inspect the ready-workspace descriptor before waiting for all generation work; both quickly distinguish synchronous analysis from a frontend rendering problem.

## Final Outcome

The observed loading is caused by the ready launcher creating a fresh project and marking it `analysisComplete: true`. On open, the backend interprets that flag as an instruction to run the full native analysis synchronously, while holding the serialized RPC gate. `workspace.initialize` therefore does not return, source-tree generation does not begin, and frontend RPC-dependent views cannot finish loading. This was not a simple WebView build delay and no RPC failure was reported in the correlated trace.

The run was still analyzing after 7 min 33 s, so its eventual completion time was not observed. The separate invalid-p-code logs remain uncorrelated and may warrant separate analysis if they persist after startup behavior is corrected. No application code was changed. A follow-up fix would either reuse a persisted analyzed ready project or let the workspace/source tree become available before running the full analysis in the background.
