# Analysis Progress Monitor Implementation Plan

## Goal

Replace the stationary “Preparing analysis pipeline...” indicator with a progress experience that reports real backend analysis activity, identifies the analyzer currently running, shows completed and remaining stages, and remains useful during multi-minute runs. Keep analyzer configuration and monitoring in a standalone UI component. No E2E tests will be added or run.

## Current Behavior and Constraints

- The Analyze Project dialog is rendered by AnalyzerDialog in webview/src/components/WorkspaceGate.tsx; the bottom progress bar is driven by events returned from analysis/start.
- analysis/start is synchronous. Its current response events are fabricated after run_analysis returns, so the webview receives no useful updates during the analysis.
- The C++ AutoAnalysisManager schedules analyzers from events. The next analyzer may only become runnable after earlier work emits new events, and the same analyzer may be invoked more than once.
- The manager exposes no intra-analyzer fraction today. A per-analyzer determinate percentage would therefore be misleading without deeper instrumentation inside every analyzer implementation.
- The extension-host RPC client already receives JSON-RPC notifications and the server serializes concurrent notification writes. The central project lifecycle webview has a typed host-message bridge suitable for delivering analysis updates.
- Closing the analyzer dialog only needs to hide its view. The shared webview store and backend run continue owning progress state.

## Proposed Data Flow

1. AnalysisRpcService emits a typed analysis/progress notification with a preparing phase before the synchronous analysis callback begins.
2. The selected profile is passed through ProjectFacade, ProjectSession, AnalysisCoordinator, and LegacyAnalysisAdapter to AutoAnalysisManager as a progress callback.
3. AutoAnalysisManager reports snapshots at pipeline start, analyzer start, analyzer completion/failure, and pipeline finalization. Each snapshot contains the registered analyzers and their states, the active analyzer, a monotonically increasing sequence, and the number of completed unique analyzers.
4. The RPC composition root adds the current operation ID and publishes each snapshot through the existing JSON-RPC stdio notification transport. The final analysis/start response remains compatible and records actual lifecycle events instead of inventing completion events for selected IDs.
5. BackendClient validates and forwards analysis/progress to the lifecycle webview. The webview RPC client validates the host message, and the Zustand store retains only the newest update for the current operation.
6. A dedicated AnalysisProgressMonitor renders the progress snapshot. It stays mounted independently of the analyzer settings and receives updates even if the modal is closed and reopened.

## Progress Semantics

- Rows represent unique registered analyzer implementations, with states for pending, running, completed, skipped, disabled, and failed.
- Disabled analyzers do not count toward the active pipeline denominator. An enabled analyzer that never receives a scheduler event is marked skipped when the manager drains; it is not described as completed.
- The overall percentage is an explicitly labelled estimate based on resolved unique analyzer stages divided by enabled unique stages. It advances only on real stage transitions, is capped below 100% while result promotion/commit is in progress, and reaches 100% only after the full RPC operation succeeds.
- A repeated invocation of an already seen analyzer updates that row and invocation count without pretending to be a new unique stage.
- Running analyzer rows use an indeterminate visual indicator because the current analyzer interface provides no internal fraction. The component must not display a fabricated per-analyzer percentage.
- During input loading, result conversion, or commit, show the actual lifecycle phase and an indeterminate overall bar if there is no defensible stage denominator yet.
- On failure, preserve completed rows, identify the failed stage when known, keep the overall percentage below 100%, and expose sanitized diagnostic detail behind a disclosure.
- Notifications are best-effort UI signals: a failed progress observer must never change analysis correctness or abort a backend run.

## UI Design

- Create webview/src/components/AnalysisProgressMonitor.tsx as a cohesive component with a quiet, VS Code-aligned status card, overall progress, current analyzer, completed/remaining counts, and a short animated list of recent completed/current analyzers.
- Put the full analyzer ledger and diagnostic messages behind a disclosure closed by default. Pending work is summarized in the compact view so the dialog remains readable.
- Use accessible progress semantics, stable analyzer keys, reduced-motion support, and restrained transitions. Preserve keyboard and screen-reader access.
- Once a run starts, show the monitor in place of settings so long-running progress has enough room. Closing the modal does not cancel the RPC or clear store state; reopening during a run restores the latest snapshot.
- The monitor reports “estimate” alongside the percentage and distinguishes pending, skipped, disabled, and completed rows.

## Planned Changes

### Backend

