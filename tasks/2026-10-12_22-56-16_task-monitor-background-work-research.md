# TaskMonitor and Background Task Architecture Research

## Task Statement

Research the ReCode backend and VS Code frontend to recommend how best to integrate a general-purpose TaskMonitor concept inspired by Ghidra. The target is one shared interface for background work across components, with progress feedback and a dedicated frontend component for monitoring tasks. The research must consider existing asynchronous work such as decompilation through the worker pool and analyzers that report progress to the frontend, while recognizing that analyzers may be rerun later and must not block normal ReCode use. It must also address large low-priority refresh work such as redecompiling approximately 1,000 affected functions after a parameter-type change, as well as future analytical subsystems and agent-like workflows. The report must make the case for its recommendations in detail and emphasize background execution rather than asynchrony alone.

## Execution Timeline

- 2026-10-12 22:56:16 UTC: Created this report before beginning research.
- 2026-10-12 22:56-22:59 UTC: Mapped backend worker, analysis, RPC, and project-session lifecycles; located the frontend checkout with the repository path script.
- 2026-10-12 22:59-23:01 UTC: Inspected the existing analyzer progress UI, extension-host notification bridge, generated-source background worker, and Ghidra TaskMonitor / task-manager sources.
- 2026-10-12 23:01-23:06 UTC (estimated): Consolidated findings into the recommended task service, RPC contract, scheduling rules, UI model, migration phases, and validation plan; checked report references.
- No product-code implementation was requested or made.

## Implementation Details

### Recommendation

Introduce a backend-owned task lifecycle service that is independent from any one feature. It should connect four distinct responsibilities:

1. A **TaskMonitor or TaskContext** supplied to feature code for cancellation checks, phase/message updates, and determinate or indeterminate progress.
2. A **TaskManager and registry** that admit work, assign a stable task ID, own status and cancellation, retain a bounded snapshot, and notify observers.
3. The existing **WorkerPool** (or a bounded orchestration lane where a job must fan out into that same pool) for resource scheduling and priority.
4. A frontend **Task Monitor view** that lists tasks across features and presents generic progress plus feature-specific detail.

TaskMonitor is the work-reporting and cooperative-cancellation contract. It is not the scheduler, the task registry, or the UI. ReCode should follow that separation from Ghidra while using its own project revisions, worker pool, RPC, extension-host bridge, and React webview.

The most important first change is to make long-running task starts return after admission. A request that starts analysis or project-wide refresh work should return a task ID and queued/running snapshot; the backend task continues independently. The ordinary RPC loop and normal UI remain available. This is different from merely returning a future to a caller that still waits for it or showing a progress notification while the request remains occupied.

### Findings in the current ReCode architecture

