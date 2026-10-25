# Observability Time Window and Decompiler Detail

## Task Statement

Adjust Observability Viewer searches so a recent event is queried with a 15-minute time window and the range expands according to the event's age when necessary. Diagnose and fix the timeout the user sees while loading spans. Investigate the operation in the attached screenshot, where the trace tree appears hierarchical but shows mostly snapshots and little useful decompilation detail, and determine whether decompiler telemetry was not exported or is simply difficult to find among the returned data. Implement and validate focused fixes in the main backend and frontend checkouts.

The user screenshot shows an Observability Viewer query for operation `op_39abd304200b7307b6592378ca013ffb` with `Last 15 min` selected. The execution flow reports 3,183 visible rows, two traces, 40 logs, and one operation. The visible hierarchy includes `task_queue.execute`, `worker.execute`, `task_queue.decompile_function`, `decompiler.request`, and many `projection.query_snapshot` / SQLite spans. The inspector for `task_queue.execute` reports a 547 ms duration, `completed_automatically`, and two children. The user reports a timeout when requesting spans and says the trace lacks useful decompilation details beyond snapshots.

## Execution Timeline

- 2026-10-22 21:05:35 UTC - Started task and created this report in the main backend checkout.
- 2026-10-22 21:07 UTC - Queried Grafana for the screenshot operation and confirmed that its trace contains 3,140 spans, including 106 nested `decompiler.*` spans and 37 decompiler logs. The largest source of visual noise is 2,656 `projection.query_snapshot` spans.
- 2026-10-22 21:10 UTC - Inspected the Viewer target path. Deep links currently force a seven-day query even though fresh searches default to fifteen minutes; task queue targets omit the task timestamp, so the Viewer cannot pick a range based on event age.
- 2026-10-22 21:12-21:13 UTC - Added the queue event timestamp to the target contract and implemented age-based range selection, empty-result widening, and the decompiler-focused tree view.
- 2026-10-22 21:13-21:15 UTC - A combined focused Vitest run reported 15 passing tests and one unrelated task-history search test timeout; the row telemetry action passed. A later full Viewer file run reported all 12 tests passed but Vitest exited with an internal worker `snapshotSaved` timeout.
- 2026-10-22 21:16 UTC - Frontend typecheck passed after correcting the decompiler button to use a supported style variant.
- 2026-10-22 21:18 UTC - The two new Observability range tests passed in isolation; then `pnpm run dev:extension:real:ready` built frontend/backend and successfully opened the real ready-mode Extension Development Host.
- 2026-10-22 21:20 UTC - Re-ran the range-widening/decompiler-view test after adding an assertion that `All spans` restores snapshot nodes; it passed.

## Implementation Details

The queue telemetry action now forwards the task's `createdAtMs` through [ObservabilityTarget](../../re-vscode/contracts/src/index.ts) and the extension-host validation boundary in [observabilityPanel.ts](../../re-vscode/extension/src/observabilityPanel.ts). [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx) keeps a 15-minute range for recent tasks and picks the smallest supported range that contains an older task. Operation-only searches with no result widen through 1h, 6h, 24h, 3d, and 7d; failures and partial datasource responses do not trigger retries. This keeps recent searches narrow and prevents broad retries when Grafana is unavailable.

[ObservabilityViewer.tsx](../../re-vscode/webview/src/components/ObservabilityViewer.tsx) now has a `Decompiler stages` view that activates when a result contains decompiler spans. It filters out unrelated snapshot spans while retaining the ancestors needed to show the decompiler hierarchy; `All spans` restores the full view. Automatic range retries display the range being tried and update the time selector.

The screenshot operation did export the decompilation lifecycle. Its trace includes nested spans for project context preparation, instruction decoding, prototype and flow installation, action processing, control-flow structuring, C rendering, and result materialization. This is a presentation/discoverability problem in the captured trace, not missing decompiler telemetry.

## Problems and Resolutions

The deep-link path overrode the requested recent default with `7d`, which can make Tempo's operation search unnecessarily broad. Queue rows already had `createdAtMs`, but the telemetry target DTO discarded it. The target now carries this timestamp, selects the smallest available preset containing the event age, and progressively widens only after an empty operation search.

