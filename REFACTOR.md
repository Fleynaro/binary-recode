# Runtime Subsystem Refactoring Plan

**Status:** implementation in progress. The incremental plan remains the acceptance checklist; completed items below have corresponding source/test changes. Phase-2 work and the final 56/56 CTest result are recorded in [`tasks/2026-10-01_13-36-01_backend-refactor-phase2.md`](tasks/2026-10-01_13-36-01_backend-refactor-phase2.md); the initial baseline findings are in [`tasks/2026-10-01_10-28-33_backend-refactor.md`](tasks/2026-10-01_10-28-33_backend-refactor.md).

## Scope and inspection basis

The review covered the complete [`runtime/`](runtime/) tree, including the RPC, project, API, dispatcher, analysis, worker, resource, event bus, event store, projection, storage, and test packages; shared observability is documented in [`observability/cpp`](observability/cpp/README.md). I inspected the named module imports and CMake target/file-set composition in [`runtime/CMakeLists.txt`](runtime/CMakeLists.txt), [`runtime/project/CMakeLists.txt`](runtime/project/CMakeLists.txt), [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt), and the runtime test CMake files. The inspected contract and test references include [`runtime/rpc/API.md`](runtime/rpc/API.md), [`runtime/rpc/AGENTS.md`](runtime/rpc/AGENTS.md), [`runtime/tests/runtime_tests.cppm`](runtime/tests/runtime_tests.cppm), [`runtime/project/tests/project_tests.cppm`](runtime/project/tests/project_tests.cppm), [`runtime/rpc/tests/rpc_tests.cppm`](runtime/rpc/tests/unit/rpc_tests.cppm), and [`runtime/rpc/tests/backend_service_integration_tests.cppm`](runtime/rpc/tests/integration/backend_service_integration_tests.cppm). The dependency inventory is in [`vcpkg.json`](vcpkg.json).

The initial implementation baseline ran `build.bat runtime --test`, `build.bat project --test`, and `build.bat rpc --test`. Runtime and project passed. The first RPC run built successfully but exposed three stale integration assertions about the generated type-file split, `alignas` declarations, and the analyzer fixture's `EnginePlayer` name; their causes and updates are recorded in [`tasks/2026-10-01_10-28-33_backend-refactor.md`](tasks/2026-10-01_10-28-33_backend-refactor.md). After those corrections, focused RPC regressions passed. Continue validating each extraction incrementally and retain the full-project build/test gate for the end.

## 1. High-level architectural assessment

The runtime already has useful boundaries. Core values and contracts live outside this subsystem; the runtime owns event history, projections, worker execution, lifecycle, and adapters. CMake also separates the core runtime, project composition, and RPC backend into distinct static-library targets. The event log is authoritative, the SQLite projection is replaceable, and the project facade keeps service implementation details out of its native caller-facing API. Those boundaries should remain.

The main issue is that some implementation modules have grown well beyond one cohesive responsibility:

| Module | Approximate size | Main concern |
|---|---:|---|
| [`runtime/rpc/backend_service.cppm`](runtime/rpc/backend_service.cppm) | 2,524 lines | One `BackendService` combines method routing, project lifecycle, analysis settings, function and instruction views, listing state, generated C++ files, source maps, source edits, type management, and search. |
| [`runtime/rpc/debugger_sessions.cppm`](runtime/rpc/debugger_sessions.cppm) | 2,150 lines | `DebugSessionRegistry` handles live and recorded sessions, breakpoints, watchpoints, worker forwarding, lifecycle, and wire serialization. |
| [`runtime/project/project_session.cppm`](runtime/project/project_session.cppm) | 1,000 lines | Project ownership, loading/decode seeding, analysis orchestration, legacy compatibility, event commits, and decompilation all meet in one class. |
| [`runtime/projections/software_model_projection.cppm`](runtime/projections/software_model_projection.cppm) | 770 lines | Query implementation and a large event-family reducer share one state-owning class. |
| [`observability/cpp/telemetry.cppm`](observability/cpp/telemetry.cppm) | 600 lines | Public wrappers, provider setup/shutdown, context propagation, span lifetime, logging, and environment parsing are colocated. |
| [`runtime/rpc/http_server.cppm`](runtime/rpc/http_server.cppm) | 530 lines | Socket lifecycle, HTTP parsing, discovery-manifest handling, authentication, and RPC dispatch are in one module. |
| [`runtime/rpc/json.cppm`](runtime/rpc/json.cppm) | 480 lines | A project-local JSON DOM, recursive parser, Unicode handling, number parsing, and serializer implement a general-purpose wire format. |
| [`runtime/rpc/tests/backend_service_integration_tests.cppm`](runtime/rpc/tests/integration/backend_service_integration_tests.cppm) | 4,000 lines | One integration-test module covers many distinct API areas, making focused review and test ownership harder. |

The RPC concentration is the highest priority. `BackendService::handle` has a long string-to-method chain, while its private helpers and state then span unrelated UI/API domains. The module imports the native project facade and debugger session registry and maintains a second process-local presentation model over the project query. The current single dispatch mutex protects shared state across the full handler call; preserve that serialization contract during extraction before considering finer-grained concurrency.

There are also smaller boundary and maintenance issues. `ProjectSession` directly imports the legacy analyzer and service implementations. The SQLite wrapper is appropriately small, but statement preparation, binding, stepping, and finalization are manually repeated. Several tiny runtime directories have skeletal README files. A repo-wide source search found no in-tree consumers for `TriggerIndex`, `AnalysisRunState`, the runtime `AnalysisSnapshot` alias, `CommandHandlers`, `ResourceLease`, or the three identity-cache shells (`SlaCache`, `CompilerSpecCache`, `FidCache`). `AnalysisScheduler` stores a worker-pool pointer it does not use in `run`. These are candidates for removal or consolidation only after public-module compatibility is checked; they should not be preserved solely because they are listed in a CMake file.

## 2. Architectural problems to address

1. **The RPC service is a god object.** It converts JSON parameters, chooses the use case, manages current-project lifecycle, projects canonical facts into frontend DTOs, stores process-local overlays, writes generated files, and performs many data-type mutations. This makes changes in a single RPC area risky to unrelated areas.
2. **State is grouped by implementation history instead of ownership.** A large mutable state block in `BackendService` includes current project facts, indexes, source artifacts and overlays, listing markers/settings, and debugger sessions. Handler extraction without first making ownership explicit would merely distribute references to another god object.
3. **RPC responsibilities are mixed with wire mechanics.** The backend service, server, transport, custom JSON module, HTTP listener, and debugger registry all perform some parameter parsing or JSON shape construction. Shared validation should be small and consistent, while each endpoint group should own its domain DTO mapping.
4. **Project orchestration crosses migration boundaries.** `ProjectSession::analyze_impl` coordinates the native scheduler and a full legacy analyzer run, optionally converts legacy facts into durable core events, and commits lifecycle markers. Compatibility behavior is legitimate, but should be behind an explicit adapter so the project session remains a composition/use-case boundary.
5. **Projection reduction is difficult to change safely.** `SoftwareModelProjection::apply_locked` owns many event schemas and query maps in one long implementation. The event-to-state mappings are central compatibility behavior and need family-specific tests and comments before they are split.
6. **The JSON implementation carries protocol risk.** `JsonValue` intentionally rejects duplicate keys and preserves signed integer values, and RPC code depends on its exact accessors. However, `json.cppm` owns a general recursive JSON parser and serializer, where malformed Unicode, numeric edge cases, duplicate members, diagnostics, and future protocol requirements all become local maintenance work.
7. **Persistence boilerplate lacks a statement ownership type.** `SqliteConnection::execute` and `scalar_u64` each manage a raw `sqlite3_stmt*`; bind return values are not checked and finalization is manual. `SqliteProjectionStore::persist` combines a transaction, event decoding, per-entity SQL projection, and checkpoint advancement.
8. **Module and package documentation does not consistently explain navigation or invariants.** Several module READMEs contain only a few lines, and the large implementation boundaries need lifecycle, concurrency, wire, and persistence invariants written near the owning abstractions.

