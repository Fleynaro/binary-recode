# Runtime Observability Implementation

## Task Statement

Fully implement the 50 scored proposals in the reviewed runtime observability audit, correcting and extending structured logs, TRACE diagnostics, and OpenTelemetry instrumentation so operators can understand whether runtime algorithms and operations completed correctly. Make the changes in a separate paired backend/frontend worktree created with the repository workflow. Do not run tests; compile the affected code and inspect the result.

The implementation follows the audit's explicit instructions for proposals 18 and 44: defer instrumentation for resource/cache/progress holders that have no active runtime callers, and revisit those boundaries when they become active.

## Execution Timeline

- 2026-10-08 00:48:41 UTC - Began implementation and read the repository worktree requirements.
- 2026-10-08 00:52 UTC - Created the paired isolated worktree using scripts/create_agent_worktree.bat runtime-observability. Backend branch: re/runtime-observability.
- 2026-10-08 00:58 UTC - Extended the shared telemetry facade with operation metrics, field bounds, sticky span errors, context diagnostics, configuration warnings, and exporter lifecycle reporting; began focused runtime compilation.
- 2026-10-08 01:00-01:40 UTC - Added lifecycle and stage instrumentation across project loading, analysis, hypotheses, event history, projections, retained storage, and workers. Iterated on compiler feedback and corrected module/API issues.
- 2026-10-08 01:40-01:55 UTC - Added RPC endpoint, HTTP ingress, source-tree, decompilation, command, and debugger instrumentation; reviewed each proposal against the audit.
- 2026-10-08 01:55-02:00 UTC - Closed remaining debugger event sampling and malformed-ingress rate-limit gaps, clarified build identity semantics, compiled the affected targets, and reviewed the final diff.
- Final measured wall time at 2026-10-08 02:00:21 UTC was approximately 71 minutes 40 seconds from task start. The final report update followed immediately after this measurement.

## Implementation Details

The reviewed plan is [the 50-proposal runtime observability audit](2026-10-07_20-53-21_runtime-observability-audit.md). The work changes the common telemetry facade, active runtime boundaries, documentation, and logging component configuration. It does not change the JSON-RPC method or response schema.

### Recommendation-by-recommendation disposition

