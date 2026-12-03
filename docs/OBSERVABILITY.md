# ReCode Observability Design

## Purpose And Refinement

This design targets the implementation in the paired backend and frontend checkouts, not the older `NEW/` layout named in the task brief. The backend source is at the repository root. The frontend is the sibling `re-vscode` checkout.

The first source pass established the actual user-operation path:

```text
React store / feature
  -> WebviewRpcClient.postMessage
  -> ProtocolBridge in the VS Code extension host
  -> BackendClient and vscode-jsonrpc
  -> framed JSON-RPC over child-process stdin/stdout
  -> runtime/rpc/Server dispatch thread
  -> BackendService
  -> ProjectFacade / ProjectSession
  -> PE loader, Sleigh, analysis services, decompiler, event/projection services
  -> shared bounded WorkerPool for queued decompilation and service work
  -> JSON-RPC response / source-change notification
  -> extension host and React state/UI
```

The initial source state had no tracing SDK or W3C propagation. `OperationContext` then carried project, revision, cancellation and task state, while the worker pool queued only a callable and control object. The RPC server initially used a thread per frame even though the project service serializes backend service access. A production subprocess test reproduced a race in which `highPcode/get` overtook its preceding `project/create`/`analysis/start`; the final dispatcher consumes frames in wire order. Long-running algorithm/decompiler work remains on explicit worker context snapshots. The analysis flow is not one generic analyzer loop: project load parses the PE and seeds exports through Sleigh; analysis runs the newer scheduler and then the legacy analyzer manager, requiring the 34-analyzer invariant before promoting results. Decompilation is a queued service call whose native engine returns raw instructions/p-code, transformed p-code, data-flow, control-flow, AST and C output. These are the boundaries to instrument.

### Critical review and refinement of the initial design

- A thread-local active span alone cannot represent queued jobs: `WorkerPool::submit` must snapshot a value-owned telemetry context into each `WorkItem`, and the worker must restore it with RAII before creating its worker span.
- The W3C `trace_id` identifies a technical trace, not a user operation. The frontend-generated logical operation ID must survive multiple RPCs belonging to one operation and remain independent of the trace/span IDs.
- `vscode-jsonrpc` owns request envelope serialization, so application metadata will travel in a reserved `__recode` member of the existing object-valued `params`; no second transport or JSON-RPC method is introduced. Backend method handlers ignore the reserved member.
- Function IDs, program IDs, addresses, operation IDs and trace IDs are useful query fields but unsuitable Loki index labels. Only bounded dimensions such as service, environment, severity and component are label candidates; all identities remain OTLP span/log attributes or structured metadata.
- The legacy analyzer and native decompiler have meaningful aggregate/stage boundaries but hot internal loops over instructions, p-code and varnodes. Default telemetry remains aggregate-only; explicit decompiler TRACE mode may emit bounded IR snapshots and records only for changed actions/successful rules, never for per-item attempts.
- The event bus is currently synchronous. Its commit/publication span should remain nested in the initiating request; the reusable explicit context wrapper will support queued callbacks without claiming that the current event bus is asynchronous.
- A second pass through [`services/decompiler/src/decompiler_impl.cppm`](services/decompiler/src/decompiler_impl.cppm) confirms the native engine is one synchronous entry point with concrete `decode_body`, `followFlow`, raw p-code, optional normalize/signature, action, graph/AST/provenance, C-rendering and optional markup boundaries. Central `ActionGroup::apply` and `ActionPool::processOp` provide low-intrusion hooks for opt-in changed-action and successful-rule TRACE records; no span is emitted per rule or p-code operation.
- The current frontend contracts have no operation lifecycle or propagation fields: [`WebviewRpcRequest`](../re-vscode/contracts/src/index.ts) contains only method and params, and `BackendClient` owns JSON-RPC serialization. The design therefore requires explicit `operationStart`/`operationEnd` Webview messages plus an optional operation ID on an RPC request; the extension host owns the span lifetime and the backend metadata remains in `params.__recode`.
- The production subprocess test demonstrated nondeterministic per-frame scheduling could overtake dependent project/analysis requests. Since `BackendService` already serializes mutations, the corrected RPC server handles frames in input order; CPU-heavy analysis/decompilation remains asynchronous in the explicitly instrumented worker pool.
- Backend C++ instrumentation is implemented in [`observability/cpp`](../observability/cpp/README.md) and linked as `ReCode::Observability` before runtime and service targets. This shared target owns provider setup, context propagation, spans, structured logs, and metrics; it has no runtime-target dependency. Its instrumentation scope is `recode.backend`, while established `recode.runtime.*` operation metric names remain stable for existing queries.

The pinned vcpkg baseline contains `opentelemetry-cpp` (observed 1.28.0) and its `otlp-http` feature. Use the existing manifest/CMake toolchain; do not add a separate C++ dependency manager or gRPC stack.

The refined design below is therefore a focused distributed trace with structured logs, explicit worker context snapshots, local OTLP fan-out, and domain-level operation IDs. An OpenTelemetry Collector is justified: it decouples both SDKs from Tempo/Loki, batches exports, centralizes bounded label/resource policy, and provides one stable local OTLP endpoint.

## Architecture