## 3. Proposed package and module structure

Keep the existing top-level runtime areas and target boundaries. Add subdirectories where they represent real ownership, especially inside `rpc`, `storage`, and `projections`. The following is a target structure, not a requirement to create empty folders before extraction:

```text
runtime/
  analysis/                         # registry, scheduling, trigger policy
  api/                              # stable native project facade
  dispatcher/                       # typed command routing, if still needed
  event_bus/                        # committed-event publication
  event_store/                      # append-only history, codec, replay
  project/
    analysis/                       # project analysis coordinator and legacy adapter
    loading/                        # PE load and initial decode use case
    project_session.cppm            # project lifecycle/commit-lane facade
  projections/
    software_model/                 # state, event-family reducer, read queries
  rpc/
    protocol/                       # JSON compatibility adapter, parameter reading, method metadata
    service/                        # BackendService facade and endpoint-group handlers
      source/                       # generated files, source maps, source edits
    debugger/                       # session lifecycle, trace/live handlers, wire DTO conversion
    transport/                      # stdio and HTTP adapters; preserve public wrappers
    tests/
      support/                      # shared fixture/client only where actual reuse warrants it
  storage/
    sqlite/                         # connection, statement, schema, event projector, store
  workers/                          # bounded worker pool and operation state
  resources/                        # only abstractions with real runtime consumers

observability/cpp/                  # shared provider/context/span/log/metric facade
  telemetry.cppm                    # public C++ module facade
  types.cppm                         # shared span/log value types
```

Shared observability lives beside runtime in `observability/cpp`; runtime, services, RPC, storage, and debugger targets consume it through `ReCode::Observability` without making the shared target depend on runtime.

Keep the existing public module names (`recode.runtime.rpc.backend_service`, `recode.runtime.rpc.json`, `recode.runtime.rpc.transport`, `recode.runtime.rpc.server`, `recode.runtime.rpc.debugger_sessions`, `recode.observability.telemetry`, and `recode.runtime.storage.projection`) as thin facade modules where consumers already import them. New implementation modules may use a `detail` or endpoint-group namespace. This keeps tests and existing C++ module consumers source-compatible while making the internal graph legible. Do not export internal state types as part of the documented API.

All new `.cppm` files must be registered in the owning `CXX_MODULES` file set. Shared telemetry belongs to `observability/cpp` and is linked through `ReCode::Observability`, independent of the runtime target. Update the relevant CMake files in the same change as each split. New C++ module directories must include a comprehensive English `README.md` with relative links to their source, parents/children, dependencies, build configuration, and tests.

## 4. Detailed refactoring plan

### A. RPC service and `BackendService`

**Files involved:** [`runtime/rpc/backend_service.cppm`](runtime/rpc/backend_service.cppm), [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt), [`runtime/rpc/API.md`](runtime/rpc/API.md), [`runtime/rpc/README.md`](runtime/rpc/README.md), and RPC tests.

The existing class and all endpoint bodies should not be copied wholesale into a family of handlers that share unrestricted access to every field. First move state to cohesive owners and pass narrow references to each handler. Keep `BackendService` as the stable entry point, runtime composition root, and serialized request boundary.

| Proposed module | Move these responsibilities from `BackendService` |
|---|---|
| `runtime/rpc/service/project.cppm` | `ProjectRpcService` owns `project_status`, `workspace_load`, `workspace_initialize`, `project_create`, `project_close`, `open_descriptor`, `write_descriptor`, `close_project`, `refresh_model`, `ensure_builtin_type_projection`, and project-scoped cleanup. Own descriptor/facade lifecycle and coordinate dependent state invalidation. |
| `runtime/rpc/service/analysis.cppm` | `AnalysisRpcService` owns `analysis_catalog`, `analyzer_setting`, `analyzer_definition`, `selected_analysis_options`, `analysis_start`, and native/legacy analysis DTO mapping. Keep analyzer IDs, option keys, defaults, and limits synchronized with `API.md`. |
| `runtime/rpc/service/functions.cppm` | `FunctionRpcService` owns `find_function`, `function_summary`, `function_metadata`, prototype serialization/search/set, address resolution, CFG, instruction/decompiler views, and the function-facing P-Code DTO helpers (`pcode_operation`, storage tokens, instruction P-Code and high-P-Code value labels). |
| `runtime/rpc/service/listing.cppm` | `ListingRpcService` owns listing position/address indexes and DTOs, listing info/range/edges/position, bookmarks, breakpoint settings/synchronization, and listing settings. The derived row stream remains a process-local view of the canonical project query. |
| `runtime/rpc/service/listing_row.cppm` | The complete `ListingRow` value type. Keep its fields and construction rules adjacent to this declaration; the service may import it. |
| `runtime/rpc/service/source/generated_source_repository.cppm` | Own the `GeneratedSourceRepository` class: `function_source_name`, stable source paths, generated-file write/permission helpers, artifact cache/invalidation, root cleanup, and `ArtifactChangeSet` responses. It does not query canonical function/type state or render source text. |
| `runtime/rpc/service/source/generated_function_artifact.cppm` | The complete immutable `GeneratedFunctionArtifact` value consumed by source generation and source mapping. Keep the stored text, ranges, entries, P-Code details, and mapping records in one declaration; it must not own cache or filesystem state. |
| `runtime/rpc/service/source/function_artifact_builder.cppm` | `GeneratedFunctionArtifactBuilder` converts a completed native decompilation plus borrowed canonical snapshots and overlay callbacks into generated C, High P-Code DTOs, and a source-map artifact. It does not queue decompilation, own cache state, or import `BackendService`. |
| `runtime/rpc/service/source/text_builder.cppm` | `GeneratedSourceTextBuilder` renders mixed headers and grouped implementations from canonical descriptors and generic file-member snapshots supplied in a short-lived context. It does not own project, cache, or filesystem state. |
| `runtime/rpc/service/source/artifact_change_set.cppm` | The complete `ArtifactChangeSet` value returned after a successful reconciliation, containing the stable revision plus changed, removed, and invalidated paths. |
| `runtime/rpc/service/source/mapping.cppm` | `SourceMappingService` owns `source_range`, generated function source maps, `source_map`, `source_resolve_address`, `source_resolve_symbol`, source-position and reference-entry helpers. Consume generated artifacts through a read-only value/interface from `GeneratedSourceRepository`; do not import endpoint handlers. Keep ranges stable and relative to generated UTF-8 document text according to the existing API contract. |
| `runtime/rpc/service/source/type_rendering.cppm` | Own the stateless `TypeRendering` algorithms for type spelling/declaration and wire-kind conversion, using core descriptors and a narrow resolver callback. Do not import RPC endpoint modules, own type mutations, or retain project state. |
| `runtime/rpc/service/source/mutations.cppm` | `SourceMutationCoordinator` owns source-edit validation, function/variable/global rename overlays, comments and symbol edits, canonical write sequencing, and post-edit artifact reconciliation. It receives lock-scoped project and overlay state plus narrow refresh, artifact, and type-response callbacks from `BackendService`; canonical writes go through `ProjectFacade`, and it does not import RPC endpoint classes. |
| `runtime/rpc/service/types.cppm` | Own the `TypeHandlers` class: type wire-kind conversion, type summaries/details, `types_get`, `type_get`, type create/update/delete, type impact, and revision validation. Physical source-file membership is handled by the shared source-file service for every entity kind. Keep RPC validation/DTO mapping here, but submit validated core mutation values to `SourceMutationCoordinator`; do not create a type-specific file catalog. |
| `runtime/rpc/service/search.cppm` | `SearchRpcService` owns global search, search deletion, function dependencies, and symbol references. Keep search result limits, ordering, and identifiers deterministic. |
| `runtime/rpc/backend_service.cppm` | Preserve the exported `BackendService` API, method entry point, construction/shutdown order, dispatch lock, handler composition, and unknown-method error behavior. |

