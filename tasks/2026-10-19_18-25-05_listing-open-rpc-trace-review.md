+# Listing Performance Test Plan and RPC Trace Findings

## Task Statement

Investigate why Listing and related workflows remain slow on the real ready Extension Host. Prepare a concrete test plan and begin executing it. Inspect frontend call paths, exercise the corresponding backend JSON-RPC methods through rpc-agent.bat, and correlate each relevant response's operation_id and trace_id with Grafana logs and spans. Measure Listing startup and visible instruction loading, navigation from Global Search, reference arrows and XREF details, function headers and metadata, variables/High P-Code, generated-source lookups, and other RPCs that can overlap these workflows. Add OpenTelemetry spans or structured logs when existing traces do not identify the slow stage. Produce a detailed English Markdown report recording the requests, elapsed times, important spans, evidence-based causes, and remaining unknowns. Do not make performance behavior fixes during this investigation.

Earlier screenshots in the same investigation showed the Listing canvas stuck at “Loading binary listing…”, an XREF popup stuck at “Loading references…”, and function variables stuck at “Loading function variables…”. Those visible symptoms informed the test matrix; they do not by themselves identify which RPC was slow.

## Execution Timeline

- 2026-10-19 18:25:05 UTC — Created this report in the backend storage-scaling worktree.
- Investigation setup — Confirmed the paired backend and frontend worktrees under storage-scaling, checked the real Extension Host logging configuration, and launched pnpm run dev:extension:real:ready. The real session opened successfully and was left running. The exact launch duration was not retained.
- Frontend mapping — Read the Listing store, Listing component, Global Search/source navigation, and generated-source provider call sites. Identified the RPC matrix below before running probes.
- RPC/Grafana investigation — Exercised the real PE project through rpc-agent.bat, captured operation and trace IDs, and used Loki/Tempo to compare client operation durations with backend handler, lock, database, and decompiler spans.
- Slow-path reproduction — One direct source/tree probe took 28.78 seconds end to end; its backend handler log measured 27.997 seconds. The trace contained 12,956 spans but exposed only about 0.983 seconds of visible span wall time.
- Latest user-provided timeout — Looked up op_2c9e496c-75d8-4c4e-8272-969e04a239e0. It is a 31.203-second function/get client operation that eventually returned success in telemetry. The backend handled function/get in 0.209 ms after it reached dispatch; it overlapped a source/tree operation that held the shared serialized request path.
- Diagnostic instrumentation — Added client-to-backend dispatch age and handler duration diagnostics, plus aggregate source-tree phase logs to preserve measurements when detailed spans are dropped. A focused C++ test passed for the dispatch-age diagnostic. The latest source-tree telemetry changes could not be rebuilt while the active Extension Host held the shared build outputs.
- Final review — Checked backend and frontend diffs for whitespace errors and updated this report with measured results and limitations. No performance behavior fix was made.

## Test Plan

| Scenario | Frontend/RPC path | Evidence to collect | Status |
|---|---|---|---|
| Cold Listing initialization | listing/info, then first listing/range; bookmarks, breakpoints, and settings load in parallel | Client duration, backend handler/lock time, entry count, payload and query spans | Frontend path inspected; direct RPC probes executed |
| Visible instruction window | listing/range for the first 64 rows and later viewport ranges | Range size, SQLite/projection spans, backend handler duration | First-page probe executed |
| Scroll decorations and jump arrows | listing/edges and bounded reference previews included with listing rows | Per-call duration, query time, error/revision state | Probed; both edge calls failed quickly on a model-revision mismatch |
| Full XREF popup and navigation | listing/xrefs and listing/resolvePosition | Backend handler/query duration and returned page size | Probed; XREF page failed quickly on the same revision mismatch |
| Global Search categories | search/global with empty query and filter=types; function search path | Result count, SQL/search span, paging behavior | Types and functions probed |
| Open a function from Global Search | function/get, cfg/get, decompiler/get in parallel, then an instruction window | Time to backend dispatch, service/decompiler stage spans, UI dependency ordering | Code path inspected; RPC probes executed; one earlier UI operation waited 31.2 seconds |
| Expand function variables | function/get and highPcode/get | Decompiler/cache/graph stages and total duration | RPC probes executed; High P-Code request failed after about 3.1 seconds |
| Generated source initialization/refresh | source/tree and source/tree/status from the generated-source provider | Inventory, publication, materialization, database, and filesystem phase timing | source/tree reproduced as a severe slow path; new phase diagnostics await backend restart |
| Correlate user-visible timeouts | operation_id and trace_id from Extension Host logs | Whether timeout is recorded by frontend, backend, or both | Latest supplied ID inspected; telemetry records a late success, not a backend timeout |

