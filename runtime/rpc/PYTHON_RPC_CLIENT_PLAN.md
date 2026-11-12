# Implementation Plan: recode-rpc-client and ReCode Python Scripts

**Status:** Historical implementation plan. The Python library, backend routes, and frontend runner have since been implemented; use the current RPC contract and Python package documentation as the source of truth.

**Current source-file model:** A physical source file is a generic file record whose membership may include types, functions, globals, or other supported entities. There is no `TypeFile` resource, `type/file/*` RPC family, or type-specific file projection. File lookup and layout use the generic `source/file/*` contract; assigning an entity's physical location uses `source/entity/location/set`.

## 1. Goal and Scope

Build a public asynchronous Python package named **recode-rpc-client**, imported as **recode_rpc_client**, with a complete typed RPC facade and an optional ergonomic class-based resource layer for every RPC entity family. Add a separate VS Code Python runner that executes user scripts inside the currently open ReCode project. The Python package is an RPC client, not a native binding: it must not embed CPython in the C++ backend, load backend libraries, or access project databases directly.

The Python library and runner use HTTP only. RPC requests go to the authenticated **POST /rpc** endpoint; asynchronous server events use the typed notifications/next long-poll RPC described below. Neither Python component opens or consumes a stdio JSON-RPC connection. The VS Code extension may keep using its existing backend connection internally, but the Python process connects to the selected backend through its HTTP discovery manifest.