The current handler chain in `BackendService::handle` should dispatch by responsibility group after method-name validation. A small method metadata table in `runtime/rpc/protocol/methods.cppm` should be the in-process source for method name, write classification, and source-change classification. It can remove drift between `handle`, `Server::is_write_method`, and `Server::is_source_change_method`; it must not become a dynamic plugin registry or an over-generalized reflection framework. Preserve the success notification and generated-source invalidation notifications exactly.

Keep component state distinct: project lifecycle and descriptor; canonical query/index snapshots; listing markers/settings; source overlays; generated artifact cache and file reconciliation; debugger sessions. The initial extraction should still acquire the existing backend lock around the full request so state mutation order does not change. A later lock-scope change would require its own concurrency design and tests.

**Required RPC dependency direction:** method dispatch calls narrow endpoint owners such as `TypeHandlers` and `FunctionRpcService`. Endpoints validate/decode and query; for a canonical function, type, or source mutation they submit a core value/command to `SourceMutationCoordinator` rather than writing directly or calling one another. The coordinator calls `ProjectFacade` for canonical writes and, only after a successful write, calls `GeneratedSourceRepository` with the affected core identity/revision. The repository owns `GeneratedFunctionArtifact` values and file/cache policy, uses `TypeRenderer`, and reads canonical facts through its query collaborator. `TypeRenderer` receives a resolver callback over core type descriptors and imports neither the facade, endpoint DTOs, nor RPC JSON. `SourceMappingService` reads artifact values and never calls a mutation handler; the repository does not import the mapping service. This keeps both current reciprocal paths (type spelling → header generation and type mutation → source reconciliation) directed through lower-level collaborators. Keep `BackendService` as the composition root that constructs these owners and holds the existing request lock. Implement and compile this seam before moving mutually dependent methods; first list each object's fields and collaborators in the extraction change.

**Why:** It makes endpoint changes local, lets pure DTO mapping and generated-source algorithms be reasoned about without lifecycle side effects, and clarifies which values are canonical versus process-local. **Risks:** The source generator, type service, and source mapper currently share helper state. The call paths from type spelling into header generation and from type mutations into source-tree reconciliation are reciprocal today; moving methods by endpoint name alone would create an import cycle. Follow the required dependency direction above and compile each owner seam before extracting the next group. **Protection:** Retain RPC contract checks in `API.md`; keep `ClassifiesAllWriteMethods`, `ClassifiesAllSourceChangeMethods`, `PublishesWriteCompletionForRequestsAndNotifications`, `DirectDispatchReturnsTelemetryMetadata`, and `RuntimeRpcListing.PresentationFieldsUseSpacedBytesAndOperands`. Keep the integration groups for project lifecycle, analysis catalog, function/decompiler, CFG/P-Code, listing, generated source maps, rename/type edits, type CRUD/layouts, and global search. Compare method names and parameter/result contracts with [`re-vscode/contracts/src/index.ts`](../re-vscode/contracts/src/index.ts) during implementation.

### B. Generated source and source-map algorithms

**Files involved:** `backend_service.cppm` source-related regions and the new `runtime/rpc/service/source/{generated_source_repository,mapping,mutations}.cppm` modules above; [`runtime/rpc/tests/backend_service_integration_tests.cppm`](runtime/rpc/tests/integration/backend_service_integration_tests.cppm); [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt).

Generated-source production, symbol/source mapping, and edits are related but not one concern. Separate them as above. Extract pure helpers for identifier/token boundaries and source ranges only when the helper has the same semantics in more than one caller. Keep filesystem policy (root-relative path validation, temporary-file staging/publication, readonly generated files, and removal of backend-owned files) in one generated-source repository/writer rather than duplicating it in endpoint handlers. The current writer stages to a `.tmp` path and attempts rename; on rename failure it removes the existing destination and retries, so this fallback does not guarantee uninterrupted atomic replacement. Preserve this sequence and its error behavior during extraction; treat any safer replacement protocol as a separate change with failure-path tests.

The existing integration suite already protects important boundaries: stable map identities, parameter rename behavior, global rename propagation, cursor resolution at identifier boundaries, generated type/header dependencies, supported MSVC aggregate layouts, and compilation of generated layouts. Preserve those exact outputs and error semantics while moving code. Add focused cases before simplifying any tokenizer or source range logic; do not assume generated C++ only contains trivial declarations.

**Risk:** source changes can update canonical event-backed entities and process-local overlays while also rewriting files. Their ordering and returned `changedFiles`, `removedFiles`, `invalidatedFiles`, and `sourceVersion` values are part of the API. Do not change mutation order, path rules, or file permissions as part of extraction.

### C. Debugger RPC/session ownership

**Files involved:** [`runtime/rpc/debugger_sessions.cppm`](runtime/rpc/debugger_sessions.cppm), [`runtime/rpc/debugger_worker.cppm`](runtime/rpc/debugger_worker.cppm), [`runtime/rpc/debugger_worker_main.cpp`](runtime/rpc/debugger_worker_main.cpp), [`runtime/rpc/main.cpp`](runtime/rpc/main.cpp), [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt), and [`runtime/rpc/tests/backend_service_integration_tests.cppm`](runtime/rpc/tests/integration/backend_service_integration_tests.cppm).

Keep `DebugSessionRegistry` as the existing public/session façade, but move the work by lifecycle domain:

- `runtime/rpc/debugger/serialization.cppm`: session, thread, register, module, stack, event, trace-position, and step-result JSON serialization currently implemented as free helpers near the top and bottom of `debugger_sessions.cppm`.
- `runtime/rpc/debugger/live_sessions.cppm`: live launch/attach, session state, threads, registers, stack, memory, modules, continue/pause/step, and live debugger ownership. Keep the managed-worker versus in-process-worker choice explicit.
- `runtime/rpc/debugger/breakpoints.cppm`: live/trace breakpoint and watchpoint list, set, enable, remove, address normalization, and hit-consumption state.
- `runtime/rpc/debugger/trace_sessions.cppm`: open/close recorded sessions, trace information/position/seek/step/continue, replay inspection, and trace watchpoint behavior.
- `runtime/rpc/debugger/worker_sessions.cppm`: registry-side worker creation, request correlation/forwarding, notification routing, and cleanup. Keep the process/pipe implementation in the existing `debugger_worker.cppm` until a separate reason justifies splitting it.
- `runtime/rpc/debugger_sessions.cppm`: compatibility façade, shared session lookup/ownership, method routing, and deterministic shutdown order.

