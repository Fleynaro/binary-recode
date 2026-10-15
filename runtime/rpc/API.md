# Runtime JSON-RPC API

This document is the agent-facing API reference for runtime methods exposed by real and mock backends. The complete field-level TypeScript DTO definitions live in [`contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts), especially `RpcMethods`, `RpcParams`, and `RpcResult`. Keep this document synchronized with that contract and the production dispatcher in [`backend_service.cppm`](backend_service.cppm); the maintenance rules are in [`AGENTS.md`](AGENTS.md).

## Connect From an Agent

Use [`rpc-agent.bat`](rpc-agent.bat) from the backend checkout. Do not guess a port or call a different VS Code instance by process name.

```bat
runtime\rpc\rpc-agent.bat discover
runtime\rpc\rpc-agent.bat call <instance-id> project/status "{}"
```

The exact call syntax uses the method as one argument, including its slash:

```bat
runtime\rpc\rpc-agent.bat call <instance-id> project/status "{}"
runtime\rpc\rpc-agent.bat call <instance-id> analysis/catalog "{}"
runtime\rpc\rpc-agent.bat call-file <instance-id> type/create C:\Temp\agent-record.json
runtime\rpc\rpc-agent.bat encode-file C:\Temp\agent-record.json
runtime\rpc\rpc-agent.bat call-base64 <instance-id> type/create <params-json-base64>
runtime\rpc\rpc-agent.bat api
```

`discover` lists every published backend with a stable `instanceId`, health, endpoint, PID, and backend worktree path. Choose the intended worktree's live instance and pass its complete ID to `call`. Multiple real and mock extension hosts are supported. The real C++ backend owns its HTTP listener; in mock mode the Extension Host provides an adapter which forwards requests over the existing JSON-RPC connection. A normal shutdown removes the owning process's manifest. If a process crashed or was force-terminated, discovery checks its recorded PID/process name and removes only the dead process's stale manifest; a still-running but temporarily unresponsive backend stays listed as `unresponsive`. `api` and `methods` print this file's path and contents without contacting a backend.

The client requires PowerShell 5.1 or newer. Omit `params-json` for `{}`. Windows `cmd.exe` can strip quotes inside a JSON argument, so use `call-file` for a UTF-8 JSON file or `call-base64` for encoded JSON when parameters contain property-name/value quotes. `encode-file` converts a JSON file to the base64 form. For example, PowerShell can construct a typed request without nested command-line quoting:

```powershell
$params = @{ name = 'AgentRecord'; kind = 'struct'; size = 8; alignment = 4; relativePath = 'types/agent-record.h' } | ConvertTo-Json -Compress
$encoded = [Convert]::ToBase64String([Text.Encoding]::UTF8.GetBytes($params))
runtime\rpc\rpc-agent.bat call-base64 <instance-id> type/create $encoded
```

Calls use the runtime API directly, including mutations, so select the intended instance and project before making changes.

## HTTP and Discovery Contract

- `POST /rpc` accepts one UTF-8 JSON-RPC 2.0 request object and returns one JSON-RPC response object. HTTP status is `200` for a parsed JSON-RPC request, including JSON-RPC errors. Notifications without an `id` return `204 No Content`.
- `GET /health` returns the listener state and instance ID. It is used only to distinguish a live discovery record from a stale one.
- RPC calls require `Authorization: Bearer <authToken>`. The random token is stored in the owning discovery manifest, is not printed by `discover`, and must not be copied into logs or shared externally.
- The server binds `127.0.0.1` and an OS-assigned ephemeral port by default. Host/port may be configured with environment variables below. Binding to a non-loopback interface increases exposure; keep the discovery directory private and do so only on a trusted network.
- The backend or mock Extension Host publishes one atomically written JSON manifest per instance under `%LOCALAPPDATA%\ReCode\runtime-rpc` on Windows. On other platforms the default is `$XDG_STATE_HOME/recode/runtime-rpc`, then `$HOME/.local/state/recode/runtime-rpc`. `RECODE_RPC_DISCOVERY_DIR` overrides the location. A manifest contains protocol version, instance ID, PID, process name, host, port, worktree, start time, and the bearer token. A process removes only its own manifest during orderly shutdown; after a crash, the client checks `/health` and whether the recorded PID/process name still identifies its owner, pruning only dead-process records.
- The frontend passes the backend checkout root as `RECODE_RPC_WORKSPACE`; when absent, the server records its current working directory. This distinguishes paired checkouts and Git worktrees even when multiple VS Code windows are open.
- `runtime/rpc/rpc-agent.bat` reads the same discovery directory. If `RECODE_RPC_DISCOVERY_DIR` is customized, set it for both the backend and the agent shell.

| Environment variable | Default | Meaning |
|---|---|---|
| `RECODE_RPC_HTTP_HOST` | `127.0.0.1` | Address/interface for the HTTP listener. Hostnames and IPv4/IPv6 addresses accepted by the OS resolver are supported. |
| `RECODE_RPC_HTTP_PORT` | `0` (ephemeral) | TCP port in `0..65535`; `0` asks the OS to select a free port. |
| `RECODE_RPC_DISCOVERY_DIR` | Per-user path above | Directory used for per-instance discovery manifests. |
| `RECODE_RPC_WORKSPACE` | Worktree derived from the selected backend executable | Worktree/check-out path displayed by discovery. The extension sets it for both real and mock backends. |

For a mock backend, the adapter runs in the VS Code Extension Host and forwards every method through the existing stdio `MessageConnection`; it does not add mock-only RPC methods. The adapter instruments each forwarded call through extension telemetry and returns the span's actual `trace_id` with the caller's `operation_id`. The standalone mock executable does not run the native C++ telemetry provider, so mock calls are traceable through extension-host spans. The real C++ listener returns the native server span ID.

The real backend logs successful write calls once at INFO with the method, operation ID, bounded relevant entity/type/symbol identifiers, result counts, revision, and up to 4 KiB of returned changed paths. Read completions stay at DEBUG. Full request and response payloads are not logged. The RPC span carries the same write summary attributes so a mutation can be understood in Tempo without opening its response body. A `decompiler/get` call also emits a `decompiler.artifact.get` child span covering function-ID validation/lookup and artifact retrieval, plus one bounded DEBUG summary with its cache hit or generation outcome, function identity, and source revision; neither copies the returned source into telemetry. `function/reports/generate` records one aggregate child span and DEBUG summary with local-function, report, original-instruction, low-P-Code-operation, tail-branch-site, and Markdown-byte counts; report contents are never copied to telemetry.

## Request and Response Shape

Request parameters use the same DTOs as the VS Code JSON-RPC stream. The reserved object `params.__recode` carries tracing metadata and is ignored by method-specific service logic:

The JSON boundary accepts only the four JSON whitespace bytes (space, tab, carriage return, and line feed), rejects malformed UTF-8 and trailing content, and reports malformed input as parse error `-32700`. This is an intentional correction for invalid JSON that the former hand-written parser accepted. The compatibility DOM still preserves signed 64-bit integers, sorted compact object serialization, and its existing six-decimal `std::to_string` formatting for floating-point output. Converting a floating-point `JsonValue` to a signed integer truncates in-range values and throws for non-finite or out-of-range values.

```json
{
  "jsonrpc": "2.0",
  "id": "a-request-id",
  "method": "project/status",
  "params": {
    "__recode": {
      "operation_id": "op_example",
      "traceparent": "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01",
      "tracestate": "vendor=value"
    }
  }
}
```

The optional `tracestate` is omitted when empty. The local `rpc-agent.bat` client sends an operation ID without inventing a `traceparent`, so the real backend emits a visible root `rpc.server` span. Instrumented callers should pass their actual W3C `traceparent`/`tracestate`; backend spans then remain children of the caller's exported trace. The response keeps the typed method payload in `result` and adds a bounded `recode` envelope extension:

```json
{
  "jsonrpc": "2.0",
  "id": "a-request-id",
  "result": { "state": "closed", "analysisStatus": "not-analyzed" },
  "recode": { "trace_id": "4bf92f3577b34da6a3ce929d0e0e4736", "operation_id": "op_example" }
}
```

Responses for valid dispatched requests have the same `recode` extension on success and method failure, so `trace_id` and `operation_id` remain available when a method fails. Parse and invalid-envelope errors that cannot establish a valid operation context may not include this extension. The API client prints both IDs before the full response; use `trace_id` to find the backend trace and `operation_id` to correlate structured logs and related spans. Errors use standard codes `-32700` (parse), `-32600` (invalid request), `-32601` (unknown method), `-32602` (invalid parameters), and `-32001` (backend failure). Domain errors may use other documented codes and optional `error.data`.

Every successful state-changing method publishes `rpc/writeCompleted` on the frontend's stdio connection, regardless of whether the request arrived over stdio or HTTP. The event carries the RPC method and its operation/trace IDs; it is emitted for JSON-RPC notifications without an `id` as well. This lets the extension update visible state and show its native completion notification for externally initiated writes. `source/changed` remains the generated-source invalidation event and is emitted for source/type mutations with file/version metadata. HTTP callers still receive only their ordinary request/response result; HTTP does not provide a server-push stream. A notification write event is best-effort and does not change the result of an already committed mutation if stdio publication fails.

## Method Reference

Every method below is a JSON-RPC method name (not a REST route). Empty parameter objects are written as `{}`. Required/optional markers and field details are defined by the linked contract types. Unless stated otherwise, results are the named DTO from `contracts/src/index.ts`.

The five paginated hypothesis read methods accept an optional `snapshot` lease and return `snapshotId`. A token pins follow-up reads across these methods to one immutable project revision; cursors carry that lease automatically. The backend keeps at most eight process-local epochs and refreshes a ten-minute idle lifetime on use. Project close, process restart, eviction, or idle expiry invalidates a token with `-32009`; these leases do not provide durable historical reads. When both `snapshot` and a cursor are supplied, they must name the same epoch.

### Workspace and Project

| Method | Parameters | Result and behavior |
|---|---|---|
| `workspace/load` | `{}` | `WorkspaceSnapshot`: image identity/range/architecture, function summaries, backend version/build timestamp, and optional project/generated-source state. |
| `workspace/initialize` | `WorkspaceInitializeRequest`: required `rootPath`; optional `project: ProjectDescriptor`. | `GeneratedSourceTree`: generated `recode` root, source version, and generation progress. Initializes/reconnects the workspace; analyzed projects start missing function artifacts in a bounded background worker, while function inventory and files remain deferred for unanalyzed projects until analysis completes. |
| `project/status` | `{}` | `ProjectStatus`: `state` (`closed`/`open`), `analysisStatus` (`not-analyzed`/`ready`), and optional project descriptor. |
| `project/create` | `{ project: ProjectDescriptor }`; descriptor fields: `id`, `name`, `rootPath`, `binaryPath`, `architecture`, `compiler`, optional `analysisComplete`, and optional `fixtureProfile: "test-analyzers-integration"`. | `ProjectStatus`. Opens/loads the described binary project. The fixture profile is an explicit opt-in used by `dev:extension:real:ready` and runtime RPC integration tests; ordinary onboarding seeds generic primitives only. |
| `project/close` | `{}` | `ProjectStatus`. Closes the active project and clears its process-local generated-source and listing state. |

### Project Event History

| Method | Parameters | Result and behavior |
|---|---|---|
| `events/facets` | `{}` | `{ kinds, sources, targetKinds }`, each derived from the complete indexed project history rather than the currently loaded page. |
| `events/list` | Optional `query` (up to 256 UTF-8 bytes), exact `kind`, `source`, `targetKind`, `targetId`, `operationId`, inclusive `fromMilliseconds`, exclusive `toMilliseconds`, `snapshotSequence`, `beforeSequence`, and `pageSize` (`1..100`, default `50`). Sequence and timestamp values are unsigned decimal strings. Search terms are matched as literal substrings across readable event facts. | `{ items, snapshotSequence, nextSequence, pageSize }`. Returns readable newest-first summaries with a detailed `description` of each event's project-state effect, from backend trigram FTS search and exact filters. The first page pins a high-water sequence; pass it with `nextSequence` as `beforeSequence` to continue that same view. |
| `events/get` | `{ eventId, snapshotSequence }` from a list result. | The selected summary, including the same detailed project-state `description`, schema-decoded field values when supported, and technical event/aggregate/correlation/causation/idempotency/checksum provenance. The payload prefix is capped at 64 KiB; `payloadEncoding` identifies the event schema, `payloadTransferEncoding` is `utf8` or `base64`, and `detailsAvailability` reports `available`, `partial`, or `unsupported`. Stale selections return `null`. |

Event rows keep opaque identities and addresses out of their prominent presentation. The inspector exposes these details explicitly. Legacy events are grouped only when an explicit logical `operation_id` was stored in the event payload; the backend never treats a correlation ID as a transaction identity. Older persisted projects rebuild the SQLite history index from their append-only event log as the project opens.

### Debugging

Each live launch/attach and trace open owns a separate opaque `sessionId`, so multiple sessions for the same executable can be controlled concurrently. The backend remains the single RPC/HTTP owner and runs each live DbgEng session in a private sibling worker process; this isolates continue/step/pause across sessions. Worker requests and asynchronous events are forwarded through the existing framed stdio channel, with no worker HTTP listener or discovery entry. Session DTOs identify live versus trace sessions and stable states. The supported native implementations are reported by `debug/capabilities`; unavailable platform services return a diagnostic rather than a mock capability.

| Method | Parameters | Result and behavior |
|---|---|---|
| `debug/capabilities` | `{}` | `DebugCapabilities`: live/trace availability and diagnostics, registry limit, and maximum memory-read size. |
| `debug/processes` | `{}` | `DebugProcess[]`: visible local process ID and image path for native attach pickers. Command line is empty when the platform cannot provide it; the process state is `unknown` until a debugger session observes it. |
| `debug/sessions` | `{}` | `DebugSession[]`: all backend-owned live and trace sessions. |
| `debug/launch` | `DebugLaunchRequest`: `program`; optional `workingDirectory`, `arguments`, `environment`, `inheritEnvironment`, target description, first-chance exception policy, operation timeout, and opt-in `runtimePatchPath`. | `DebugSessionCreated`: new isolated session plus process identity. With `runtimePatchPath`, the x64 DLL is loaded after the launched image reaches its PE entry point and the optional `ReCodePatchInitialize` export completes before launch returns; `runtimeLibrary` contains the load result. |
| `debug/attach` | `DebugAttachRequest`: decimal-string `processId`; optional target description, first-chance exception policy, operation timeout, and opt-in `runtimePatchPath`. | `DebugSessionCreated`: new isolated session plus attached process identity; an optional runtime library is loaded and initialized before attach returns. |
| `debug/trace/open` | `{ tracePath }` | `{ session, trace }`: creates a read-only replay session and returns trace bounds, process metadata, and thread/module/exception counts. |
| `debug/session/close` | `{ sessionId, action? }`; live actions are `detach` or `terminate`; trace action is `close`. | `DebugOperationResult`. Closes only the named session. Without `action`, an attached target is detached and a launched target is terminated; trace sessions are closed. |
| `debug/session/library/load` | `RuntimeLibraryLoadRequest`: `sessionId`, `libraryPath`, optional `initializerSymbol` (defaults to `ReCodePatchInitialize`). | `RuntimeLibraryLoadResult`: target `moduleBase`, `alreadyLoaded`, and `initialized`; initializer status `1` means installed, `2` means already initialized. Loader/initializer failures include `runtimeLibraryFailureCode` and remediation in `error.data`. |
| `debug/session/state` | `{ sessionId }` | Session state, continuation flag, process metadata, current thread, current instruction pointer, and optional full-width trace position. Replay state includes the selected trace thread and cursor instruction. |
| `debug/session/threads` | `{ sessionId }` | `DebugThread[]`: per-thread state and current instruction pointer. |
| `debug/session/thread/select` | `{ sessionId, threadId }` | `{ threadId, selected }`; changes the thread used by register, stack, and step operations. |
| `debug/session/registers` | `{ sessionId, threadId? }` | `DebugRegister[]`: architecture metadata, raw `hexBytes`, and explicit byte order for sampled values. |
| `debug/session/stackTrace` | `{ sessionId, threadId?, maximumFrames? }` | `DebugStackFrame[]`: runtime instruction, stack/frame pointers, function, module identity, and per-frame PDB path/line when available. |
| `debug/session/source/resolve` | `{ sessionId, path, line, moduleBase? }`; `line` is one-based and optional `moduleBase` disambiguates identical source paths. | All `DebugNativeSourceAddress[]` returned by DbgEng for the PDB line, including runtime instruction and module identity. A missing or unloaded PDB source resolves to an empty array so the client can retain a pending breakpoint. |
| `debug/session/frame/variables` | `{ sessionId, threadId, frameLevel, scope?, expression? }`; scope is `locals`, `arguments`, or `children`, with `expression` required for children. | `DebugNativeVariable[]` for the requested thread and zero-based stack frame. Values are sampled from DbgEng's current PDB scope and do not retain native symbol handles. |
| `debug/session/frame/evaluate` | `{ sessionId, threadId, frameLevel, expression }` | One `DebugNativeVariable` evaluated by DbgEng in the selected native PDB frame, with type, value, child count, and optional storage address. |
| `debug/session/memory/regions` | `{ sessionId }` | `DebugMemoryRegion[]`: readable/writable/executable target ranges. |
| `debug/session/memory/read` | `{ sessionId, address, size }` | `DebugMemoryRead`: requested/transferred lengths, completion flag, and lowercase hexadecimal `hexBytes` prefixed with `0x`. Reads are bounded by `maximumMemoryRead`. |
| `debug/session/memory/write` | `{ sessionId, address, hexBytes }` | Live-only `DebugOperationResult` with `writtenSize`; replay sessions return an unsupported/read-only error. |
| `debug/session/modules` | `{ sessionId }` | `DebugModule[]`: full path, runtime base, size, and symbol-load state. |
| `debug/session/symbol/resolve` | `{ sessionId, name }` | `{ name, address }` for a name resolved in that session's process. |
| `debug/session/events` | `{ sessionId, maximumEvents? }` | Ordered `DebugSessionEvent[]`; HTTP clients poll this queue because HTTP is request/response only. |
| `debug/session/continue` | `{ sessionId }` | `DebugOperationResult` immediately acknowledges the nonblocking continuation. Completion arrives later through `debug/event` on stdio or as an `operationCompleted` entry from `debug/session/events`. |
| `debug/session/pause` | `{ sessionId }` | `DebugStopReason` after the target has stopped. |
| `debug/session/step` | `{ sessionId, action?, count?, sourceLevel? }`; action is `into`, `over`, `out`, `forward`, or `back`. For live native PDB frames, `sourceLevel: true` applies DbgEng source-line stepping to `into` or `over`; other live steps retain instruction behavior. Replay `over` steps one selected-thread instruction; for a call, it tracks nested call/return callbacks until the original dynamic call returns to its starting activation, including recursive and mutually recursive callees that reuse the same return PC. A trace boundary or replay limit before that return is reported without a completed result. Replay `out` tracks nested calls on the selected thread and completes at the current frame's return event. `count` applies to `into`/`forward`/`back` only. | Live sessions return `DebugStopReason`; replay sessions return `DebugTraceStepResult` for all supported actions. |
| `debug/session/stepLine` | `{ sessionId, addresses, maximumInstructions? }`; `addresses` is the bounded set (maximum 65,536) of runtime instruction VAs mapped to the current generated C line. `maximumInstructions` is 1-256 and defaults to 32. | `DebugLineStepResult`: last stop reason, instructions executed, and whether the actual instruction pointer left the supplied line address set. Live-only; Step Over is applied between each address check. Intermediate `stepComplete` notifications are suppressed for the batch; the result is authoritative. |
| `debug/session/breakpoints` | `{ sessionId }` | `DebugBreakpoint[]`, including enabled state, hit count, and all owner groups. Replay code breakpoints are logical session entries installed as temporary TTD execute watchpoints during directional continue. |
| `debug/session/breakpoints/set` | `DebugBreakpointGroupRequest`: `sessionId`, `groupId`, and exactly one full replacement list: legacy `addresses`, or `breakpoints` entries with `address` and optional `oneShot`. A persisted listing owner may update the one-shot setting of its shared native breakpoint, and that setting applies to every owner. | `DebugBreakpointLocation[]`; repeated addresses from different groups share the session breakpoint until the last owner removes it. One-shot entries are retired from all session groups when hit. |
| `debug/session/breakpoint/enable` | `{ sessionId, breakpointId, enabled }` | Updated breakpoint ID and enabled state. Replay sessions apply the change to the logical breakpoint registry used by continue and reverse-continue. |
| `debug/session/breakpoint/remove` | `{ sessionId, breakpointId }` | Breakpoint ID and whether it was removed. |
| `debug/session/watchpoints` | `{ sessionId }` | `DebugWatchpoint[]`, including optional user name, access mode, and hit count. |
| `debug/session/watchpoint/add` | `{ sessionId, address, size?, access?, name? }`; size is one through eight bytes; access is `read`, `write`, or `readWrite` for DbgEng memory breakpoints. | Named `DebugWatchpoint` created by the live engine. |
| `debug/session/watchpoint/enable` | `{ sessionId, watchpointId, enabled }` | Updated watchpoint ID and enabled state. |
| `debug/session/watchpoint/remove` | `{ sessionId, watchpointId }` | Watchpoint ID and whether it was removed. |
| `debug/session/trace/info` | `{ sessionId }` | `DebugTraceInfo`; trace positions are decimal strings to preserve unsigned 64-bit values. |
| `debug/session/trace/position` | `{ sessionId }` | Current `DebugTracePosition` using exact decimal strings. |
| `debug/session/trace/seek` | `{ sessionId, sequence, steps }`; `sequence` and `steps` are decimal strings. | New `DebugTracePosition`. |
| `debug/session/trace/step` | `{ sessionId, direction?, count? }`; direction is `forward` or `backward`. | `DebugTraceStepResult` with the new cursor and stop category. |
| `debug/session/trace/continue` | `{ sessionId, direction? }`; direction is `forward` or `backward`. | `DebugTraceStepResult`; replay runs to the nearest enabled code breakpoint, recorded exception, or trace boundary. A breakpoint at the current cursor is passed before searching to prevent a repeat stop. |
| `debug/session/trace/watchpoint` | `{ sessionId, address, size?, access? }` | `DebugTraceStepResult` after replaying to the matching access or trace boundary. |

The backend adds `image.preferredImageBase` to `workspace/load`; the existing `imageBase` continues to mean the first listing row. Runtime/image conversion is valid only for a loaded module whose normalized path matches the analyzed project binary and whose RVA lies inside its module size. If DbgEng reports only a basename for the main executable module, the adapter resolves the session PID to its full process image path and qualifies the module only when the process path and module basename identify the analyzed executable. Clients must not infer an image mapping from a process-wide offset or an unverified basename. `source/resolveAddress` then resolves an exact preferred-image instruction VA through the bidirectional generated instruction/source map to `documentPath`, `functionId`, and a zero-based C++ source line/range. Unknown or mismatched modules remain unmapped.

`debug/event` is a stdio notification carrying either a core session event or asynchronous `continue` completion. Launched live processes forward standard output and standard error as `processOutput` events with `stream` set to `stdout` or `stderr` and a UTF-8 `text` chunk. Notifications include the owning `sessionId`; clients must ignore events for other sessions. HTTP agents use `debug/session/events` to collect those events without adding a second server-push transport.

An unsuccessful asynchronous `continue` completion includes a stable integer `diagnosticCode` from `core::DiagnosticCode`. The values are append-only and mirror the shared TypeScript [`DiagnosticCode`](../../../re-vscode/contracts/src/index.ts) contract: `0` unknown, `1` invalid argument, `2` I/O failure, `3` parse failure, `4` resource unavailable, `5` resource mismatch, `6` conflict, `7` cancelled, `8` timeout, `9` project closed, `10` queue full, `11` event corrupt, `12` projection failure, `13` unsupported, `14` committed projection pending, and `15` committed notification pending. Codes 14 and 15 mean the request's event history has already committed; clients should retry with the same idempotency keys and event IDs so projection catch-up or at-least-once subscriber delivery can finish safely.

### Trace Recording

Recording is coordinated by the provider-neutral `TraceRecordingCoordinator`, which owns validation, output-name selection, one active session, duration enforcement, status sampling, and shutdown. `ITraceRecorder` supplies provider metadata, process discovery, validation, asynchronous recording, and a non-destructive stop operation. The Windows implementation translates those requests to TTD.exe; TTD command-line options are not part of the core model. HTTP clients poll `traceRecorder/status` because the listener is request/response only.

| Method | Parameters | Result and behavior |
|---|---|---|
| `traceRecorder/providers` | Optional `{ providerConfiguration: Record<string, string> }` | `{ provider }`: provider label, artifact extension, optional `diagnosticLogExtension`, health/diagnostic, and data-driven capabilities. The Windows provider accepts `executablePath`; an empty value uses the system `PATH`. |
| `traceRecorder/targets` | `{}` | `{ targets, defaultOutputDirectory }`: project executable candidates and the project's `recode/traces` destination when a workspace is open. |
| `traceRecorder/processes` | `{}` | `{ processes }`: attachable processes with positive PID, name, executable, architecture, and optional elevation state. Non-attachable PID-zero system entries are omitted. |
| `traceRecorder/validate` | `{ request }` | `{ valid, outputTrace }` or a domain error. Validates target/options/provider health, output directory, safe name, and collision policy without starting a process. |
| `traceRecorder/start` | `{ request }` | `TraceRecordingSnapshot`: reserves a session and returns its initial lifecycle state. The request carries a launch/attach target, output directory/name/naming strategy, optional `keepDiagnosticLog` (defaults to false), full/rolling retention, optional duration and byte limits, child-process choice, module filters, and opaque provider configuration. |
| `traceRecorder/stop` | `{ sessionId }` | `TraceRecordingSnapshot`: requests provider stop for that session. It never terminates a target process. |
| `traceRecorder/status` | Optional `{ sessionId }` | The named or current `TraceRecordingSnapshot`, including state, target, elapsed time, sampled file size, limits, completion reason, child traces, and bounded diagnostics. |

The coordinator enforces `maximumDurationMs` on the backend and reports `durationLimitReached`; this works even if the editor closes. `maximumFileSizeBytes`, rolling mode, children, module filters, and replay CPU/virtual CPU settings are advertised through provider capabilities, with provider-specific values carried only in `providerConfiguration`. Existing trace and advertised diagnostic companion files are never silently replaced: explicit naming fails on collision, while numeric/timestamp strategies choose an unused stem. `keepDiagnosticLog` controls whether a provider-created companion log remains after capture; the Windows TTD provider removes its `.out` sidecar when the option is false. Backend shutdown requests a provider stop and joins the session worker. TTD attach may leave its injected recorder components in the target after tracing stops, as documented by Microsoft; stopping capture does not kill the target.

### TTD Function Snapshots

Function snapshot extraction replays a recorded trace and writes portable, isolated test inputs beneath each selected function's existing generated `build/tests` directory. A selected batch is processed in one ordered replay so call boundaries and nested target invocations retain one shared trace order.

| Method | Parameters | Result and behavior |
|---|---|---|
| `traceTestSnapshot/create` | `{ tracePath, functionId, limit?, schemaFile? }` for one function, or `{ tracePath, functionIds: string[], limit? }` for a selected batch. The ID forms are mutually exclusive; the batch must be non-empty and contain unique IDs. `limit` is an optional per-target invocation bound. `schemaFile` is accepted only for one `functionId`, must be a direct-child `.json` filename under that function's `build/tests/snapshots/schemas` directory, and selects a parsed `recode.snapshot_recording_schema` version 1 document. Omit it to decompile full High P-Code SSA, derive ENTER/LEAVE and known-callee schemas, then record through Windows TTD. Identical generated schema content reuses the existing content-addressed file. | Aggregate counts and one result per selected target, including status, scanned/created invocation counts, snapshot file paths, and bounded diagnostics. Snapshot files are written under `build/tests/snapshots`; linked schema artifacts live under `build/tests/snapshots/schemas` and are referenced by a relative `schemas/<filename>` path. A single selected function's snapshot directory is created by this method; batch capture only visits functions with an existing generated test project and always uses automatic High-Pcode schemas. |
| `traceTestSnapshot/createAll` | `{ tracePath, limit? }` | The same result shape for every function that already has a generated test project. Each target is decompiled before TTD replay, and its High-Pcode graph supplies memory access paths, call sites, and return boundaries to the provider-independent recorder. |

Target status is `created`, `no_invocations`, `unsupported`, or `failed`. An unsupported invocation is omitted from generated snapshots and includes diagnostics; callers should inspect the target details even when the RPC itself succeeds. Both methods publish `rpc/writeCompleted` after successful RPC completion.

### Analysis and Functions

| Method | Parameters | Result and behavior |
|---|---|---|
| `analysis/catalog` | `{}` | `AnalyzerDefinition[]`, including settings/defaults exposed by each analyzer. |
| `analysis/start` | `AnalysisStartRequest`: `analyzerIds: string[]`, `settings: Record<string, Record<string, boolean \| number \| string>>`. | `AnalysisResult`: analysis ID, completed status, terminal events for actual native analyzer stages (completed, skipped, or disabled). While the synchronous request runs, the real backend publishes analysis/progress snapshots on its stdio JSON-RPC connection. After successful analysis, the backend starts deferred function-source generation in a bounded background worker. |

analysis/progress is an outbound stdio notification associated with analysis/start. Its payload contains operationId, a request-scoped monotonic sequence, elapsed steady-clock microseconds for the whole request, the coarse phase and stage message, a complete bounded analyzer ledger, and completed/total unique-analyzer counts. Each analyzer row includes invocation count, cumulative callback microseconds (including analyzer finalization), input-event records, summed distinct input addresses per invocation, emitted state-change records, and a sparse `entityDelta` object. Entity deltas are signed net cardinality changes for independent artifact collections (functions, instructions, references, data, symbols, strings, and other recorded families); positive values mean collection growth and negative values mean shrinkage. These figures do not count in-place refinements that leave a collection size unchanged, and input addresses/event records can recur in later invocations or other analyzer rows. Analyzer states distinguish pending, running, completed, skipped, disabled, and failed; a running analyzer does not include a percentage because the current analyzer contract does not expose internal work fractions. The overall UI percentage is an estimate based on enabled unique stages and remains below 100% until analysis/start succeeds. Progress delivery is best-effort and cannot fail analysis. An authenticated HTTP caller still receives only the final request/response result; HTTP does not stream this notification to that caller.
| `function/get` | `{ functionId }` | `FunctionMetadata`: summary plus signature, namespace, parameter, and local metadata. |
| `function/reports/generate` | `{ functionIds?, limit? }`; omit `functionIds` to select all local functions, otherwise pass a non-empty unique string array; `limit` is an optional positive integer applied after selection and entry-address ordering. | `{ imageId, totalLocalFunctionCount, generatedFunctionCount, limit, functionOrder, reports }`; each report contains `functionId`, `name`, `entryAddress`, original instruction and low-P-Code operation counts, and complete Ghidra-oracle-style Markdown. Reports use entry-address ascending order and exclude external functions. Markdown includes function information, a collapsible caller/callee section with address-named Markdown links, intersecting memory blocks, collapsible low P-Code, and generated C source. Native call relationships include resolved local direct calls and unconditional branches from one function body to a different local function entry as tail-call relationships; intra-body branches and unresolved indirect calls are omitted. Full-project calls return all report text in one response, so use `limit` or `functionIds` when a smaller response is needed. |
| `function/candidates` | `{ functionId }` | `FunctionBodyCandidateListing`: project revision, selected/conflicting candidate IDs, and supported or historical body alternatives at the function entry. Each candidate returns half-open ranges, decoder instruction starts, eligibility, and body-owned names; raw instruction bytes are not exposed. |
| `function/candidate/select` | `FunctionCandidateSelectRequest`: `functionId`, `candidateId`, optional `expectedRevision`. | `FunctionCandidateSelectResponse`: persisted selection revision and generated source invalidations. The candidate must remain supported for the exact entry; stale revisions return `-32009`, while missing or unsupported candidates return `-32602`. Successful selection refreshes the compatibility projection and invalidates that function's `.cpp` and `.h` documents. |
| `function/prototype/set` | `SetFunctionPrototypeRequest`: `functionId`, complete `prototype`. | `MutationResponse`; assigns the ordinary function's canonical core signature and reports regenerated source files. |
| `function/prototype/search` | `PrototypeSearchRequest`: `query`, optional `limit`. | `PrototypeSearchResponse`: ranked existing function/signature-type matches, maximum 50, and `hasMore`. |
| `runtimePatch/editFunction` | `RuntimePatchEditFunctionRequest`: `functionId`; optional `implementation` (`replacement` or `hook-only`). | `RuntimePatchEditFunctionResult`: `implementation-required`, `existing`, or `created` status and the editable source path. This prepares a copy for later SDK compilation; it does not build, load, or invoke the patch. |
| `function/resolveAddress` | `{ imageId, address }` | `FunctionSummary` or `null` when no function owns the address. Address strings accept the contract's canonical address form. |
| `function/dependencies` | `{ functionId }` | `FunctionId[]` for direct function dependencies. |
| `cfg/get` | `{ functionId }` | `ControlFlowGraph`: entry block, basic blocks, typed edges, and version. The backend derives leaders and branch/fallthrough edges from decoded instruction flow when an older or initial function snapshot has no stored blocks. Conditional taken and fallthrough edges are returned as `conditional-true` and `conditional-false`. |
| `highPcode/get` | `{ functionId, mode? }`, where `mode` is `full` (default) or `simplified` | `HighPcodeGraph`: operations, SSA values/uses, instruction mapping, rendered text, version, and the selected graph mode. Full mode preserves the exact High P-Code/SSA projection. Simplified mode conservatively contracts single-use temporary/register COPY chains in the native backend, including transparent copies directly before RETURN while retaining the return operation. It emits optional `edgeOnlyValueIds` for verified, unnamed unique-space temporaries and register-backed values with surviving producers and consumers. Such values remain in the SSA payload with their provenance, while the viewer draws one labeled operation-to-operation edge per input use, including fan-out. The simplifier does not remove PHI/merge, control, call, memory, or cast operations; named/addressable values, dead outputs, and values with inconsistent or incomplete def-use data remain visible as nodes. Simplified operations, values, and rewritten input edges include original operation/value provenance; rewritten input edges also retain bypassed operation addresses for source-address search. Addressable source variables also carry optional `symbolId`, current `symbolName`, and `displayType`; each value's `space`, `offset`, and `size` describe its RAM, register, or stack storage for debugger inspection. RAM offsets are preferred-image addresses and must be mapped through the exact loaded image before a process-memory read. |
| `hypothesis/get` | `{ hypothesisId, snapshot?, cursor?, maxBytes? }`; `maxBytes` defaults to 65536 decoded bytes and is bounded to `1..1048576`. | `HypothesisPayloadPage`: immutable hypothesis identity metadata, `revision`, `snapshotId`, and one Base64-encoded byte chunk of the canonical payload. The query copies only the requested stored byte range. Decode and concatenate chunks before interpreting the record schema. Send the cursor with the same `hypothesisId` to resume its pinned epoch, or pass a `snapshot` from any hypothesis response to begin another read at that same revision. The endpoint never returns dense registry handles or the full payload in one response. |
| `hypothesis/graph/neighborhood` | `{ focusType, focusId, relation, snapshot?, cursor?, pageSize? }`; hypothesis relations are `all`, `supports`, `dependents`, and `ownership`; derivation supports `premises`. `all` bundles the first page of the three direct hypothesis relations; page size defaults to 8 and is bounded to `1..24` per relation. | `HypothesisGraphNeighborhood`: deduplicated stable-ID hypothesis/derivation summaries, typed directed provenance edges, and relation-specific continuation pages from one retained snapshot. Hypothesis nodes include identity, scope, required references, and payload byte count; payload bytes are read through the bounded `hypothesis/get` endpoint. Derivation nodes include conclusion, rule key, scope, premise count, and current active/inactive activation state. Eligibility remains `unknown` because this query contract does not currently expose a generic per-ID grounded-state lookup. `premise` edges point hypothesis в†’ derivation, `conclusion` edges point derivation в†’ hypothesis, and `owner` edges point owner в†’ child. Expanding a derivation pages only its premises. Cursors bind focus, relation, revision, and snapshot; every response is capped at 1 MiB. |

The same `values` rows may include `registerName` for register-space values. When the active project language resolves the exact storage offset and width, this is the processor register alias from Sleigh; it is presentation metadata and does not replace `highVariableName` or the persisted graph identity. Unsupported or unnamed storage ranges omit the field.

| `hypothesis/explain` | `{ hypothesisId, snapshot?, cursor?, maxRecipes?, maxDepth?, maxItems?, maxBytes?, expansionCursor? }`; `maxRecipes` defaults to 16 and is bounded to `1..64`. Set `maxDepth` (0..16) to start depth-first proof expansion; `maxItems` defaults to 32 and is bounded to `1..64`; `maxBytes` defaults to 1 MiB and is bounded to `1..1048576`. Continue with `expansionCursor` alone (it preserves the root, snapshot, and depth cap); page size and byte budget may change. | `HypothesisExplanationPage`: proposition identity, `revision`, `snapshotId`, mandatory `ownerReferences`, and a bounded page of direct OR-alternative recipes with their AND-premises and current `activeActivationIds`. Optional `expansion` contains depth-first `hypothesis` and `derivation` rows; owner links remain separate from traversed proof-premise edges. Each response byte budget includes direct and recursive pages. The recursive cursor is independent of `cursor`/`maxRecipes`. A depth-limited derivation marks `depthLimited`, sets `truncatedByDepth`, and leaves `complete: false`; callers must restart with a larger depth to see omitted premises. Active assertion tags do not claim that the recipe's full dependency closure is grounded; hypothesis rows report current grounded eligibility. Foreign/malformed cursors return `-32602`, a mismatched snapshot returns `-32602`, and an unknown/expired lease returns `-32009`; a response over `maxBytes` returns `-32002`. Complete route/context explanation and cold-partition behavior remain pending. |
| `hypothesis/dependencies` | `{ hypothesisId, mode, snapshot?, cursor?, pageSize? }`; `mode` is `ownership`, `premises`, or `dependents`; `pageSize` defaults to 32 and is bounded to `1..64`. | `HypothesisDependencyPage`: indexed direct links where ownership returns mandatory child hypotheses, premises returns alternative recipe IDs for a conclusion, and dependents returns recipes using the requested evidence plus their conclusion IDs. These relations stay distinct so owners are never mistaken for proof evidence. The complete encoded page is capped at 1 MiB. The response includes `revision` and `snapshotId`; cursors pin the same epoch across commits. |
| `hypothesis/candidates` | `{ subject, kind?, scope?, snapshot?, cursor?, pageSize? }`; optional `kind` and `scope` filters are exact; `pageSize` defaults to 32 and is bounded to `1..64`. | `HypothesisCandidatePage`: stable proposition IDs with kind, subject, scope, mandatory owners, canonical payload byte count, grounded eligibility, revision, and snapshot identity. The endpoint returns summaries only; fetch payload bytes through `hypothesis/get`. Unknown subjects return an empty page, and the complete encoded page is capped at 1 MiB. Function-body selection remains available through `function/candidates`. |
| `hypothesis/list` | `{ scope: { type: 'function', functionHypothesisId } \| { type: 'subject', subject }, snapshot?, cursor?, pageSize? }`; page size defaults to 32 and is bounded to `1..48`. | `HypothesisListPage`: stable-ID ordered hypothesis rows, bounded payload previews, grounded eligibility, direct support recipe counts, mandatory owners, nullable `ownerDepth`, and evidence-source references. Function scope begins at one exact body candidate and follows bounded ownership and reverse evidence links. Cursors bind scope, revision, and snapshot; each response is capped at 1 MiB. |
| `instructions/get` | `InstructionRangeRequest`: `imageId`, `startAddress`, `endAddress`, optional `maxInstructions`. | `InstructionRangeResponse`: instructions, range boundary flags, owning `blockId`/`isBlockEntry`, and version. Each instruction's block ownership uses its containing block; older blockless snapshots use the same decoded-flow CFG recovery as `cfg/get`. |
| `decompiler/get` | `{ functionId }` | `DecompilerDocument`: C source text and source version. |
| `decompiler/candidateGet` | `{ candidateId }` | `CandidateDecompilerDocument`: candidate-specific C source, High P-Code, control-flow text, status, owning function, and pinned read revision. |
| `instruction/delete` | `DeleteInstructionRequest`: `imageId`, `functionId`, `address`. | `DeleteInstructionResponse`: deleted address, updated function metadata, instruction version, and CFG. |


The `highPcode/get` response also carries optional `highControlFlowBlocks` and `highControlFlowEdges` for clients that need the transformed native CFG. Each operation may include `parentBlock`; `MULTIEQUAL` operations include ordered `phiInputs` with the predecessor block and paired outgoing/incoming slot ordinals when available. An edge may include `conditionState`, the numeric DFG-local `branchConditionValue`, `nativeTrueEdge`, and the raw native Boolean-flip/fall-through flags. A CBRANCH terminator can be absent from the alive High P-Code operation list after optimization, so clients should use the edge's value ID and not require a serialized CBRANCH operation. These identities belong to the High CFG used by SSA and must not be inferred from the separately decoded `cfg/get` result. Older backends may omit these optional fields.

Addressable `highPcode/get` values may also include `firstUseAddress`, the canonical address string for the mapped HighSymbol's first-use scope. It accompanies `symbolId`, `symbolName`, and `displayType` when the native value is tied to a mapped local. Clients that create a local type binding should preserve this scope alongside storage so locals that reuse one register remain distinct. Dynamic locals continue to use their PC-plus-DynamicHash identity and do not expose this mapped-storage field.

`FunctionMetadata.prototype` is present when the native or decompiled declaration
can be recovered. The prototype shape contains `returnTypeId`, `returnTypeName`,
ordered `parameters` (`id`, `name`, `typeId`, `displayType`, `ordinal`,
optional `comment`, and ABI `storage` when one register, stack, or RAM location
is known), optional function-level `comment`, `callingConvention`, optional
`compilerSpecId`, and the `varargs`, `noReturn`, `inline`, and `thisCall` flags.
Storage is omitted when the backend cannot describe one supported location;
clients must present that state as unavailable rather than infer a register.
`function/prototype/set` validates referenced type IDs, unique C++ parameter
identifiers and stable parameter IDs, and a non-empty calling convention, then executes
`AssignFunctionSignature`. Compatible existing ABI storage is retained only
when a parameter's type and ordinal still match; storage is not reused after
calling-convention or type changes. Parameter IDs are serialized with function events and remain attached to rows when declaration order changes. Older events without IDs replay with empty IDs, and the RPC view supplies ordinal-based IDs until the next edit. The prototype is function state and does not create a visible
function-signature datatype. Omitting the function-level comment preserves its
saved value; an empty string clears it.

When decompiler output contains width-only types such as `undefined`,
`undefined1`, or `undefined8`, the backend exposes matching `unknown` type descriptors in the primitive catalog.
Their stable IDs, display names, and storage widths are preserved in the
editable prototype until the user assigns more specific types.

`function/prototype/search` scans function names/IDs/entries and explicit
function-signature type names/IDs/paths on the backend; the full catalogs are
never sent to the selector. An empty query returns the first ranked page for
the closed selector. Non-empty queries shorter than two characters return no
matches. The default result limit is 25 and the backend caps it at 50. Ranking
is exact name, name prefix, name substring, then other matched fields. Each
result contains `kind`, `id`, and `name`, plus optional `path` for types or
`entry` for functions. `hasMore` indicates that the user can refine the query.
Missing/non-string queries or non-positive limits return `-32602`; a missing
project returns `-32001`.

### Listing, Bookmarks, and Settings

| Method | Parameters | Result and behavior |
|---|---|---|
| `listing/info` | `{ imageId }` | `ListingInfoResponse`: listing identity/count/address bounds/version and current `ListingSettings`. |
| `listing/range` | `ListingRangeRequest`: `imageId`, `startPosition`, `count`, optional `requestToken`, optional `debugSessionId`. | `ListingRangeResponse`: page entries and listing version. Without `debugSessionId`, rows come from the analyzed image. When supplied, it must identify a stopped live or TTD trace session containing the analyzed image; the backend overlays memory at that session's current stop or trace cursor, re-decodes instruction bytes and refreshes typed data fields, then echoes the same ID in `debugSessionId`. Rows that cannot be decoded or formatted retain their current runtime bytes as `DB` or hexadecimal fallback values. Invalid identities return `-32602`; a running or image-mismatched session returns `-32002`; memory-read failures preserve their debugger RPC error. |
| `listing/resolvePosition` | `ListingPositionRequest`: `imageId`, `address`. | `ListingPositionResponse`: position, entry ID, and canonical address. |
| `listing/edges` | `ListingEdgesRequest`: `imageId`, `startPosition`, `endPosition`. | `ListingEdgesResponse`: visible jump/call/return edges and listing version. |
| `listing/bookmarks` | `{}` | `Bookmark[]`. |
| `listing/bookmark/create` | `BookmarkCreateRequest`: `entryId`, `address`, `color` (`blue`, `green`, `yellow`, `red`, `purple`), `comment`. | The created `Bookmark`. |
| `listing/bookmark/update` | `BookmarkUpdateRequest`: `bookmarkId`, `color`, `comment`. | The updated `Bookmark`. |
| `listing/bookmark/delete` | `{ bookmarkId }` | `{ bookmarkId }` for the removed bookmark. |
| `listing/breakpoints` | `{}` | `Breakpoint[]`. |
| `listing/breakpoint/set` | `BreakpointRequest`: `entryId`, `address`, `enabled`, optional `name` (1-128 characters), and optional `oneShot`. | Named `Breakpoint` with its one-shot setting, or `null` when disabling/removing it. The name is indexed by Global Search. |
| `listing/settings/get` | `{}` | `ListingSettings`: visibility flags, `maxPCodeLines`, and address/bytes/code column widths. |
| `listing/settings/set` | Full `ListingSettings` object. | The accepted `ListingSettings`. |

### Generated Source and Symbols

| Method | Parameters | Result and behavior |
|---|---|---|
| `source/tree` | `{ backgroundGeneration?: boolean, generateAll?: boolean }`; `backgroundGeneration: true` requests non-blocking materialization; `generateAll: true` explicitly requests every function. | `GeneratedSourceTree`: canonical type/global/function file inventory plus generation progress. The automatic full-generation threshold defaults to 500 and is configurable with `RECODE_AUTO_FUNCTION_GENERATION_LIMIT` in the backend process environment or `.env` file. Projects at or below the configured threshold keep automatic generation. Larger projects leave missing function artifacts deferred; opening one function uses `source/refreshEntity` to generate only that function. The Command Palette's **ReCode: Generate All Function Sources** command sets both flags to start the complete low-priority background pass. That worker writes each completed `.cpp`/`.h` without holding the serialized RPC request while native decompilation waits. A source-versioned manifest lets a complete generated tree be reused on later opens. |
| `source/tree/status` | `{}` | `SourceTreeGenerationStatus`: `idle`, `queued`, `running`, `complete`, or `partial`, completed/total function count, and per-function failures. Poll this lightweight endpoint while generation is queued/running; if queued after a prior job is cancelled, refresh `source/tree` to start the replacement job. |
| `source/map` | `SourceMapRequest`: `documentPath`; optional `includeHighPcodeSourceNodes` boolean. | `SourceMapDocument`: source entity ranges, semantic instruction mappings, and (for generated function sources) separate debugger-only instruction coverage mappings. Semantic mappings include direct Clang provenance and SSA data-flow predecessors; coverage mappings associate otherwise-unmapped instructions with a nearby source statement, or a function declaration when no statement markup exists, and are not source-breakpoint candidates. When requested for a generated function `.cpp`, `highPcodeSourceNodes` maps native markup ranges to primary and statement-level P-Code operation IDs, SSA value IDs, and the markup tree parent. The VS Code C editor uses these ranges to resolve a selection before requesting an isolated High P-Code subgraph. Function local declaration names, leading type/pointer tokens, and trailing array or pointer-to-array declarator suffixes map to the same stable local ID; all declared type ranges use `editTarget: type`, so F2 and Change Type work on every array dimension while the name remains an ordinary rename target. Function and parameter comment lines use `editTarget: comment` and carry the current comment value. Generated structure bit-field width literals use `editTarget: bit-size` and carry their current `bitSize`. `globals/default.h` maps both the global name (`editTarget: name`) and declared type (`editTarget: type`) to the stable global ID. |
| `source/resolveAddress` | `{ address }`: preferred-image instruction VA. | `SourceAddressResolution` or `null`: generated document path, function ID, address, and zero-based C++ source range/line. Exact semantic mappings are preferred; debugger-only coverage is used when no semantic mapping exists. |
| `source/resolveSymbol` | `ResolveSymbolRequest`: `documentPath`, zero-based `line`, zero-based `character`. | `ResolveSymbolResponse` or `null`; includes entity identity, range, edit target, owner/type metadata where available. Comment targets include the current comment value; generated structure bit-field width targets include the current positive `bitSize`. Global declaration names and types resolve as `entityType: global`; use this to resolve a symbol before editing it. |
| `source/renameSymbol` | `RenameSymbolRequest`: `symbolId`, `newName`. | `MutationResponse`: entity ID, changed/removed/invalidated files, new source version. |
| `source/setSymbolType` | `SetSymbolTypeRequest`: `symbolId`, `typeId`; optional `ownerTypeId`, `targetKind` (`field`, `parameter`, `local`, `return-type`, `typedef`, `global`). | `MutationResponse`. For `targetKind: global`, `symbolId` is the stable global ID; the selected type is applied to its declaration in `globals/default.h` and the header is invalidated. For a mapped single-storage `targetKind: local`, `symbolId` is a function-scoped local ID derived from storage and first use; its process-local overlay is passed into native type recovery before C rendering, so casts, array declarators, and structure-member accesses reflect the selected type and survive re-decompilation while the project session remains open. The affected function's `.cpp` and `.h` are regenerated and published before this RPC responds, without waiting for project-wide background source generation. Mapped locals in `unique` space are supported when their stable mapped identity includes a first-use address. Dynamic-only and split-storage local type assignments are rejected because their storage cannot be represented by the native variable provider. Global and local source overlays are process-local. Use `source/resolveSymbol` or source-map data to get the exact editable entity ID. |
| `source/setEnumValue` | `SetEnumValueRequest`: `symbolId`, signed 64-bit enum `value` encoded as a decimal string. | `MutationResponse`. |
| `source/setBitFieldSize` | `SetBitFieldSizeRequest`: `symbolId`, positive integer `bitSize`. | `MutationResponse`. Updates an existing structure bit-field, rejecting ordinary fields, widths that exceed the field's integer storage, and invalid overlapping layouts. |
| `source/setComment` | `SetSymbolCommentRequest`: `symbolId`, `comment`; optional `ownerTypeId`. | `MutationResponse`. Updates data-type comments, ordinary function comments, or function-parameter comments using their source-map IDs. An empty comment clears the comment. |
| `source/refreshEntity` | `RefreshEntityRequest`: `entityId`. | `MutationResponse` after regenerating the selected entity's source. For an analyzed function, the backend uses the interactive decompiler path and writes only that function's `.cpp` and `.h`; it does not wait for the project-wide background source pass. Other entity kinds retain the existing source-refresh behavior. |
| `symbol/references` | `SymbolReferencesRequest`: `symbolId`. | `SourceLocationReference[]`, each containing document path, exact range, entity type/ID, name, and `isDeclaration`. Results are gathered from generated source maps. Exact function names, global names, owned type/field declarations, and earliest local/parameter tokens are marked as declarations; global declaration type tokens are excluded from variable references. |

For generated function sources, each instruction mapping first uses the exact source span of its primary Clang
operation reference. When one machine address has several distinct primary operations, the last operation in sequence
order owns the mapping; repeated appearances of that same operation retain the first source occurrence. If that
operation node has no exact source span, its enclosing statement anchor is retained. When no primary operation mapping
is available, a debugger statement anchor is used before the most specific exact markup span. Keeping condition
operation spans separate from body-operation spans lets breakpoints distinguish a control condition from the first
command in its body.

### Data Types and Type Files

`DataTypeKindWire` is one of `primitive`, `pointer`, `array`, `struct`, `union`, `enum`, `typedef`, or `function-signature`. A `TypeDetail` includes identity/name and optional `namespaceName` (the C++ namespace path without a trailing `::`), kind, path/category/declared size/alignment, `computedSize` for the maximum field end before synthesized padding, fields and enum values, optional pointer/array target metadata or function signature, dependency references, optional generated `fileBinding`, and revision. `TypeSummary` exposes the same optional namespace metadata. A field contains ID/name/type ID, byte offset and backend-derived storage length, optional bit layout/ordinal/comment. Type mutations accept `namespaceName` for source declarations; the backend validates each namespace component as a C++ identifier. Type mutations ignore a submitted field length and derive it from the referenced type; by-value self references and fields whose type has no known positive size are rejected. Enum values are decimal strings to preserve signed 64-bit values. Generated type files are backend-owned read-only headers.

Type mutations reject invalid type alignments, unsupported enum widths (only 1,
2, 4, and 8 bytes are represented), duplicate enum and composite member names,
out-of-range enum values, overlapping structure members, and union members not
starting at byte offset zero. Structure bitfields may overlap in bytes only
when they share an identical storage unit and their bit ranges do not overlap.
Generated composite headers synthesize byte gaps and trailing storage without
persisting those bytes as members, and emit size/alignment/ordinary-field-offset
`static_assert`s. Synthetic unnamed bitfields retain declared bit gaps. Native
C++ bitfield allocation remains implementation-defined; assertions verify
overall size, alignment, and ordinary member offsets, but cannot prove each
bitfield's runtime bit position on every compiler or target ABI.

| Method | Parameters | Result and behavior |
|---|---|---|
| `types/get` | `{}` | `TypeSummary[]`: all type IDs, names, optional namespace paths, kinds, fields, derived-type links, and optional path/revision/size/count metadata. |
| `type/get` | `TypeGetRequest`: `typeId`; optional `revision`. | Full `TypeDetail` at the requested/current revision. |
| `type/create` | `TypeCreateRequest`: required `name`, `kind`; optional `typeId`, `namespaceName`, `path`, `category`, `size`, `alignment`, `signed`, `elementTypeId`, `elementCount`, `targetTypeId`, `fields`, `enumValues`, `functionSignature`, `declaration`, `comment`, archive/UID/priority metadata, and file binding fields `fileId`, `relativePath`, `headerName`. Each field may include `bitOffset` and `bitSize`; `bitSize: 0` describes an ordinary member, while a positive `bitSize` creates a structure bit-field whose offset is measured from the least-significant bit of its storage. Bit-fields must use integer, boolean, enum, or integer-typedef types and may share storage when their bit ranges do not overlap. | `TypeMutationResponse`: source changes, entity ID, revision, optional resulting `type`, `fileBinding`, and `impact`. Pass `relativePath` to create/use a generated header when no existing `fileId` is supplied. |
| `type/update` | `TypeUpdateRequest`: required `typeId`; optional `expectedRevision` and the editable type/file-binding fields from `TypeCreateRequest`, including field bit ranges. | `TypeMutationResponse`. `expectedRevision` enables optimistic concurrency; a path without `fileId` reuses a matching header or creates one. |
| `type/delete` | `TypeDeleteRequest`: `typeId`; optional `expectedRevision`, `dependencyPolicy` (`reject` or `replace-with-undefined`). | `TypeMutationResponse`; dependent types/functions and generated file changes are reported. |
| `type/file/list` | `TypeFileListRequest`: optional `fileId`. | `TypeFileBinding[]`; each binding includes file ID, relative/absolute path, header name, ordered type IDs, read-only flag, and optional revision. |
| `type/file/create` | `TypeFileCreateRequest`: required `relativePath`; optional `fileId`, `absolutePath`, `headerName`, initial ordered `typeIds`. | `TypeMutationResponse` including the generated binding and impacted source files. |
| `type/file/update` | `TypeFileUpdateRequest`: required `fileId`; optional `expectedRevision`, `relativePath`, `headerName`, ordered `typeIds`. | `TypeMutationResponse`. |
| `type/file/delete` | `TypeFileDeleteRequest`: `fileId`; optional `expectedRevision`, `reassignFileId`, `dependencyPolicy` (`reject` or `reassign`). | `TypeMutationResponse`. Deletion can be rejected when bound types cannot be safely reassigned. |
| `type/impact` | `TypeImpactRequest`: `typeId`; optional `expectedRevision` and proposed `change: TypeUpdateRequest`. | `TypeImpact`: affected type/function/file IDs, generated paths, and typed references without applying the proposed change. |

### Global Search

| Method | Parameters | Result and behavior |
|---|---|---|
| `search/global` | `SearchRequest`: `query`, `filter` (`all`, `functions`, `globals`, `types`, `fields`, `strings`, `bookmarks`, `breakpoints`), `requestId`; optional category filter, page category, keyset `cursor: { lastModified, id }`, and `limit`. | `SearchResponse`: echoed request ID, result page, completion flag, total count, and category counts. Named data symbols and cached generated global declarations appear as `globals`; page size is bounded by the backend (maximum 30). Each result includes its ID/kind/name/detail and a source/listing navigation target. |
| `search/delete` | `SearchDeleteRequest`: `id`, concrete `kind` (not `all`). | `{ deletedId }`; immutable/native entities may reject deletion. |

## Notifications

The backend publishes `rpc/writeCompleted` on stdio after every successful write method: `workspace/initialize`, `project/create`, `project/close`, `analysis/start`, `instruction/delete`, `function/candidate/select`, listing bookmark create/update/delete, `listing/breakpoint/set`, `listing/settings/set`, `function/prototype/set`, both `traceTestSnapshot/*` methods, both `runtimePatch/*` methods, all `source/*` mutation methods, type and type-file create/update/delete, and `search/delete`. Its `RpcWriteCompleted` payload contains `method`, `operationId`, and `traceId`. The event is delivered over the existing frontend stdio connection even when an authenticated HTTP client initiated the write; HTTP itself remains request/response only.

Successful source, function candidate selection, function-prototype, and data-type mutations additionally publish `source/changed` with `SourceChange`: `changedFiles`, `removedFiles`, `invalidatedFiles`, and `sourceVersion`. This includes enum-value and symbol-comment edits. HTTP callers receive the same source metadata in the mutation result.

## Contract Source and Changes

The `RpcMethods` map is the source of truth for method names, parameter DTOs, and result DTOs in [`contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts). The native method routing and parameter validation are implemented in [`backend_service.cppm`](backend_service.cppm), while JSON-RPC envelope/error/telemetry behavior is implemented in [`server.cppm`](server.cppm). Mock forwarding and its agent HTTP adapter are implemented in [`extension/src/backendClient.ts`](../../../re-vscode/extension/src/backendClient.ts) and [`extension/src/rpcAgentServer.ts`](../../../re-vscode/extension/src/rpcAgentServer.ts). All successful mutations must continue to return the documented source invalidation metadata. Mock-only implementation differences do not add runtime RPC methods.