The probes were deliberately bounded to the small real-ready PE and one project. The large source/tree response was requested only once because it returned over 11,000 lines and took nearly 29 seconds. No stress test or full backend/frontend suite was run. The direct rpc-agent probes measure backend RPC behavior but are not substitutes for a repeated end-to-end UI timing study.

## Implementation Details

### Frontend call paths

- Listing initialization in [store.ts](../../re-vscode/webview/src/state/store.ts) first awaits listing/info. Once image bounds are available, it starts the first 64-row listing/range request without waiting for bookmarks, breakpoints, or listing settings. Those three metadata RPCs run in parallel.
- Viewport and navigation ranges are aligned and capped at 512 rows; the normal initial viewport requests 64 rows. Later range requests are scheduled from the visible listing.
- Selecting a function in Global Search invokes function/get, cfg/get, and decompiler/get concurrently. The store waits for all three before publishing the selected function metadata and then loading its initial instruction window. Therefore decompiler/get can delay the visible function listing even when function/get and cfg/get are already complete.
- Expanded variables request function/get and highPcode/get. The high-P-Code artifact depends on the decompiler artifact.
- The Listing component uses listing/xrefs for the full XREF popup. Address navigation uses listing/resolvePosition. Listing rows include bounded reference previews; edge queries are separate.
- The [generated-source provider](../../re-vscode/extension/src/generatedSource.ts) invokes source/tree during initialization, refresh, explicit generation, and metadata reload. The backend implementation is in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) and [source/tree.cppm](../runtime/rpc/service/source/tree.cppm). This is a separate path that can overlap Listing and other UI requests.
- [BackendService::handle](../runtime/rpc/backend_service.cppm) takes a request mutex and a state mutex; the stdio [RPC server](../runtime/rpc/server.cppm) processes requests sequentially. A long handler can therefore delay otherwise cheap requests behind it.

### Diagnostic instrumentation added

- The extension telemetry implementation in [telemetry.ts](../../re-vscode/extension/src/telemetry.ts) now puts an optional client_send_unix_ms timestamp in reserved RPC metadata and records synchronous client send-call time. The backend [server.cppm](../runtime/rpc/server.cppm) validates the timestamp and records client-to-backend elapsed time when usable.
- Backend RPC dispatch now records handler-only elapsed microseconds in the RPC span and completion log.
- source/tree and GeneratedSourceTreeService::publish now record aggregate phase durations and bounded entity/file counts. The source-tree summary logs are intended to remain useful when a trace's high span volume causes detailed spans or parent spans to be missing.
- Added a focused [transport-server unit test](../runtime/rpc/tests/unit/transport_server_tests.cppm) for dispatch-age telemetry and allowed bounded recode.rpc attributes in the [telemetry test capture](../observability/cpp/telemetry.cppm). The optional metadata contract is documented in [API.md](../runtime/rpc/API.md).
- These are diagnostic changes only. No query strategy, chunk size, locking behavior, cache policy, or user-visible runtime behavior was changed in this investigation.
- backend_source_rpc.cppm also contains an existing change from the earlier user-requested removal of the function/get decompilation fallback. That behavior change predates this task and is not claimed as an implementation of this performance investigation.

## Measurements

Times below distinguish the complete rpc-agent process wall time from backend spans where both were available. rpc-agent wall time includes PowerShell/client startup and result handling; for quick calls it is roughly 0.45–0.57 seconds even when the backend takes less than a millisecond.

### Listing, search, and metadata probes