**Why:** These paths have different lifetimes and failure modes. Making that visible reduces accidental coupling between debugger UI DTOs, replay semantics, and subprocess lifecycle. **Risks:** The registry must not outlive its notification publisher or worker pipes; callbacks must not re-enter a locked registry; timeout and shutdown behavior must stay bounded. Preserve the current cross-platform compile path, where isolated live workers are Windows-only. **Protection:** Keep `DebuggerSupportsConcurrentLaunchAttachAndBreakpoints`, `RecordedTraceRpcSupportsReplayInspectionAndContinue`, `RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries`, and the debugger wire-contract cases for stable names, full-width timeline positions, addresses, and register bytes. Keep the RPC CTest `RESOURCE_LOCK win_debugger_runtime` behavior.

### D. Project loading, analysis, and legacy compatibility

**Files involved:** [`runtime/project/project_session.cppm`](runtime/project/project_session.cppm), [`runtime/project/project_manager.cppm`](runtime/project/project_manager.cppm), [`runtime/project/runtime_core.cppm`](runtime/project/runtime_core.cppm), [`runtime/project/project.cppm`](runtime/project/project.cppm), [`runtime/project/CMakeLists.txt`](runtime/project/CMakeLists.txt), and project/runtime tests.

`ProjectSession` remains the project-lifetime owner and event commit lane. Extract two use-case collaborators:

- `runtime/project/loading/primary_binary_loader.cppm`: PE loading, region/symbol event drafts, Sleigh setup, entry/export seed decode, instruction materialization, and initial CFG seeding from `load_primary_binary`. Keep the project-session commit callback explicit so all durable mutations still pass through one coordinator.
- `runtime/project/analysis/analysis_coordinator.cppm`: the analysis start/finish lifecycle, immutable snapshot construction, scheduler run, error/result aggregation, and commit of analyzer mutation commands.
- `runtime/project/analysis/legacy_analysis_adapter.cppm`: `configure_complete_legacy_profile`, invocation of `AnalysisContext`/`AutoAnalysisManager`, completeness checks, unwind/provider repair, and conversion of legacy function/instruction facts into canonical events when `promote_legacy_analysis` is enabled.
- `runtime/project/project_session.cppm`: stable lifecycle/state/query API, locking, commit coordination, resource/service ownership, and collaboration with the loader and analysis coordinator.

Do not remove the legacy pipeline in this refactor: it is observable behavior and currently supports selected options and promoted analysis events. The purpose is to mark it as a compatibility implementation with an explicit conversion seam, not to describe it as equivalent to the new native scheduler. Keep the `ProjectConfig::promote_legacy_analysis` behavior and current event provenance.

**Why:** The loader, scheduler lifecycle, and legacy event translation can be tested and documented independently, while the session remains the authority for revisions and commit ordering. **Risks:** Snapshot revision, optimistic concurrency, analysis-run markers, error state, cancellation, and telemetry IDs must not change. Avoid moving locking into components in a way that permits overlapping project commits. **Protection:** Keep `RealExecutableCompletesNativePipeline`, `EventCommitAndReplayReconstructCurrentModel`, and the existing worker/context propagation tests. Add or retain focused coverage for loader failure state, analysis-start/finish events, adapter option completeness, and promotion conversion if those paths are rearranged.

### E. Software-model projection and SQLite persistence

**Files involved:** [`runtime/projections/software_model_projection.cppm`](runtime/projections/software_model_projection.cppm), [`runtime/projections/projection_coordinator.cppm`](runtime/projections/projection_coordinator.cppm), [`runtime/CMakeLists.txt`](runtime/CMakeLists.txt), [`runtime/storage/sqlite_connection.cppm`](runtime/storage/sqlite_connection.cppm), [`runtime/storage/sqlite_projection_store.cppm`](runtime/storage/sqlite_projection_store.cppm), and runtime tests.

Split the software projection along state reduction and read queries, not by making one module per trivial getter:

- `runtime/projections/software_model/state.cppm`: a private value-owned model state (revision, event deduplication identities, and entity maps).
- `runtime/projections/software_model/event_reducer.cppm`: validation and application of event families to that state. Keep instruction, function/CFG, memory, symbol/reference, type, and generic generated-source file/member decoding grouped by their event schemas, with bounded count/number parsing helpers local to the reducer.
- `runtime/projections/software_model/query.cppm`: `IProjectQuery` lookups, range filtering, and snapshot copies over the state under the existing shared-lock policy.
- `runtime/projections/software_model_projection.cppm`: compatibility façade for `IProjection`/`IProjectQuery`, idempotency, batch application, rebuild, revision/checkpoint, and synchronization.

Move the SQLite-specific code to `runtime/storage/sqlite/`:

- `connection.cppm` keeps connection opening, WAL/foreign-key configuration, and core error conversion.
- `statement.cppm` adds a small move-only RAII owner for `sqlite3_stmt`, checked positional text binding, stepping, and cleanup; use it from `connection.cppm` rather than repeating raw handle lifetime management.
- `schema.cppm` owns schema DDL and its compatibility/version assumptions.
- `event_projector.cppm` maps supported event families to the materialized SQLite tables.
- `projection_store.cppm` keeps project open state, one-event transaction/rollback behavior, applied-event recording, checkpoint advancement, and flush.

The existing SQL projection persists only selected query columns plus event payloads; preserve the durable schema and do not turn this task into a schema or recovery redesign. Preserve the current transaction boundary and `ProjectionCoordinator` order: append history, apply in-memory projection, persist each event/checkpoint, flush, then publish.

**Why:** Event schema code and SQL connection resource management become independently understandable, and RAII makes statement cleanup reliable. **Risks:** Rebuild/replay idempotency, schema compatibility, checkpoint sequence, lock behavior, and event ordering are persistence invariants. Changes in these areas can leave SQLite and `events.log` disagreeing. **Protection:** Keep `EventCommitAndReplayReconstructCurrentModel`, `EventLogRecoversIncompleteTail`, `EventLogRejectsChecksumFailure`, and checkpoint assertions. Add focused statement failure/binding and event-family projection tests before changing the SQLite helper.

### F. Telemetry, transport, and protocol helpers

**Files involved:** [`observability/cpp/telemetry.cppm`](observability/cpp/telemetry.cppm), [`runtime/rpc/json.cppm`](runtime/rpc/json.cppm), [`runtime/rpc/server.cppm`](runtime/rpc/server.cppm), [`runtime/rpc/transport.cppm`](runtime/rpc/transport.cppm), [`runtime/rpc/http_server.cppm`](runtime/rpc/http_server.cppm), [`runtime/rpc/rpc-agent.ps1`](runtime/rpc/rpc-agent.ps1), [`runtime/rpc/rpc-agent.bat`](runtime/rpc/rpc-agent.bat), [`runtime/rpc/API.md`](runtime/rpc/API.md), [`observability/cpp/CMakeLists.txt`](observability/cpp/CMakeLists.txt), [`runtime/CMakeLists.txt`](runtime/CMakeLists.txt), [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt), and runtime/RPC tests.

**Telemetry:** Keep `recode.observability.telemetry` as a stable re-export façade. Give each existing public type one complete owning module (including its member definitions): `ContextSnapshot` in `observability/cpp/context_snapshot.cppm`, `ContextScope` in `observability/cpp/context_scope.cppm`, `Span` in `observability/cpp/span.cppm`, and `Field` in `observability/cpp/field.cppm`. Keep provider/configuration and shutdown ownership in `providers.cppm`; put free capture/extract/current-operation-ID functions and W3C carrier logic in `context.cppm`; keep structured log functions in `logging.cppm`. Register these files in the existing `ReCode::Observability` target rather than creating another library boundary.

