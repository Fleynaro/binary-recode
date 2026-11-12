# Task Execution Report: Type Editor File Refresh

## Task Statement

Investigate why changing a data type in the Type Editor during the `dev:extension:test_analyzers_integration` session does not update the generated file where that type is defined. Trace operation `op_3487c2a5-2342-4230-a252-a29668e8b2be` through the editor mutation, RPC response, source invalidation/publication, and generated file refresh. Identify the cause and fix it if the evidence shows a product defect. If Grafana lacks enough evidence to identify the stalled refresh, add low-volume structured logs and spans that expose the startup dispatch gate and worker claim state, build the changes, and let the user repeat the operation for a second trace review.

## Execution Timeline

- 2026-11-12 00:29 UTC — Started investigation in the requested paired worktree `C:\RE\wt\frontend-profile-renames`; created this report before investigation.
- 2026-11-12 00:29–00:35 UTC — Matched `project/status` to the live `test_analyzers_integration` migration workspace and searched Loki/Tempo for the supplied operation ID. The first TraceQL form used the wrong attribute scope; corrected it using the recorded `span.recode.operation_id` attribute and retrieved the complete operation trace.
- 2026-11-12 00:35–00:42 UTC — Read task queue status/runs and the generated file metadata; inspected the runtime queue database read-only to distinguish unreleased mutation gates from an unclaimed background task.
- 2026-11-12 00:43 UTC — Recorded the diagnosis and validation evidence. No project or source files were mutated during the investigation.

## Implementation Details

### Instrumentation Follow-up (2026-11-12)

Grafana did not expose why the released task remained unclaimed, so diagnostics were added in [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) and [`runtime/task_queue/dispatcher.cppm`](../runtime/task_queue/dispatcher.cppm). Mutation enqueue and activation spans capture activation/backfill/header-publication flags. A rate-limited `project.decompilation.dispatch_gate_wait` span and matching INFO log name the startup barrier reason and revisions; a changed reason reports immediately, and an unchanged reason is limited to one event per 15 seconds. `task_queue.dispatcher_idle` reports either `dispatch_paused` or `no_claimable_task` with bounded SQLite queue counters, under the same rate limit. `project.decompilation.dispatch_enabled` marks successful activation. These events distinguish a closed startup gate from an enabled worker that sees no eligible task and show whether pending work remains in the queue.

Follow-up timeline: from approximately 00:43 to 00:50 UTC, inspected Grafana coverage and implemented telemetry; from 00:50 to 00:52 UTC, ran the focused production RPC compile (about 129 seconds including configuration/build); at 01:02 UTC, reviewed the final diff. The active backend was not restarted.

### Repeat Operation Diagnosis (2026-11-12 01:30-01:36 UTC)

The user repeated the edit as operation `op_4994a367-b14e-45f1-83dd-6a57f613a2f7`. Tempo trace `16c2f6668dae82d44401dce34c32f909` shows `type/update` succeeded for `Vehicle__` at revision 12465 (213.6 ms backend handler), invalidated one generated file, changed zero file contents synchronously, and queued one `source_refresh` coordinator. Its enqueue span captured `activation_requested=true`, `initial_backfill_ready=false`, `decompilation_dispatch_enabled=false`, and `generated_project_headers_published=false`.

Startup telemetry provides the root cause: Loki warning metadata reports `Unable to publish initial generated project headers`; remediation says `Unable to read source data types: Type state event contains an unknown kind`. The gate reason is `generated_header_publication_failed`. Read-only SQLite inspection found 57 current `data_types` rows whose kind is `union`, the first at event revision 2668. The current `parse_data_type_kind` accepts `structure` but intentionally has no `union` token. The pending coordinator for this edit is task 1240 (requested revision 12465, gate batch 22, attempt count 0); at inspection the durable queue had 7 pending and 0 active workers.

This is an old persisted development project format, not a defect in the new GZF mapper or the edit RPC. The current GZF extractor maps Ghidra's `Composite Data Types` (including unions) to the single `structure` kind and preserves overlapping components. The existing project marker at `C:\RE\projects\test_analyzers_integration\.recode\project.json` points to the GZF fixture, but the frontend `dev:extension:test_analyzers_integration` launcher calls `inspectRealProjectDirectory`; a valid marker makes `launch-real-extension.mjs` reuse the project and change the requested migration launch into ready/open mode. Thus rerunning the profile did not remigrate its old `union` events. Per the development-data policy, no legacy `union` reader or in-place compatibility migration was added. The user can preserve the current project and create a fresh destination with `node tools/launch-real-extension.mjs --migration --project-dir "C:\RE\projects\test_analyzers_integration_fresh"` after the normal frontend/backend build; the bundled `.gzf` remains the default migration source.

No project data was changed. Inspection used Grafana Tempo/Loki and read-only SQLite queries. Current GZF mapping behavior and test expectations were source-inspected in [`services/migrators/ghidra/gzf/gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), [`services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm), and frontend launcher files in the paired checkout.

The initial investigation made no code changes. Its operation trace showed that `type/update` succeeded for `Vehicle__` at revision 12463, invalidated one path, changed zero file contents synchronously, and enqueued a `source_refresh` task. This is the documented asynchronous file-publication contract. The selected generated header at `C:\RE\projects\test_analyzers_integration\recode\types\ghidra\engine\engine.h` was still at file revision 12432 and had a modification time of 2026-11-12 00:22:41 UTC, before the type update at 00:22:54 UTC.