| ID | Status and implementation evidence |
|---:|---|
| 1 | Implemented sticky OTel ERROR status and separate domain result/status-class semantics in [runtime/telemetry.cppm](../runtime/telemetry.cppm). |
| 2 | Implemented typed diagnostic fields and sanitized error logging; exception events are reserved for caught exceptions. See [runtime/telemetry.cppm](../runtime/telemetry.cppm), [core/domain/diagnostics.cppm](../core/domain/diagnostics.cppm), and [runtime/projections/projection_coordinator.cppm](../runtime/projections/projection_coordinator.cppm). |
| 3 | Implemented independent traceparent, tracestate, and operation-ID disposition fields at [runtime/telemetry.cppm](../runtime/telemetry.cppm) and [runtime/rpc/server.cppm](../runtime/rpc/server.cppm). |
| 4 | Added invalid severity, malformed assignment, invalid component severity, unknown component, and truncation diagnostics in [runtime/telemetry.cppm](../runtime/telemetry.cppm). |
| 5 | Added truthful provider-created/connection-unverified reporting, SDK internal warning summaries, and timed per-provider flush/shutdown results in [runtime/telemetry.cppm](../runtime/telemetry.cppm). |
| 6 | Normalized project/program aliases, readable partition and socket names, and space-aware hexadecimal addresses in [runtime/telemetry.cppm](../runtime/telemetry.cppm), [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm), [runtime/rpc/http_server.cppm](../runtime/rpc/http_server.cppm), and [runtime/project/project_session.cppm](../runtime/project/project_session.cppm). |
| 7 | Added role-specific field/body caps, UTF-8-safe clipping, omitted-identity byte counts, and bounded error text in [runtime/telemetry.cppm](../runtime/telemetry.cppm). |
| 8 | Added build version, revision, and configuration resource attributes; kept service.version at the product release and left the instrumentation-scope version unset in [runtime/telemetry.cppm](../runtime/telemetry.cppm) and [runtime/CMakeLists.txt](../runtime/CMakeLists.txt). |
| 9 | Added a typed-field overload for span events in [runtime/telemetry.cppm](../runtime/telemetry.cppm). |
| 10 | Added low-cardinality operation counters and duration histograms by normalized component/result, plus stage spans and bounded result categories in [runtime/telemetry.cppm](../runtime/telemetry.cppm) and the instrumented runtime boundaries below. |
| 11 | Added project open/reuse/close and recovery lifecycle summaries in [runtime/project/project_manager.cppm](../runtime/project/project_manager.cppm), [runtime/project/project_session.cppm](../runtime/project/project_session.cppm), and [runtime/project/project_state.cppm](../runtime/project/project_state.cppm). |
| 12 | Added event-log recovery counts, offsets, repair action, stage timings, and failure diagnostics in [runtime/event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm). |
| 13 | Added append idempotency counts, duplicate distinctions, sequence range, event-family summary, flush boundary, and bounded TRACE samples in [runtime/event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm). |
| 14 | Added in-memory history scan/copy counts and truthful flush outcome; kept last_revision and close covered by owning lifecycle spans in [runtime/event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm). |
| 15 | Added PE/load stages and entry/export seed attempted, accepted, skipped, and reason summaries in [runtime/project/loading/primary_binary_loader.cppm](../runtime/project/loading/primary_binary_loader.cppm). |
| 16 | Added decode-window processor context, work/failure/rejected-edge counts, stop reason, and capped TRACE decisions in [runtime/project/project_session.cppm](../runtime/project/project_session.cppm). |
| 17 | Added artifact, architecture, decoder, effective option-set, and analyzer-set/version identities in [runtime/project/loading/primary_binary_loader.cppm](../runtime/project/loading/primary_binary_loader.cppm), [runtime/project/analysis/analysis_coordinator.cppm](../runtime/project/analysis/analysis_coordinator.cppm), [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm), and [runtime/analysis/analysis_scheduler.cppm](../runtime/analysis/analysis_scheduler.cppm). |
| 18 | Honored the audit's explicit defer: the resource manager has no active consumers. No misleading verification signal was added; revisit [runtime/resources/resource_manager.cppm](../runtime/resources/resource_manager.cppm) when acquisition becomes active. |
| 19 | Added analysis phase timing and a distinct legacy analysis span while retaining caller diagnostics in [runtime/project/analysis/analysis_coordinator.cppm](../runtime/project/analysis/analysis_coordinator.cppm) and [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm). |
| 20 | Added registered/triggered/skipped/executed/complete/partial/budget-incomplete/discarded counts and separate quality status in [runtime/analysis/analysis_scheduler.cppm](../runtime/analysis/analysis_scheduler.cppm). |
| 21 | Added failing read-set index/kind, readable error family, and observed revision context without replacing content-based currentness in [runtime/analysis/read_set_currentness.cppm](../runtime/analysis/read_set_currentness.cppm) and [runtime/project/analysis/analysis_coordinator.cppm](../runtime/project/analysis/analysis_coordinator.cppm). |
| 22 | Added bounded proof-rejection reasons, decisive outcomes, and alternative-branch summaries in [runtime/hypotheses/hypothesis_resolver.cppm](../runtime/hypotheses/hypothesis_resolver.cppm). |
| 23 | Added shared proof-closure support totals and capped root/unsatisfied-recipe samples in [runtime/hypotheses/hypothesis_store.cppm](../runtime/hypotheses/hypothesis_store.cppm). |
| 24 | Added scoped-field incompleteness reason codes, effective limits, and returned-view details in [runtime/hypotheses/hypothesis_store.cppm](../runtime/hypotheses/hypothesis_store.cppm). |
| 25 | Added PDB configuration source, enabled/path state, option identity, parse/apply/promotion counts, and identity_match=not_checked in [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) and [services/analyzers/pdb_universal/src/pdb_universal.cppm](../services/analyzers/pdb_universal/src/pdb_universal.cppm). |
| 26 | Added commit stage timings, input/new/replayed counts, reached publication boundary, and typed failure evidence in [runtime/projections/projection_coordinator.cppm](../runtime/projections/projection_coordinator.cppm), reusing event-bus and storage child spans. |
| 27 | Added aggregate rebuild/recovery spans, strategy and sequence summaries, and failure event details in [runtime/projections/projection_coordinator.cppm](../runtime/projections/projection_coordinator.cppm) and [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm). |
| 28 | Added SQLite open/persist/checkpoint telemetry and truthful passive checkpoint progress in [runtime/storage/sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm). |
| 29 | Added retained-blob phase, integrity, size, cleanup, and failure evidence; reduced per-blob success noise in [runtime/storage/retained_blob_store.cppm](../runtime/storage/retained_blob_store.cppm). |
| 30 | Added subscriber lifecycle, matched delivery counts, event family, and callback failure categories in [runtime/event_bus/event_bus.cppm](../runtime/event_bus/event_bus.cppm). |
| 31 | Separated capacity wait from accepted queue wait and added wait/depth summaries in [runtime/workers/worker_pool.cppm](../runtime/workers/worker_pool.cppm). |
| 32 | Added canonical project identity, work category, priority name, task identity, and dequeue context in [runtime/workers/worker_pool.cppm](../runtime/workers/worker_pool.cppm). |
| 33 | Added worker-pool startup/shutdown and aggregate saturation/drain outcomes in [runtime/workers/worker_pool.cppm](../runtime/workers/worker_pool.cppm). |
| 34 | Moved decompile preparation success to after accepted submission and added candidate-delegation reasons in [runtime/project/project_session.cppm](../runtime/project/project_session.cppm). |
| 35 | Added per-status batch counts, task/error distinction, consumer timing/failure stage, and capped TRACE addresses in [runtime/project/project_session.cppm](../runtime/project/project_session.cppm). |
| 36 | Added post-lock handler duration and outcome evidence without duplicating existing endpoint spans in [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm). |
| 37 | Added substantive project, analysis, listing, and type endpoint stage/count evidence in [runtime/rpc/service/project.cppm](../runtime/rpc/service/project.cppm), [runtime/rpc/service/analysis.cppm](../runtime/rpc/service/analysis.cppm), [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm), and [runtime/rpc/service/types.cppm](../runtime/rpc/service/types.cppm). |
| 38 | Added filter, cursor/page, scan/match/return, source failure, and scan-vs-page completeness summaries in [runtime/rpc/service/search.cppm](../runtime/rpc/service/search.cppm). |
| 39 | Added source-tree reuse/generate/repair/remove/pending/manifest and stage-duration summaries in [runtime/rpc/service/source/tree.cppm](../runtime/rpc/service/source/tree.cppm) and [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm). |
| 40 | Added malformed envelope, JSON parse, and transport framing categories, safe request-ID presence, body-size evidence, and sampled warning summaries in [runtime/rpc/server.cppm](../runtime/rpc/server.cppm) and [runtime/rpc/transport.cppm](../runtime/rpc/transport.cppm). |
| 41 | Added typed HTTP framing/size categories, authentication/route/JSON/dispatch/write stages, byte counts, bounded category counters, and sampled warnings in [runtime/rpc/http/request_parser.cppm](../runtime/rpc/http/request_parser.cppm) and [runtime/rpc/http_server.cppm](../runtime/rpc/http_server.cppm). |
| 42 | Kept bounded useful repository-relative source paths, removed the absolute worktree from startup telemetry in favor of a configured flag, and documented path identity policy in [runtime/rpc/http_server.cppm](../runtime/rpc/http_server.cppm), [runtime/rpc/service/source/mutations.cppm](../runtime/rpc/service/source/mutations.cppm), and [docs/OBSERVABILITY.md](../docs/OBSERVABILITY.md). |
| 43 | Added readable event/stop names, cumulative event rate, a 128 repetitive-span cap per session, suppression checkpoints, and retained full functional notification delivery in [runtime/rpc/debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm). |
| 44 | Honored the audit's explicit defer: progress/cache holders have no active callers. Revisit [runtime/workers/progress.cppm](../runtime/workers/progress.cppm) and resource caches when a live acquisition/task boundary exists. |
| 45 | Added worker execution outcome distinct from returned domain outcome, including returned error, exception, and cancellation context in [runtime/workers/worker_pool.cppm](../runtime/workers/worker_pool.cppm) and caller-owned result spans. |
| 46 | Separated debugger notification delivery from history storage and made publisher failure set sticky ERROR status in [runtime/rpc/debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm). |
| 47 | Added retained history size/capacity and cumulative eviction checkpoints without calling eviction a dropped notification in [runtime/rpc/debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm). |
| 48 | Replaced per-hypothesis-event spans with batch/rebuild parent summaries, family counts, bounded success samples, and exact failure position in [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm). |
| 49 | Added recognized method normalization, unknown-method category, method length/truncation, and catalog evidence in [runtime/rpc/server.cppm](../runtime/rpc/server.cppm) and [runtime/rpc/protocol/methods.cppm](../runtime/rpc/protocol/methods.cppm). |
| 50 | Added typed command intent/outcome, command/correlation/causation IDs, mode, revision, and committed event counts at the dispatcher/session boundary in [core/contracts/command.cppm](../core/contracts/command.cppm), [core/domain/diagnostics.cppm](../core/domain/diagnostics.cppm), [runtime/dispatcher/command_dispatcher.cppm](../runtime/dispatcher/command_dispatcher.cppm), and [runtime/project/project_session.cppm](../runtime/project/project_session.cppm). |