- Extend the analyzer runtime progress contract in services/analyzers/shared/src/analyzer_types.cppm.
- Add stage transitions and a best-effort progress callback to services/analyzers/shared/src/analyzer_manager.cppm.
- Thread the callback through runtime/project/analysis/legacy_analysis_adapter.cppm, runtime/project/analysis/analysis_coordinator.cppm, runtime/project/project_session.cppm, and runtime/api/project_facade.cppm.
- Add progress notification serialization and failure/terminal handling in runtime/rpc/service/analysis.cppm and runtime/rpc/backend_service.cppm; publish it from runtime/rpc/main.cpp.
- Keep operation correlation from telemetry::current_operation_id(), preserve the existing analysis/start request/result contract, and update runtime/rpc/API.md.
- Add focused analyzer and RPC integration coverage for stage transitions, notification delivery, operation correlation, and observer-failure isolation.

### Frontend

- Add AnalysisProgressNotification and typed Webview bridge messages in contracts/src/index.ts.
- Validate backend notifications in extension/src/backendClient.ts; route them from extension/src/globalSearchView.ts directly to lifecycle Webviews and replay the retained latest snapshot after readiness.
- Validate and dispatch host messages in webview/src/lib/rpcClient.ts; keep latest progress in webview/src/state/store.ts.
- Extract the visual monitor into webview/src/components/AnalysisProgressMonitor.tsx and integrate it with WorkspaceGate.tsx.
- Add focused unit tests for notification validation, stale/out-of-order update handling, and the monitor’s accessible states.

## Plan Review

- **Truthfulness:** Dynamic scheduling means total invocation count is unknowable until the queue drains. The plan counts unique enabled implementations and labels the ratio as an estimate; it does not claim an analyzer's internal percent.
- **Completion semantics:** An enabled analyzer that never gets scheduled is explicitly skipped. Disabled stages are visible but excluded from the denominator. Final success, rather than reaching the last analyzer, is the only event that sets 100%.
- **Transport fit:** The feature uses standard JSON-RPC notifications over the existing stdio connection and the existing typed host-to-webview bridge. No new polling loop, endpoint, or transport is introduced.
- **Lifecycle fit:** Store-owned snapshots outlive the modal component, so closing/reopening the dialog does not cancel analysis or discard its latest progress.
- **Compatibility:** The analysis/start method name and request/result shape remain stable for existing integrations. Progress is additive; current integrations that ignore notifications continue to receive the final response.
- **Failure isolation:** Notification callbacks are guarded so a closed or broken observer cannot fail analysis. Failed runs keep their actual error state and incomplete estimate.
- **Validation scope:** Use focused analyzer unit tests, RPC/backend integration tests, contract/webview/extension unit tests, and type/build checks as appropriate. Do not run or add E2E tests.

## Review Decision

Approved for implementation after confirming the existing JSON-RPC notification path, analyzer-manager scheduling behavior, and current project/API call chain. The two limitations that remain intentional are the approximate overall denominator and indeterminate per-analyzer work until analyzer implementations expose internal progress.


## Plan Amendment — Long-Running RPC Deadline

A follow-up review of WebviewRpcClient found that every request currently expires after 30 seconds. That deadline would reject analysis/start during the requested multi-minute run even while progress notifications continue to arrive. The implementation will keep the existing 30-second default for ordinary RPC methods and give analysis/start a bounded 60-minute request deadline. The Webview remains responsive while its Promise is pending, and closing the analyzer dialog remains a view-only action. The backend analysis call remains synchronous in this change; all progress is pushed while that request runs.

### Amendment Review

- **User-visible failure prevented:** A multi-minute analysis can now reach a success or backend failure response instead of becoming a client timeout at 30 seconds.
- **Failure containment:** The analysis request remains bounded to one hour; all unrelated RPC deadlines remain unchanged.
- **Compatibility:** No new job lifecycle or polling API is introduced. Existing synchronous analysis semantics and the final result contract are preserved.
- **Decision:** Approved. Include one focused unit check that verifies method-specific timeout selection without waiting for the one-hour deadline.

## Plan Amendment — Host-to-Webview Routing

The extension review located the persistent lifecycle host in GlobalSearchViewProvider. Backend progress must travel from BackendClient through that provider directly to its sidebar and project-setup Webviews; ProtocolBridge is the inbound Webview-to-host request path and is not part of this notification route. The provider will retain the latest snapshot and replay it after a Webview-ready handshake so an editor reload does not lose the current stage.

### Amendment Review

- **Boundary correctness:** The backend notification listener stays in the extension host; React still has no child-process or JSON-RPC transport dependency.
- **Reconnect behavior:** Replaying one latest snapshot is bounded and avoids building an unbounded notification history in the provider.
- **Decision:** Approved. Update the planned-file list to omit ProtocolBridge and include the retained lifecycle snapshot behavior.