Use matching named modules such as `recode.observability.telemetry.context_snapshot`, `recode.observability.telemetry.context_scope`, `recode.observability.telemetry.span`, `recode.observability.telemetry.field`, `recode.observability.telemetry.context`, `recode.observability.telemetry.providers`, and `recode.observability.telemetry.logging`. The `recode.observability.telemetry` facade should re-export only its established classes, enums, functions, and `Field` value so its importers keep source-compatible names; import implementation modules without blindly re-exporting provider internals or the context bridge. Record every named module import in the dependency sketch and verify that MSVC scans them through the existing CMake `CXX_MODULES` file set.

Keep OTel SDK headers and provider state inside implementation modules. Before extraction, define the acyclic dependency order: provider operations are the base; context free functions use providers; `ContextSnapshot` depends on the provider/context bridge; `ContextScope` and `Span` depend on snapshot access functions plus context/provider operations; logging depends on the active operation-identity function and provider logger; the shared observability facade re-exports the API. `ContextSnapshot` owns two narrowly scoped helpers in its own module and grants them access to its private state: `detail::make_snapshot(std::shared_ptr<void>, core::OperationId)` invokes the private constructor, and `detail::snapshot_context(const ContextSnapshot&)` returns the opaque context handle. Define both helpers with the class in `context_snapshot.cppm`. The public `capture_context` and `extract_context` functions belong to `context.cppm` and call `make_snapshot`; `ContextScope` and `Span` import `snapshot_context` and never touch snapshot storage directly. The facade re-exports the public capture/extract functions, but imports the detail helpers only for implementation dependencies. This avoids reciprocal imports, cross-module private access, and moving class definitions to another module merely to preserve today's friend arrangement. The detail bridge remains undocumented and exposes no OTel SDK types. Compile this class/factory/access seam before moving provider or call sites. Preserve the rule that each captured context is attached and restored exactly once on the worker thread. The current module already has useful method comments; add module-level documentation and stronger intent comments around provider lifetime, active-context restoration, thread-local operation identity, opaque-handle ownership, and exception-swallowing telemetry behavior.

**Protocol validation and method metadata:** Add `runtime/rpc/protocol/parameters.cppm` for reusable required/optional field conversion and consistent `RpcError{-32602,...}` creation only where call-site semantics match. Add `methods.cppm` for the method metadata table described above. Keep domain-specific DTO shaping in endpoint groups.

**HTTP transport:** Keep `HttpServer` and its loopback/bearer-token discovery behavior. Consider extracting a bounded `http_request.cppm` parser/value module only if it produces a direct test seam. Preserve request/header/body limits, `GET /health`, `POST /rpc`, manifest ownership and permissions, and constant-time token comparison. The `rpc-agent.ps1`/`.bat` tools depend on the manifest fields, health probe, bearer-authenticated RPC route, and documented commands; keep those contracts stable and keep credentials out of discovery output. Keep stdio framing in `Transport`; do not merge HTTP and stdio into a generic transport framework.

### G. JSON library decision

**Files involved:** [`runtime/rpc/json.cppm`](runtime/rpc/json.cppm), [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt), [`runtime/rpc/tests/rpc_tests.cppm`](runtime/rpc/tests/unit/rpc_tests.cppm), and [`vcpkg.json`](vcpkg.json).

`JsonValue` is a useful compatibility surface, but it exposes more than parse/stringify: `Array`, `Object`, and `Storage` are public aliases; `storage()` returns a reference to the exact variant; `object()` and `array()` return mutable references used by RPC code. A library-owned DOM cannot transparently provide these same `std::map`/`std::vector`/`std::variant` references. First perform a configure/compile spike at the repository's pinned vcpkg baseline and compare two bounded options: (1) preserve the existing `JsonValue` storage/API and replace only parsing with a library SAX/event reader that builds the existing DOM, or (2) convert through a temporary library DOM and measure its cost while retaining the current DOM at the boundary. Treat a migration to a library-owned DOM and changed public container types as a separate API migration, not a drop-in parser refactor. The official nlohmann documentation describes parser errors and exception controls and its CMake imported target; the vcpkg registry has a dedicated `nlohmann-json` port ([parsing and exceptions](https://json.nlohmann.me/features/parsing/), [CMake integration](https://json.nlohmann.me/integration/cmake/), [vcpkg port manifest](https://raw.githubusercontent.com/microsoft/vcpkg/master/ports/nlohmann-json/vcpkg.json)). Its module build is opt-in in the library's CMake integration, so contain it inside the JSON adapter rather than exporting its types or relying on a third-party module build.

Before changing either codec half, add characterization cases for signed/request-ID values, signed 64-bit boundaries and overflow fallback, negative values, fractions/exponents, double stringify precision/rounding, `integer()` conversion and range, compact sorted-key output, nested duplicate keys, escaped surrogate handling, raw invalid UTF-8 acceptance/rejection, accepted JSON whitespace, trailing input, mutable array/object access, and parse-error mapping to JSON-RPC. Make expected outcomes match today's implementation where behavior is intentional. Where characterization exposes an unsafe or invalid-JSON behavior (for example, out-of-range floating-to-integer conversion or malformed UTF-8 acceptance), record it as an explicit compatibility-versus-correction decision and implement a correction separately with its own tests/release note; do not silently attribute that behavior change to a library swap. The current test explicitly checks escaped Unicode and duplicate-key rejection. A default library DOM may accept duplicate keys with last-value semantics, so the SAX/event adapter must reject duplicate keys before insertion at every object depth. Keep parse errors sanitized at the existing server boundary.

**Recommendation and gate:** Prefer evaluating nlohmann's parser behind the existing DOM first; this can retire handwritten parsing while deliberately leaving the compact serializer until an output-equivalence test demonstrates that replacement is safe. If replacing both halves, add a second explicit gate covering numeric text/precision, UTF-8 bytes, key ordering, escaping, and non-finite values. **Trade-off:** nlohmann reduces parser maintenance and has focused vcpkg integration, but adds dependency, compile cost, exception translation, and compatibility work. **Boost.JSON** ([official documentation](https://www.boost.org/latest/libs/json/doc/html/index.html)) is also mature, but the project has no Boost dependency; adding it only for JSON widens the build footprint. Use one library, not both. Retain the custom parser if the representation-preserving spike is complex, costly, or cannot match the characterized contract; document the result. Do not change public storage aliases as part of this split.

Other custom components should remain for now: the event codec and append-only file framing encode this application's durable event contract; the High P-Code simplifier implements domain-specific graph/provenance rules; SQLite itself is already a mature dependency and the runtime wrapper is intentionally thin. Boost.Beast is a possible future replacement for the HTTP/1 parser/socket layer ([parser API](https://www.boost.org/latest/libs/beast/doc/html/beast/ref/boost__beast__http__parser.html)), but it also brings an Asio-based server design. The current single-client-at-a-time local listener does not justify that dependency by itself; first isolate and test current parsing/limits, then revisit if throughput or protocol requirements expand.

### H. Analysis, workers, resources, API, and dispatcher cleanup

**Files involved:** [`runtime/analysis/analysis_scheduler.cppm`](runtime/analysis/analysis_scheduler.cppm), [`runtime/analysis/trigger_index.cppm`](runtime/analysis/trigger_index.cppm), [`runtime/analysis/analysis_run.cppm`](runtime/analysis/analysis_run.cppm), [`runtime/analysis/analysis_snapshot.cppm`](runtime/analysis/analysis_snapshot.cppm), [`runtime/analysis/analysis.cppm`](runtime/analysis/analysis.cppm), [`runtime/resources/`](runtime/resources/), [`runtime/dispatcher/`](runtime/dispatcher/), and [`runtime/CMakeLists.txt`](runtime/CMakeLists.txt).