The corresponding coordinator task (ID 1239, run ID 5456) remained `pending` with attempt count 0. At inspection, the queue reported `enabled: true`, concurrency 14, 6 pending tasks, 0 active workers, and project analysis status `ready`; the source-tree generation status was `idle`. The mutation gate for task 1239 was already `released`, confirmed both by the persisted task record (gate batch 21) and the queue-batch table. Therefore the frontend did submit the change and the backend did enqueue refresh work, but the durable worker lane had not claimed it. The observed defect is a stalled/idle queue dispatcher in this running project session, rather than a rejected type edit or a missing invalidation path.

Other old pending work includes a `regenerate_source_file` task with the recorded error `The selected global shard inventory is not available in the bounded source cache.` and a source-refresh coordinator at attempt 255. These demonstrate pre-existing source-refresh queue trouble in this workspace; they are not the error returned by the supplied `type/update` operation. The investigation did not restart the live backend or force a source-tree write, so the generated project file was left untouched.

## Problems and Resolutions

The supplied operation completed successfully (91.76 ms in the Extension Host trace; backend handler 90.06 ms). `rpc.server` reported `invalidated_file_count: 1` and `changed_file_count: 0`, which is expected before the asynchronous regeneration task publishes a new header. The editor mutation path is therefore working.

The corresponding refresh task had zero attempts despite an enabled queue and a released gate. No source-refresh worker span was found for its run operation ID. The workspace reports analysis ready and the shared-header/tree job idle, while the durable queue has no active workers. This points to the task dispatcher not activating/claiming work for the current session. Root-cause evidence for why its activation barrier remains closed was not exposed by the bounded status API; an application restart could change the live session and was intentionally not performed during this read-only diagnosis.

## Validation

- `runtime/rpc/rpc-agent.bat discover` and `project/status` — confirmed the selected live backend belongs to `C:\RE\wt\frontend-profile-renames\re` and is open on the `test_analyzers_integration` project with `analysisStatus: ready`.
- Grafana Tempo TraceQL `{ span.recode.operation_id = "op_3487c2a5-2342-4230-a252-a29668e8b2be" }` — returned trace `3a034eb4c30f67121ef0e99ed0fe8b04`; verified successful `type/update`, committed revision 12463, one invalidated path, zero changed paths, and a queued source refresh.
- `taskQueue/status`, `taskQueue/list`, and `taskQueue/runs` — task 1239/run 5456 remains pending with zero attempts; queue has six pending tasks, zero active workers, and dispatch configuration enabled.
- `source/tree/status` and `source/file/get` for `types/ghidra/engine/engine.h` — tree generation idle; file revision 12432, stale relative to project revision 12463.
- Read-only Python SQLite query (`mode=ro`, `PRAGMA query_only=ON`) against `runtime.sqlite` — verified task 1239's gate batch 21 is released and no queue batches remain gated.
- Targeted Loki query for the historical global-shard error in 00:15–00:35 UTC returned no lines; the prior error is retained in the durable task-run record. This was an observability lookup limitation, not a product command failure.
- No tests or builds were run because no source changes were made and the user asked for diagnosis. `git status` shows only this investigation report; the checked project data was read-only.

Follow-up validation: `build.bat rpc_compile` passed once in about 129 seconds, compiling the modified project-session and dispatcher modules and linking the production RPC library. `build.bat rpc --no-test` then passed in about 60 seconds and linked `recode-backend.exe` with the new telemetry. `git diff --check` passed. No tests were run because the user requested telemetry for a repeat operation and did not ask for behavior tests.

## Performance and Process Reflection

Wall-clock duration from report creation (00:29 UTC) to final inspection (about 00:43 UTC) was about 14 minutes. Approximately 11 minutes went to trace/RPC/task-database investigation and 3 minutes to report/final checks; there was no editing or build/test time. Two initial tool-usage mistakes took under 10 seconds total: a misspelled JS variable during tool discovery and a malformed shell quoting attempt for JSON RPC parameters. A first TraceQL query also used span filters outside the braces and failed immediately; the correct query then returned the operation. No parallel agents or worktrees were used. On similar incidents, querying the operation trace before broad API documentation and using `call-base64` for JSON parameters would reduce investigation time.

Follow-up added about 26 minutes wall time from the first instrumentation update to final review: approximately 7 minutes reviewing Grafana gaps and implementing the changes, 2 minutes 9 seconds for `rpc_compile`, 1 minute for `rpc --no-test`, and the remainder in tool/session overhead and report updates. Each build ran once; the second linked the actual backend executable required by the user's next profile launch. The command runner returned live sessions after its 30-second synchronous window, requiring brief output waits. No tests were run for this instrumentation-only follow-up.

## Final Outcome

`build.bat rpc_compile`, `build.bat rpc --no-test`, and `git diff --check` passed. The backend executable is rebuilt with the diagnostic telemetry; no tests were run for this instrumentation-only change. Grafana review of the repeat operation found that the Type Editor mutation succeeds and queues source refresh, but initial shared-header publication fails while reading a persisted type event with the removed `union` kind. The project contains 57 such rows (revisions 2668-3404). Current GZF migration maps unions to `structure`; the launcher reused the existing valid project instead of remigrating it. Create a fresh project destination to migrate through the current schema, preserving or renaming the old directory if its data is needed. No project or generated source was changed during investigation.
