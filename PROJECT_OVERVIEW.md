# Binary ReCode Backend: Architecture and Project Guide

> **Purpose:** explain how this C++23 backend turns executable files into a queryable, replayable software model and readable decompilation output, and map the repository to the components that do that work.
>
> **Scope:** this guide describes the backend repository at its current implementation state. It was prepared from the repository's 137 tracked `README.md` files, [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md), build configuration, and the core project, event, service, runtime, binding, RPC, and debugger sources.

## Project in One Page

Binary ReCode is an independent C++23 implementation built around binary lifting: analyze a binary, recover its code and data model, then expose readable source and structured results while preserving the original program's behavior. Ghidra supplies important algorithms, file-format knowledge, language descriptions, and compatibility behavior. ReCode owns its own types, runtime, project model, persistence, and service boundaries; it is not a Ghidra patch or a Java application.

The backend follows one main path:

1. The PE loader parses a Windows executable and exposes its mapped memory and metadata.
2. The Sleigh service uses a compiled processor specification to decode machine bytes into instructions, operands, control flow, and p-code.
3. Analysis services use that information to discover functions, references, strings, types, symbols, constants, and other facts.
4. The native decompiler consumes memory, instruction, type, symbol, and function providers to produce C-like source and structured metadata.
5. Runtime project code records supported state changes in an append-only event log and maintains a queryable current projection.
6. A C++ facade and the JSON-RPC process expose the model to native clients and the separate VS Code frontend.

The key design boundary is between **portable values and contracts** (`core`), **binary-analysis algorithms** (`services`), and **project lifecycle and infrastructure** (`runtime`).

## Architecture at a Glance

### Compile-Time Dependency Direction

In this diagram, an arrow means “the component on the left imports or uses the component on the right.”

```mermaid
flowchart LR
    Services[Analysis services]
    Core[Core values, contracts, events]
    Runtime[Runtime infrastructure]
    Project[Project composition]
    Bindings[Native C++ facade]
    RPC[JSON-RPC adapter]
    Backend[recode-backend process]
    Debuggers[Debugger services]
    Legacy[recode_app smoke and legacy CLI]

    Services --> Core
    Runtime --> Core
    Project --> Runtime
    Project --> Services
    Bindings --> Project
    RPC --> Project
    RPC --> Debuggers
    Backend --> RPC
    Legacy --> Services
```

The core remains independent of files, databases, thread pools, Ghidra native engine objects, user interfaces, and concrete services. Services consume core values and provider contracts. Runtime owns scheduling and persistence. Project composition wires the services and runtime together. The native facade and RPC adapter are outer interfaces.

### Main Components

| Area | Responsibility | Useful starting points |
|---|---|---|
| `core/domain` | Address-space-aware addresses, bytes, instructions, p-code, functions, references, symbols, data types, debugger values, and results | [`core/domain/README.md`](core/domain/README.md), [`core/domain/domain.cppm`](core/domain/domain.cppm) |
| `core/contracts` | Read-only providers and service, project-query, operation, command, event-store, projection, and event-bus contracts | [`core/contracts/README.md`](core/contracts/README.md) |
| `core/events` | Typed, serializable changes to project state | [`core/events/README.md`](core/events/README.md) |
| `services` | PE loading, Sleigh decoding, decompilation, Function ID, BSim, analyzers, and debugger implementations | [`services/README.md`](services/README.md) |
| `runtime` | Worker pool, project lifecycle, analysis orchestration, event history, projections, SQLite storage, and resources | [`runtime/README.md`](runtime/README.md) |
| `observability/cpp` | Shared backend OpenTelemetry providers, context propagation, spans, structured logs, and metrics | [`observability/cpp/README.md`](observability/cpp/README.md) |
| `bindings/cpp` | Stable native C++ handles and copied query/result values for client code | [`bindings/cpp/README.md`](bindings/cpp/README.md) |
| `runtime/rpc` | JSON-RPC 2.0 process boundary for the extension and local automation clients | [`runtime/rpc/README.md`](runtime/rpc/README.md), [`runtime/rpc/API.md`](runtime/rpc/API.md) |

## How a Binary Becomes an Analyzed Project

