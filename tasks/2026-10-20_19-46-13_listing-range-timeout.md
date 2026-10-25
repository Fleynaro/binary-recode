# Listing Range RPC Timeout Investigation

## Task Statement

After rerunning the focused backend tests that had failed earlier, investigate why the frontend reported `RPC request timed out: listing/range` for operation `op_a07b7642-15be-4990-ab07-8f056ae3b8e5`. Trace the operation through frontend, Extension Host, and backend telemetry; identify where the timeout originated and what caused it, and report findings based on evidence. Do not run unrelated or full test suites.

## Execution Timeline

- 2026-10-20 19:44-19:45 UTC - The preceding focused backend test rerun passed 3 selected CTest entries and the exact previously failing GoogleTest case. Its build wrapper stopped during DLL refresh because the ready-mode backend held `abseil_dll.dll`; the test binary was reused. See [backend test rerun report](2026-10-20_19-44-14_backend-failing-tests-rerun.md).
- 2026-10-20 19:46:13 UTC - Started the timeout investigation and created this report.
- 2026-10-20 19:46-19:49 UTC - Located the frontend's 30-second local timeout and inspected the Webview-to-Extension Host-to-backend request path. Initial exact-operation Tempo searches returned no completed trace.
- 2026-10-20 19:50 UTC - A scoped Loki query found the exact operation's `User operation started` record at 19:43:40.043 UTC, type `listing.range`, with trace ID `250bc61e714deb1cce0776fabe5fcebc`.
- 2026-10-20 19:50-19:52 UTC - Correlated four `listing.range` operation starts from the same Extension Host: two at 19:43:40.042-043 UTC and two more at 19:44:10.068-109 UTC. No matching operation-finished or RPC-failure records were present through 19:52 UTC. Tempo returned no trace for the target trace ID.
- 2026-10-20 19:52-19:53 UTC - `rpc-agent.bat discover` found no live ReCode RPC instance, and the extension process recorded in the telemetry was no longer running. Reviewed backend handler and telemetry code; a live stack or backend dispatch trace could not be recovered.
- 2026-10-20 19:53:33 UTC - Completed investigation and updated this report.

## Implementation Details

No runtime source changes were made. This was a read-only telemetry and code-path investigation.

- [rpcClient.ts](../../re-vscode/webview/src/lib/rpcClient.ts) sets a 30,000 ms default timeout. When it expires, it removes the pending Webview request and rejects locally with `RPC request timed out: <method>`; it does not send a cancellation to the Extension Host.
- [protocolBridge.ts](../../re-vscode/extension/src/protocolBridge.ts) accepts the `rpcRequest` and calls `BackendClient.request` with the same operation ID. [backendClient.ts](../../re-vscode/extension/src/backendClient.ts) awaits `connection.sendRequest` without an extension-side deadline.
- [telemetry.ts](../../re-vscode/extension/src/telemetry.ts) ends the Extension Host client span and its implicit operation root only when that request promise settles. The exact operation's start log exists, but there is no finish/failure log or exported Tempo trace.
- The backend's [server.cppm](../runtime/rpc/server.cppm) emits handler completion/failure telemetry after the handler returns. [listing.cppm](../runtime/rpc/service/listing.cppm) bounds a listing page to 512 rows, then synchronously batches XREF/reference lookup through `reference_pages_to` before formatting the response. That lookup is a possible backend stall location, but there is no trace evidence that the target request reached it.

## Problems and Resolutions

- The first Tempo query used an invalid TraceQL pipeline form and returned a syntax error. It was corrected to use predicates inside the spanset selector. Corrected exact-ID and trace-ID searches still returned no trace.
- A broad Loki catch-all selector was rejected by the query cost guardrail. Searches were narrowed to `service_name` streams and the exact `recode_operation_id` structured metadata field.
- Two source-inspection commands were initially run from the wrong checkout or included directories absent from the backend root; they returned path errors and were immediately rerun against the correct frontend/backend paths.
- The runtime session was already gone by the time a live RPC inspection was attempted. Discovery returned no instances, so the backend stack and in-flight request state could not be captured. This leaves the exact internal stall point unresolved.

## Validation

- The preceding focused backend checks passed: 3/3 selected CTest entries and 1/1 execution of the previously failing GoogleTest case. The exact commands and durations are recorded in the [test rerun report](2026-10-20_19-44-14_backend-failing-tests-rerun.md).
- No build or test command was run during this read-only investigation; no source behavior changed.
- Frontend source inspection confirmed the Webview deadline is 30 seconds and the Extension Host `sendRequest` path has no explicit deadline.
- Loki confirmed the exact operation started in the Extension Host at 19:43:40.043 UTC. Two additional listing-range operations started at 19:44:10.068 and 19:44:10.109 UTC. No completion/failure records for the four starts were found through the 19:52 UTC query time.
- Tempo returned `{}` for trace ID `250bc61e714deb1cce0776fabe5fcebc`; no completed backend span or matching backend log was found for the target operation. Nearby completed listing-range traces in the preceding interval were under 2.3 seconds, far below the Webview's 30-second deadline.
- `runtime\\rpc\\rpc-agent.bat discover` returned no live ReCode RPC instances. A process check found neither the recorded Extension Host process nor a ReCode backend process available for stack inspection.

## Performance and Process Reflection

The investigation took about 7 minutes 20 seconds of wall time (19:46:13-19:53:33 UTC). Approximately 6 minutes were spent correlating Loki/Tempo records and reading the request path; less than 1 minute was spent updating this report. No code editing, builds, tests, or blocking waits occurred during this task. Grafana query batches returned in roughly 0.2-1.0 seconds; the individual nested query durations were not exposed by the tool. Failed path/syntax attempts and the Loki guardrail retry cost only a few seconds. No parallel agents, worktree conflicts, or duplicated implementation work occurred. The full backend suite was intentionally not run because the user had requested focused checks only and the preceding focused rerun had already passed. A future reproduction will be faster to diagnose if the ready session is kept open until the operation settles or times out, allowing the live RPC instance and backend stack to be inspected immediately.

## Final Outcome

The displayed timeout is generated by the Webview's own 30-second timer; it is not a backend timeout response. The exact operation reached the Extension Host. Its request promise did not settle in the available telemetry, and two more `listing/range` requests also remained without completion records. The backend was still alive shortly after the timeout: the preceding test report records that it held `abseil_dll.dll` during the 19:44:15 build-wrapper attempt. This makes a hung or non-responsive Extension-Host-to-backend RPC the likely failure boundary, rather than a Webview-to-Extension Host delivery failure.

The evidence does not distinguish a blocked stdio/RPC transport from a backend request stuck before or inside the synchronous `listing/range` handler. In particular, it does not prove that `reference_pages_to` was reached; it is only a candidate stage in the handler. The exact backend root cause remains unverified because the backend produced no completed trace/log for this request and the live runtime was gone by investigation time. No code fix was made. Follow-up diagnosis requires one reproduction with the ready session kept alive long enough to capture the in-flight backend request or stack.