Logging and attribute policy updates are documented in [docs/OBSERVABILITY.md](../docs/OBSERVABILITY.md); the logging component catalog is synchronized in [AGENTS.md](../AGENTS.md). No environment variables or RPC method contracts were added.

## Problems and Resolutions

- The isolated worktree initially had no build directory. The prescribed build wrapper configured its local tree and reused the available vcpkg package cache.
- The first asynchronous build-status helper misread Wait-Process output. The process state was verified and subsequent waits used process exit status. This cost one investigation interval, not a code change.
- Early compile feedback exposed Windows min macro collisions, an OpenTelemetry attribute overload ambiguity, anonymous/internal namespaces placed inside an exported module namespace, worker task-array deduction, string_view ownership at an RpcError boundary, and a StopReason value-vs-kind mismatch. Each source issue was corrected and the focused target was rebuilt.
- The final builds emitted Git line-ending notices that LF files may be normalized to CRLF. git diff --check reported no whitespace errors; these notices were not compiler warnings or code failures.
- Proposals 18 and 44 intentionally remain deferred because the reviewed audit verified their holders have no active callers. Adding spans to unused code would not explain a running operation.

## Validation

All builds were compile-only. No tests, CTest, integration scenarios, or runtime probes were run, per the user's instruction.

| Command | Runs | Failures and resolution | Final result |
|---|---:|---|---|
| build.bat runtime | 13 | Earlier failures: Windows min macro (25.7s and 9.4s), OTel iterable ambiguity (14.0s), exported namespace/helper placement (19.3s and 6.5s). Fixed the source and rebuilt. Approximate cumulative wall time: 268s. | Pass, final run 24.7s. |
| build.bat rpc | 8 | Earlier failures: boolean array CTAD (37.5s), string_view ownership (37.5s), StopReason.kind selection (24.2s). Fixed the source and rebuilt; later passes included HTTP, transport, debugger and project modules. Approximate cumulative wall time: 344s. | Pass, final run approximately 60.3s. |
| build.bat pdb_universal | 2 | No failed attempts. | Pass, final run approximately 5.4s. |
| git diff --check | 1 final review | No whitespace errors. Git printed line-ending normalization notices. | Pass. |