```mermaid
sequenceDiagram
    participant Client as Native client or VS Code
    participant Project as ProjectSession
    participant PE as PE Loader
    participant Sleigh as Sleigh service
    participant Analysis as Analysis coordinator
    participant Decompiler as Decompiler service
    participant Log as events.log
    participant Projection as Software model projection / SQLite

    Client->>Project: open project and load primary binary
    Project->>PE: parse artifact and open mapped image
    PE-->>Project: architecture, regions, symbols, PE details
    Project->>Log: append input, memory, and symbol events
    Log->>Projection: apply and checkpoint committed events
    Project->>Sleigh: open compiled SLA
    Project->>Sleigh: decode entry point and executable exports
    Sleigh-->>Project: assembly, operands, flow, and p-code values
    Project->>Log: append listing and function seed events
    Log->>Projection: update queryable current state
    Client->>Analysis: request analysis
    Analysis->>Analysis: run scheduler and compatibility analyzers
    Analysis->>Log: commit enabled canonical mutations
    Log->>Projection: apply mutations and advance revision
    Client->>Project: request function decompilation
    Project->>Decompiler: decompile against current providers
    Decompiler-->>Client: C-like source and structured results
```

### 1. Project Creation and Loading

[`RuntimeCore`](runtime/project/runtime_core.cppm) owns a shared worker pool, event bus, and project manager. The project manager opens a [`ProjectSession`](runtime/project/project_session.cppm), which owns the project lifecycle, service instances, event writer, current projection, and the serialized commit path.

The project loader in [`PrimaryBinaryLoader`](runtime/project/loading/primary_binary_loader.cppm) calls the PE loader, opens an immutable memory image, derives an architecture description, and records primary-input, mapped-memory, and import/export symbol facts. It then opens the configured compiled `.sla` specification, decodes the executable entry point and executable exports, and records decoded instructions and function snapshots. Entry and export seeds are processed deterministically and duplicate addresses are coalesced.

Project-level values and status live in [`project_config.cppm`](runtime/project/project_config.cppm) and [`project_state.cppm`](runtime/project/project_state.cppm). The native API facade is [`ProjectFacade`](runtime/api/project_facade.cppm); the outer C++ wrapper is in [`bindings/cpp`](bindings/cpp/README.md).

### 2. Decoding and Canonical Values

The [PE Loader service](services/pe_loader/README.md), implemented by [`pe_loader_service.cppm`](services/pe_loader/pe_loader_service.cppm) and [`pe_loader.cppm`](services/pe_loader/src/pe_loader.cppm), validates and parses PE images: headers, sections, address translation, imports and exports, relocations, debug information, TLS, runtime functions, resources, and related metadata. It returns typed values and mapped image access; project/runtime code decides how those facts become durable project state.

The [Sleigh service](services/sleigh/README.md) is implemented by [`sleigh_service.cppm`](services/sleigh/sleigh_service.cppm) and its native adapter. It loads compiled SLA resources and decodes bounded byte windows. Results include assembly text, operands, instruction length/mask, control-flow classification, processor context, and p-code. The service maps native Ghidra translation values to canonical values under `core/domain`. The repository includes compiled x86-64 and ARM little-endian specifications under [`services/sleigh/specifications`](services/sleigh/specifications/README.md).

[`core/domain`](core/domain/README.md) keeps transient decoded instructions distinct from identity-bearing listing instructions. `materialize_decoded_instruction()` is the explicit promotion boundary used before an instruction enters persisted project state. Address-space identity, storage locations, flow, CFG, function signatures, type descriptors, and provenance are represented in reusable core values.

### 3. Analysis

Analysis has two cooperating pieces today:

- [`runtime/analysis`](runtime/analysis/README.md) owns the canonical analyzer registry, prerequisite ordering, event-trigger selection, coalescing, snapshot contracts, and scheduler. An analyzer reads a revision-stamped project view and returns results or mutation proposals; the scheduler itself does not write the event log or projection.
- [`services/analyzers`](services/analyzers/README.md) contains the migrated Ghidra analyzer algorithms and their focused tests and fixtures.

The shared compatibility model is [`services/analyzers/shared`](services/analyzers/shared/README.md). Its `AnalysisContext` currently owns PE/Sleigh state and collections for instructions, functions, references, data, symbols, CFGs, strings, PDB records, and other analysis results. Runtime wraps that legacy pipeline in [`LegacyAnalysisAdapter`](runtime/project/analysis/legacy_analysis_adapter.cppm) while moving durable project state toward canonical snapshots and events.