```text
React / TypeScript Webview
  - create a strong logical operation_id at user-action boundary
  - keep it through related RPCs and UI result/error state
  - send operationStart/operationEnd and operationId-bearing RPC messages
              | postMessage: operation lifecycle + JSON-RPC method/params
              v
VS Code extension host (service.name=recode-vscode)
  - OTel JS SDK; operation root and RPC client spans/logs
  - structured diagnostics and notification/error records
  - inject traceparent/tracestate in reserved RPC params metadata
              | vscode-jsonrpc; Content-Length framing unchanged
              v
C++ backend (service.name=recode-backend)
  - extract W3C context; RPC server span and structured log
  - ReCode RAII span/log wrappers; project/service/stage spans
  - capture OTel + operation context in every queued WorkItem
  - aggregate-only hot-path diagnostics
              | OTLP/HTTP (traces and logs)
              v
OTel Collector
       +------+------+
       v             v
     Tempo          Loki
       +------Grafana------+
                 |
       read-only Grafana MCP server
                 |
              AI agent
```

The browser Webview does not export telemetry directly. It creates/retains operation identity and forwards it over the already trusted extension-host message boundary. An `operationStart` message is acknowledged only after the extension host has created and registered a root span; each RPC names that operation ID, and `operationEnd` closes the root with its final outcome after awaited work settles. The extension-host OpenTelemetry SDK owns exported frontend/RPC spans, avoiding Webview CSP/CORS dependencies and token exposure. The backend receives a W3C parent generated by the extension host and creates true server/service child spans. Direct extension-host commands without a Webview operation use one generated root per RPC.

### Operation lifecycle and propagation

1. A meaningful UI action creates a strong `core::OperationId` with opaque `op_<uuid>` value. A grouped action (for example, project creation followed by the authoritative workspace refresh, or analysis followed by refreshed workspace state) creates it once and passes it explicitly to all included RPC requests.
2. `operationStart` causes the extension host to start/register the operation root and acknowledge its operation/trace IDs. Each RPC call is a client child span with method, result/error and duration attributes. `operationEnd` closes the root when the UI action settles, including partial failure; the host retains context by operation ID rather than relying on one mutable global current operation.
3. The extension host injects W3C `traceparent` and optional `tracestate` together with `recode.operation_id` into the reserved `params.__recode` metadata. IDs and trace headers are validated and bounded at both trust boundaries. RPC request IDs remain transport correlation only.
4. The C++ RPC dispatcher extracts the context and starts `rpc.server`; the same operation ID is attached to server and child spans/logs. The ID is not substituted for the W3C trace ID.
5. Service calls add nested spans under the RPC span. `OperationContext` carries the strong domain operation ID where the runtime creates queued work. `WorkerPool::submit` captures an explicit telemetry-context value plus operation ID; the `WorkItem` retains it until execution and the worker restores it before starting `worker.execute`. Completion, cancellation, rejection, exceptions and queue delay are recorded.
6. Events published synchronously during a commit inherit the active operation. Any future event/callback queue must capture and restore the same value context as the worker pool.
7. RPC responses/errors carry operation and trace IDs to the Webview, which also retains the IDs from its operation scope. UI errors and operation-status views expose compact copy actions. Operation ID remains visible even if telemetry export is unavailable.

Backend context scopes own their OpenTelemetry tokens and release each token exactly once. Nested service and worker spans must restore the parent context before the next sibling span begins, so one batch operation remains one trace while preserving its logical operation ID.

Standalone C++ calls and tests without incoming metadata start a local root span and generate an operation ID. Missing/invalid remote trace context is a recoverable propagation failure: the request still executes as a new trace, and the invalid header is not trusted.

## Telemetry Data Model

### Resource attributes

Both SDKs set `service.name`, `service.version`, `deployment.environment` and `telemetry.sdk.language`. Backend `service.version` is the product release, while `recode.build.version`, `recode.build.revision` and `recode.build.configuration` separately identify the compiled source build. The C++ instrumentation scope leaves its version unset because the telemetry facade has no independent package version. Service names are stable (`recode-vscode`, `recode-backend`); the environment defaults to `development`. Provider construction is not evidence that the Collector accepted data, so exporter/flush status is reported separately. The Collector retains resource identity when exporting.

### ReCode attributes

