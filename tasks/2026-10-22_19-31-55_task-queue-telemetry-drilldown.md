# Per-Task Queue Telemetry and Recent-Run Performance Review

## Task Statement

Investigate the reported Task Queue opening error for operation `op_6242ae03-7aac-49d8-8f53-61ecf9f35320`, even though the queue appeared to keep working. Add a right-side action to each Task Queue history row that opens the telemetry viewer for that individual task. Bulk enqueue requests currently share their caller's operation identity, so each durable task must receive and persist its own operation ID and trace context, which must follow that task through claim, worker execution, decompilation, and generated-source publication. Update the RPC contract and cover the behavior with focused backend and frontend tests.

Inspect the user's recent run in Grafana and explain, with measured evidence, where time is spent. In particular, clarify what `architecture.prepare` measures and whether it means loading the SLEIGH `.sla` file; distinguish generated-source file writing from other work included in publication; and quantify event, function, and SQLite read costs. Explain the limits of the available telemetry rather than presenting overlapping span durations as wall-clock totals.

The user attached screenshots showing Task Queue history rows alongside generated function source, and a dependent-functions view for `internal_state` with `_mbtowc_internal` open and a “Decompilation refreshed” notification. These screenshots motivate both task-specific drilldown and the request to understand the time spent during decompilation/publication.

## Execution Timeline

- 2026-10-22 19:31:55 UTC — Started the task and inspected backend/frontend checkouts and the supplied operation in Grafana.
- 2026-10-22 19:33 UTC — Found that the supplied operation correlated with an `instructions/get` listing failure, not a failed Task Queue status/list request. Loki attributed it to listing-cache admission: a request for 31,372,780 bytes spent 304 ms across 12 retries before failing. A nearby successful 100-row `taskQueue/list` request took about 801 ms and returned 51,699 bytes; its trace showed repeated per-row entity snapshots and event reads.
- About 2026-10-22 19:36 UTC — Examined a recent decompilation trace with 13,279 spans over 2.397 seconds. This supplied stage-level samples and exposed that the existing `architecture.prepare` span was too broad to support the previous interpretation.
- 2026-10-22 19:36–19:46 UTC — Implemented per-task durable correlation, dispatcher context restoration, row-specific telemetry navigation, focused tests, and narrower decompiler stage spans.
- About 2026-10-22 19:46–19:48 UTC — Ran `pnpm run dev:extension:real:ready` from the frontend checkout. It built the integrated extension/backend and opened the VS Code Extension Development Host against the main checkouts.
- 2026-10-22 19:48–19:56 UTC — Reviewed Grafana telemetry and backend source for event reads, project-context setup, and source publication. The new dev backend's startup log reported default/INFO logging rather than loading `.env` TRACE settings, so no `rpc-agent` runtime investigation was performed against it.
- 2026-10-22 19:59–20:02 UTC — Updated the runtime RPC API reference and execution report; reviewed the changed C++ tests and checked both repository diffs for whitespace errors.

## Implementation Details

- Added per-task `operation_id` and W3C `traceparent` columns to durable task rows, with a schema migration and compatibility handling for older rows in [`sqlite_task_queue.cppm`](../runtime/task_queue/sqlite_task_queue.cppm). Each newly inserted task owns an independent operation/trace root. Pending-task coalescing retains the pending row's identity, while work arriving after claim remains a distinct successor.
- Restored the task's persisted trace and logical operation identity before dispatching its handler in [`dispatcher.cppm`](../runtime/task_queue/dispatcher.cppm). Added explicit root-context creation, traceparent serialization, and explicit span termination in [`telemetry.cppm`](../observability/cpp/telemetry.cppm).
- Exposed the optional per-task `operationId` in task history and documented it in [`task_queue.cppm`](../runtime/rpc/service/task_queue.cppm) and [`API.md`](../runtime/rpc/API.md). Legacy rows without a recorded task identity remain unlinked until they are claimed and assigned an execution identity.
- Added a telemetry action to each frontend task-history row. It sends only the row's validated operation identity through the Webview host bridge, which opens the existing Observability Viewer. The button is disabled for legacy rows without a task operation ID. Relevant files are [`TaskQueueViewer.tsx`](../../re-vscode/webview/src/components/TaskQueueViewer.tsx), [`protocolBridge.ts`](../../re-vscode/extension/src/protocolBridge.ts), and [`analysisPanels.ts`](../../re-vscode/extension/src/analysisPanels.ts).
- Split the misleading, long-lived `decompiler.architecture.prepare` measurement from a new `decompiler.project_context.prepare` stage in [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm). Architecture selection now ends before project-backed symbol/type/prototype/function/flow provider setup, and the project-context stage ends before native architecture initialization and decompilation. This prevents provider reads and later decompilation work from being reported as architecture preparation.
- Added focused coverage for task identity across bulk enqueue/reopen and dispatcher execution in [`task_queue_runtime_tests.cppm`](../runtime/tests/task_queue_runtime_tests.cppm), context serialization in [`telemetry_tests.cppm`](../observability/cpp/tests/telemetry_tests.cppm), stage separation in [`decompiler_service_provider_tests.cppm`](../services/decompiler/tests/decompiler_service_provider_tests.cppm), and frontend row navigation/host validation in [`taskQueueViewer.test.tsx`](../../re-vscode/webview/tests/taskQueueViewer.test.tsx) and [`protocolBridge.test.ts`](../../re-vscode/extension/tests/protocolBridge.test.ts).