| Area | Current evidence | Consequence for a unified task model |
|---|---|---|
| Worker pool | [Runtime Workers README](../runtime/workers/README.md), [WorkerPool](../runtime/workers/worker_pool.cppm), [core operation contracts](../core/contracts/operation.cppm) | A runtime-owned bounded pool already orders queued work by priority, exposes a shared-future Task, and propagates cancellation/status through OperationControl. WorkPriority has interactive, analysis, and background levels. Lower numeric values are more urgent. The pool does not retain a user-facing task record, title, task ID, queryable progress snapshot, or subscription. |
| Worker progress channel | [ProgressChannel](../runtime/workers/progress.cppm) | It carries completed/total/phase updates in a bounded local queue, dropping the oldest update when full. A production-code search found no callers outside its own module. It is a useful low-level building block, but it is not connected to task identity, RPC, or frontend state. |
| Analyzer progress | [Analyzer progress DTOs](../services/analyzers/shared/src/analyzer_types.cppm), [analyzer manager](../services/analyzers/shared/src/analyzer_manager.cppm), [analysis RPC adapter](../runtime/rpc/service/analysis.cppm) | The analyzer manager already produces useful full snapshots: phase, message, per-analyzer state, counts, elapsed time, event/address metrics, and artifact deltas. This is a feature-specific progress contract, not a common task contract. The in-progress analyzer has no true percentage because its internal work fraction is unknown; the UI estimates only from resolved analyzer stages. That honesty should be preserved in a generic monitor. |
| Analyzer cancellation | [Analyzer cancellation token](../services/analyzers/shared/src/analyzer_cancellation_token.cppm) and [core operation contract](../core/contracts/operation.cppm) | There are two cancellation shapes today. Worker operations use a read-only shared CancellationToken observed by a worker and an OperationControl that can request cancellation. The analyzer layer has its own mutable token with cancel/reset and AutoAnalysisManager::cancel(). A unified monitor must bridge these deliberately; adding a third unrelated cancellation flag would make cancel state unreliable. |
| Analysis start lifecycle | [AnalysisRpcService](../runtime/rpc/service/analysis.cppm), [BackendService analysis_start](../runtime/rpc/backend_service.cppm), [RPC API](../runtime/rpc/API.md) | analysis/start currently invokes the analyzer pipeline inline, streams analysis/progress while the request is active, and returns a completed result only after work ends. The extension communicates with the real backend through stdio. The stdio Server reads and dispatches requests in one loop, so a long handler also occupies that request path. Progress notification does not by itself make this operation background work. |
| Analyzer UI | [WorkspaceGate](../../re-vscode/webview/src/components/WorkspaceGate.tsx), [AnalysisProgressMonitor](../../re-vscode/webview/src/components/AnalysisProgressMonitor.tsx), [App](../../re-vscode/webview/src/components/App.tsx) | While analysis is running, WorkspaceGate selects a lifecycle-only branch instead of the normal workspace children and displays progress in a fixed aria-modal dialog. Closing the dialog hides it but does not cancel the analysis. This is a useful run-details UI, but it is not a persistent cross-feature task monitor and does not let the user continue using the ordinary workspace. |
| Frontend notification bridge | [BackendClient](../../re-vscode/extension/src/backendClient.ts), [GlobalSearchViewProvider](../../re-vscode/extension/src/globalSearchView.ts), [webview RPC client](../../re-vscode/webview/src/lib/rpcClient.ts) | The extension host validates analysis/progress, remembers the latest analysis snapshot, and replays it to lifecycle webviews after their ready handshake. This is good infrastructure to generalize: keep task state and notification routing in the extension host, not solely in a mounted React component. |
| Existing generated-source job | [BackendService source-tree implementation](../runtime/rpc/backend_service.cppm), [RPC API](../runtime/rpc/API.md), [GeneratedSourceController](../../re-vscode/extension/src/generatedSource.ts) | Project source generation is already truly background work. It starts a dedicated coordinator jthread, decompiles in bounded waves of two at background priority, writes each result as it finishes, and uses a generation epoch and stop token to discard stale work after project changes. source/tree/status exposes queued/running/complete/partial and counts. The extension host polls at 1.5-second intervals and reconciles generated files. This is a second, separate task lifecycle rather than part of the analyzer monitor. |
| Automatic analysis | [ProjectSession](../runtime/project/project_session.cppm) | Post-commit analyzer deltas already run through the shared WorkerPool at background priority. Their trigger mailbox is bounded, overflow promotes to a full refresh, and the worker drains a finite number of waves before rescheduling. This demonstrates that ReCode already needs independently managed background analysis, but it has no common task ID or frontend snapshot. |
| Batch decompilation | [ProjectSession::decompile_batch](../runtime/project/project_session.cppm), [ProjectFacade](../runtime/api/project_facade.cppm), [project tests](../runtime/project/tests/project_tests.cppm) | ReCode already supports bounded decompilation waves, consumes each wave in input order, and avoids retaining all project results at once. The API waits for each wave and the returned tasks. This is useful for bulk refresh, but it is an orchestration method, not a user-visible background task. |
| Current re-decompilation API | [RPC API: prototype and source mutations](../runtime/rpc/API.md) | function/prototype/set updates one function signature; source/refreshEntity regenerates one selected function; mapped local type edits synchronously regenerate that affected function. I found no general RPC contract that computes a project-wide affected-function closure and refreshes it as one task. TaskMonitor cannot provide that dependency calculation; the impact set and revision policy remain feature work. |
| Runtime ownership | [RuntimeCore](../runtime/project/runtime_core.cppm) | RuntimeCore owns the process-wide WorkerPool, event bus, and project manager. It is the natural lifecycle boundary for a process-wide TaskManager/registry with task records scoped to ProjectId. ProjectSession and BackendService would submit through that service rather than invent separate registries. |