| Attribute | Meaning | Placement |
|---|---|---|
| `recode.operation_id` | Opaque logical user-operation identifier | Every operation/RPC/service/worker span and related log; UI error/status state |
| `recode.operation.type` | Bounded action name such as `analysis.start` or `decompiler.get` | Operation root, relevant logs |
| `recode.component` | Stable component (`rpc`, `rpc.http`, `project`, `pe_loader`, `sleigh`, `analyzer`, `function_id`, `decompiler`, `bsim`, `worker_pool`, `event_bus`, `event_store`, `storage`, `debugger`) | Spans and logs |
| `recode.project.id` | Project lifecycle and durable-storage owner identity | Relevant spans and logs, never a Loki label |
| `recode.program.id` | Current compatibility alias for the analyzed project identity | Relevant spans and logs, never a Loki label; the telemetry facade mirrors it to `recode.project.id` while project and program IDs remain one-to-one |
| `recode.function.id` | Stable function entity ID | Function-specific spans/logs, never a Loki label |
| `recode.function.address` | Space-aware readable address such as `ram:0x401000` | Function-specific spans/logs, never a Loki label |
| `recode.function.address_space`, `recode.function.address_offset_hex` | Separate address-space name and exact hexadecimal offset for reliable filtering | Function-specific spans/logs, never a Loki label |
| `recode.analysis.analyzer_id` | Stable analyzer identifier | Per-analyzer span and aggregate logs |
| `recode.analysis.analyzer_set_version_digest` | Digest of the ordered analyzer ID, namespace, and producer-version set | Analysis scheduler summary |
| `recode.analysis.option_set_digest` | Digest of effective legacy analyzer settings after defaults and sidecar selection | Legacy analysis child span |
| `recode.pe.input.artifact_id`, `recode.pe.input.artifact_digest` | Exact primary binary identity without recording its bytes or path | PE load span |
| `recode.analysis.primary_artifact.*`, `recode.analysis.processor.*`, `recode.analysis.decoder.sla_filename` | Binary, architecture, and decoder identities needed to compare analysis runs | Analysis span; SLA uses a filename, never an absolute path |
| `recode.worker.name` | Bounded worker identity/index | Worker spans/logs |
| `recode.result` | Bounded outcome (`ok`, `error`, `cancelled`, `rejected`, `partial`, `skipped`) | Span and completion log |
| `recode.project.model_partition.kind_name` | Readable partition kind paired with its numeric compatibility code | Analysis currentness spans |
| `recode.rpc.socket.error_name` | Stable socket failure category paired with the platform error code | HTTP listener diagnostics |
| `recode.debugger.event_kind_name`, `recode.debugger.stop_reason` | Readable bounded debugger event and stop-reason values | Debugger event spans |
| `recode.debugger.session_event_rate_per_second`, `recode.debugger.telemetry_suppressed_count` | Cumulative event rate and sampled repetitive-span total | Debugger event spans and periodic DEBUG summaries |
| `rpc.ingress.*`, `rpc.http.diagnostic.*` | Bounded malformed-request category totals and suppressed-log counts | Every rejected ingress span; warning summaries are sampled |

W3C `trace_id`, `span_id` and trace flags retain their standard OTel representation. Durations use span timestamps and standard `server.address`/`rpc.method`/`rpc.system` attributes when applicable. Counts are aggregate numeric span attributes (for example decoded instructions, blocks, p-code operations, analyzer count and output bytes).

The backend telemetry facade enforces a 4 KiB default for string attributes, a 64 KiB cap for attributes whose name marks an explicit snapshot, a 64 KiB log-body cap and a 2 KiB span failure message cap. It preserves valid UTF-8 at truncation boundaries and records original byte counts when text is clipped. Oversized identifier/digest/fingerprint fields are omitted whole and report redaction plus the omitted byte count so truncation cannot create a false identity. A span event accepts at most 32 caller fields and a structured log at most 128 caller fields; both surface omission/truncation metadata. Project and program identity aliases are generated by the facade for string span/log fields; current IDs are equal, and future separate IDs can be emitted without changing existing project queries.

Backend OTel status remains unset for normal and expected domain outcomes such as `stale`, `rejected`, `cancelled`, or `partial`; those exact outcomes live in `recode.result` and expected decisions carry `recode.telemetry.status_class=expected_domain_outcome`. A typed failure sets sticky OTel ERROR status, and a later result annotation cannot clear it. The `exception` event is reserved for a caught thrown exception. The backend exports `recode.runtime.operations.completed` (count, unit `{operation}`) and `recode.runtime.operation.duration` (histogram, unit `ms`) with only normalized `recode.component` and `recode.result` dimensions. Operation, project, function, event, and address identities never become metric labels.

### Spans, events, logs, baggage and RPC metadata

- Spans describe operation, RPC, service, algorithm-stage and worker boundaries; only low-volume, semantically useful boundaries are emitted.
- Span events describe state transitions, skipped stages, fallback paths and aggregate completion/failure details. No event is emitted per instruction, p-code operation or varnode.
- Structured logs use OTel severity, body and typed attributes. Error logs include operation ID, trace/span identity, service/component, stable error code and sanitized message. Request bodies, binary bytes, credentials and arbitrary paths are not logged by default. Successful write RPCs emit one INFO summary with bounded operation-specific identifiers, result counts, revision, and up to 4 KiB of returned changed paths; read completions remain DEBUG. Decompiler IR/C/markup snapshots are available only at explicit `TRACE` level, are capped at 64 KiB per record, and carry a truncation flag. A symbol rename also records the final generated C for the affected function in a bounded TRACE snapshot after overlay materialization. Snapshots contain binary-derived information; enable them only when the configured OTLP collector is trusted.
- Baggage is not used for high-cardinality or sensitive ReCode identity. Context crosses the local RPC boundary in reserved application metadata and crosses queues in an explicit captured context value.
- RPC metadata carries operation ID, traceparent and optional tracestate. It is excluded from domain DTOs and never persisted with program events.

### Logging policy and cardinality