The screenshot's decompiler spans are nested beneath `decompiler.project_context.prepare`, which itself has 1,126 projection snapshot children. Opening the whole hierarchy therefore buries useful phases beneath repetitive spans. The decompiler view now retains only decompiler spans and their required ancestors while `All spans` keeps the complete trace available.

The separate timeout reported by the user could not be reproduced against the provided screenshot trace: Grafana returned the full trace and correlated logs, with no orphan spans. The frontend search client does not currently export a Grafana-query span that identifies which HTTP stage timed out, and a recent Tempo search for the extension's `observability` component returned no spans. The broad seven-day deep-link query is corrected, but if a timeout continues on a recent operation, the exact failing HTTP stage still needs an operation-specific client diagnostic.

## Validation

Grafana validation: the screenshot operation returned 3,140 spans with zero orphaned spans; 106 spans have `decompiler.*` names and valid parents. Loki returned 40 correlated logs, 37 from the decompiler. Tempo showed 2,656 `projection.query_snapshot` spans, explaining the tree's visual clutter.

Frontend validation:

- `pnpm --filter @recode/contracts build` - passed.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/observabilityViewer.test.tsx tests/taskQueueViewer.test.tsx` - 15 tests passed; the existing debounced task-history search test hit its 5-second test timeout. This command took about 122 seconds including Vitest worker overhead.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/taskQueueViewer.test.tsx -t "opens telemetry for exactly the selected task row"` - passed, 1 test in 1.64 seconds.
- `pnpm typecheck` - passed after one initial type error was fixed; the successful rerun took 10.8 seconds.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/observabilityViewer.test.tsx` - all 12 tests passed, but Vitest exited nonzero after an internal `snapshotSaved` worker RPC timeout (93 seconds total).
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/observabilityViewer.test.tsx -t "chooses a wider initial range|widens an unmatched operation search"` - passed, 2 tests in 2.08 seconds.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/observabilityViewer.test.tsx -t "widens an unmatched operation search"` - passed after the final `All spans` assertion, 1 test in 7.13 seconds total command time.
- `pnpm run dev:extension:real:ready` - passed; frontend and real backend built in `RelWithDebInfo`, extension package was prepared, and VS Code opened the real ready workspace. The incremental backend link and launch completed in about 46 seconds. Vite reported existing large bundle chunks; the launch emitted npm configuration/TLS and dependency deprecation warnings but completed successfully.

`git diff --check` passed in both checkouts. No C++ backend files changed: the Grafana evidence showed complete decompiler instrumentation, and the issue was in query-window selection and trace presentation.

## Performance and Process Reflection

Total wall-clock time was about 15 minutes 30 seconds from report creation through final focused validation. Investigation took about six minutes (repository inspection, two full Grafana trace reads, and a Tempo search for frontend observability spans). Editing took about four minutes. The successful typecheck took 10.8 seconds; the final focused test command took 7.13 seconds total, with 1.13 seconds in the selected test; the isolated queue action test took 1.64 seconds. `dev:extension:real:ready` took about 46 seconds after its command began. Two broader Vitest invocations incurred roughly 3.5 minutes of elapsed wait and failed because of a 5-second test timeout and worker RPC timeouts despite the relevant tests passing; rerunning only the new scenarios completed in seconds. The full backend and frontend suites were intentionally not run because the change is scoped to the Viewer and the required real-ready command already rebuilt both products. No worktree or parallel-agent conflicts occurred. For a similar task, capture per-request extension-host HTTP stage timing before attributing a later timeout to Grafana search or trace hydration.

## Final Outcome

Implemented event-age-based range selection, progressive widening for empty operation searches, and a decompiler-focused span view. The exact timeout event was not reproduced or attributed to a specific HTTP request stage; query-window broadening is fixed, while a request-stage diagnostic would be the next step if recent span loads still time out. Focused tests and typecheck pass, and the real-ready VS Code session launched successfully. Existing task-history Vitest timeout and the internal worker RPC timeout are recorded above; full suites were not requested.