The default compatibility profile runs 34 unique analyzer instances. It includes entry-point disassembly, function-start and call-flow discovery, reference/data analysis, constant propagation, Function ID, decompiler-driven switch and signature work, stack and calling-convention analysis, strings and embedded media, PE/PDB handling, and Windows-specific enrichments. Individual implementations and behavioral boundaries are documented in each analyzer folder and its `GHIDRA_PORT.md`.

### 4. Decompilation and Similarity

The [Decompiler service](services/decompiler/README.md) is adapted by [`decompiler_service.cppm`](services/decompiler/decompiler_service.cppm) and ports the native Ghidra C++ decompiler engine under [`services/decompiler/src`](services/decompiler/src/README.md). Its provider frontend builds native inputs from canonical memory and project values, including p-code, symbols, types, prototypes, comments, variables, and flow. It returns C-like text plus structured information such as function signatures, variables, control flow, diagnostics, and optional provenance. Native state is created per decompilation task; a process-wide lock protects a remaining native global initialization boundary.

The standalone [Decompiler CLI](services/decompiler/cli/README.md) accepts compiled SLA files, hex bytes, a function range, and provider metadata. It offers a reproducible way to inspect a decompilation without coupling the request to test fixtures or a Ghidra process.

The [BSim service](services/bsim/README.md), implemented in [`bsim_service.cppm`](services/bsim/bsim_service.cppm) and its vector modules, consumes native-decompiler graph-signature features and implements Ghidra-style weighted sparse-vector similarity and ranking. It is a computation service, not a database or network server.

### 5. Commit, Persistence, and Replay

Project mutation follows a single durable path:

```mermaid
flowchart LR
    Request[Command or analysis proposal]
    Validate[Validate project state and expected revision]
    Draft[Typed EventDraft values]
    Log[AppendOnlyLog: assign IDs and sequence]
    Reduce[Apply events to SoftwareModelProjection]
    SQLite[Persist rows and projection checkpoint]
    Bus[Publish committed events]
    Query[Read-only IProjectQuery values]

    Request --> Validate --> Draft --> Log --> Reduce --> SQLite --> Bus
    Reduce --> Query
```

Commands, responses, and domain events have separate meanings. A command requests work, its response is transient, and an event records a state change that should survive reopening. Events contain versioned value payloads; the physical event log uses framed records and checksums. Recovery truncates an incomplete final frame, while a checksum failure in a complete record is reported as corruption.

[`ProjectionCoordinator`](runtime/projections/projection_coordinator.cppm) serializes commits: validate the expected revision, append drafts, apply committed envelopes, persist/checkpoint the projection, then notify event-bus subscribers. [`AppendOnlyLog`](runtime/event_store/append_only_log.cppm) owns authoritative history; the SQLite projection is an indexed current view that can be rebuilt by replay. [`IProjectQuery`](core/contracts/project_query.cppm) exposes copied read-only values instead of a mutable global `Program` object.

Per-project files are created under the configured project directory. Current code uses `events.log` and `projection.sqlite`; the project configuration and artifact/resource identity are described by `ProjectConfig`. Reopening reconstructs the in-memory query model from event history. The current `ProjectSession::open()` calls projection rebuild during opening, so the implementation should not be read as having the architecture document's proposed “load a current SQLite projection directly” fast path yet.

### 6. Work, Cancellation, and Telemetry

[`runtime/workers`](runtime/workers/README.md) supplies one bounded runtime-owned pool. It orders queued work by priority and enqueue sequence, reports queue saturation, supports cooperative cancellation, and carries operation/trace context into worker execution. Cheap queries and single-instruction decoding can remain synchronous; decompilation, batches, and broad analysis use queued work.

[`observability/cpp`](observability/cpp/README.md) provides shared structured OpenTelemetry spans and logs to runtime, services, RPC, storage, and debugger code. Meaningful boundaries include RPC dispatch, project load/analysis, service work, worker queue/execution, persistence, and debugger operations. The code records bounded metadata and avoids logging raw executable contents or full request/response payloads. [`docs/OBSERVABILITY.md`](docs/OBSERVABILITY.md) describes the local collector and Grafana/Loki/Tempo workflow.