| Request | rpc-agent wall | Backend timing and outcome | Operation ID / trace ID |
|---|---:|---|---|
| listing/info | Not retained | Server 0.147 ms; handler 0.069 ms; returned 638 entries | op_9fc7fd60a38b41ae9885aaaaac2a2ed5 / cf74ce00ee26e45c5d581ca1aa18630f |
| listing/range, start 0, count 64 | Not retained | Server 82.945 ms; handler 82.761 ms; returned 64 rows; 488 trace spans | op_5b401a91ae8d46c6b4bf0c22ddb291f9 / c1ac21106f26b3fc82ccea462d99739b |
| listing/resolvePosition, 0x14000B856 | Not retained | Server 0.157 ms; handler 0.064 ms | op_e6c88aaf09574852ae3842f6c8f753b0 / 9ac67bee8a9af31fba2e1c3c4b0cfbdd |
| listing/bookmarks | 0.505 s | HTTP 0.537 ms; server 0.105 ms; handler 0.022 ms | op_dd8282e90b7a4a90beeb1bb3a4db9ad0 / 3b554314e4b3e106a4b3e02b7b35c0bb |
| listing/breakpoints | 0.463 s | HTTP 0.500 ms; server 0.096 ms; handler 0.020 ms | op_f2d21253450b4b2f94b581569f799c6c / 02ecaa112f4141bd9dccf3e761ea8ba4 |
| listing/settings/get | 0.515 s | HTTP 0.860 ms; server 0.183 ms; handler 0.045 ms | op_5daee251badb4b379c5745909bd115bc / c6a2aa17132f8d3c7a1e72a42c9ec0e6 |
| search/global, filter=types, empty query, limit=1 | 0.571 s | Search 17.058 ms; handler 17.088 ms; server 17.195 ms. 2,554 results matched before paging, 2,545 were page-limited; response contained 9 grouped rows. Categories included 1,710 fields, 323 structs, 218 pointers, 132 arrays, 118 enums, 21 primitives, 18 function signatures, 13 unions, and 1 typedef. | op_23c79e88c68e4ff6a62f481200afc3e9 / 402870c6c219d2afb4195ae008fc9711 |
| search/global, functions | Not retained | Backend server about 2.8 ms | op_2238eb749f4b4028b1c95272e7f00b24 / a856a4131fc33d777495fd915fb92c67 |
| listing/edges, request 1 | Fast error | Server about 0.20–0.32 ms; handler about 0.10–0.20 ms; rejected because SQLite checkpoint revision 1940 disagreed with model revision 1939 | op_210b1ed6ff5b4d019998721f160fa482 / 9faa384797c270e13dadb9d4236da2b7 |
| listing/edges, request 2 | Fast error | Same checkpoint/model revision mismatch | op_3329f48327f94866abad1da120faadd4 / c802d05325b52f6f9e722821b7370be3 |
| listing/xrefs, address 0x140001840, offset 0, limit 16 | Fast error | HTTP 2.065 ms; server 1.688 ms; handler 1.607 ms; XREF query 0.177 ms; same revision mismatch | op_f5cc6ca34fde444e8be58ed60689a7db / 3409a03c191f77bcab98ab2e0616114b |

### Function navigation, variables, and concurrent dispatch

| Request | rpc-agent or client wall | Backend timing and outcome | Operation ID / trace ID |
|---|---:|---|---|
| function/get, function-5368756310 | 0.463 s | Server 0.174 ms; handler 0.098 ms; lock wait 0.022 ms; signature status default_void | op_e2fd14121ee848939634c10c6903a8aa / c2c245ee455b47a9da3ed4a345a8af0e |
| cfg/get, function-5368756310 | 0.455 s | Server 2.039 ms; handler 1.958 ms; lock wait 0.018 ms | op_0165b71c586041cca0bf9602067c5458 / d1076f567f5578980a0a69b8ddd885d8 |
| decompiler/get, function-5368756310 | 3.073 s; returned -32001 | Decompiler request/queue span about 207 ms; native decompiler span about 26 ms; architecture preparation about 101 ms and initialization about 28.7 ms. Telemetry reported a warning-count parity mismatch, then a generic backend exception about 2.4 seconds later. The exact exception text was not recorded. | op_e524ee32eb8444c2ab1abab7b695f09a / c8c6e3e22f63bd3327140f8f52b48cb2 |
| highPcode/get, simplified mode | 3.114 s; returned -32001 | Decompiler request span about 204 ms and native span about 21.6 ms. Trace/log evidence does not identify the later generic failure stage. | op_a9387d8e985942729b1d8f13e7517629 / e934502841039fe29b1d8f13e7517629 |
| function/resolveAddress, image.real-ready-test-analyzers, 0x14000B856 | 0.473 s | Successful; detailed span duration was not retained in the summary | op_2c849f8b16b9410c9a44515e32e965fb / 7fbd86c855155a947c2b77e35f74875d |
| project/status while another operation held dispatch | Not retained | Backend lock wait 3,309.6 ms; handler 0.025 ms | op_3008436a60964e5383d94f2221fcc4dc / 8c243691223b05945971b67e785bd983 |

### Severe source/tree holdoff and the user-provided timeout