The initial supported runtime should be CPython 3.12 and newer, with CI covering 3.12, 3.13, and 3.14. Python 3.14.10 is the current stable documentation line at the time of this plan ([official Python 3.14 docs](https://docs.python.org/3.14/)). Use a src package layout, PEP 561 typing support, a modern pyproject.toml, and wheel plus source distributions ([PyPA src-layout guidance](https://packaging.python.org/en/latest/discussions/src-layout-vs-flat-layout/), [typing distribution specification](https://typing.python.org/en/latest/spec/distributing.html)).

The frontend adds a user-owned `recode/scripts/example/create_packet_header.py` domain example, a launch/debug configuration, and an Explorer context action titled **"ReCode: Run Python Script"**. The runner supplies the active ReCode client to the script so the script does not discover or select a backend instance itself. A script run outside ReCode can use the public package's explicit discovery and connection API.

## 2. Current Contract Audit and Decisions

### Original contract audit (historical)

The original audit found that `types/reports/generate` was documented and routed but missing from the frontend `RpcMethods` interface. That discrepancy has since been resolved in the shared TypeScript contract and generated Python schema. Do not use the historical counts below to infer current coverage; run the shared contract export check and consult [API.md](API.md) for the current wire methods.

The method counts and groupings in this original audit were planning-time estimates and are not current contract documentation. The generated shared contract and its check are authoritative. In particular, this historical grouping's “Data Types and Type Files” label does not describe a separate current type-file API.

### Sources of truth and synchronization

Use [API.md](API.md) for wire behavior, validation limits, errors, side effects, paging rules, and transport semantics. Use [RpcMethods and RpcNotifications](../../../re-vscode/contracts/src/index.ts) for field-level parameter/result/event types. Keep both synchronized with [BackendService](backend_service.cppm), [protocol/methods.cppm](protocol/methods.cppm), the native server, and the mock HTTP adapter.

Add a deterministic contract-export step in the frontend contract project. It should read the TypeScript contract, emit a normalized method/notification schema and field documentation into the Python package's generated contract area, and support a --check mode that fails when checked-in generated files are stale. The Python package should consume generated DTOs, while its high-level resource facades remain explicit and documented. A separate consistency check should compare the exported method list with the method rows in API.md, the Python service coverage manifest, and the backend dispatcher/metadata. Unsupported TypeScript constructs must fail generation; do not fall back to Any or omit an endpoint silently.

Add to [AGENTS.md](AGENTS.md) a required synchronization rule: every RPC method, parameter/result DTO, notification, or transport change must update API.md, the TypeScript contract, the Python contract export/client/docs/tests, and the backend/mock implementations as applicable. Include the generator check in the relevant CI/build path. Preserve the existing native/frontend stdio contract for the current extension; the Python package must not use it.

Before the first public release, add an explicit RPC API version/capability to /health or another documented discovery capability. The existing discovery protocolVersion identifies the manifest format, not the method/DTO version. The package should fail with a clear compatibility error when connected to an unsupported runtime instead of failing later with obscure decode errors.

## 3. Repository Layout

Place the public library beside the runtime RPC implementation:

~~~text
runtime/rpc/python/
  pyproject.toml
  README.md
  CHANGELOG.md
  docs/
    quickstart.md
    api-reference.md
    events.md
  schema/
    rpc_contract.json                 # generated contract inventory/schema
  src/recode_rpc_client/
    __init__.py
    client.py
    discovery.py
    errors.py
    transport.py
    events.py
    _codec.py
    py.typed
    models/
      __init__.py
      _generated.py                   # generated DTO models and validators
    resources/
      __init__.py
      project.py                      # project/workspace/history handles
      debug.py                        # sessions, threads, breakpoints, watchpoints
      trace.py                        # recording and analysis handles
      functions.py                    # function and prototype handles
      listing.py                      # bookmarks, settings, listing resources
      source.py                       # generic physical source files, locations, and global-symbol handles
      types.py                        # data types, fields, and signatures
      tasks.py                        # analysis/task handles
    rpc/
      __init__.py                     # complete typed wire-method facades
      workspace.py
      project.py
      history.py
      debug.py
      trace_recording.py
      trace_analysis.py
      snapshots.py
      analysis.py
      functions.py
      listing.py
      source.py
      types.py
      search.py
  tests/
    unit/
    contract/
  tools/
    check_contract.py
~~~

The distribution name is recode-rpc-client; the import package is recode_rpc_client. Keep the src layout so repository tooling and tests cannot accidentally import unbuilt source files (see [PyPA guidance](https://packaging.python.org/en/latest/discussions/src-layout-vs-flat-layout/)). Include py.typed in the wheel and sdist. Declare all exported runtime dependencies and metadata in pyproject.toml; do not add setup.py or use deprecated direct setup.py build commands. Build and validate both distributions with the standardized Python packaging flow ([PyPA build flow](https://packaging.python.org/en/latest/flow/)).

The runner belongs to the frontend extension, separate from the public package:

~~~text
re-vscode/extension/python/recode_runner/
  __main__.py
  runner.py
re-vscode/extension/src/pythonScriptCommands.ts
re-vscode/extension/src/pythonDebugConfiguration.ts
re-vscode/extension/tests/pythonScriptCommands.test.ts
re-vscode/tools/package-python-runtime.mjs
~~~

Adapt the exact filenames to existing conventions during implementation. The extension package step must stage the runner and the same client package version into the VSIX. The machine supplies the Python interpreter; no interpreter is embedded in C++, Node, or the VSIX. Keep the extension runner private to ReCode and use the public package implementation rather than maintaining a second RPC stack.
## 4. Two-Layer Python API

The public API has two deliberate layers. The lower layer is the complete typed RPC client; the higher layer is an optional ergonomic object model built only on that client. Scripts can use either layer, and neither layer exposes a generic public `send_rpc` method.

### Layer 1: explicit typed RPC methods and DTOs

`client.rpc` mirrors the RPC contract by category. Every wire method has exactly one explicit Python method with a method-specific request signature, typed result DTO, Pythonic name, and complete English docstring. Calls make one corresponding JSON-RPC request and do no hidden pagination, resource wrapping, discovery, or mutation merging. Generated immutable DTOs describe wire results and remain independent of client state.

~~~python
async def inspect_type(client: ReCodeClient, type_id: str) -> None:
    # One explicit wire method; returns an immutable DTO.
    descriptor = await client.rpc.type.get(type_id=type_id)
    print(descriptor.name, descriptor.kind, descriptor.size, descriptor.alignment)

    # Callers choosing the lower layer construct the contract request themselves.
    await client.rpc.type.update(
        type_id=descriptor.id,
        expected_revision=descriptor.revision,
        name="RenamedPacketHeader",
    )
~~~

### Layer 2: client-bound domain objects

The higher-level facades (`client.project`, `client.types`, `client.functions`, `client.debug`, and the other domain groups) return client-bound objects for persistent or long-lived runtime entities. Their ordinary properties read from a local snapshot and never perform RPC implicitly. Editable objects stage assignments locally, expose `is_dirty`, and support `pull()` and `push()`; read-only snapshots expose refresh/read methods but reject assignment and have no `push()`. Action-oriented handles expose explicit async operations such as `session.continue_()` or `trace.stop()` because those operations are commands, not staged field edits.

Cover every RPC domain with an appropriate high-level class or value object, not only data types:

| RPC domain | High-level objects and behavior |
|---|---|
| Workspace, project, and durable history | `Workspace` and `Project` handles; immutable `ProjectEvent` history records; explicit async project lifecycle methods. |
| Debugging | `DebugSession`, `DebugThread`, `DebugBreakpoint`, and `Watchpoint` handles; local state snapshots plus explicit continue/step/pause/stop and breakpoint commands. |
| Trace recording, trace analysis, and snapshots | `TraceRecordingSession`, `TraceAnalysis`, and typed trace/function/P-Code snapshot values; explicit start/stop/analyze/evaluate commands and bounded reads. |
| Analysis and functions | `Function` and `FunctionPrototype` handles where edits are supported, plus immutable analysis/report results and explicit task/status objects for asynchronous work. |
| Listing, bookmarks, and settings | Bounded listing/page values, editable `Bookmark` handles, and setting resources whose `push()` maps to a single supported update. |
| Generated source and symbols | Generic `SourceFile`, `GlobalSymbol`, and source-location/result values; editable handles only where the server exposes a compatible mutation contract. A source file may contain members of any supported entity kind. |
| Data types | `DataType` and tracked `TypeField`/enum/signature values. A type's optional location is assigned through the generic source-location API; there is no type-specific file handle. |
| Search and notifications | Immutable typed `SearchResult` and event variants; `NotificationSubscription` is an async iterator with explicit gap/reconnect behavior. |

The contract audit must enumerate every RPC request/result entity and assign it to this matrix. Ephemeral results (for example, a search hit or event) are typed values rather than fake mutable resources. Collections and listing facades remain page-bounded and do not fetch an entire project to create an object model.

### Local editing, pull, and push semantics

A loaded editable handle keeps a private client reference, immutable server baseline, local working state, and (when supported) the server revision. Reads and assignments are local. Nested edits mark the owning resource dirty. `pull()` refreshes from the corresponding typed RPC; with staged edits it raises `UnsavedChangesError` unless the caller explicitly requests `discard=True`. `push()` submits the staged state, then replaces the baseline and revision from the response. A revision conflict raises `RevisionConflictError` and leaves every staged value intact. A clean `push()` returns a typed no-op result without sending a request. After client shutdown, local reads remain available while network methods fail with a typed closed-client error.

One `push()` means one RPC request when the backend has one mutation endpoint that accepts the resource's combined editable state. The current `DataType` convenience accepts an optional project-relative source path: its first push creates the type with `type/create`, then assigns the path with generic `source/entity/location/set`. That two-request sequence is not a cross-resource transaction; callers must treat a partial failure as an uncertain state and inspect or pull the created type before retrying. Edits to a loaded type map to one `type/update`. Do not describe the generic physical file as a type-owned resource or promise transaction semantics the backend does not implement.

For type fields, a high-level `add_field(name, data_type, offset)` stores a local draft referencing a `DataType`; marshaling resolves the canonical type ID/name/size and constructs the wire DTO without a request per field. Before implementation, verify the backend's required field identity and derived-length rules so newly drafted fields are encoded exactly as `TypeCreateRequest`/`TypeUpdateRequest` require. Type creation/layout validation remains server-authoritative.

### Domain example: create a packet-header structure

The shipped project example should be named `recode/scripts/example/create_packet_header.py`. It finds or creates a structure, stages three fields locally, and pushes once. The `find_one` helper is a high-level convenience over bounded typed search; it returns an exact-name match, `None`, or an ambiguity error rather than silently choosing an unrelated result. It uses a bounded result page; if that page is incomplete and cannot prove an exact match, it reports an incomplete lookup instead of scanning the full project.

~~~python
from recode_rpc_client import ReCodeClient


async def main(client: ReCodeClient) -> None:
    """Create a small packet-header type using the project's active RPC client."""
    uint32 = await client.types.find_one(name="uint32")
    if uint32 is None:
        raise RuntimeError("This project needs an existing uint32 type.")

    packet = await client.types.find_one(name="PacketHeader")
    if packet is None:
        packet = client.types.new_struct(
            name="PacketHeader",
            size=12,
            alignment=4,
            relative_path="types/packet_header.h",
        )

    existing_fields = {field.name for field in packet.fields}
    for field_name, offset in (("magic", 0), ("payload_size", 4), ("version", 8)):
        if field_name not in existing_fields:
            packet.add_field(name=field_name, data_type=uint32, offset=offset)

    await packet.push()  # One type/create or type/update RPC for all staged edits.
    print(f"Saved {packet.name}: {packet.size} bytes")
~~~

The first run creates the type and all three fields in a single request. Later runs load the existing object, stage only missing fields, and either issue one combined update or return a no-op result. This example demonstrates the object layer; the quickstart should also show one direct `client.rpc.*` call so the distinction between the two layers is clear.

Standalone callers may select an instance explicitly or use unambiguous discovery:

~~~python
async with ReCodeClient.discover(worktree="C:/work/re") as client:
    packet = await client.types.find_one(name="PacketHeader")
    if packet is not None:
        print(packet.name, packet.size)
~~~

In ReCode scripts, the runner injects the same client into `main(client)`; no script-side connection setup is needed. Keep the generated resource classes and handwritten facades separate from DTOs, and ensure both layers delegate to the same typed RPC implementation. Every class, public property, method, and parameter must have an English docstring or field description. RPC methods document wire name, purpose, each parameter and its constraints/defaults, result shape, possible `RpcError` cases, timeout behavior, and side effects. Resource methods document local/network behavior, dirty tracking, push/pull conflicts, and action semantics. A documentation test checks coverage of public signatures and properties.

Use a typed exception hierarchy such as `ReCodeClientError`, `DiscoveryError`, `AmbiguousInstanceError`, `AuthenticationError`, `TransportError`, `RpcProtocolError`, `RpcError`, `RequestTimeoutError`, `RevisionConflictError`, `UnsavedChangesError`, and `EventGapError`. Preserve JSON-RPC error code/message/data and returned `recode.trace_id`/`recode.operation_id`. Redact bearer tokens from repr, exceptions, logs, and debug output. Do not retry mutations automatically.

Use method-specific request/result signatures, `Literal` and discriminated unions where the contract defines them, and recursive `JsonValue` only for genuinely open JSON fields. Do not use `Any` in public signatures. Map JSON aliases explicitly. Preserve omitted-vs-null distinctions and decimal-string encodings for unsigned 64-bit addresses/trace positions.

Provide bounded async pagination helpers only for APIs exposing offsets/cursors. They fetch and yield one bounded page at a time; page size and request limits remain caller-visible. Do not create methods that silently enumerate an entire project. Every resource collection must preserve those same page bounds.

## 5. HTTP Transport, Discovery, and Request Behavior

The current HTTP contract is authenticated POST /rpc plus unauthenticated GET /health; the default listener is loopback and discovery manifests contain the endpoint and bearer token. Implement the Python client against this contract, extending it with the bounded notifications/next RPC described in the next section.

discovery.py should resolve the documented per-user discovery directory (or RECODE_RPC_DISCOVERY_DIR), validate manifest fields and protocol version, and perform /health checks. Support exact instance_id selection and an explicit worktree filter. Never select the first live process when more than one candidate remains; raise AmbiguousInstanceError with safe instance/worktree details. The VS Code runner passes the exact current instance ID, avoiding ambiguity when multiple VS Code windows use the same backend worktree.

Read the bearer token only from the selected manifest and send it as an Authorization header. For the initial release, reject non-loopback endpoints. Do not send bearer credentials over plaintext HTTP to a remote host; remote support requires a separately designed secure transport or trusted tunnel. Validate that the health response instance ID matches the selected manifest. Do not print the secret or include it in telemetry, Python exceptions, environment, or command-line arguments.

Use an asynchronous HTTP client with a bounded connection pool, explicit connect/read/write timeouts, unique request IDs, strict JSON-RPC envelope and response-ID checks, and graceful handling of HTTP and JSON-RPC error responses. Preserve JSON numeric/string semantics. Cancellation must close the in-flight request and propagate asyncio.CancelledError; context-manager shutdown must close the HTTP pool and stop the notification poller without leaked tasks. Keep transport exceptions separate from backend RpcError exceptions.

The client should not make a slow method look fast by adding retries or hidden polling. Use the API's task IDs and bounded status methods for work that is already asynchronous. Audit long-running methods such as project/migrate against the repository's request latency rule; if a documented operation cannot return within the server limit, make it an explicit background-task API with a status/progress method before treating the Python wrapper as complete. A client timeout is a safety bound, not a substitute for a bounded backend request.
## 6. HTTP-Only Asynchronous Events

The current API says HTTP has no server-push stream. debug/session/events provides a pollable debugger queue, but debug/event, analysis/progress, project/migrationProgress, rpc/writeCompleted, and source/changed are currently described as stdio notifications. The Python client must not open stdio. To expose these events while staying strictly on HTTP JSON-RPC, add a typed notifications/next method served through the existing POST /rpc endpoint. Do not add an SSE route or a second event transport.

notifications/next accepts an optional opaque afterSequence cursor, waitMs in the range 0–500 ms, and limit in the range 1–64. It returns a bounded events array whose entries contain a decimal-string sequence, method, and typed params, plus nextSequence, timedOut, gap, and oldestAvailableSequence. Cap the encoded result size at 1 MiB. If the cursor fell behind the retained window, set gap and return the oldest available sequence. A call without a cursor captures a current-tail checkpoint and returns immediately; subsequent calls return events after that checkpoint. This subscribe-from-now behavior lets scripts start listening before issuing a long-running RPC without replaying stale events from a previous process lifetime.

Expose live events as a typed async subscription/iterator:

~~~python
async with await client.notifications.subscribe() as events:
    async for event in events:
        if event.method == "project/migrationProgress":
            print(event.params.percent)
~~~

The subscription performs the initial cursor handshake, runs one async polling loop per client, and fans events out through bounded local queues. Each poll is a JSON-RPC request with a maximum wait of 500 ms, so ordinary server latency stays below one second and no single poll can violate the three-second request limit. On transient HTTP failure, reconnect from the last received cursor with bounded backoff. Cancellation and context-manager shutdown stop the poll task cleanly.

Assign a monotonically increasing sequence/event ID per backend instance and keep the replay buffer bounded by both event count and bytes. Bound concurrent poll waiters, result batch size, and each client queue. If a client falls behind the retained replay window, return a gap indicator or raise EventGapError; never silently claim lossless delivery. Document which event families have an authoritative resynchronization read (for example, debug/session/events or event history) and where a gap requires the script to re-read state. Do not retain an unbounded project-wide event list in RAM.

Publish all five methods currently in RpcNotifications: source/changed, rpc/writeCompleted, debug/event, analysis/progress, and project/migrationProgress. Add event capture to the same backend publication points that currently emit these notifications, so event polling works regardless of whether the triggering request arrived over HTTP. In mock mode, let the HTTP adapter append notifications it already observes from BackendClient to its bounded event buffer. The Python package and runner themselves never attach to stdio.

Do not merge client.history.list() (durable project event history) with live runtime notifications; they are different API concepts. The existing debug/session/events method remains available as the explicit HTTP polling queue for debugger session details. notifications/next is the unified cursor-based notification feed.

Update API.md, backend_service.cppm, protocol/methods.cppm, server.cppm, http/README.md, runtime/rpc/README.md, rpcAgentServer.ts, the TypeScript contract, and focused backend/frontend tests. Document notifications/next parameters/results, cursor semantics, max wait, event cap, replay retention, gap behavior, and errors. Keep HTTP transport on POST /rpc for JSON-RPC plus GET /health; do not introduce an SSE route.

## 7. VS Code Script Runner and Project Layout

Create `project.rootPath/recode/scripts/example/create_packet_header.py` when a ReCode project is initialized/opened and the file is absent. Treat `recode/scripts` as user-owned, writable content: do not put it in generated-source cleanup, do not overwrite an existing file, and do not recreate it on every project refresh. Use the project descriptor returned by the active backend rather than assuming that a VS Code workspace folder is the project root. The example creates or finds a `PacketHeader` structure, adds missing fields to its local object, calls `push()` once, and prints the result; its full illustrative API appears in Section 4.

The runner accepts a script path, the active instance ID, the project root, and optional script arguments. It validates that the target is a regular `.py` file under the current project's `recode/scripts` tree, imports it under a dedicated module name, requires an `async def main(client: ReCodeClient)` entry point, creates the client for the exact instance, invokes `main`, forwards stdout/stderr, and closes the client in `finally`. It resets `sys.argv` to the user's script arguments before user code runs. The runner reports clear errors for missing Python, missing client package, closed project, stale instance, invalid script path, or malformed main function.

The Extension Host must expose the exact backend identity associated with its BackendClient: use its mock adapter's instance ID or resolve the real backend discovery manifest by the owned child-process identity, then pass the nonsecret instance ID to Python. Do not select by worktree path alone because multiple ReCode instances may share a checkout. Confirm the project root against `project/status`. Never pass the bearer token to the child process.

Add the `recode.runPythonScript` command and an Explorer/context contribution titled exactly **"ReCode: Run Python Script"**, scoped to `.py` files inside the active project's `recode/scripts` tree and a trusted, ready ReCode workspace. Validate containment after path normalization, including symlink/escape cases. The command uses the selected interpreter from the VS Code Python extension and invokes the Python Debugger extension with `type: "debugpy"`, `request: "launch"`, and `console: "integratedTerminal"`; `print()` output must appear in the VS Code terminal. The official [VS Code Python debugging guide](https://code.visualstudio.com/docs/python/debugging) documents the debugpy type and selected-interpreter behavior.

Add a default ReCode: Run Python Script launch entry and preserve existing user launch configurations/comments. Extend the existing [debugLaunchConfiguration.ts](../../../re-vscode/extension/src/debugLaunchConfiguration.ts) helper to merge a missing entry safely rather than replacing an existing `launch.json`. The Explorer command should start the same debuggable configuration with the selected script and exact backend context. Declare `ms-python.python` as an extension dependency, which supplies the Python Debugger, and resolve the interpreter selected for the workspace. Verify breakpoints in the user's script; do not mark debug support complete based solely on the runner process launching.

Package the public client and runner in the VSIX staging path in [tools/package-extension.mjs](../../../re-vscode/tools/package-extension.mjs). Bundle only the pure Python runtime dependencies needed by the client, with pinned versions and included license notices, so running the example does not require network access or installing into the user's global Python environment. Keep the runner private and lightweight; the selected machine interpreter remains responsible for executing it.

## 8. Documentation and Tests

Publish English documentation beside the package: installation, supported Python versions, API overview, all service groups, a quickstart, all method parameters/results/errors, discovery and multiple-instance selection, authentication/security, paging, timeouts/cancellation, events/reconnect/gaps, standalone use, and compatibility/version policy. Include the full `create_packet_header.py` project example, one lower-level RPC example, and one standalone discovery example. Link the detailed method reference to API.md, but make the installed package docs useful without a source checkout. Keep public Python method docstrings complete even if a generated API reference is also shipped.

Python tests are unit-level and must not connect to a ReCode process or open a real network socket. Use an injected fake transport or httpx.MockTransport for request, response, HTTP error, JSON-RPC error, response ID, auth header, timeout, cancellation, and concurrent request tests. Use temporary discovery manifests and a mocked health response. Test notifications/next polling through fake HTTP responses, including timeout, cursor replay, gap, malformed payload, queue overflow, and cancellation. Test model encode/decode, aliases, optional-versus-null fields, discriminated unions, 64-bit decimal strings, invalid server payloads, local dirty tracking for every editable resource family, one-request batched push, pull/discard behavior, action-object commands, and revision conflicts. A generated coverage test must prove every documented RPC method and notification has a typed Python implementation and a test case; no generic untyped method fallback may hide omissions.

Add strict static checks (pyright or mypy --strict) and lint/format checks (ruff). Test on CPython 3.12, 3.13, and 3.14. Build wheel and sdist with python -m build, validate distribution metadata/files with twine check, install the built artifacts into a temporary environment, and verify py.typed is present. Tests must also assert each public RPC method's English docstring describes every parameter.

Backend tests should cover notifications/next authentication, bounded wait, cursor replay, gap behavior, event/result limits, waiter cancellation, and unchanged JSON-RPC behavior. Frontend tests should cover the recode/scripts creation/no-overwrite rule, path containment, menu condition, instance selection, launch-config merge, Python invocation arguments, terminal output routing, and notification forwarding from the mock adapter. Run focused tests first, then broader checks at the final milestone. For any actual frontend implementation, follow the frontend worktree completion rule and finish by launching pnpm run dev:extension:real:ready from its paired frontend checkout.

## 9. Implementation Order

1. **Reconcile and export the contract.** Resolve the 136-versus-135 method drift; add any missing notification DTO information; build deterministic TypeScript-to-Python contract export and stale-generation checks. Update API.md/AGENTS.md rules and current module documentation.
2. **Build the Python package skeleton.** Add packaging metadata, py.typed, generated DTOs, typed errors, transport/discovery, complete category-based `client.rpc` facades, and higher-level resource classes for every persistent/long-lived entity family. Add explicit action handles and immutable wrappers for transient values/events. Make every wire method map to one API row and cover both layers with mocked unit tests.
3. **Add HTTP JSON-RPC event delivery.** Implement bounded notifications/next with cursor replay and matching mock behavior; update API and transport documentation; add backend/frontend event tests; implement Python subscription/reconnect APIs and fake-response tests.
4. **Add project scripts and runner.** Create the managed create_packet_header.py example that builds a structure locally and pushes its fields in one request, exact active-instance handoff, script validation, main(client) runner contract, debugpy launch entry, Explorer menu item, and VSIX Python assets. Add frontend unit/host tests.
5. **Release readiness.** Verify wheel/sdist installation, typing/lint/test matrix, package size and bundled licenses, API compatibility behavior, complete English docs, and the required real-ready frontend launch. Publish recode-rpc-client only as a separate future release action.

## 10. Completion Criteria and Known Risks

The work is complete only when:

- Every method documented in API.md has a typed, documented Python method, with the contract discrepancy resolved and automated one-to-one drift checks passing.
- All five runtime notification types are available through authenticated HTTP JSON-RPC polling; Python code has no stdio connection path.
- Standalone scripts can select a backend explicitly or by unambiguous discovery; project-run scripts receive the exact active instance and do not contain connection setup.
- The generated create_packet_header.py example runs under the machine's selected Python, creates a structure with multiple fields using one push request, prints in the integrated VS Code terminal, and supports a verified breakpoint in user code.
- Every persistent or long-lived entity represented by the RPC contract has a suitable high-level resource class; immutable/transient results use typed value objects, and command-oriented entities expose explicit async actions. The lower `client.rpc` layer remains complete and independently usable.
- Library unit tests use only fakes/mocks and never connect to a real backend; test every editable resource family for local edits without network calls until push, test action-object commands separately, and verify that a new structure with several fields uses one type/create call, subsequent edits share one type/update call, and pull/conflicts preserve dirty edits. Backend and frontend route/command tests cover their own integration boundaries.
- Public package typing, docs, wheel, sdist, dependencies, release compatibility, and size are verified.

Main risks are HTTP event polling/replay semantics, exact instance identity when several extension hosts share one worktree, bundle size for offline Python dependencies, and the current API/TypeScript method mismatch. Surface dropped-event gaps explicitly, keep all queues and replay memory byte-bounded, and never imply exactly-once event delivery unless the backend stores and replays every event durably. The backend's short-RPC latency policy also needs a focused audit for any currently blocking operation; client-side async code cannot repair an unbounded server handler.

## References Inspected

- [API.md](API.md), [AGENTS.md](AGENTS.md), [backend_service.cppm](backend_service.cppm), [protocol/methods.cppm](protocol/methods.cppm), [http_server.cppm](http_server.cppm), [server.cppm](server.cppm), [rpc-agent.ps1](rpc-agent.ps1), and [runtime/rpc/README.md](README.md).
- [Frontend RPC contracts](../../../re-vscode/contracts/src/index.ts), [BackendClient](../../../re-vscode/extension/src/backendClient.ts), [rpcAgentServer.ts](../../../re-vscode/extension/src/rpcAgentServer.ts), [extension.ts](../../../re-vscode/extension/src/extension.ts), [debugLaunchConfiguration.ts](../../../re-vscode/extension/src/debugLaunchConfiguration.ts), [extension/package.json](../../../re-vscode/extension/package.json), [package-extension.mjs](../../../re-vscode/tools/package-extension.mjs), and [rpcAgentServer.test.ts](../../../re-vscode/extension/tests/rpcAgentServer.test.ts).
- [Python 3.14 documentation](https://docs.python.org/3.14/), [PyPA src layout](https://packaging.python.org/en/latest/discussions/src-layout-vs-flat-layout/), [PyPA build flow](https://packaging.python.org/en/latest/flow/), [Python typing distribution specification](https://typing.python.org/en/latest/spec/distributing.html), and [VS Code Python debugging](https://code.visualstudio.com/docs/python/debugging).