A critical scheduling constraint follows from the batch implementation: do not occupy a WorkerPool worker with a coordinator that synchronously calls decompile_batch(), because decompile_batch() submits child work to the same pool and waits for it. With a one-worker pool this deadlocks; with a small pool it consumes a worker while waiting. Run such coordinators on a bounded orchestration lane outside the child pool, or convert the coordinator to non-blocking continuations. Do not create one unbounded std::jthread per requested task.

The current WorkerPool chooses the highest-priority queued item when a worker becomes free. That is useful for yielding between function jobs, but it is not preemption: a function already executing continues. Strict priority also has no aging in the inspected scheduler, so sustained interactive work could indefinitely postpone background work. A TaskManager should surface queue state and admission failure, cap background fan-out, keep work in small cancellable units, and later add an explicit fairness policy if telemetry shows starvation.

### What to take from Ghidra

The original sources were inspected under GHIDRA_SOURCE_DIR:

- Ghidra/Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java
- Ghidra/Framework/Docking/src/main/java/ghidra/util/task/TaskMonitorComponent.java
- Ghidra/Framework/Project/src/main/java/ghidra/framework/plugintool/mgr/ToolTaskManager.java
- Ghidra/Framework/Project/src/main/java/ghidra/framework/plugintool/mgr/BackgroundCommandTask.java
- Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java

TaskMonitor defines progress and control rather than launching a background thread. It supports cancellation checks, a message, a current value and maximum, increments, determinate/indeterminate mode, and cancellation listeners/button enablement. ToolTaskManager and BackgroundCommandTask own execution: background commands run outside the Swing event thread, the manager tracks pending/current work, exposes a monitor in the tool status area, supports cancellation and queued follow-on work, and merges mergeable queued commands. BackgroundCommandTask wraps work that mutates a DomainObject in a transaction and handles commit/rollback outcomes. AutoAnalysisManager accepts TaskMonitor while dispatching prioritized analyzer work.

The relevant design lesson is to keep the monitor contract separate from execution and UI. ReCode should not copy Ghidra's Swing status component, modal task dialog, Java thread priority, or DomainObject transaction mechanics. ReCode's equivalents are the TaskManager, bounded WorkerPool/orchestration lane, ProjectSession commit lane, revision-aware publication, RPC notifications, and VS Code view. Ghidra's TaskMonitor is cooperative: the task code still has to check cancellation and report useful progress. The ReCode decompiler and analyzer paths must do the same.

One small reference discrepancy was observed: analyzer_cancellation_token.cppm points to Ghidra/Framework/Project/src/main/java/ghidra/framework/TaskMonitor.java, but the inspected TaskMonitor interface is under Framework/Utility at ghidra/util/task/TaskMonitor.java. Correct that source reference when the analyzer cancellation adapter or its port documentation is next updated.

### Recommended backend design

#### 1. Separate task reporting, execution, and task state

Use these responsibilities and names consistently:

- **TaskContext / TaskMonitor**: per-execution interface passed to feature code. It provides a read-only cancellation token, phase/message updates, and optional progress counts/unit. Feature code can report progress without knowing RPC or UI.
- **TaskManager**: start/admit, request cancellation, coordinate completion, attach telemetry context, and own the registry. It wraps/reuses Task or OperationControl rather than replacing WorkerPool futures.
- **TaskRegistry**: bounded current and recent task snapshots, monotonically increasing update sequence, and observer notifications. It is in-memory for the first version; it does not persist executable jobs.
- **WorkerPool**: continues to decide where CPU work runs and how priorities/backpressure are applied. It is an executor, not the source of task truth.