`TRACE` is opt-in algorithm diagnostics; `DEBUG` is bounded internal decisions; `INFO` is meaningful lifecycle and aggregate success; `WARN` is recoverable anomaly/fallback; `ERROR` is failed operation or unexpected exception. The default is `INFO`. A global environment level and per-component overrides permit temporary focused verbosity, including `event_store`, `source`, and `storage`. Invalid settings report the fallback and ignored/unknown component counts while preserving extension component names. The default path emits no hot-loop logs; opted-in decompiler TRACE records successful rule rewrites only, never rule attempts or p-code traversal. Rewrite details are retained in ordered JSONL bundles capped at 48 KiB per ActionPool record, with bundle index and partial-pass marker, instead of one log record per rewrite. Decode decision samples are capped at 12; projection replay samples at 64; event append sequence samples at 16; and repetitive debugger event spans at 128 per session while stop, breakpoint, watchpoint, exit, and exception events remain fully represented. Debugger event rate and cumulative telemetry suppression are reported without changing notification delivery. Invalid JSON-RPC envelopes, transport framing, HTTP authentication/route/parse failures, and HTTP size limits retain one span per request but emit a warning summary on the first occurrence and each 256th repeat per bounded category; the span and summary expose the occurrence and suppressed-log counts. Each sampled path exposes its limit and suppressed count. Loki indexes only low-cardinality service/environment/severity/component dimensions; trace, operation, project, function and address values remain structured metadata for exact filtering and correlation.

Generated source retrieval adds a decompiler.artifact.get child span from function-ID validation and lookup through source retrieval, with function identity, source revision, and an explicit cache hit or generation outcome. A matching bounded DEBUG record makes cache-only reads searchable in a focused decompiler log query; neither signal duplicates the source response.

## Trace Boundaries

- Frontend: logical operation lifetime, RPC client request/result/error, long-running analysis state transitions, and user-visible notification/error state. React renders/hooks are not instrumented.
- JSON-RPC: request validation/dispatch, method/outcome, response and transport errors. A bounded backend lock-wait span identifies serialized dispatch contention by RPC method and wait duration. Stdio `rpc.server` spans also carry frame-read elapsed milliseconds and request bytes; the correlated `rpc.transport.write` span splits serialization time from stdout write/flush time and records message bytes only. This separates request framing, handler execution and output backpressure without recording JSON payloads. Stdout remains exclusively framed RPC; diagnostics remain on stderr.
- Runtime-patch artifacts: backend project/request validation, generated-source lookup, function metadata preparation, and artifact publication. Failed edit/create operations record a bounded `recode.runtime_patch.failure_stage` and JSON-RPC error code on the server span and correlated structured log; filesystem paths and source payloads stay out of telemetry.
- Project runtime: workspace/project open/close, PE parse/load, initial function seeding, analysis run and commit/projection publication.
- PE loader: parse/open, header/section/resource work at available service boundaries, image size/region/import/export aggregate counts, and parse failure.
- Sleigh: specification initialization and decode batch; aggregate decoded/failure counts and cancellation. No span per instruction.
- Analyzers: analysis pipeline and one span per actual analyzer execution, with stable analyzer name, event/input/output counts, elapsed time and failure. Undefined Function Coverage adds a candidate-graph span with staged row/byte counts, staging overflow, staged read hits/misses, fallthrough predecessor hits, Listing fallback counts, graph builds/reuse/truncation, maximum graph shape, and graph-phase duration. Five-second progress logs expose candidate and bounded graph traversal progress while avoiding per-instruction records; graph traversal progress includes its current target address.
- Function ID: queued match, hash, database lookup and bounded candidate count.
- Decompiler: queued request, provider preparation and bounded body decode, symbol/type installation, native `followFlow` CFG/raw-p-code construction, optional normalize/signature pass, native action/SSA/type/structure/control-flow pipeline, graph/AST/provenance capture, C generation, optional markup emission and final status/counts. A listing fallback keeps the returned domain status `failed`, sets the request span result to `fallback`, and records the native failure stage; batch spans count non-complete per-function results even when the batch RPC completed. Output warning comments, output error comments, and diagnostic parity mismatches have separate counts and outcomes (`completed_with_warnings`, `completed_with_output_errors`, and `completed_with_telemetry_mismatch` respectively). A rendered error comment is mirrored as required ERROR telemetry and does not itself count as a parity mismatch. In `decompiler=TRACE` mode, stage snapshots expose Low/High P-code, post-action-pool P-code, CFG, AST, C and optional markup; changed leaf actions and successful rules include names/counts and the affected p-code address/opcode. Each changed ActionPool may emit one bounded post-pass snapshot, and rule details are preserved in bounded JSONL bundles. No spans or records are emitted for unsuccessful rule attempts, per-varnode work, or individual p-code traversal.
- Worker pool: queue rejection, queue wait, execution, completion/cancellation/failure, bounded priority and worker index.
- Debugger: process/session lifecycle, launch/attach/continue/step/pause and stop/error transitions when the service is invoked; no per-debug-event flood.
- Event/projection: batch commit, projection application, synchronous subscriber publication and recovery/replay boundaries.
- SQLite storage: each connection-wrapper SQL call emits a nested client span with `db.system.name=sqlite`, a bounded operation summary, sanitized/truncated `db.query.text`, and returned-row or failure-stage/code attributes. SQL literal values, bind values, and database paths stay out of telemetry; failure status messages are generic because SQLite may echo malformed SQL tokens in its diagnostics. Sparse Listing multi-range reads emit `storage.sqlite_listing_query.multi_range` for batches of 16 or more ranges, with bounded range/coverage, distinct/loaded scope, visited-record, returned-instruction, and elapsed-time counts; no addresses or instruction payloads are attached.