- Existing user operation op_1aa95323-e7e8-447b-9b1f-215f5d783b3a (trace 98d4a37c81ebc79d63208d04462aa2a) ran source/tree for about 31.351 seconds. Its trace had 13,231 spans, including 10,796 projection.query_snapshot spans, 352 PRAGMA spans, and 187 page/event query spans. The visible backend trace wall was only about 1.349 seconds.
- The direct reproduction source/tree operation op_9ac9c0a012d14b8896a64fde9c5cb8a1 (trace 819f3fae2ca9c8798dee024b480d0066) took 28.78 seconds as an rpc-agent call. Loki recorded recode.rpc.handler_elapsed_us=27,996,825. Tempo held 12,956 backend spans, including 10,529 projection.query_snapshot spans, 352 PRAGMA spans, and 183 page/event query spans, but exposed only about 0.983 seconds of visible trace wall. There was no useful rpc.server/source.tree parent span in the retained trace.
- The user-provided op_2c9e496c-75d8-4c4e-8272-969e04a239e0 (trace 9c7a6ebff017ef4318ba10b52d919211) began at 18:23:45.791 UTC and ended about 31.203 seconds later. Its client operation and jsonrpc.client spans report 31.203 seconds and result=ok. The backend rpc.server span begins at the end of that wait and takes 0.209 ms; backend handler takes 0.144 ms, lock wait 0.011 ms, and function metadata work 0.034 ms. The client observed the timeout, but this trace records a late successful response rather than a backend timeout.
- The slow source/tree operation began at 18:23:45.515 UTC, just before the function/get client operation. It ended at about 18:24:16.866 UTC; function/get completed at about 18:24:16.993 UTC. Their overlap and the late backend dispatch explain why a cheap function/get could appear to take more than 30 seconds. Since the stdio RPC loop handles frames sequentially and BackendService also serializes request handling, this is strong evidence of head-of-line blocking behind source/tree. It is not evidence that function/get itself decompiled anything.
- This source-tree handler has a large database/projection span count, but current telemetry does not identify which uninstrumented or dropped stage consumed the remaining ~27 seconds. Repeated SQLite snapshots are a plausible contributor, not a confirmed exclusive root cause. The new aggregate stage logs are intended to separate inventory preparation, tree publication, and finalization once a backend containing them is running.

## Findings and Root-Cause Assessment

1. **Confirmed primary cause of long unrelated RPCs: a long serialized source/tree request.** A 28-second measured BackendService handler delays later RPCs behind it. The user's 31-second function/get operation was fast after it reached the backend, and its trace overlaps the long source/tree operation.
2. **The 64-row listing chunk is not the leading cause shown by these measurements.** The initial 64-row range completed inside the backend in about 83 ms, while listing/info and decorations each took under 1 ms. Smaller chunks may reduce per-request payload or work, but they cannot explain or eliminate a 28-second shared-dispatch holdoff.
3. **Opening a function has a frontend dependency that can expose other slowness.** selectFunction waits for function/get, cfg/get, and decompiler/get together before loading the selected instruction window. The sampled function/get and cfg/get were fast when dispatched; decompiler/get failed in about 3 seconds, after a short native decompilation span and a warning-parity problem. The direct cause of its later exception remains unclassified.
4. **High-P-Code and XREF behavior has correctness failures in these probes.** highPcode/get returned a generic backend failure. listing/edges and listing/xrefs failed on a checkpoint/model revision mismatch (1940 vs 1939). The XREF probe did not show a slow query; the screenshot's loading state can still result when the request is queued behind another handler.
5. **Global Search's tested type query was not slow inside the backend.** The small real-ready PE returned a bounded response in about 17 ms of backend time for 2,554 pre-page matches. That does not establish performance for a substantially larger project, but it does not implicate the tested SQLite search request as the current delay.
6. **The internal source/tree cost is still unresolved.** Trace volume is high, but trace wall and handler duration disagree because the trace is incomplete. The added stage logs have not yet been observed from a rebuilt process, so this report does not claim whether snapshots, filesystem work, source artifact preparation, or another uninstrumented stage consumes the bulk of the 28 seconds.

## Problems and Resolutions