## Service Catalogue

| Service area | What it does | Where to start |
|---|---|---|
| Translation engine | Shared architecture metadata boundary used by the decoder and decompiler adapters | [`services/translation_engine`](services/translation_engine/README.md) |
| PE loader | Checked PE parser and immutable mapped image in [`pe_loader_service.cppm`](services/pe_loader/pe_loader_service.cppm) | [`services/pe_loader`](services/pe_loader/README.md) |
| Sleigh | Compiled-SLA decoding into canonical instruction and p-code values in [`sleigh_service.cppm`](services/sleigh/sleigh_service.cppm) | [`services/sleigh`](services/sleigh/README.md) |
| Function ID | Packed `.fidb` parsing, function hashing, matching, and evidence in [`function_id_service.cppm`](services/function_id/function_id_service.cppm) | [`services/function_id`](services/function_id/README.md) |
| Decompiler | Native Ghidra decompiler port and provider adapter in [`decompiler_service.cppm`](services/decompiler/decompiler_service.cppm) | [`services/decompiler`](services/decompiler/README.md) |
| BSim | Graph signature validation, vectorization, and similarity comparison in [`bsim_service.cppm`](services/bsim/bsim_service.cppm) | [`services/bsim`](services/bsim/README.md) |
| Analyzer services | Ghidra analysis algorithms registered by [`analyzer_builtin.cpp`](services/analyzers/analyzer_builtin.cpp) and implemented under `services/analyzers/*` | [`services/analyzers`](services/analyzers/README.md) |
| Live debugger | Windows DbgEng adapter in [`win_dbg_eng.cppm`](services/debugger/win_dbg_eng/win_dbg_eng.cppm) for process, thread, register, memory, stepping, and breakpoint operations | [`services/debugger/win_dbg_eng`](services/debugger/win_dbg_eng/README.md) |
| Trace replay and recording | Windows Time Travel Debugging replay in [`win_ttd.cppm`](services/debugger/win_ttd/win_ttd.cppm), recording, and offline trace analysis | [`services/debugger/win_ttd`](services/debugger/win_ttd/README.md) |
| Hello | Minimal service and smoke-test example | [`services/hello`](services/hello/README.md) |

The analyzer directories cover:

- **Code and function discovery:** `disassemble_entry_points`, `function_start_search`, `external_entry_references`, `subroutine_references`, `aggressive_instruction_finder`, `shared_return_calls`, `call_fixup_installer`, `non_returning_functions_known`, and `non_returning_functions_discovered`.
- **References and memory facts:** `reference`, `data_reference`, `scalar_operand_references`, `constant_propagation`, `x86_constant_reference`, `create_address_tables`, `ascii_strings`, `embedded_media`, `condense_filler_bytes`, and `windows_resource_reference`.
- **Names, types, and platform metadata:** `function_id`, `demangler_microsoft`, `pdb_universal`, `pdb_msdia`, `apply_data_archives`, and `windows_pe_x86_propagate_external_parameters`.
- **Decompiler and ABI analysis:** `decompiler_parameter_id`, `decompiler_switch_analysis`, `stack`, `call_convention_id`, and `variadic_function_signature_override`.
- **Shared infrastructure:** `shared` contains compatibility state/scheduling helpers; `tests` contains aggregate integration coverage. Feature-local `tests/data` README files describe each fixture's scenario and original Ghidra behavior evidence.

## Runtime and External Interfaces

### Project Runtime

The runtime packages have distinct roles:

- [`runtime/project`](runtime/project/README.md) owns project open/load/analyze/close, the project session, and the service composition root.
- [`runtime/project/loading`](runtime/project/loading/README.md) owns PE-to-memory/event ingestion and initial instruction/function seeding.
- [`runtime/project/analysis`](runtime/project/analysis/README.md) bridges the canonical scheduler and compatibility analyzer pipeline.
- [`runtime/analysis`](runtime/analysis/README.md) owns analyzer ordering and trigger scheduling.
- [`runtime/task_queue`](runtime/task_queue/README.md) owns generic durable task-lane state, history, claims, and dispatch.
- [`runtime/decompilation_index`](runtime/decompilation_index/README.md) owns decompilation artifacts, source-derived dependencies, and index coverage.
- [`runtime/dispatcher`](runtime/dispatcher/README.md) routes typed application commands through the shared worker pool; it is separate from durable task dispatch.
- [`runtime/event_store`](runtime/event_store/README.md) encodes, appends, recovers, and replays durable event history.
- [`runtime/projections`](runtime/projections/README.md) reduces committed events into read-only current project state.
- [`runtime/storage`](runtime/storage/README.md) persists projection rows and checkpoints through SQLite.
- [`runtime/event_bus`](runtime/event_bus/README.md) publishes committed events to in-process subscribers; it is not storage or command transport.
- [`runtime/resources`](runtime/resources/README.md) manages resource identities and SLA, compiler-spec, and FID resource access.
- [`runtime/api`](runtime/api/README.md) exposes the native project facade used by outer layers.

### JSON-RPC Backend

The production backend executable is `recode-backend`, whose entry point is [`runtime/rpc/main.cpp`](runtime/rpc/main.cpp). It starts two transports in one process:

- **Extension channel:** JSON-RPC 2.0 over framed stdin/stdout. Standard output is reserved for protocol frames; diagnostics go to standard error.
- **Local agent channel:** authenticated HTTP JSON-RPC, bound to loopback by default and normally assigned an ephemeral port. Instance manifests let an automation client discover the correct backend process and worktree.

[`BackendService`](runtime/rpc/backend_service.cppm) composes project lifecycle, analysis, function/CFG/decompiler queries, listing, generated source and source maps, data types, search, and debugger endpoints. Endpoint-specific DTOs and logic live under [`runtime/rpc/service`](runtime/rpc/service/README.md); framing, JSON, HTTP, and protocol metadata have separate subpackages. The supported agent client is [`runtime/rpc/rpc-agent.bat`](runtime/rpc/rpc-agent.bat), and the full wire method reference is [`runtime/rpc/API.md`](runtime/rpc/API.md).

Generated source is a presentation layer over canonical project state. The RPC source repository caches generated artifacts and maps C/C++ tokens back to functions, symbols, types, fields, and addresses. Mutations still pass through project commands/events; the extension does not write directly into the analysis projection.

### Debugging

The portable debugger vocabulary lives in `core/domain/debugger.cppm` and `core/contracts/debugger.cppm`. The Windows DbgEng service implements live debugging. Each managed live session can be isolated in a private `recode-debugger-worker` process, keeping DbgEng's process-global state apart from other sessions. The TTD service adds read-only trace replay, recording through `ttd.exe`, and bulk trace-analysis contracts. This work is separate from static PE analysis but can be connected to analyzed addresses and generated source by the RPC layer.

The VS Code project is a separate sibling checkout. This backend exposes its integration contract through JSON-RPC and keeps API/interface notes in [`runtime/rpc/API.md`](runtime/rpc/API.md) and the RPC README. The backend repository itself implements only the native C++ facade; Python, JavaScript, and Go bindings are future work.

## Repository Folder Map

```text
.
├── core/                 Portable domain values, contracts, events, core tests
├── runtime/              Project lifecycle, scheduling, event history, projection, RPC
├── services/             PE, Sleigh, decompiler, FID, analyzers, BSim, debuggers
├── bindings/cpp/         Native facade; no language-specific bindings yet
├── src/                  Small legacy/demo and smoke-test application entry point
├── tests/                Architecture-level integration and replay tests
├── docs/                 Architecture and observability documentation
├── scripts/              Build, analysis-oracle, project, and maintenance helpers
├── observability/        Local Collector and Grafana/Loki/Tempo configuration
├── .agents/skills/        Repository-scoped reusable Codex skills
├── .vscode/ and .kilo/    Editor and agent-workspace configuration
├── tasks/, review/, todo/ Task reports, review records, and project backlog
├── build/                 Generated CMake/build/test artifacts (not source)
└── vcpkg_installed/       Restored local C++ dependencies (not source)
```

### `core/`