Missing, unsupported, cached, fallback and skipped stages are expressed on enclosing spans as an outcome/reason attribute or span event rather than disappearing from the trace.

### Decompiler diagnostic and stage schema

Every warning comment registered through the native `Funcdata` warning path is emitted through the mandatory log path at `WARN`, regardless of `RECODE_LOG_LEVEL` or `RECODE_LOG_LEVELS`. The `decompiler.diagnostic` span carries the same readable message as the comment, plus `recode.diagnostic.code`, `scope`, `origin`, `severity`, `affects_output`, and the function/address identity. Repeated warning text is identified as deduplicated rather than counted as a new output comment. Live warning call-sites require an explicit stable code and origin; codes are grouped by the responsible flow, jump-table, type, prototype, variable-map, symbol-map, merge, or restart decision. Examples include `flow.out_of_bounds`, `flow.bad_instruction_data`, `jump_table.table_truncated`, `jump_table.normalized_variable_missing`, `symbol.unmapped_variable`, and `type.invalid_description`.

When native action/rule warning output is enabled, `architecture.warning` records preserve the legacy warning stream and use `action.applied_warning` or `rule.applied_warning` with `recode.decompiler.action.name` or `recode.decompiler.rule.name`. These architecture-scope records set `affects_output=false`; output comments use the function-level diagnostic path above.

After C rendering, a bounded lexical scan compares visible warning/error comments with captured native warning comments. A visible warning with no registered native warning produces its own mandatory `WARN`; every visible output error comment and every warning-count mismatch produces `ERROR`. This final pass keeps diagnostics visible when a printer or another engine path bypasses the central warning helper. Provider contract failures and native exceptions also use required `ERROR` records with a failure stage and stable category. Nested error capture prevents an already-reported provider/native error from being duplicated by the service fallback boundary.

The decompiler trace uses readable stage names for queueing and queue wait, architecture prepare/initialize, revision-bound type snapshot, body decode, native flow, jump-table recovery, assisted jump-table sizing/address emulation and returned recovery mode, bounded unusual-flow decision events (at most 16 DEBUG samples per raw-flow pass), call-spec summary, heritage, action group/restart/pool, metadata/prototype capture, stack-variable mapping, type recovery summary, control-flow structuring, trace snapshots, raw P-Code, C rendering, markup rendering, and result materialization. Pre-structuring and post-structuring graph spans report block and edge shape separately. Action profiles include bounded operation and Varnode counts before and after each profiled leaf; merge spans report attempts, successes, COPY splits, and rejected intersections. Call-spec lock counts describe resolved callee prototypes; unresolved callees contribute to `recode.decompiler.call_spec.callee_prototype_unavailable_count` because call-site prototype storage may be absent during initial setup. Result-copy stages separate decoded instructions, markup nodes, SSA provenance, high CFG blocks/edges, instruction provenance, and debugger source mappings. Batch spans aggregate output bytes, input/result counts, warning/error counts, non-complete statuses, and consumer duration. Completion-publication spans measure callback time and distinguish rejection, exception, cancellation, and success.

The stack-variable mapping summary reports stack range count/bytes, collected range hints, mapped parameter/local/fake-input entries, dynamic symbols, aliases, name/type recommendations, overlap status, and mapped versus unmapped stack bytes. The final type summary reports readable metatype and storage-width buckets, locked and unlocked concrete varnodes, unknown fallback types, casts, and pointer arithmetic. Global metadata installation counts provider symbols that were installed, reused as function shells, aliased, collision-renamed, synthesized for unresolved external targets, or rejected. These are aggregate counts and do not emit records from per-varnode or per-symbol loops.

Action-group spans record total changes and a capped profile of up to 16 leaf children, with each child’s readable name, order, elapsed nanoseconds, apply count, and change count. Remaining leaf actions are represented by `profile_truncated_leaf_action_count`. Rule-pool spans record up to 16 distinct successfully applied rule names with application counts, the total changed-rule count, and explicit identity truncation, alongside operation/rule test/application totals, ratios, JSONL capture failures, snapshot cost, and snapshot truncation. Successful rewrite detail remains opt-in at `TRACE`, capped at 48 KiB per ActionPool record; rule attempts and per-instruction traversal are not emitted as telemetry records.

Decompiler duration histograms use bounded stage, result, processor-family, and input-size-bucket dimensions: `recode.decompiler.stage.duration` records elapsed milliseconds and `recode.decompiler.stage.duration_per_1k_instructions` normalizes by instruction count when known. Function duration, completed-function count, and output-byte histograms use the same bounded family and size dimensions. Processor families are `x86`, `arm`, `mips`, `powerpc`, `riscv`, `sparc`, `m68k`, `wasm`, `other`, or `unknown`; size buckets are `0`, `1-16`, `17-64`, `65-256`, `257-1024`, and `1025+`, based on the best available instruction count or, when it is unavailable, body-byte count. The native function span also records decoded instruction, operation, block, edge, and varnode counts for interpreting these measurements.