- Confirm whether `AnalysisScheduler::workers_` is intentionally part of the API. It is stored but not used in `run`; if the analyzer tasks own their execution scheduling as they do now, remove the unused field/constructor dependency. If future scheduling is intended, wire it in under a tested contract instead of keeping a misleading dependency.
- Repo-wide search found no current in-tree caller of `TriggerIndex`, `AnalysisRunState`, or the runtime `AnalysisSnapshot` alias. Either use `TriggerIndex` only if measured event/analyzer scale warrants it, or remove the unused module; do not add a second trigger path speculatively. Remove unused alias/state modules only after checking supported external imports and CMake consumers.
- `CommandHandlers::execute` is a thin unused wrapper around `ProjectSession::handle`; remove `runtime/dispatcher/handlers.cppm` if no external module consumer relies on it. Keep `CommandDispatcher` only for its actual inline/queued routing role.
- The `SlaCache`, `CompilerSpecCache`, and `FidCache` implementations are three identical optional-identity holders and have no current consumers. Remove them if they are abandoned scaffolding; if a real consumer appears, replace them with one clearly named `ResourceIdentityCache` rather than a template hierarchy. Keep `ResourceManager` or `ResourceLease` only where their verification/lifetime semantics are actually used.
- Preserve the bounded priority queue and its cancellation/context semantics in `WorkerPool`; it is a cohesive custom runtime primitive, not generic boilerplate. Clarify and test shutdown behavior: the implementation currently stops new submissions and processes queued items until the queue is empty, while the destructor comment says “drains no unstarted work.” Reconcile the comment with the behavior before further changes.
- Keep [`runtime/api/project_facade.cppm`](runtime/api/project_facade.cppm) as the narrow public native wrapper; do not split its forwarding methods without evidence of separate ownership. Keep event bus, replay, and the append-only log cohesive unless future growth creates a clear new seam.

**Protection:** runtime tests already cover worker priority/cancellation, bounded-capacity waiters, trace-context propagation, project event commit/replay, log recovery/checksum, analyzer graph validation, and event-trigger coalescing. Extend them only for behavior whose implementation changes; retain the worker shutdown drain contract explicitly.

### I. Test module structure and CMake

**Files involved:** [`runtime/rpc/tests/backend_service_integration_tests.cppm`](runtime/rpc/tests/integration/backend_service_integration_tests.cppm), [`runtime/rpc/tests/rpc_tests.cppm`](runtime/rpc/tests/unit/rpc_tests.cppm), [`runtime/rpc/tests/CMakeLists.txt`](runtime/rpc/tests/CMakeLists.txt), [`runtime/project/tests/project_tests.cppm`](runtime/project/tests/project_tests.cppm), [`runtime/tests/runtime_tests.cppm`](runtime/tests/runtime_tests.cppm), and the three production runtime CMake files listed above.

Split the 4,000-line backend integration test module into endpoint-domain test modules while retaining one GoogleTest executable initially: project/function/analysis; listing/P-Code; generated source and maps; type mutations/layouts; protocol/process integration; debugger and trace; and High P-Code simplifier tests. Move fixture/client helpers to `runtime/rpc/tests/support/` only when multiple modules use them. This keeps existing test names and filters stable while making new assertions easier to place. Do not split test targets or CTest registrations until build times or ownership require it.

Every source split must update the owning CMake file set, linked targets, C++ module imports, and README navigation in the same commit. Module dependency direction should be checked after each move: `RuntimeRpc` may depend on `RuntimeProject` and debugger service implementations, but source/type endpoint modules should not acquire direct service implementation dependencies when `ProjectFacade` already owns those operations.

## 5. Shared abstractions worth adding

1. **RPC parameter reader:** a small `JsonParams`/free-helper surface for required strings, objects, bounded integers, booleans, and arrays. It should produce the existing `RpcError` codes/messages and should not absorb domain validation or silently coerce types.
2. **RPC method metadata:** one constexpr/static table for supported method names and write/source-change flags, consumed by dispatch classification and server notifications. Keep actual handler bodies as normal strongly named C++ functions.
3. **SQLite statement owner:** one move-only RAII statement wrapper with checked bind/step operations and a narrow typed result API. Keep SQL entity/table policy out of the wrapper.
4. **Generated source writer/repository:** one owner for root-relative generated paths, the existing temporary-file publication/error policy, readonly transitions, removal, artifact cache, and invalidation. It should not own canonical function/type state or imply a stronger atomicity guarantee than the current implementation provides.
5. **Software model state/reducer boundary:** a value-owned state and reducer seam that lets event-family validation be tested without a live SQLite store or project session.

Do not add a generic `BaseRpcHandler`, generic CRUD framework, second service locator, templated cache family, generalized persistence abstraction over the already-small `IProjectionStore`, or asynchronous event bus. Existing core contracts and facade patterns already cover those needs; additional layers would obscure the actual domain owners.

## 6. Documentation and comments

The runtime root README explains the broad architecture, and RPC has an API reference, but the README files for [`analysis`](runtime/analysis/README.md), [`api`](runtime/api/README.md), [`dispatcher`](runtime/dispatcher/README.md), [`event_bus`](runtime/event_bus/README.md), [`event_store`](runtime/event_store/README.md), [`projections`](runtime/projections/README.md), [`resources`](runtime/resources/README.md), [`storage`](runtime/storage/README.md), and [`workers`](runtime/workers/README.md) are currently very short. Enrich those that survive the cleanup. The resource README should agree with which resource classes actually have consumers. Each README should state module ownership, import/dependency direction, key invariants, test/build entry points, and links to sibling/parent packages. Update [`runtime/README.md`](runtime/README.md), [`runtime/project/README.md`](runtime/project/README.md), and [`runtime/rpc/README.md`](runtime/rpc/README.md) to map the new packages. Update [`runtime/project/GHIDRA_PORT.md`](runtime/project/GHIDRA_PORT.md) and [`runtime/analysis/GHIDRA_PORT.md`](runtime/analysis/GHIDRA_PORT.md) when moved module references change; keep their statements about transferred legacy behavior accurate.

During implementation, add or improve English comments immediately before each new class, struct, function, method, and test fixture/case, following the repository rule. Preserve useful comments already present; improve comments that omit intent. Prioritize comments that explain:

- `BackendService` request-lock coverage and state ownership; the difference between canonical query state and presentation/source overlays; method write and source-change notification ordering.
- Generated-file path containment, temporary-file replacement, writable/readonly transitions, artifact invalidation, and source-map identity/range assumptions.
- Project commit ordering, revision refresh before analysis start, loader seed boundaries, and the explicit legacy-to-canonical event conversion.
- Projection replay idempotency, supported event fields/count limits, query-lock lifetime, and the relationship between in-memory state, SQLite checkpoints, and `events.log`.
- Worker queue priority/tie ordering, capacity-wait behavior, captured context lifetime, cancellation result visibility, and shutdown drain behavior.
- HTTP request/body limits, loopback/bearer authentication, discovery-manifest ownership/permissions, and debugger worker request/notification lifetime.
- Telemetry provider initialization fallback and exactly-once restoration of OTel context tokens.

Comments must explain invariants and why the surrounding components interact as they do; do not add comments that merely repeat a method name or assignment. Test comments should state the scenario and why the assertion protects a runtime contract.

## 7. Potential simplifications and explicit non-goals

