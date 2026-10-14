# Runtime JSON-RPC Adapter

This module is the process boundary between the real C++ runtime and the VS
Code extension. It owns JSON-RPC 2.0 envelopes, UTF-8 JSON values,
`Content-Length` framing, request dispatch, serialized response writes, and the
agent-facing authenticated HTTP listener.

The adapter deliberately does not own PE analysis or project state. Those
responsibilities remain in [`../project/`](../project/),
[`../api/`](../api/), [`../../services/`](../../services/), and the core event
and projection modules. The wire contract is defined by
[`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts)
and [`../../../re-vscode/BACKEND_INTEGRATION.md`](../../../re-vscode/BACKEND_INTEGRATION.md).

## Files

- [`protocol/`](protocol/README.md) owns stable JSON-RPC errors, shared
  parameter validation, and direct-method metadata including write-completion
  and generated-source invalidation classification.
- [`http/`](http/README.md) contains the pure bounded HTTP request-head parser
  and bearer-token comparison used by the socket listener; platform networking,
  body reads, and discovery remain in `http_server.cppm`.
- [`service/`](service/README.md) owns the function, listing, type, project,
  search, and analyzer endpoint collaborators plus their service-owned values.
- [`service/analysis.cppm`](service/analysis.cppm) maps the analyzer RPC
  catalog, selected options, and result lifecycle around the native project
  callback.
- [`service/functions.cppm`](service/functions.cppm) owns function metadata and
  prototype endpoints, prototype search and assignment, exact body-candidate
  listing and durable selection, CFG and instruction queries, candidate-pinned
  and compatibility decompiler responses, High P-Code, bounded hypothesis
  payload and typed graph-section paging, endpoint-rooted access-only ABI
  field observations, durable endpoint-scoped indexed-member candidates,
  bounded snapshot-pinned hypothesis/derivation graph
  neighborhoods, direct and depth-bounded recursive support explanations,
  filtered subject-candidate summaries, indexed
  ownership/premise/dependent pages, address resolution, and deletion
  diagnostics. Raw Low-Pcode page records retain provider storage and order
  before optimization; prototype-assumption pages retain exact provider query
  outcomes, including misses. Both raw and High operation-page records retain
  opcode identity and expose normalized families with conservative effects.
  These inputs do not independently establish ABI parameters.
  The backend provides borrowed snapshots and callbacks
  for its project, source, and generated-artifact owners.

`BackendService` shares a `HypothesisSnapshotLeaseRegistry` with each temporary
`FunctionRpcService` instance. It retains at most eight immutable query epochs
with a ten-minute sliding idle lifetime, allowing paged payload, graph,
explanation, dependency, and candidate reads to finish across later commits.
Closing the project clears these process-local leases; durable historical
reconstruction remains part of event/history storage.
- [`service/search.cppm`](service/search.cppm) owns global search and deletion,
  direct function dependencies, and generated-source symbol reference queries. It
  uses bounded callbacks for source navigation, generated artifacts, marker updates,
  and live debugger watchpoints.
- [`service/listing.cppm`](service/listing.cppm) owns listing rows and bounded
  range/edge queries, bookmarks, breakpoint presentation, and listing settings.
  The backend retains live-session mapping and synchronization for persisted
  breakpoints.
- [`service/types.cppm`](service/types.cppm) owns type/file DTO assembly,
  validation, CRUD, impact queries, member rebinding, and source-mutation
  response mapping through narrow project and source-tree callbacks.
- [`service/source/`](service/source/README.md) contains type rendering,
  artifact values, change-set values, the generated-artifact cache, source-map
  DTO assembly, cursor/address resolution, and source-tree
  publication/reconciliation. `GeneratedSourceTextBuilder` renders type and
  global headers, while `GeneratedFunctionArtifactBuilder` converts completed
  native decompilations into generated C, High P-Code DTOs, and source-map
  entries. `SourceMutationCoordinator` owns source edits and commits canonical
  updates through `ProjectFacade`. `BackendService` retains decompiler
  scheduling, canonical snapshots, cache ownership, and lock-scoped lifecycle
  callbacks for these collaborators.
- [`debugger/`](debugger/README.md) owns debugger JSON DTO conversion and the
  replay-only trace endpoint group; live session and worker lifecycle remain in
  their existing facades.
- [`snapshot_abi.cppm`](snapshot_abi.cppm) contains runtime-side Windows x64 register/stack mapping and the bounded
  read-before-write fallback used when a direct callee has no recovered prototype. The snapshot service receives the
  resulting ABI facts and remains free of Low-Pcode analysis.
- `traceTestSnapshot/create` and `traceTestSnapshot/createAll` decompile each selected function to full High P-Code,
  derive portable ENTER/LEAVE and known-callee schemas, and record invocations through the provider-neutral test
  snapshot service using Win TTD replay for execution. Canonical schema snapshots are written beneath the selected
  function's generated test directory; the runtime no longer dispatches snapshot creation to the old TTD analyzer.
- [`trace_recording.cppm`](trace_recording.cppm) implements the provider-neutral
  `TraceRecordingCoordinator`. It validates generic requests, reserves unique
  output paths, owns the active session and duration timer, samples trace size,
  translates provider events to snapshots, and requests a non-destructive stop
  during shutdown. TTD command switches remain inside the Windows provider.

- [`json.cppm`](json.cppm) preserves the public JSON value and serializer while
  parsing JSON text through a private nlohmann SAX adapter that rejects
  duplicate keys and malformed UTF-8.
- [`transport.cppm`](transport.cppm) implements binary stdin/stdout framing and
  protocol-safe stderr diagnostics, with sanitized structured OTel transport logs.
- [`server.cppm`](server.cppm) validates envelopes, dispatches requests through
  one shared processor for stdio and HTTP, publishes completion events for all
  successful writes (including JSON-RPC notifications without IDs), and writes
  stdio frames without interleaving.
- [`debugger_worker.cppm`](debugger_worker.cppm) starts and supervises one
  private stdio-only worker process for each live DbgEng session. The parent
  correlates framed JSON-RPC responses while forwarding asynchronous stop
  notifications and remapping worker-local session IDs; workers add no HTTP
  listener or runtime discovery record.
- [`debugger_worker_main.cpp`](debugger_worker_main.cpp) runs the private
  worker-side JSON-RPC service. It uses the same debugger API and event framing
  as the main backend but creates its live session in-process, keeping DbgEng's
  process-global execution context isolated from sibling workers.
- [`debugger_sessions.cppm`](debugger_sessions.cppm) owns independent live and
  trace session records, routes managed live sessions to isolated workers, and
  routes process, thread, register, stack, memory,
  module, event, stepping, breakpoint, watchpoint, and replay operations to the
  Windows debugger services. Replay sessions provide cursor-backed state, stack,
  registers, memory, code breakpoints, and forward/reverse continue while keeping
  target memory read-only. Live line stepping accepts the mapped runtime
  instruction addresses for the current generated C line and performs bounded
  Step Over batches until the actual instruction pointer leaves that set, so
  control flow does not depend on the next displayed source row. It also maps
  direct and launch/attach runtime-library requests through the portable loader
  contract, returns module/initializer results, and remaps worker-local session
  identities. Continuation
  runs asynchronously so another RPC request can pause or inspect a session
  while the target executes. Its event queues back HTTP polling through
  `debug/session/events`; the stdio publisher sends `debug/event` notifications.
- [`backend_service.cppm`](backend_service.cppm) owns runtime resources and
  request-serialized state, builds narrow endpoint contexts, routes methods to
  their service groups, shuts down sessions before teardown, and maps persisted
  listing breakpoints between the analyzed PE image and matching loaded runtime
  module.
- `FunctionRpcService` keeps CFG and instruction range responses derived from
  the same canonical block ownership. It recovers leaders from instruction flow
  for older snapshots without blocks and reports each instruction's real
  `blockId` and `isBlockEntry` value.
- `BackendService` seeds only native primitive aliases for ordinary projects.
  The separate [`analyzer_test_fixture.cppm`](analyzer_test_fixture.cppm) module
  owns the sample `Player` types and analyzer fixture's struct/class layouts;
  it is invoked only when a project descriptor explicitly opts into
  `fixtureProfile: "test-analyzers-integration"`, as the real-ready launcher
  and runtime RPC integration tests do. Ordinary onboarding accepts any binary
  and does not create fixture headers. The fixture module also provides
  `PacketControlFlags`, the four-byte sample with named 1-, 3-, 4-, and 8-bit
  fields. Derived C++ classes flatten inherited members at their original
  offsets because generated type descriptors do not encode methods or class
  inheritance. Existing projects with saved type state retain their declarations
  and only receive missing primitive aliases. The generated `types/primitives.h`
  also defines the decompiler-compatible `code` function type so unprototyped
  indirect-call expressions compile without source rewriting.
- Listing navigation can call `source/refreshEntity` for a selected function.
  The backend materializes only that function's C++ source and header at
  interactive priority; it leaves the other generated files to the existing
  low-priority background pass. See [`backend_service.cppm`](backend_service.cppm),
  [`source/README.md`](service/source/README.md), and [`API.md`](API.md).
- Fixture-enabled projects bind the sample Player descriptors to
  `types/player.h` and analyzer layouts to
  `types/test_analyzers_integration.h`.
- [`high_pcode_simplifier.cppm`](high_pcode_simplifier.cppm) provides the
  deterministic, conservative JSON-graph contraction pass for single-use
  temporary/register COPY chains. It retains stable surviving IDs and attaches
  original SSA node and bypassed-operation provenance; control, merge, call,
  memory, cast, symbol-backed, multi-use, and cyclic boundaries remain visible.
- [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm)
  covers source-address mapping and concurrent live launch/attach/breakpoint
  behavior using the checked-in debugger fixture and an attach target, including
  the bounded line-step RPC against a live session. Replay-session and function
  snapshot cases use checked-in per-executable TTD fixtures through the production
  dispatcher, including unknown-type object fields proven by the p-code ABI
  boundary. They require the Microsoft Replay API on Windows; they do not drive
  the VS Code UI or extension host. PDB-backed member roots and resolved direct
  calls carry a bounded receiver extent from the matching PDB; dynamic virtual
  candidates keep a minimal synthetic receiver bound to support derived objects.
- [`http_server.cppm`](http_server.cppm) serves authenticated `POST /rpc` and
  `GET /health`, chooses an ephemeral port by default, and atomically publishes
  and removes one per-instance discovery record. The listener binds to
  `127.0.0.1` by default, enforces bounded request sizes, and stores its random
  bearer credential only in the per-user manifest.
- [`API.md`](API.md) documents all runtime methods, parameter DTOs, result
  contracts, transport/discovery behavior, telemetry metadata, and errors.
- [`rpc-agent.bat`](rpc-agent.bat) with [`rpc-agent.ps1`](rpc-agent.ps1) is the
  supported Windows agent entry point for discovery, authenticated requests,
  and printing the API reference. It probes health so stale crash manifests are
  not mistaken for running instances.
- The mock executable does not link the native runtime module. In mock mode the
  VS Code Extension Host exposes the same discovery/HTTP contract through
  [`rpcAgentServer.ts`](../../../re-vscode/extension/src/rpcAgentServer.ts) and
  forwards methods over its existing JSON-RPC `MessageConnection`; lifecycle
  wiring and worktree selection are in
  [`backendClient.ts`](../../../re-vscode/extension/src/backendClient.ts).
- [`AGENTS.md`](AGENTS.md) defines the required API-document update workflow
  when runtime methods or their behavior change.
- The dispatcher extracts W3C `traceparent`/`tracestate` and the independent
  logical operation ID from the reserved object-valued `params.__recode` member;
  it never adds this metadata to persisted project events. Every response
  includes a `recode` extension with `trace_id` and `operation_id`, including
  JSON-RPC failures, without wrapping the typed method result.
- The direct `rpc-agent.bat` caller sends an operation ID but no synthetic
  `traceparent`, because it does not export a corresponding client span. The
  real backend therefore creates a visible root `rpc.server` span. Instrumented
  callers, including the real VS Code extension host, pass their actual W3C
  parent context for cross-service trace continuity.
- Successful write requests publish `rpc/writeCompleted` to the frontend stdio
  connection regardless of whether stdio or HTTP initiated the write. The
  extension uses this event to refresh visible UI state and show the same native
  VS Code completion toast; generated source/type, function-prototype, and
  function-body selection and hypothesis-aggregate materialization mutations additionally retain the detailed
  `source/changed` invalidation event.
- [`backend_service.cppm`](backend_service.cppm) materializes readonly function
  sources under `recode/functions/FUN_<ENTRY>/FUN_<ENTRY>.cpp` and the matching
  `.h`, where `<ENTRY>` is the uppercase hexadecimal entry offset without the
  `0x` prefix. Generated-to-generated includes are rooted at `recode`, for
  example `functions/FUN_<ENTRY>/FUN_<ENTRY>.h` and `types/primitives.h`, rather
  than depending on the including file's directory. Each source includes its
  own header first and then headers of directly called projected functions.
  Address-backed global variables are emitted into `globals/default.h`;
  generated function sources include that header only when their decompiler
  markup references a RAM-backed global. Global declarations import their
  canonical type-file headers when type metadata is available and otherwise use
  a fixed-width integer type inferred from the referenced storage size. Header
  source maps expose editable name and type tokens for F2 and context-menu
  actions. Global type changes update the shared declaration and are retained as
  backend-session overrides, like global rename overlays. The extension's F12
  provider resolves global uses to these declarations. The function header
  includes the canonical signature and local-variable type headers, plus
  `types/primitives.h` when the decompiled declaration uses primitive aliases
  such as `int4`. The source inherits those dependencies without duplicate
  direct type includes. Source-map matching uses address-derived paths rather
  than mutable entity IDs, and call-site entries retain the callee entity for
  F12 navigation.
- Generated function source maps can opt in to native Clang markup ranges
  associated with P-Code operations and SSA values. The editor context action
  requests these ranges to identify the selected C expression's High P-Code node
  before opening its data-flow subgraph; ordinary source-map requests avoid the
  additional mapping payload.
- `highPcode/get` also returns the transformed native High CFG that owns SSA
  operations, with paired outgoing/incoming edge slots. Each operation reports
  its parent block, and `MULTIEQUAL` inputs retain operand-ordered predecessor
  blocks and reciprocal edge slots when known. This graph is separate from the
  decoded machine CFG exposed through `cfg/get`; RPC shape and compatibility
  details are documented in [`API.md`](API.md).
- [`API.md`](API.md) documents all runtime methods and the ordinary-function
  prototype get/set/search contract. Prototype template search is bounded and
  performed server-side; shared DTOs are defined in frontend contracts.
- Project and binary paths are normalized to absolute generic paths at the RPC
  boundary. Closing a project removes backend-owned generated sources and clears
  markers, source artifacts, rename overlays, and listing indexes while retaining
  extension-owned persisted settings.
- Global search covers projected functions, data-string symbols, types, fields,
  bookmarks, and breakpoints. Type and field source navigation is resolved from
  the generated source map rather than fixed line offsets.
- Structure field mutations preserve `bitOffset` and `bitSize`; generated type
  headers emit C++ bit-field declarations, and source maps expose each width
  literal for `source/setBitFieldSize`. The extension can edit that width from
  F2 or its editor context action without opening the data-type editor. The same
  ranges are supplied to the native decompiler provider. The RPC integration
  suite assigns the seeded bitfield pointer to the real fixture's packet-control
  mutator and verifies that its packed reads and writes appear in decompiled C++.
- RPC integration projects opt into the analyzer fixture module. The suite
  checks that ordinary project creation binds only `types/primitives.h`, while
  fixture-enabled projects retain the `Player` and analyzer-specific headers,
  structure layouts, generated declarations, and assignment of an
  `EntityPointer` type to the compiled entity-pointer function.
- [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm)
  runs the complete adapter contract against
  `services/analyzers/tests/data/test_analyzers_integration.exe`. The suite
  creates one temporary project and loads the real PE once, then covers lifecycle,
  analysis, listing, CFG/decompiler queries, source maps, markers, settings,
  search, symbol references, function dependencies, framed transport, and data-type editor mutations. Type-file ownership
  and generated source locations are checked as integration invariants.
- `type/update` accepts `relativePath` without `fileId` to reuse a matching
  generated header or create a custom one. Rebinding preserves type ownership and
  removes the prior header when the moved type was its last member.
- `function/get` exposes the recovered canonical prototype when available, and
  `function/prototype/set` replaces an ordinary function's `FunctionSignature`
  through `AssignFunctionSignature`. The prototype remains function state rather
  than creating a visible datatype; its generated declaration/header are
  regenerated and reported as changed files. Function and parameter comments are
  rendered above the generated declaration and expose comment source-map targets
  for F2 and the native `Edit Comment` context action. Signature-local parameter
  IDs are persisted with function events so table rows keep their identity when
  declaration order changes. Native decompiler
  placeholders (`undefined`, `undefined1`, `undefined2`, `undefined4`, and `undefined8`) are
  projected as editable unknown types so signature recovery can retain the
  decompiler's parameter list until a user assigns more specific types.
- `function/reports/generate` renders native Markdown snapshots for selected
  functions or all local project functions. It sorts by entry address, applies
  an optional limit after sorting, and returns function metadata, low P-code,
  caller/callee counts followed by collapsible caller/callee relationships with
  address-named report links, and decompiled C alongside the report text. The
  per-function report omits memory-block details while retaining concise function
  metadata and instruction counts. Native relationships include resolved
  local direct calls and unconditional branches that leave one function body for
  another local function entry, which are reported as tail calls. Intra-body
  branches and unresolved indirect calls are omitted. The architecture
  end-to-end test exercises this production endpoint, compares each local-function report and run summary against
  [`tests/integration/reports/native-function-report-generation`](../../tests/integration/reports/native-function-report-generation),
  and stores generated copies under `build/test-reports/native-function-report-generation`. The shared verify/rewrite
  workflow is documented in [`tests/README.md`](../../tests/README.md).
- The `recode-backend` target is composed by the parent runtime CMake file and
  starts both transports: stdin/stdout remains the extension's framed RPC
  channel, and HTTP remains available to local agents for the process lifetime.
  On orderly process shutdown the listener removes its own discovery record
  before telemetry exporters shut down.
- Serialized real-backend dispatch emits a short `rpc.backend.lock_wait` span with the RPC method and mutex wait duration, so time spent waiting for another operation is distinct from handler work.
- Stdio `rpc.server` spans record full-frame read elapsed milliseconds and
  request body bytes. A correlated `rpc.transport.write` span separates JSON
  serialization time from serialized stdout write/flush time and records only
  the message byte count. These boundaries expose transport stalls without
  logging request or response contents.
- Successful real-backend writes emit one INFO completion summary with bounded
  mutation identifiers, changed/invalidated/removed file counts, revision, and
  returned changed paths up to 4 KiB. Read completion summaries remain DEBUG;
  request and response payloads are not logged.

Type descriptors are checked for contradictory layouts before persistence.
Field storage lengths are derived from the referenced type, composite offsets
remain absolute, enums are checked against supported signed/unsigned widths,
and union members must share offset zero. `type/get` reports both declared
`size` and field-derived `computedSize`; generated readonly headers synthesize
byte/bit gaps and assert representable sizes, alignments, and ordinary offsets.
C++ bitfield positions remain compiler and ABI specific even when their
declared range and storage size pass validation.

## Validation

Transport and real-backend integration tests are registered with the runtime test
target. Run `build.bat rpc` to build the target; add `--test` to execute the test group. The
suite includes an executable-level case that closes stdin after sending framed
requests. The full `build.bat all` workflow builds every registered test target
before CTest, and [`../../scripts/recode_app_smoke.cmake`](../../scripts/recode_app_smoke.cmake)
provides EOF to the smoke test so the production server exits gracefully.
The executable must keep stdout exclusively framed JSON-RPC and write diagnostics
to stderr. The real-backend suite requires the checked-in PE fixture and writes
the fixture to a stable build-local `runtime/rpc/tests/fixtures/` path during
post-build setup, then writes only to temporary project directories.

Use `build.bat rpc --test --gtest_filter=TraceRecordingCoordinator.*` for the
focused coordinator lifecycle tests. Use `build.bat rpc --test` for the full RPC
integration group and `build.bat rpc_debugger`
to build the worker and run only the concurrent launch/attach debugger
integration case during focused iteration. The helper is published beside
`recode-backend.exe`; both executables are needed for live debugging. For manual
agent access, run
`runtime\rpc\rpc-agent.bat discover`, choose a live instance by worktree, then
run `runtime\rpc\rpc-agent.bat call <instanceId> <method> [params-json]`.
Run `runtime\rpc\rpc-agent.bat api` to print [`API.md`](API.md). The extension
sets `RECODE_RPC_WORKSPACE` from the selected native backend executable so
instances from paired worktrees are distinguishable.