### Recent-run timing evidence

The sampled 2.397-second trace was concurrent and its spans overlap; their durations must not be added as if they were sequential wall time. It contained 13,279 spans and represents several active task operations, not the whole project run.

| Measured group in the sampled trace | Count | Sum of span durations | Maximum single span | Interpretation |
|---|---:|---:|---:|---|
| `task_queue.execute` | 4 | 2,133.8 ms | 931.0 ms | Four task executions overlapped across workers. |
| `task_queue.decompile_function` | 4 | 2,133.2 ms | 930.8 ms | The same task interval is represented at the decompilation layer; do not add it to queue execution. |
| `decompiler.request` | 5 | 1,097.0 ms | — | Several synchronous decompiler requests, including overlapping work. |
| Old `decompiler.architecture.prepare` | 5 | 716.2 ms | 234.2 ms | **Mis-scoped measurement:** the span remained open through project/provider setup and the rest of the decompile request. It did not isolate `.sla` loading. |
| `decompiler.architecture.initialize` | 5 | 52.0 ms | — | Closest available measurement for native architecture/decompiler construction in this trace; source shows it constructs the native `Decompiler` from selected architecture metadata and providers. |
| `source.function.task_publish` | 3 | 714.8 ms | 605.6 ms | Whole publication routine, not just filesystem writes. It includes state-lock coordination, artifact parsing/reconstruction, generated source/header construction, and two file writes. The trace cannot attribute the 605.6 ms to disk alone. |
| `event_store.read_events` | 209 | 393.6 ms | 8.29 ms | Many small event reads add measurable cumulative work. |
| `storage.sqlite_projection.query_snapshot` | 13 | 20.5 ms | 2.30 ms | Snapshot queries were small in this sample. |

There were 256 SQLite client spans in the same trace: `SELECT` 189 spans / 13.5 ms summed (maximum 0.408 ms), `COMMIT` 14 / 39.8 ms (maximum 6.0 ms), `PRAGMA` 26 / 16.8 ms (maximum 1.96 ms), and `BEGIN` 27 / 3.65 ms. These client-span totals overlap enclosing work and should not be added to event/projection/service spans. In this sample, individual SQL statements were short; repeated event reads and provider lookups were the more visible aggregate read cost. The separate successful queue-list trace also showed repeated per-row project queries, which is a candidate for reducing list-page overhead.

The old `architecture.prepare` name led to a misleading conclusion: it did not measure loading the compiled SLEIGH language specification. In this backend path, the measured work was architecture selection and provider setup; the native initialization span surrounded construction of the native decompiler object. The recent sample measured native initialization at about 52 ms summed across five spans, while the old 716 ms preparation measurement was inflated by its scope. The new split is validated by a service test, but no subsequent user-run trace was captured with the corrected boundaries in this task.

## Problems and Resolutions

- **Bulk operation identity was unsuitable for a row-level link.** All tasks inherited the caller's identity, so an operation filter could return sibling work. Each newly created durable task now starts an independent trace root and persists its operation ID plus parent span context. The dispatcher restores both before creating execution spans.
- **Legacy rows cannot be retroactively tied to their enqueue request.** A claimed row without task-level correlation is assigned a fresh execution operation ID; completed legacy rows without one have no telemetry button. This avoids inventing links to unrelated work.
- **Old architecture timing mixed unrelated work.** `architecture.prepare` stayed alive across provider reads and later native stages. Its lifetime now ends after architecture selection, and provider setup has its own stage. The prior run cannot be reinterpreted into exact substage durations after the fact.
- **Publication timing is not split in the old trace.** The source span covers lock coordination, rebuilding generated artifacts, and writing both `.cpp` and `.h` files. The trace proves the combined routine reached 605.6 ms for one task, but it does not prove file I/O itself was expensive. Separate publication substage timers were not added in this change.
- **The ready-mode backend did not load the configured TRACE settings.** Its startup telemetry record reported `default` logging configuration even though the checkout `.env` requests TRACE. Following the runtime-investigation instructions, no RPC-agent experiment was run against that process. The integrated ready session nevertheless built and opened successfully.
- **An initial frontend test run failed.** A fixture passed `undefined` into a defaulted optional argument, and the subsequent test timed out after the failed case left cleanup incomplete. The fixture now uses an explicit null sentinel and unmounts between cases; the focused retry passes.
- **A typecheck initially failed on VS Code's `Thenable`.** Its return value does not expose Promise `.catch`; the host callback now handles rejection through `.then(undefined, onRejected)`.
- **The first decompiler stage test asserted the wrong telemetry field.** Span outcomes store the general status while the result category is an attribute. The test now checks `recode.result`, and the focused rerun passes.
- **Minor command issues:** an initial Git status/diff was run from `C:\RE` instead of the repository root and returned “not a git repository” (2.5 s); rerunning from `C:\RE\re` succeeded. One `rg` search included a nonexistent `source` directory (2.1 s); rerunning against existing module directories produced the needed source location. Neither changed code or validation state.