Focused targets were used because they cover every changed runtime, RPC, and PDB analyzer translation unit without invoking the repository's all-mode CTest suite. No build/test command was run with --test. The successful compile proves the changed target graph builds; it does not replace behavioral tests or a live Collector/runtime validation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 72 minutes, measured from 2026-10-08 00:48:41 UTC to the final review window around 02:00 UTC.
- Worktree creation took 3.38 seconds. No agents or conflicting worktrees were used.
- Approximate time distribution: 24 minutes inspecting and mapping the audit to callers; 36 minutes editing runtime code and documentation; 10.4 minutes waiting for compile-only commands; about 2 minutes on final diff and this report. These are estimates from the task timeline and command wall times.
- Validation counts: runtime compiled 13 times, RPC 8 times, and PDB Universal 2 times. Failed compiler passes are included above rather than omitted. The final RPC compile rebuilt a broad 308-step target graph after shared module interfaces changed; the focused command was justified by dependency invalidation.
- No tests or full all-mode build were run. This was intentional: the user explicitly prohibited tests, and the repository's all mode runs CTest.
- One status-helper retry and vcpkg/CMake configure output added overhead. The local package cache prevented dependency downloads. The repeated RPC rebuild after telemetry interface changes was the main validation cost.
- For a similar task, first create an audit-to-source checklist, then implement by subsystem and compile after each stable group. Capture command output and duration in a task log as commands run to reduce retrospective timing estimates.

## Final Outcome

The active runtime observability work for all 50 audit entries is complete in the paired worktree, subject to the audit's explicit defer semantics for inactive resource/cache/progress holders in proposals 18 and 44. The final affected targets compile successfully. Tests and runtime/Collector integration remain unverified by design and are follow-up validation if separately requested. No commit or push was created.