- **Incomplete high-volume trace:** source/tree emitted more than 12,000 spans, while Tempo exposed less than one second of visible wall time and omitted useful parent spans. Added bounded aggregate stage attributes and DEBUG summaries in the source-tree handler and publisher. The running backend still uses the old binary, so these new measurements remain pending.
- **Shared build output locked by the live Extension Host:** the focused command .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedTypeDependenciesUseRootRelativePaths failed in 0.54 seconds with Access is denied for build\recode-backend.exe and build\abseil_dll.dll. The active VS Code Extension Development Host owns the files. The host was left running; no second build directory was created.
- **Decompiler failure logs lack exception detail:** decompiler/get reports a warning parity mismatch and a generic std.exception after native decompilation. Current RPC exception logging records only the exception category, not a sanitized diagnostic message. Exact post-processing failure remains unknown.
- **XREF revision mismatch:** listing/edges and listing/xrefs report SQLite checkpoint 1940 versus model revision 1939. This is an observed fast correctness failure, not a measured slow database query.
- **One first focused test run failed:** the new telemetry assertion could not see recode.rpc attributes because the in-memory span capture allowlist did not retain them. Expanded the bounded allowlist; the next focused run passed.

## Validation

### Completed

- Frontend telemetry unit test: pnpm --filter recode-vscode exec tsx --test tests/telemetry.test.ts — passed 5/5; command wall 14.93 seconds, suite reported about 13.0 seconds.
- Frontend typecheck: pnpm --filter recode-vscode typecheck — passed in 7.31 seconds.
- Focused backend RPC telemetry test: .\build.bat rpc --test --gtest_filter=RuntimeRpcServer.MeasuresClientToBackendDispatchAgeFromReservedMetadata — after correcting the capture allowlist, passed all 3 selected CTest entries; CTest duration 0.12 seconds. Compilation across the first and second attempts took about 5 minutes total, estimated from the command chunks.
- Real integrated launch: pnpm run dev:extension:real:ready from the paired frontend worktree succeeded; the VS Code Extension Development Host and sample PE opened. Exact wall duration was not retained.
- Runtime probes: rpc-agent.bat calls listed above completed or returned the documented failures. Grafana was queried by operation_id/trace_id for the severe source/tree and function/get operations.
- Final whitespace checks: git diff --check passed in both paired worktrees.

### Not run

- Full backend suite, full frontend suite, frontend E2E suite, and stress tests were not run. This task focused on runtime timing and bounded RPC probes; a large source/tree call already took nearly 29 seconds and produced a very large response.
- The latest source-tree aggregate-log changes were not compiled or exercised because the active Extension Host locked the shared build outputs. They require verification after a normal backend restart/rebuild window is available.
- No performance behavior changes were made, so no before/after performance claim is made.

## Performance and Process Reflection

- Total task wall time: approximately 61 minutes 32 seconds, from 18:25:05 to the final review checkpoint at 19:26:37 UTC.
- Time allocation estimate: about 40 minutes on call-path/Grafana investigation, 9 minutes on focused instrumentation and edits, 6 minutes on build/test attempts, and 6 minutes on report and final review. These are estimates from the sequence of tool work, not process profiler timings.
- Frontend validations were each run once and passed: telemetry tests 14.93 seconds and typecheck 7.31 seconds.
- Focused C++ test was run twice: the first execution exposed only a test-capture filter issue; the second passed 3 CTest entries in 0.12 seconds. Compilation/wrapper time was about 5 minutes in total, estimated from command output chunks.
- One later focused RPC build/test attempt took 0.54 seconds and failed before compilation due to locked files in the active Extension Host. No retry or alternate build directory was used.
- Runtime RPC probes were focused rather than stress tests. The source/tree reproduction waited 28.78 seconds and returned a very large response; this was the main avoidable wait/output cost. It was not repeated.
- No parallel agent, worktree, rebase, or merge conflict occurred. Backend build storage was reused; no extra build directory was created.
- A faster follow-up should rebuild once the user closes or restarts the active Extension Host, then execute one source/tree request with the new aggregate logs. Keep result-producing RPC output suppressed to a count/summary where possible and continue using existing build storage.

## Final Outcome

The test plan was executed far enough to identify a confirmed broad latency mechanism: source/tree can occupy the serialized backend request path for roughly 28-31 seconds, causing later RPCs such as function/get to wait even when their own backend handler takes less than a millisecond. The tested listing page and metadata requests are fast after dispatch; reducing the initial listing chunk is not supported as the primary fix by current evidence.

The internal stage consuming most of source/tree time remains unknown. Aggregate instrumentation was added, but it is not in the running backend because the live process locks the shared build outputs. The report also records the decompiler warning-parity/generic-exception failure and the XREF model-revision mismatch for follow-up diagnosis.

No performance behavior fix, stress test, full test suite, or commit was performed. The paired real Extension Host remains running. Follow-up work should first get the stage breakdown from the newly instrumented source/tree process, then use those measurements to choose and validate the performance fix.