Set `RECODE_DECOMPILER_SLOW_STAGE_MS` to an integer from 1 through 600000 to emit a required WARN record for stages at or above the threshold; unset or `0` disables these duration warnings. Set `RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN` to a ratio from 0 through 1000 to emit a required WARN record when restarted action groups revisit at least that many operations per original operation; unset or `0` disables restart-amplification warnings. That diagnostic uses the stable code `decompiler.action.restart_amplification` and includes pass, restart, operation-revisit, and threshold-category fields. Function IDs, addresses, rule names, warning text, and exact source sizes stay on spans/logs and do not become metric labels.

## Structured Logs And Correlation

Backend stderr remains a human-readable fallback and never contaminates stdout. OTel logs are emitted separately to the Collector with resource and active span context. Frontend structured logs carry the same operation/trace fields. Errors and completion records include stable error/result categories and sanitized messages; binary input content and full RPC parameter/result payloads are excluded.

Tempo is provisioned as a Grafana datasource. Loki is provisioned with OTLP resource mapping that indexes only stable low-cardinality dimensions and retains high-cardinality OTel attributes as structured metadata. Grafana trace-to-logs queries constrain by service and trace ID; logs-to-traces use the structured trace ID field. Agents can start from `recode.operation_id`, query Loki structured metadata for the exact value, open the matching trace ID, inspect the failing/slow span, and pivot back to its logs. The full path/address/function identity stays available on the trace without polluting Loki's index.

## Local Infrastructure And Retention

Docker Compose runs Grafana, Tempo, Loki and the OTel Collector from immutable image digests. SDKs send OTLP/HTTP to the Collector; it batches and fans traces to Tempo and structured logs to Loki. The Collector is a stable local endpoint/policy boundary, not another application-facing service. Datasources, trace/log links and the `ReCode Observability` dashboard are provisioned from [`observability/grafana/provisioning`](observability/grafana/provisioning). Data is stored in named persistent volumes with bounded retention (Tempo 72 hours; Loki 7 days); Grafana and OTLP ports bind to loopback. The Collector uses a memory limiter and bounded send queues.

Local setup does not require manual datasource/dashboard creation. [`observability/prepare_local_env.mjs`](observability/prepare_local_env.mjs) creates a random repository-root `.env` password without overwriting an existing file or printing the password. [`observability/bootstrap_grafana_mcp.mjs`](observability/bootstrap_grafana_mcp.mjs) then provisions a Grafana Viewer service account and stores its token only in ignored `observability/.secrets/`; the token is never emitted to logs.

```powershell
node observability/prepare_local_env.mjs
docker compose --env-file .env -f observability/compose.yaml up -d --wait
docker compose --env-file .env -f observability/compose.yaml --profile mcp-bootstrap run --rm grafana-mcp-bootstrap
```

Open `http://127.0.0.1:3001` with user `admin` and the local password in the ignored `.env`. Port 3001 avoids the existing service already bound to local port 3000; override `GRAFANA_PORT` and `GRAFANA_URL` together if necessary. Stop the stack without deleting persisted telemetry with `docker compose --env-file .env -f observability/compose.yaml down`. To permanently clear local Loki log and Tempo trace history while preserving Grafana users, dashboards, and the Viewer token, run [`observability/clear_telemetry.bat`](../observability/clear_telemetry.bat) and type `DELETE` at its confirmation prompt. The script removes the Loki and Tempo volumes declared by the local Compose project.

## Grafana MCP

The project [`.kilo/kilo.jsonc`](.kilo/kilo.jsonc) registers the official `mcp-grafana` v1.5.1 server through [`observability/grafana_mcp.mjs`](observability/grafana_mcp.mjs). The launcher reads the ignored Viewer-token file and uses `uvx --from mcp-grafana==1.5.1`; the token is not placed in project Kilo configuration or forwarded to the model. It explicitly enables only `datasource,loki,tempo` tools, disables writes and the raw API proxy, enforces Loki query cost/range guardrails, and disables usage statistics.

The read-only workflow supports datasource discovery, dashboard lookup, Loki LogQL queries and Tempo trace searches. Use a Loki query such as `{service_name="recode-backend"} | recode_operation_id = "op_<uuid>"` to find an operation, then open its trace ID or query Tempo with `{ resource.service.name = "recode-backend" } | span.recode.operation_id = "op_<uuid>"`. The provisioned dashboard exposes both query paths. [`observability/verify_grafana_mcp.mjs`](observability/verify_grafana_mcp.mjs) performs an actual MCP initialize/tools-list, validates provisioned datasources and dashboard, and executes bounded Loki/Tempo queries; optional operation and trace IDs narrow the lookup.

### Live GZF Migration Progress

The provisioned **GZF Migration Progress** dashboard refreshes every five seconds. Its first panel lists recent migration starts; copy the `trace_id` from the row and enter it in the dashboard's **Trace ID** textbox. The second panel then shows throttled progress for that import, formatting phase, table/family, counts, percentages, bytes, and elapsed time inline. The final migration row also shows `events.log`, snapshot, projection, and total project bytes. Expand any row to inspect every structured attribute. A focused LogQL query is:

```logql
{service_name="recode-backend"} | trace_id =~ "<trace-id>" |~ "GZF"
```