- Replace repeated local parsing and serialization only after introducing a compatibility adapter and tests. Avoid changing frontend-visible DTOs, error codes/messages, RPC method names, notifications, event payload schemas, event-log frame bytes, project files, or SQLite schema in this effort.
- Keep `event_codec.cppm`, `append_only_log.cppm`, and `replay.cppm` together as the compact durable-history package. Their checksum, frame, and incomplete-tail recovery rules are domain behavior, not generic boilerplate.
- Keep `high_pcode_simplifier.cppm` as a standalone pure transformation and expand its existing graph/provenance tests rather than generalizing it into a graph framework.
- Do not replace the worker pool with a library solely to reduce line count. Its bounded queue, priority ordering, cancellation, and trace propagation are runtime contracts.
- Do not replace the custom HTTP listener with Boost.Beast until there is a demonstrated protocol or scalability need; its authentication/discovery contract still needs explicit ownership and tests.
- Do not introduce many tiny modules for one or two getters. The module splits above correspond to ownership seams and should remain cohesive.
- Do not make performance optimizations to indexes, queues, or JSON libraries without a baseline; this task is about clarity and maintainability while retaining behavior.
- Do not remove apparently unused exported module types until import compatibility has been checked outside the current repository. If no supported consumer exists, record removal and update CMake/umbrella modules deliberately.

## 8. Incremental implementation checklist

### Preparation and compatibility

- [x] Record the current worktree state and run the existing runtime, project, and RPC focused test/build commands once as a baseline. The original RPC run exposed three stale generated-type assertions; the findings and correction are recorded in [`tasks/2026-10-01_10-28-33_backend-refactor.md`](tasks/2026-10-01_10-28-33_backend-refactor.md).
- [x] Inventory supported imports of every candidate module before removing or renaming it. No pre-existing public module was removed or renamed; the new protocol metadata and listing-row modules are consumed by the existing RPC implementation.
- [ ] Capture method names, `API.md` parameter/result contracts, error behavior, notification behavior, and frontend TypeScript contract references.
- [x] Add focused tests for any currently untested behavior that a split would otherwise make ambiguous. Direct RPC dispatch coverage and JSON compatibility/error-boundary characterization now have focused cases.

### Protocol and backend service

- [x] Add `runtime/rpc/protocol/parameters.cppm` for genuinely shared JSON field validation. Common string/boolean/object/array/numeric/decimal-uint64 readers now share `-32602` diagnostics; debugger endpoints import them without depending on `Server`.
- [x] Add `runtime/rpc/protocol/methods.cppm` and move write/source-change method metadata into one table.
- [x] Establish backend service object/field ownership and named endpoint handler classes from section 4A before moving handler bodies. `FunctionRpcService`, `ListingRpcService`, and `TypeRpcService` now receive narrow snapshots and callbacks while `BackendService` retains resource ownership, cross-group source composition, and the request lock.
- [x] Add `runtime/rpc/service/source/type_rendering.cppm`; keep it dependent on core type values and a resolver callback only. It is stateless, imports core and `std` only, and has focused pointer/array/cycle/identifier tests.
- [ ] Add `GeneratedSourceRepository` and `SourceMutationCoordinator`; enforce endpoint → coordinator → repository → type renderer/query direction and compile before moving reciprocal call paths.
- [x] Give `ListingRow` its own complete module. It contains the row's fields and construction rules; source-map ownership is tracked separately below.
- [x] Move source-map DTO assembly into `SourceMappingService` under `runtime/rpc/service/source/mapping.cppm`; type, global, and function range mapping now uses canonical spans and narrow render/entry callbacks. Address and symbol resolution remain in `BackendService`.
- [x] Give shared `GeneratedFunctionArtifact` and `ArtifactChangeSet` values dedicated modules.
- [x] Move generated artifact cache ownership, stable function path naming, generated-file write/permission helpers, and generated-root cleanup into `GeneratedSourceRepository`. The module now owns cache maps, per-function invalidation, temp-file publication, permission restoration, and root deletion; write, directory, publication, cleanup, and path-identity cases have focused coverage.
- [x] Move generated source-tree publication and stale-path reconciliation into `GeneratedSourceTreeService`; type/global/function stage order, removed paths, and file inventory are covered by RPC integration and repository tests.
- [x] Update `runtime/rpc/CMakeLists.txt` and add comprehensive `README.md` files for new `protocol`, `service`, `service/source`, and `debugger` module directories.
- [x] Preserve `recode.runtime.rpc.json` and the current `JsonValue` storage/accessor types while characterizing the existing API and codec outputs.
- [x] Run the parser-only nlohmann/vcpkg spike, comparing SAX-to-existing-DOM and temporary-DOM conversion; retain the handwritten implementation if neither path is acceptably simple or efficient. The SAX path compiled and passed compatibility cases. A temporary nlohmann DOM would add a second object tree and convert last-key-wins duplicates unless it added a separate duplicate-key event pass; SAX builds the required existing DOM directly and rejects duplicates during key events.
- [x] Test nested duplicate rejection, numeric boundaries/overflow, floating serialization, UTF-8/escapes, whitespace, trailing input, mutable array/object aliases, and server parse-error mapping before selecting an adapter.
- [x] Keep the serializer until its serialized output passes explicit compatibility tests; log any approved behavior corrections separately from the adapter change. Invalid raw UTF-8, non-JSON whitespace, and out-of-range floating-to-integer conversion are now rejected with focused tests and an API note.
- [x] If vcpkg dependencies or the CMake target graph change, refresh the preserved build once with `build.bat rpc --clean` before incremental builds; do not clean for ordinary source edits. The final `build.bat all --clean --test` refreshed the complete graph, including the new project endpoint module and RPC test module.
- [x] Define narrow owners for project lifecycle, query/index snapshots, listing state, source overlays/generated files, and debugger sessions. BackendService now groups its state into lifecycle, query/index, listing-presentation, and source-presentation bundles while retaining its request lock and existing debugger registry owner.
- [x] Extract project status/workspace DTOs and create/close/initialize endpoint orchestration into `ProjectRpcService`; resource ownership remains in `BackendService` callbacks, and the existing dispatch lock stays in place.
- [x] Extract analysis catalog/options/start methods and protect option defaults and analyzer completeness. `AnalysisRpcService` owns catalog and option DTO mapping while native/legacy execution remains behind the project callback; catalog and run integration checks pass.
- [x] Extract function/prototype/CFG/instruction/decompiler/P-Code endpoint methods into `FunctionRpcService`; function prototype commits and generated source/high-P-Code artifacts cross narrow callbacks to the existing project and source owners.
- [x] Extract listing queries, row/address helpers, bookmarks, breakpoints, and settings into `ListingRpcService`; native session breakpoint mapping and launch/close synchronization remain in `BackendService` behind the listing service callback.
- [x] Move the existing temporary-file write/rename fallback, generated-file permissions, and artifact-cache invalidation into `GeneratedSourceRepository`; add write and publish failure coverage before considering a safer protocol separately.
- [x] Extract generated-source text and decompiler artifact production from `BackendService`; `GeneratedSourceTextBuilder` now renders type/global/function headers, and `GeneratedFunctionArtifactBuilder` maps completed decompilations into C, High P-Code, source-map, and symbol values. The backend retains decompiler scheduling, artifact cache ownership, canonical query snapshots, and callback composition.
- [x] Extract source address/symbol resolution into `SourceResolutionService`; source-map DTO assembly remains in `SourceMappingService`, and existing cursor/instruction mapping coverage remains in the RPC integration suite.
- [x] Extract source edit validation, type/bit-field/enum/comment/rename/refresh mutations, process-local overlays, and change-set assembly into `SourceMutationCoordinator`; canonical updates continue through `ProjectFacade` and backend callbacks preserve refresh, cache invalidation, and response ordering.
- [x] Keep type descriptor DTOs, validation, CRUD, and impact in `TypeRpcService`; route physical source membership for types, functions, and globals through the shared generated-source file model and `source/entity/location/set` operation.
- [x] Extract search, dependency, and reference queries into `SearchRpcService`; the backend passes canonical snapshots and narrow source-map, generated-artifact, marker, and live-debugger callbacks.
- [x] Compare `BackendService::handle`, method metadata, `Server` notification classification, `API.md`, and frontend contracts for exact method coverage. The 54 direct dispatch names match metadata exactly; all 88 API method names match the TypeScript `RpcMethods` keys. Parameter/result/error/notification semantics remain in the broader contract audit below.
- [x] Add each new module to [`runtime/rpc/CMakeLists.txt`](runtime/rpc/CMakeLists.txt) and update RPC README navigation for the added `protocol`, `service`, `source`, `debugger`, and `http` packages.