Put task contracts at the core/runtime boundary so analyzers and other services can report progress without importing VS Code or JSON-RPC. Put the manager/registry beside runtime worker infrastructure and own it from RuntimeCore, because that is already process-wide and closes projects before shutting down the pool.

Feature methods continue to own work-specific validation, impact selection, idempotency, commit semantics, and useful details. The manager owns generic lifecycle. Do not expose a universal client command that can invoke arbitrary task kinds; feature RPCs remain the authorized entry points.

#### 2. Define a stable, truthful task snapshot

The base snapshot should cover identity, lifecycle, scheduling and display, while a versioned tagged details payload preserves feature-specific data.

~~~json
{
  "taskId": "task_...",
  "projectId": "project...",
  "kind": "decompilation.refresh",
  "title": "Refresh affected function outputs",
  "status": "running",
  "priority": "background",
  "phase": { "id": "decompiling", "message": "Updating generated function output" },
  "progress": { "mode": "determinate", "completed": 327, "total": 1000, "unit": "functions" },
  "createdAt": "...",
  "startedAt": "...",
  "updatedAt": "...",
  "canCancel": true,
  "parentTaskId": null,
  "operationId": "op_...",
  "sequence": 18,
  "details": { "schema": "decompilation.refresh.v1", "succeeded": 322, "failed": 5 }
}
~~~

Recommended lifecycle states are queued, running, cancel-requested, completed, partial, failed, cancelled, and superseded. A task is either admitted or rejected; queue-full rejection should be returned clearly and must not look like accepted background work. Use a separate TaskId for the monitor entity. Keep operationId and traceId for telemetry correlation; they describe request/trace context and should not be overloaded as retained task identity.

Progress should have an explicit mode: determinate, indeterminate, or unavailable. Send completed/total and unit only when the work can count them. Preserve phase/message when a percentage is unknown. Do not invent a percentage for an active analyzer or an agent task that cannot estimate its remaining work. Keep generic text and errors bounded and sanitized. Avoid raw binary data and high-cardinality task details in telemetry.

Retain active task snapshots and a small recent terminal history in memory with a configured TTL/capacity. The manager cannot resume arbitrary C++ closures after a process restart. If later workflows need restart recovery, persist task intent/progress separately and define idempotent replay semantics first; do not imply that an in-memory task continues after VS Code or the backend exits.

#### 3. Keep task IDs, RPC starts, and telemetry operations distinct

Feature RPCs start tasks; generic RPC methods inspect and control them:

- A feature-specific start or mutation method validates and admits work, then returns the accepted task ID and initial snapshot immediately.
- task/list returns active tasks plus a bounded recent history. It should include a registry snapshot version so the caller can reconcile notification gaps.
- task/get returns one current snapshot.
- task/cancel requests cooperative cancellation and returns the updated snapshot. It does not promise that an in-flight decompiler stops instantly.
- task/changed sends a complete current snapshot with a per-task sequence. Full snapshots make replay and resynchronization safer than requiring the UI to reconstruct a long delta chain.

The extension host subscribes to task/changed and retains the latest registry state. Each Task Monitor webview requests task/list after its ready handshake, merges later notifications by sequence, and requests a fresh snapshot if it detects a gap or reconnects. This combines push updates on the local stdio connection with query-based recovery. The current RPC documentation says HTTP callers receive final request/response results rather than stdio notifications, so list/get/cancel must remain useful without push; add an HTTP event stream only if a future client needs it.

Do not call the generic task API from the frontend to launch a kind string supplied by a client. analysis/start, source refresh, and future mutation APIs should start only validated feature tasks and return their task ID.

#### 4. Enforce background semantics

A task counts as background only when its lifecycle and resource behavior meet these conditions:

1. The initiating RPC accepts or rejects quickly and does not wait for task completion.
2. The request/response loop is free to handle normal queries and new commands.
3. The task has a bounded queue slot, an explicit priority and visible queued/running state.
4. The work does not hold a global request or project mutex while doing expensive computation. ProjectSession's analysis coordinator already has a commit lane that it releases during analyzer computation and reacquires for publishing; preserve this boundary.
5. Long batches check cancellation between units, stop enqueueing after cancellation, and drain already-started child work safely. Cancellation is a request, not forced thread termination.
6. Writes use the project revision/commit lane. A task started for an older source/projection revision must not overwrite newer work; mark it superseded or schedule a coalesced refresh for the current revision.
7. Project close requests cancellation for project-scoped jobs, invalidates their publication epoch, and drains work before destroying project state.
8. Background CPU work leaves capacity for interactive work. Cap background fan-out and let higher-priority work enter between short units. Queued priority cannot preempt a long-running decompilation already occupying a worker.
9. Progress updates are coalesced to a modest cadence (for example, at most 4 updates per second per task) while the registry always retains the latest snapshot. This is enough for a progress bar and avoids one notification for every low-level operation.
10. Repeated requests for the same project/revision may join or coalesce into one task. Newer revisions should supersede obsolete work rather than create an unbounded duplicate queue.

These requirements explain why asynchronous submission alone is insufficient. A future-backed RPC that still calls wait/get, a UI modal that hides the project, or a low-priority queue that consumes every worker is not yet a usable background task.

### Applying the model to the requested workloads

#### Re-running analyzers

Change analysis start to admit a project-scoped task and return immediately. Keep the existing selected-profile validation. The task manager passes a cancellation adapter and progress sink into the analysis coordinator. Translate coarse phase/message/count data to the generic snapshot and retain the existing per-analyzer ledger as analysis-specific details.

ProjectSession's one-analysis-at-a-time guard and commit lane remain authoritative. Do not permit two analyzer runs to publish concurrently simply because both have task IDs. If a run is already active, return its task ID for an identical request or return a clear conflict for a non-mergeable profile. A later run starts a new task when the session is available.

The current analysis path has a useful foundation: ProjectSession explicitly releases its mutex while the coordinator performs native and legacy analysis, and reacquires the lane for commit. The main obstacles are that AnalysisRpcService::start still calls it inline, the stdio request loop waits for that handler, and WorkspaceGate replaces the regular workspace branch while it runs. Background conversion must address all three; changing only the dialog will not make the RPC path free.

For compatibility, decide deliberately whether to make analysis/start return an accepted task snapshot or add a new analysis/submit method during migration. The current API contract promises a completed AnalysisResult with final events. If any external client relies on that, retain a synchronous compatibility method or version the new response rather than silently changing the meaning of analysis/start. The ReCode frontend can move to the accepted-task contract and read terminal details from the task snapshot.

#### Refreshing about 1,000 affected functions

After the type/prototype edit commits, compute or receive the stable affected-function set and source revision. Return the mutation result plus a task ID for the project-wide refresh. The task owns one aggregate row, not 1,000 top-level UI rows.

Run bounded waves through existing decompilation operations at background priority. Report counts such as 327/1000 functions and succeeded/failed counts; publish each completed artifact through the established source-file update path rather than returning 1,000 decompilation bodies to the frontend. Preserve the useful bounded-wave behavior in ProjectSession::decompile_batch, but add parent cancellation and progress reporting. A cancel request should stop new submissions, cancel not-yet-started child tasks when possible, drain in-flight work, and discard stale results safely.

The existing type and prototype APIs are single-entity contracts; they do not currently define transitive impact discovery. Implement that as a separate dependency/index query and revision policy. For repeated edits, use a coalescing key like project + refresh kind + target revision; do not allow one stale 1,000-function pass per keystroke.

If the user opens one of these functions during refresh, the interactive decompilation should be scheduled at interactive priority and use the latest committed signature. The user should not need to wait for the bulk pass to finish. If a function is already in a background wave, define whether the interactive request joins that result or supersedes it; never publish an old-signature result over the fresh output.