| Folder | Contents |
|---|---|
| [`core/domain`](core/domain/README.md) | Immutable values for address spaces/ranges, binaries, memory, instructions, operands, p-code, flow, functions/blocks/signatures, symbols, references, data, types, replay, tracing, and decompilation. |
| [`core/contracts`](core/contracts/README.md) | Feature services/providers, project queries, operation/task context, commands, persistence and projection interfaces, debugger and trace contracts. |
| [`core/events`](core/events/README.md) | Project, memory, code/listing, function, symbol, type, and analysis event values and codecs' logical payload model. |
| [`core/tests`](core/tests/README.md) | Value, contract, event-codec, and data-type behavior. |

### `runtime/`

| Folder | Contents |
|---|---|
| [`runtime/project`](runtime/project/README.md) | Project config/state/session/manager/runtime core; `loading/` owns initial binary ingestion; `analysis/` bridges canonical and legacy analysis; `tests/` covers project lifecycle. |
| [`runtime/analysis`](runtime/analysis/README.md) | Canonical analyzer registry, dependency/priority order, event triggers, coalescing, and scheduler. |
| [`runtime/task_queue`](runtime/task_queue/README.md) | Generic durable task persistence, named lanes, leases, retries, and worker dispatch. |
| [`runtime/decompilation_index`](runtime/decompilation_index/README.md) | Decompilation artifacts, reverse dependency edges, coverage, and nested source access paths. |
| [`runtime/workers`](runtime/workers/README.md) | Task wrappers, worker pool, cancellation, progress, context propagation, and queue backpressure. |
| [`runtime/dispatcher`](runtime/dispatcher/README.md) | Typed command routing through the shared worker pool; not the durable task queue. |
| [`runtime/event_store`](runtime/event_store/README.md) | Event codec, append-only framed log, recovery, and replay. |
| [`runtime/event_bus`](runtime/event_bus/README.md) | In-process notification of already committed events. |
| [`runtime/projections`](runtime/projections/README.md) | Event reducers, software-model queries, analysis/diagnostics views, commit coordination; `software_model/` separates read-only query operations. |
| [`runtime/storage`](runtime/storage/README.md) | SQLite connections, statements, projection rows, event identities, and checkpoints. |
| [`runtime/resources`](runtime/resources/README.md) | Resource manager, leases, and caches for SLA, compiler specs, and FID data. |
| [`runtime/api`](runtime/api/README.md) | Native `ProjectFacade` over the runtime project session. |
| [`runtime/rpc`](runtime/rpc/README.md) | Real backend process adapter: JSON/JSON-RPC, HTTP, endpoint services, generated-source support, debugger sessions/workers, API reference, and RPC tests. |
| [`runtime/tests`](runtime/tests/README.md) | Worker, operation context, event recovery, projection checkpoint, and trigger tests. |

### `observability/`

| Folder | Contents |
|---|---|
| [`observability/cpp`](observability/cpp/README.md) | Shared backend OpenTelemetry providers, context propagation, spans, structured logs, metrics, and focused contract tests. |
### `services/`

| Folder | Contents |
|---|---|
| [`services/translation_engine`](services/translation_engine/README.md) | Shared architecture metadata boundary and translation source mapping. |
| [`services/pe_loader`](services/pe_loader/README.md) | PE parser, PE value model, immutable image and focused fixtures. |
| [`services/sleigh`](services/sleigh/README.md) | Compiled-SLA decoder; `src/` contains the private native runtime, `specifications/` the checked-in SLA binaries, `cli/` decoder CLI, and `tests/` decoder behavior. |
| [`services/function_id`](services/function_id/README.md) | FID database parser, hasher, scorer, adapter and standalone CLI. |
| [`services/decompiler`](services/decompiler/README.md) | Native decompiler modules under `src/`, service adapters, direct-input CLI, fixtures and provider/engine tests. |
| [`services/bsim`](services/bsim/README.md) | Graph-signature and weighted similarity service, resources, unit and end-to-end fixture tests. |
| [`services/analyzers`](services/analyzers/README.md) | Analyzer implementations listed above; `shared/` contains compatibility state and test support, feature folders contain implementation/port notes/tests, `tests/` contains the complete integration fixture, and `function_start_search/data/` contains pattern XML. |
| [`services/debugger`](services/debugger/README.md) | `win_dbg_eng/` live DbgEng adapter; `win_ttd/` TTD replay, recorder, dependencies, analysis, and fixtures. |
| [`services/hello`](services/hello/README.md) | Minimal service and smoke test. |
| [`services/tests`](services/tests/README.md) | Cross-service PE/Sleigh/decompiler/FID adapter integration checks. |