### Debugger, project, projection, and storage

- [x] Extract debugger DTO serialization while preserving wire shapes. Stateless mappings now live in `runtime/rpc/debugger/dto.cppm`, with process/thread wire-shape regression coverage.
- [x] Split trace/replay RPC validation, stepping, continuation, and watchpoint search into `TraceSessionService`, retaining synchronized breakpoint/error callbacks and trace DTO wire shapes.
- [ ] Split live-session lifecycle and breakpoint/watchpoint mutation handlers behind the existing debugger session facade.
- [ ] Isolate session worker forwarding/notification ownership and preserve shutdown order.
- [x] Extract primary binary loading from `ProjectSession`; preserve commit callback, seed ordering, and returned summaries. `PrimaryBinaryLoader` accepts borrowed state and narrow commit/decode callbacks; `ProjectSession` keeps the mutation lock and `build.bat project --clean --test` passes.
- [x] Extract project analysis lifecycle coordination from the session. `AnalysisCoordinator` owns run markers, native scheduling, legacy aggregation, and event commit sequencing while `ProjectSession` retains the lock and commit callback.
- [x] Move legacy analysis profile and legacy-event conversion behind an explicit compatibility adapter; keep option and promotion behavior unchanged. `LegacyAnalysisAdapter` owns the temporary analyzer context, 34-analyzer default-profile check, provider-body repair, and optional event mapping; `ProjectSession` retains locking and commits.
- [x] Split immutable software-model query operations into `SoftwareModelQuery`; projection-owned reducer state, event ordering, and shared-lock lifetime remain unchanged.
- [x] Add the SQLite statement RAII wrapper and check bind, step, and explicit-finalize error paths; statement contract coverage includes constraint and no-row failures.
- [ ] Separate SQLite schema setup, event-family writes, and store transaction/checkpoint orchestration.
- [ ] Preserve event append/apply/persist/flush/publish order and test replay/checkpoint reconstruction.
- [ ] Add all moved modules to [`runtime/CMakeLists.txt`](runtime/CMakeLists.txt) or [`runtime/project/CMakeLists.txt`](runtime/project/CMakeLists.txt), as appropriate.

### Telemetry, cleanup, tests, and documentation

- [x] Move public telemetry scalar/value types (`SpanKind`, `Severity`, and `Field`) into `observability/cpp/types.cppm`; the `telemetry.cppm` public facade re-exports them.
- [ ] Split `ContextSnapshot`, `ContextScope`, and `Span` implementations into complete modules; provider/context/logging implementation still resides in `observability/cpp/telemetry.cppm`.
- [ ] Define `detail::make_snapshot` and `detail::snapshot_context` beside `ContextSnapshot`, compile their access/factory seam, and verify the public telemetry facade imports them privately rather than re-exporting them.
- [ ] Compile and review the acyclic context/provider/span/log module imports before migrating call sites; keep OpenTelemetry SDK types private.
- [x] Relocate the shared provider, context, log, and metric facade plus value types from `runtime` to `observability/cpp`; all code consumers use `recode.observability.telemetry` and `ReCode::Observability`.
- [x] Add focused HTTP request-parser, bearer comparison, and header/body limit coverage; isolate pure parser and authentication helpers under `runtime/rpc/http/`.
- [ ] Preserve `rpc-agent.ps1`/`.bat` discovery, health, authentication, and command-line compatibility while moving HTTP implementation modules.
- [ ] Decide whether unused analysis/resource/dispatcher modules are supported public imports; remove or consolidate only after that check.
- [x] Correct the worker-pool shutdown comment and assert the existing queued-work drain behavior. The test proves shutdown first rejects new work while accepted items remain pending, then resolves all accepted futures in deterministic order.
- [ ] Split the full RPC integration fixture into project/function, listing, source, type, protocol, and debugger domains; debugger/P-Code unit coverage and project endpoint contract tests have been split into standalone modules while the large integration fixture remains.
- [x] Add comprehensive README files for every new C++ module directory and update affected existing READMEs. New `protocol`, `service`, `service/source`, `debugger`, `http`, `storage/sqlite`, `projections/software_model`, `telemetry`, `project/loading`, and `project/analysis` packages have navigation and ownership documentation.
- [x] Add and review intent comments on every new/modified class, function, method, fixture, test, and non-obvious invariant. New module declarations and test cases have purpose/contract comments; existing method documentation was retained through the extractions.
- [x] After implementation edits, format the affected runtime sources first with `format.bat runtime` (includes RPC); review formatter changes before validation. The final project-endpoint pass formatted 163 files, followed by the full clean build/test gate.
- [x] Run focused `build.bat runtime --test` after runtime module/test changes; the worker shutdown drain case and runtime suite passed.
- [x] Run focused `build.bat project --test` after project module/test changes; the project suite passed after loader, legacy-adapter, and coordinator extractions.
- [x] Run complete `build.bat rpc --test` after RPC module/test changes. The final clean full run includes the RPC executable and all new endpoint contract tests; all 56 registered CTest entries passed.
- [x] Run `tidy.bat runtime --check` against the configured build. It processed 1 non-module translation unit and skipped 162 module consumers that clang-tidy cannot parse with MSVC `.ifc` files; this is supplemental coverage, while the full build validates the `.cppm` module graph.
- [x] Run [`build.bat all --clean --test`](build.bat) after formatting and focused checks as the final full build/test gate. It passed all 56 CTest entries; total CTest time was 381.06 seconds and the clean build/test command took 521.48 seconds.
- [x] Inspect the complete phase-2 diff for API drift, module imports, documentation gaps, accidental unrelated files, secrets, and declaration comments. The final diff has no whitespace errors; the 13 applicable module-local review reports and their relative links were checked.

## 9. Expected outcome

The target outcome is explicit state ownership for endpoint groups and runtime infrastructure, stable public import/API facades, documented dependency direction, and focused test locations. The handwritten JSON parser may be replaced behind a behavior-compatible adapter while retaining the current `JsonValue` storage and, initially, its serializer; retain the parser as well if no library reader fits that boundary simply. Consider a library-owned JSON DOM only as a separately scoped public API migration. The event log, project lifecycle, RPC contract, generated-source behavior, debugger semantics, telemetry propagation, and existing test suite must remain behaviorally compatible. Work is incremental: completed items are checked above and the unchecked endpoint, persistence, telemetry, and integration-test splits remain future work.