#### Existing source generation and automatic analysis

Migrate the source-generation jthread/status-polling pair as an early compatibility exercise. Its generation epoch, two-function wave, low priority, and per-function failure summary are valuable behavior to preserve. Replace the bespoke lifecycle record with a TaskSnapshot while leaving source artifact generation in the source service. The extension can still react to file watchers for individual files, but the task monitor should own status and progress.

Register the post-commit automatic analysis drain as one internal/visible task per project or one coalesced task with wave counts. Keep its bounded trigger mailbox and retry rules. Internal maintenance can have a visibility policy such as hidden-unless-long-running, but it should still share cancellation, telemetry, task identity, and close behavior.

### Recommended frontend component

Add a dedicated **Task Monitor** webview view alongside Global Search inside the existing ReCode activity-bar container. The current extension contributes Global Search as a WebviewView and already has retained editor-panel infrastructure; a sibling monitor view uses familiar extension-host and webview patterns while staying available when the analyzer dialog or another panel is closed. Add a small status-bar summary with active/queued counts that opens the view. Keep operation/trace ID copy actions available in task details.

The React view should have:

- A compact summary: running, queued, failed/recent counts.
- Grouped sections for Running, Queued, and Recent, with filters by project/kind/status if volume grows.
- One row per user-meaningful task or parent job. Show title, feature, priority, phase, elapsed time, and progress. For determinate work, show a bar and exact counts; for unknown work, show an indeterminate bar plus the latest useful message.
- A cancel action only when the backend says canCancel. After click, show cancel-requested until the task actually reaches cancelled/completed/failed.
- Expandable details. Reuse the analyzer ledger and AnalysisCompletionSummary as an analyzer-specific detail renderer. Add decompilation refresh details as an aggregate count/failure view. Let future task kinds register a renderer by versioned details schema.
- Clear empty state, keyboard navigation, aria-live announcements for meaningful state changes, reduced-motion support, and no modal overlay over the editing workspace.
- A bounded completed-history section. Clear/dismiss is a view-retention operation and must not cancel or alter project data.
- Parent/child presentation for future agent-like workflows. Collapse internal child operations by default and avoid rendering one row per function or token.

Keep the display contract generic, but do not flatten meaningful feature information. The analyzer ledger, failed-function sample, and agent subtask tree are details owned by their feature. Task Monitor should summarize and drill down, not absorb each feature's business semantics into the common base DTO.

The current [extension contribution manifest](../../re-vscode/extension/package.json) declares one ReCode sidebar webview view named Global Search, and [GlobalSearchViewProvider](../../re-vscode/extension/src/globalSearchView.ts) already owns a host-side notification subscription and Webview ready/replay flow. This is a practical base for a new view and shared task-state provider. Do not make a single React dialog the task source of truth; it unmounts and is hidden independently of backend lifetime.

### Suggested architecture and lifecycle

~~~mermaid
flowchart LR
  Feature["Analysis / source refresh / future agent"]
  Feature --> Context["TaskContext: progress + cancellation"]
  Context --> Manager["TaskManager + bounded TaskRegistry"]
  Manager --> Pool["WorkerPool / bounded orchestration lane"]
  Pool --> Feature
  Manager --> RPC["task/list, task/get, task/cancel"]
  Manager --> Notify["task/changed full snapshots"]
  Notify --> Host["VS Code extension host state"]
  RPC --> Host
  Host --> View["Task Monitor webview"]
  Host --> Status["Status bar count and open action"]
~~~