Expand a log row to inspect its structured metadata. `recode_migration_phase` distinguishes archive unpacking, preflight scans, source indexing, entity extraction, and projection. Source scans include the active `recode_migration_source_table`, completed/total rows, match counts, and percentage; entity extraction includes the active family, completed/total counts, and overall percentage; unpack and projection report completed/total bytes and entities. Indexing also reports the current table count, while final records retain exact totals and elapsed time. Lifecycle and progress records are emitted at phase transitions and at a bounded three-second cadence, not once per source row. The instrumentation avoids binary contents and full entity payloads.

## Configuration

The implementation uses these environment variables (and will keep the repository's environment-variable table synchronized):

| Variable | Purpose / default |
|---|---|
| `OTEL_EXPORTER_OTLP_ENDPOINT` | OTLP/HTTP Collector endpoint; local default `http://127.0.0.1:4318` |
| `OTEL_SERVICE_NAME` | SDK service identity; backend/frontend defaults are `recode-backend` and `recode-vscode` |
| `OTEL_RESOURCE_ATTRIBUTES` | Standard resource attributes, including `deployment.environment=development` |
| `RECODE_DISABLE_TELEMETRY` | Backend-only opt-out: `1`, `true`, `yes`, or `on` (case-insensitive) disables backend spans, structured telemetry logs, and metrics; defaults to enabled. The process environment wins over the executable-adjacent `.env`, then the working-directory `.env`; restart the backend after changing it. |
| `RECODE_LOG_LEVEL` | Global minimum structured log level; default `INFO`; backend process environment takes precedence over the executable-adjacent `.env` setting |
| `RECODE_LOG_LEVELS` | Comma-separated component overrides such as `decompiler=TRACE,event_store=TRACE,analysis=DEBUG,source=DEBUG`; the backend reads it from the executable-adjacent `.env` (then the current working directory) when the process environment does not define it |
| `RECODE_DECOMPILER_SLOW_STAGE_MS` | Optional integer threshold from 1 to 600000 milliseconds for mandatory WARN records on slow decompiler stages; unset disables these threshold warnings |
| `RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN` | Optional ratio threshold from 0 to 1000 for mandatory WARN records on pathological action restarts; unset or 0 disables these threshold warnings |
| `GRAFANA_ADMIN_PASSWORD` | Generated local Grafana admin password stored only in the ignored repository-root `.env` |
| `GRAFANA_URL` | Optional Grafana MCP endpoint override; local default is derived from `GRAFANA_PORT` |
| `GRAFANA_PORT` | Grafana loopback host port; local default `3001` |
| `GRAFANA_SERVICE_ACCOUNT_TOKEN` | Read-only Grafana Viewer token populated from an ignored token file only in the MCP process environment; never committed |

The C++ package is `opentelemetry-cpp[otlp-http]` through vcpkg/CMake, and the extension uses OpenTelemetry JS SDK/API/exporters in its existing extension-host package. Root CMake copies the ignored repository `.env` next to the backend executable so startup can load its settings; explicit process environment variables take precedence. With telemetry enabled, the backend emits a startup record with the logging settings source, severity, and a bounded summary of component overrides, without logging unrelated `.env` values. `RECODE_DISABLE_TELEMETRY=1` (or another accepted truthy value) is read before provider construction: the backend creates no OTel providers/exporter threads and emits no backend telemetry spans/logs/metrics. It skips OTel trace-context capture and shutdown flushing while preserving logical operation-ID propagation for task and RPC correlation. A disabled span call returns after an atomic flag read without allocating span state; the call-site arguments to ordinary log functions are still evaluated by C++ before reaching the facade. This switch affects backend telemetry only; extension-host telemetry remains controlled by the extension. Missing Collector availability must never break analysis; when telemetry is enabled, exporter failures are reported to stderr while work continues. `.env`, the Viewer token and all local telemetry data are excluded from Git.

## Validation Plan

- C++ tests: span creation/lifetime/status/attributes, generated operation IDs, W3C extraction/injection, nested spans, structured log metadata, explicit worker context propagation, cancellation/exception outcomes, and RPC dispatch propagation.
- Frontend tests: operation ID creation/reuse, W3C header/metadata bridging, JSON-RPC request lifecycle and errors, operation-ID display/copy, and grouped-operation lifetime.
- Real integration: use the checked-in real PE fixture to create/load a project, run analysis and decompile a known function; assert one operation/trace spans frontend RPC, backend RPC, project/service and worker boundaries. Send a second safe invalid-PE operation and assert a failed span and correlated error log retain its operation ID.
- Infrastructure: start Compose, wait for all health checks, verify Collector OTLP ingestion, query Tempo and Loki by operation ID/trace ID, and run `node observability/verify_grafana_mcp.mjs [operation_id]` through the configured read-only Grafana MCP server. Record any unavailable capability instead of claiming unperformed validation.
- Build/test: use focused backend RPC/runtime/service builds, frontend typecheck/unit/integration checks, then the full integration checks required by the project rules if time and environment permit. Run C++ format/tidy wrappers and inspect all changed code, tests and docs.

## Validation Record

- `build.bat all` completed the complete C++ target graph and all 56 registered CTest tests; the final CTest run passed in 278.61 seconds.
- Extension and Webview TypeScript typechecks, extension tests, 127 Webview tests, and both production builds passed.
- The real extension-host OpenTelemetry SDK called the native stdio JSON-RPC server with propagated W3C context. The integration exercised the checked-in PE through project creation/load, native analysis, and decompilation, then exercised a separate invalid-PE failure.
- The loopback Compose stack started Grafana, Tempo, Loki, and Collector with the Viewer token bootstrap. The official Grafana MCP v1.5.1 stdio server was invoked directly; datasource/dashboard discovery, an operation-filtered Loki query, a Tempo trace lookup, and required native span names were verified.
- The all-module clang-tidy wrapper encountered vcpkg GoogleTest source units it could not parse; focused selectors pass their wrappers but clang-tidy skips the MSVC C++ module consumers. This remains a static-analysis limitation, not a clean analysis result.

## VS Code Observability Viewer

The paired VS Code frontend provides a native **ReCode: Open Observability Viewer** panel for investigating this telemetry without opening Grafana. Its transport remains in the extension host: [`observabilityClient.ts`](../../re-vscode/extension/src/observabilityClient.ts) calls Grafana's existing `tempo` and `loki` datasource proxy routes using the documented [Tempo HTTP API](https://grafana.com/docs/tempo/latest/api_docs/) and [Loki HTTP API](https://grafana.com/docs/loki/latest/reference/loki-http-api/); [`observabilityPanel.ts`](../../re-vscode/extension/src/observabilityPanel.ts) retains the panel and validates host messages, and the browser receives only normalized contracts from [`contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts). The React implementation and semantic navigation are in [`ObservabilityViewer.tsx`](../../re-vscode/webview/src/components/ObservabilityViewer.tsx), [`observabilityTree.ts`](../../re-vscode/webview/src/observability/observabilityTree.ts), and [`semanticAttributes.ts`](../../re-vscode/webview/src/observability/semanticAttributes.ts).

The extension reads `GRAFANA_URL` when present and otherwise uses `recode.observability.grafanaUrl`, whose local default is `http://127.0.0.1:3001`. It accepts `GRAFANA_SERVICE_ACCOUNT_TOKEN` from a nonempty host environment value, then the paired frontend repository root `.env`, or asks the user to enter a read-only Grafana Viewer token, storing that fallback in VS Code SecretStorage. Development source and staged extension layouts resolve the frontend root; an installed extension can also find it among workspace roots with the expected frontend manifest. `.env` is ignored by Git. The Webview never receives the token and does not issue direct Grafana requests. The contributed commands configure or clear the SecretStorage fallback.

Queries support `recode.operation_id`, W3C `trace_id`, time range, severity, service, component, result/status, span name, operation type, error-only results, free text, and structured-attribute name/value filters. A free-text query without an operation ID, trace ID, or span-name filter is a Loki-only log search: it applies an escaped, case-insensitive line matcher before the result limit and avoids broad Tempo trace discovery and per-trace hydration. This keeps common words such as `create` from causing unrelated Tempo work or flooding the log result with trace warnings. Queries with explicit IDs or a span-name filter can still combine Tempo spans and Loki logs. Operation searches use Tempo TraceQL to collect up to 64 matching trace IDs, then hydrate those traces individually so one operation can display multiple traces. Loki returns at most 250 normalized log rows per viewer page; when Loki reports additional matching entries, the Webview offers **Load more logs**. Continuation retains the submitted IDs, filters, and time interval, and uses Loki's exclusive nanosecond `end` bound so older rows load without repeating Tempo discovery. The Webview tolerates up to 4,000 valid logs from an older extension host during reload and trims them to the newest 2,000 before rendering. The client streams responses under a 24 MiB per-response cap and a 64 MiB total search budget, retains up to 5,000 spans per trace and 50,000 spans per search, applies a 15-second request timeout, and returns partial Tempo/Loki evidence with a visible warning if one datasource fails. Oversized log bodies are clipped to the shared 8,192-character bridge limit, including the truncation marker, so one large message cannot reject a complete result. These caps protect each interactive response and do not imply exhaustive export of every matching record.

The Webview groups logs under a correlated span where possible, leaves unmatched records accessible with their available trace context, retains ancestors when filtering, and virtualizes visible tree rows. The inspector provides span timing/status/events and log body/severity/correlation, readable semantic attributes with raw-value copy, and host navigation to Listing, a selected event record, generated type definitions, or artifact locations. Selecting a toast's **Copy Operation ID** or **Copy Trace ID** button also opens or updates the corresponding search in a background Observability tab while preserving focus. Viewer-local Back/Forward history preserves submitted filters, selection, expanded branches, and scroll position for visits that remain in the bounded history. Focused tests live in the paired frontend at [`extension/tests/observabilityClient.test.ts`](../../re-vscode/extension/tests/observabilityClient.test.ts), [`extension/tests/observabilityEnvironment.test.ts`](../../re-vscode/extension/tests/observabilityEnvironment.test.ts), [`extension/tests/observabilityCopyAction.test.ts`](../../re-vscode/extension/tests/observabilityCopyAction.test.ts), [`webview/tests/observabilityTree.test.ts`](../../re-vscode/webview/tests/observabilityTree.test.ts), and [`webview/tests/observabilityViewer.test.tsx`](../../re-vscode/webview/tests/observabilityViewer.test.tsx).