### `bindings/`, `tests/`, and Project Support

- [`bindings/cpp`](bindings/cpp/README.md) contains `Runtime`, `Project`, command/result aliases, immutable `ProjectView` queries, and debugger facade values.
- [`tests/integration`](tests/integration/README.md) exercises the PE-to-analysis-to-projection-to-decompilation path. It generates a deterministic Markdown report and compares it to [`tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md`](tests/integration/reports/FullPeRuntimePipelineProducesProjectionAndReport.md).
- [`tests/replay`](tests/replay/README.md) validates reconstruction of the software-model projection from committed events.
- `scripts/` includes supported build/runtime wrappers, Ghidra oracle runners, fixture helpers, validation scripts, and maintenance utilities. PyGhidra scripts are launched through `scripts/run_ghidra_python.bat`.
- `observability/` contains local Collector, Grafana, Loki, and Tempo configuration. `observability.bat` is the repository launcher; details and environment variables are in [`docs/OBSERVABILITY.md`](docs/OBSERVABILITY.md).
- `tasks/`, `review/`, and `todo/` are process documentation, not runtime modules. `.agents/skills/` stores reusable repository skills, including the [project overview skill](.agents/skills/project-architecture-overview/SKILL.md).

## Build, Tests, and Development Workflow

The supported native toolchain is MSVC with C++23, CMake, Ninja, and vcpkg. Root [`CMakeLists.txt`](CMakeLists.txt) adds `core`, runtime, services, project composition, bindings, tests, and RPC. [`vcpkg.json`](vcpkg.json) declares GoogleTest, nlohmann JSON, pugixml, zlib, SQLite, and OpenTelemetry dependencies. Windows debugger/TTD dependencies are managed by the debugger service.

Build through the repository wrapper rather than inventing a separate CMake invocation:

```powershell
.\build.bat core --test
.\build.bat runtime --test
.\build.bat services --test
.\build.bat project --test
.\build.bat rpc --test
.\build.bat all --test
```

Focused build modes are faster while editing one subsystem. `all --test` is the broad final pass. TTD replay/recording uses explicit modes because it may provision Microsoft components and record a process. Test targets are registered next to their modules and can be listed with `ctest --test-dir build -N`.

## Implementation Status and Reading Notes

[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) is both an architecture specification and a record of decisions across migration stages. Some historical paragraphs still describe the old feature-only tree or claim that runtime/project infrastructure does not exist. The current build graph, source tree, and module READMEs show that `core`, `runtime`, `services`, bindings, event storage, projections, and RPC now exist. Where the documents differ, this guide uses the current source and CMake state to describe what is implemented.

Three migration boundaries are particularly important:

1. **Analyzer migration:** runtime's canonical scheduler and the compatibility analyzer manager coexist. Project analysis uses `AnalysisCoordinator` and `LegacyAnalysisAdapter`; the default complete legacy profile remains a behavior baseline. `ProjectConfig::promote_legacy_analysis` defaults to `false`; when enabled, the adapter promotes selected function/instruction results into canonical events.
2. **Native translation consolidation:** `services/translation_engine` supplies the shared architecture boundary, but the Sleigh and decompiler low-level native module sets have not all been consolidated into one shared native implementation. The service READMEs and architecture plan mark this as compatibility/migration work.
3. **Bindings:** the native C++ facade is implemented. Python, JavaScript, and Go language bindings are future scope.

The root `src/main.cpp`/`recode_app` remains a demo, smoke test, and direct compatibility analysis path. The runtime JSON-RPC process `recode-backend` is the production-facing backend composition for the VS Code integration.

The repository skill [`project-architecture-overview`](.agents/skills/project-architecture-overview/SKILL.md) describes how to recreate or refresh this guide after the tree changes.

## Primary References

- [Root project README](README.md)
- [Architecture specification and decisions](docs/ARCHITECTURE.md)
- [Observability workflow](docs/OBSERVABILITY.md)
- [Core README](core/README.md)
- [Runtime README](runtime/README.md)
- [Services README](services/README.md)
- [Runtime RPC API](runtime/rpc/API.md)
- [Integration-test README](tests/integration/README.md)
- [Repository agent instructions](AGENTS.md)