~~~mermaid
sequenceDiagram
  participant UI as Feature UI
  participant RPC as RPC Server
  participant TM as TaskManager
  participant Work as Feature worker
  participant Host as Extension host
  participant View as Task Monitor
  UI->>RPC: analysis/start or feature mutation
  RPC->>TM: validate and admit task
  TM-->>RPC: taskId + queued snapshot
  RPC-->>UI: accepted response; request returns
  TM-->>Host: task/changed queued/running snapshots
  TM->>Work: execute with TaskContext
  Work-->>TM: phase/progress/result
  TM-->>Host: coalesced task/changed snapshots
  View->>RPC: task/list after ready/reconnect
  RPC-->>View: active + recent snapshot
  View->>RPC: task/cancel(taskId)
  RPC->>TM: request cooperative cancellation
~~~

### Phased implementation plan

1. **Contract and lifecycle groundwork.** Define TaskId, TaskSnapshot, status/progress mode, cancellation context, bounded retention, progress coalescing, task ownership, and project-close behavior. Add focused backend contract tests, especially queue admission, sequence ordering, cancellation, and terminal retention.
2. **RPC and frontend bridge.** Add feature-task start responses plus task/list, task/get, task/cancel, and task/changed. Extend API.md and TypeScript contracts. Make list/get authoritative and notifications an optimization; use snapshot replay after view ready.
3. **Frontend monitor.** Add the Task Monitor view, task store, status-bar shortcut, generic row/progress, cancel flow, and analyzer detail renderer. Change analyzer selection to submit then close/return control instead of holding a modal over the workspace.
4. **Migrate an existing background job.** Move generated-source generation from its private jthread/status polling lifecycle to the registry while keeping its source-specific generation logic and stale-epoch safeguards.
5. **Make analyzer runs background tasks.** Start selected profiles through the manager, adapt native snapshots and cancellation, keep the existing single-analysis/commit-lane rules, and move final events into retained task details. Preserve a synchronous compatibility API if needed.
6. **Add bulk re-decompilation.** Define affected-function discovery/revision semantics, build a bounded cancellable coordinator outside the WorkerPool child lane, throttle progress, and coalesce duplicate invalidations. Check worker_count=1 explicitly to prevent nested-pool deadlocks.
7. **Unify other long workflows.** Register automatic delta drains and future heavy subsystems; add optional parent/child tasks for agent-like runs only when there is actual user value.

### Main design risks and decisions still needed

- **Impact set:** Which dependents of a changed prototype/type must be re-decompiled, and where the reverse dependency query lives, is not answered by current TaskMonitor or task code.
- **Stale publication:** Define whether task results are discarded, partially published, or superseded when the project/source revision changes mid-run.
- **Cancellation depth:** decompile_batch currently has no parent task cancellation parameter. Add safe propagation to child tasks and drain them before marking the parent terminal.
- **Worker responsiveness:** Priority only orders queued jobs. Decide a background concurrency cap/reserved interactive capacity and a fairness policy; background work cannot preempt an in-flight decompiler.
- **Analysis semantics:** Current analysis/start returns a completed result. Decide whether it changes to acceptance semantics, gets a new submit method, or retains a sync compatibility path.
- **Persistence:** First version should be explicitly process-local. If task history must survive backend restart, define persisted job records, replay safety, and interrupted-task semantics separately.
- **Transport:** stdio can deliver task/changed. HTTP currently does not stream progress notifications; snapshots still work, but remote push would need a separate transport.
- **Task visibility:** Some short/internal jobs should not create distracting rows. Define a visibility threshold and keep one aggregate task for bulk work.
- **Project compatibility:** Keep project mutation serialized through the existing commit lane and use revision/epoch guards. A monitor must never imply that a task succeeded before its artifacts are committed.

## Problems and Resolutions

- The first guessed Ghidra TaskMonitor path under Framework/Project did not exist. A focused search located the actual interface at Framework/Utility/src/main/java/ghidra/util/task/TaskMonitor.java; the comparison uses the actual source.
- An initial frontend symbol query assumed a root src directory. Frontend sources are split between extension/src and webview/src; subsequent searches targeted those directories.
- One backend lookup used a non-existent runtime/runtime_core.cppm path. A repository file search located runtime/project/runtime_core.cppm.
- One source search ran from the backend checkout while naming frontend contracts. It was rerun from the frontend checkout.
- A broad recursive Ghidra search produced more than 2 MB of truncated output and took about 6.4 seconds. It was replaced with narrow searches in Utility, Docking, Project, and Features/Base. No project state was changed by these searches.
- Two report-writing attempts used unavailable base64 helpers in the JavaScript tool runtime; both stopped before writing. A single oversized Windows process command was also rejected with OS error 206 after about 0.3 seconds. The report was then written successfully in bounded 8,000-character chunks (about 2.1 seconds total).
- No architectural issue was left unresolved in the report itself. Open product decisions and implementation risks are listed above.