## Validation

All checks were focused; the full backend suite and frontend E2E suite were not run.

| Command | Result | Duration / retries |
|---|---|---|
| `cmd /c build.bat observability --test` | Passed 1/1 test | 47.9 s initial run; 14.1 s after adding context/span coverage. |
| `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueue.*:RuntimeTaskQueueDispatcher.ExecutesClaimedHandlerAndPersistsItsResult` | Passed focused runtime queue/dispatcher cases | Two runs, approximately 60 s and 57.6 s including incremental builds; test execution 3.48 s and 2.93 s. |
| `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx` | Initial run failed; corrected retry passed 4/4 | 16.1 s failed run; 4.3 s passing run. |
| `pnpm --filter recode-vscode exec tsx --test tests/protocolBridge.test.ts` | Passed 9/9 | 12.7 s. |
| `pnpm typecheck` | First run failed on unsupported `Thenable.catch`; retry passed contracts, webview, and extension typechecks | Passing run 8.8 s; initial duration not captured. |
| `cmd /c build.bat decompiler --test --gtest_filter=DecompilerServiceProvider.PinsOneProjectQueryForAllRequestProviders` | First build succeeded but test assertion failed; incremental retry passed all 6 registered CTest entries in the selected mode, with the filter limiting actual test cases | About 70 s initial run; 9.1 s retry. |
| `pnpm run dev:extension:real:ready` from `C:\RE\re-vscode` | Integrated build succeeded and opened the Extension Development Host using the main backend/frontend checkouts | About 130 s. The command runner returned a session after its 30-second wait limit, so a small number of session waits were needed to observe completion. |
| `git diff --check` in `C:\RE\re` and `C:\RE\re-vscode` | Passed both repositories | Final check after API contract update. |

Grafana evidence was read from Tempo and Loki for the supplied operation and recent run. The supplied failed operation was an instruction-listing cache admission failure, not a Task Queue RPC timeout. No bearer tokens were recorded. The frontend ready-mode launch succeeded; no manual click-through was claimed because its backend started without TRACE logging and the extension session's RPC response was not used for the telemetry investigation.

## Performance and Process Reflection

- Total elapsed wall time from report creation to final review was about 30 minutes (19:31:55–20:02:15 UTC). The implementation and report did not use parallel agents or multiple worktrees.
- Measured focused build/test command time totaled about 5.0 minutes; the integrated ready build/open added about 2.2 minutes. This is cumulative command wall time, not extra time to be added to the total task duration. Investigation and implementation were interleaved; their individual durations were not timed separately. Based on timeline checkpoints, Grafana/source investigation took roughly 8–10 minutes and implementation/test repair roughly 7–9 minutes; these are estimates, not instrumented durations.
- Two frontend/backend commands required correction after actionable failures: frontend cleanup/fixture behavior and the decompiler test's result-field assertion. One typecheck needed a source fix for `Thenable` rejection handling. The first compile/test attempt caught each issue before final validation.
- The ready-mode build required several waits because the command wrapper caps a synchronous wait at 30 seconds. A longer synchronous timeout would reduce orchestration overhead if supported by the environment; otherwise one session wait after the initial result is the appropriate bounded pattern.
- A future performance pass should first enable TRACE in the launched backend process, then compare corrected per-stage spans on a full user run. If publication remains material, split its current combined span into mutex wait, artifact reconstruction, C++ write, and header write. For listing latency, inspect and reduce the repeated per-row entity/event lookups identified in the successful `taskQueue/list` trace.

## Final Outcome

- Implemented independent per-task telemetry identities and trace-context propagation, plus a per-row Task Queue action that opens the existing telemetry viewer for only that task. Updated the RPC API reference and added focused backend/frontend coverage.
- Corrected decompiler telemetry boundaries so architecture selection, project-context provider setup, and native architecture initialization can be distinguished in future traces.
- Determined from the recent sample that event reads contribute hundreds of milliseconds cumulatively, SQLite projection snapshots and individual SQL spans were comparatively small, and a source-publication invocation reached 605.6 ms for its complete lock/build/two-file-write routine. The old trace cannot assign that duration to file writing alone, nor recover the corrected provider-stage timing.
- The supplied opening error is explained by listing-cache admission failure in `instructions/get`; nearby queue status/history calls succeeded. Full test suites were intentionally not run because the task requested focused checks and the repository rules prohibit routine full-suite runs.
- Remaining limitation: collect a new TRACE-enabled user run with the corrected spans (and, if needed, publication substage timing) to give an exact breakdown for the same workload. No commits were requested or created.