## Validation

- Ran .\scripts\show_project_paths.bat once (0.11 seconds): Backend C:\RE\re and Frontend C:\RE\re-vscode.
- Ran rg -n "ProgressChannel|ProgressUpdate" runtime services --glob '*.cppm' once from the backend checkout (0.24 seconds); only the ProgressChannel module was found.
- Ran rg -n "source/tree/status|source/tree" extension\src webview\src contracts\src once from the frontend checkout (0.23 seconds); confirmed the typed route and GeneratedSourceController polling path.
- Ran the repository-relative Markdown link resolver once (0.14 seconds); all 32 links resolved.
- Read-only source inspection covered the listed backend and frontend modules, RPC API, worker/task contracts, existing batch decompilation and source-generation paths, and original Ghidra TaskMonitor/ToolTaskManager sources under GHIDRA_SOURCE_DIR.
- Checked the exact generated-source status route and confirmed the extension polls source/tree/status from GeneratedSourceController.
- Checked for production references to ProgressChannel; only its own module was found in runtime and services.
- Manually checked repository-relative links in this report after writing it.
- No build or test was run: this was a research/report task with no executable-code changes, and the user did not request test or build validation. Existing relevant test surfaces are [backend analyzer progress integration tests](../runtime/rpc/tests/backend_service_integration_tests.cppm), [project batch decompilation tests](../runtime/project/tests/project_tests.cppm), and [frontend analysis monitor tests](../../re-vscode/webview/tests/analysisProgressMonitor.test.tsx).

## Performance and Process Reflection

- Total wall-clock duration: approximately 10 minutes, from 2026-10-12 22:56:16 UTC to 2026-10-12 23:06 UTC, measured with the tool clock.
- Investigation and source reading: approximately 6 minutes. Report synthesis/editing: approximately 2 minutes. Command execution: approximately 20 seconds of aggregate reported tool wall time; parallel queries overlap, so this is not an additive wall duration. Waiting on tools: under 15 seconds total; all commands were synchronous and no polling or sleeps were used.
- Builds and tests: none run (zero runs, zero duration). A focused test/build was not relevant because no product code changed. No full-project validation was run.
- Tooling time lost: approximately 10 seconds to one over-broad Ghidra scan, several incorrect exploratory paths, two unavailable JavaScript encoding helpers, and one Windows command-line length limit (about 0.3 seconds for the rejected command). The report payload was split into 8,000-character writes. The actual source locations were identified and all research continued successfully.
- No agents or separate worktrees were used, and there were no merge, rebase, or shared-file conflicts.
- A similar task would be faster by starting with the project path script, limiting recursive searches to known module roots, and locating Ghidra framework sources from the repository's existing source references before searching globally.

## Final Outcome

The report recommends a shared backend TaskManager/registry and per-task TaskContext, with WorkerPool remaining the executor; task-list/query/cancel RPCs and replayable task snapshots; and a persistent Task Monitor view beside Global Search with a status-bar entry point. It explains how to move analyzers out of the blocking RPC/UI path, reuse existing bounded batch decompilation for low-priority project refresh, and migrate current background source generation and automatic analysis without losing their lifecycle safeguards.

No backend or frontend product code, API contract, build files, or tests were changed. Intentionally omitted work includes implementing the manager/UI, selecting the exact affected-function dependency algorithm, and deciding RPC backward compatibility; those choices are called out as follow-up design decisions before implementation.
