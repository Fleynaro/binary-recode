# Core and Runtime C++ Module Size Audit

Audit snapshot: 2026-10-15 20:37 UTC. Line counts are for the current working tree, including comments and blank lines.

## Task Statement

Audit the backend core and runtime areas to identify very large .cppm files with substantial line counts that are suitable for decomposition into smaller modules. Produce a detailed Markdown report explaining the candidates, their responsibilities, and concrete proposed module/file boundaries for each decomposition.

## Scope and Method

- Counted .cppm files recursively under core/ and runtime/, including test modules, and inspected the largest production files, their documented method boundaries, nearby tests, CMake module file sets, and package READMEs.
- Treated production modules with at least 1,000 physical lines as primary size candidates. Reviewed test modules separately at 1,500 lines and above because their useful split boundaries follow test families rather than runtime ownership.
- Counts were obtained with .NET ReadAllLines against the current worktree. The counts include documentation and whitespace; they are a navigation signal, not a measure of executable complexity.
- This is an investigation and planning task. No C++ source, CMake, test, or runtime behavior was changed.
- The worktree was already dirty when inspected: backend_service.cppm has an existing uncommitted extraction and service/snapshot_targets.cppm plus a separate task report are present. These belong to a parallel/in-progress backend-service refactor, so they were left untouched. That refactor advanced during this audit; sizes, CMake registration, and documentation references were checked again against the latest observed worktree.

## Executive Summary

There are no core production .cppm files at or above 1,000 lines. The largest core modules are the debugger value model at 627 lines and project query contracts at 596 lines; both are cohesive model/API modules and do not need a size-driven split.

Runtime has nine production .cppm files at or above 1,000 lines. The clearest low-coupling extraction opportunities are:

1. Move the function report renderer out of the function RPC service.
2. Move event-history presentation and decoding helpers out of the SQLite projection store.
3. Move imported PDB type/prototype conversion out of the legacy analysis adapter.
4. Break the generated function artifact builder into source-map, local-declaration rewrite, and High-P-Code projection collaborators.

The largest files overall are test modules: the RPC integration tests (7,166 lines), runtime tests (3,103), and RPC tests (1,706). Splitting these by feature family should make navigation and focused test selection easier, but shared fixture extraction is needed to avoid duplicating setup.

backend_service.cppm remains the largest production concern at 5,939 lines in the latest observed snapshot. It is a stateful composition root with project ownership, request locking, and many endpoint adapters, so splitting its class text across modules is not a safe or valid C++ module strategy. Extract independent collaborators with narrow contexts and keep the root responsible for resource ownership and lock sequencing. The worktree already contains a roughly 560-line snapshot-target extraction and a separate trace-recorder RPC module.

## Primary Production Candidates

| Current file | Lines | Priority | Main reason to split |
|---|---:|---|---|
| [backend_service.cppm](../runtime/rpc/backend_service.cppm) | 5,939 | Very high, phased | Composition root also contains protocol mapping, listing/debugger bridges, project lifecycle adapters, and source-generation coordination. |
| [debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm) | 2,424 | High, after state boundary | One registry owns session lifecycle, inspection, execution control, breakpoint/watchpoint policy, worker forwarding, and event telemetry. |
| [legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) | 1,891 | High | Legacy execution orchestration is combined with extensive PDB type/signature conversion and reference fingerprinting. |
| [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) | 1,685 | High | A single build path combines generated text, source-map range discovery, local declaration rewriting, and High-P-Code projection. |
| [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) | 1,678 | High | SQLite writes and projection reads are mixed with event-history decoding, search text, titles, and human-readable descriptions. |
| [project_session.cppm](../runtime/project/project_session.cppm) | 1,573 | Medium-high | Project resource lifecycle, commits, automatic-analysis mailbox, analyzer waves, and decompilation scheduling share one stateful class. |
| [functions.cppm](../runtime/rpc/service/functions.cppm) | 1,331 | Medium-high | Function RPC endpoints also contain a sizeable deterministic Ghidra-oracle Markdown report renderer. |
| [software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) | 1,213 | Medium, architectural | Query snapshots and the event reducer share one projection state and rollback/replay invariants. |
| [types.cppm](../runtime/rpc/service/types.cppm) | 1,069 | Medium | Type DTO parsing/rendering and CRUD/file-binding impact operations are combined in one service. |

### 1. RPC backend composition root

The backend already composes separate endpoint services for functions, listing, types, search, project events, and generated-source operations. Its remaining size comes from lifecycle ownership plus adapter logic that translates those resources into service contexts. Relevant boundaries are visible in the dispatch and helper sections, debugger/listing callbacks, source-generation pipeline, and final state structs in [backend_service.cppm](../runtime/rpc/backend_service.cppm#L159), [backend_service.cppm](../runtime/rpc/backend_service.cppm#L3107), [backend_service.cppm](../runtime/rpc/backend_service.cppm#L3385), [backend_service.cppm](../runtime/rpc/backend_service.cppm#L4152), and [backend_service.cppm](../runtime/rpc/backend_service.cppm#L5913).

A parallel refactor has moved snapshot PDB/ABI target discovery to [snapshot_targets.cppm](../runtime/rpc/service/snapshot_targets.cppm) and recorder request/DTO mapping to [trace_recording_rpc.cppm](../runtime/rpc/service/trace_recording_rpc.cppm). Both files are listed in [runtime/rpc/CMakeLists.txt](../runtime/rpc/CMakeLists.txt#L6) and linked from the service README in the latest observed worktree. The separate work report is [split-backend-service.md](2026-10-15_20-27-30_split-backend-service.md); it still marks implementation and validation pending. This audit did not edit or build those changes, so it records their current integration state without claiming they compile or pass tests.

Recommended decomposition, in order:

- Keep the existing snapshot-target extraction as a separate service utility. Complete its imports, CMake registration, focused schema tests, and service README navigation in the in-progress refactor.
- Extract recorder request parsing, lifecycle serialization, and provider result DTO mapping into service/trace_recording_rpc.cppm. These helpers are grouped around the recorder parsing/serialization methods and calls into TraceRecordingCoordinator; keep the coordinator and transport lifecycle ownership in BackendService.
- Extract the runtime listing bridge into service/listing_runtime_bridge.cppm. Move the debugger memory decoding, typed runtime row formatting, page re-decoding, and static listing breakpoint synchronization now grouped around [backend_service.cppm](../runtime/rpc/backend_service.cppm#L3405) and [backend_service.cppm](../runtime/rpc/backend_service.cppm#L4030). Pass a bounded context for the selected debugger session, immutable project snapshots, marker state, and callbacks. Do not transfer the request/state mutexes or session registry ownership.
- Extract source publication orchestration into service/source/source_generation_coordinator.cppm only after defining a narrow context. The current backend owns generation worker scheduling, cache lifetime, canonical query access, and lock-scoped publication while source modules already own text building, mapping, resolution, mutation, and tree algorithms. Preserve that ownership split, documented in [source/README.md](../runtime/rpc/service/source/README.md).
- Keep API method dispatch, project/session ownership, and lock sequencing in backend_service.cppm. Avoid a giant shared “utilities” module; group helpers by endpoint behavior and dependency direction.

Because methods are currently part of BackendService, this work requires collaborator classes/free functions with explicit inputs, not moving chunks of a class definition into multiple .cppm files. Preserve RPC telemetry around method execution and do not widen callback lifetimes beyond the request lock.

### 2. Debugger session registry

[debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm#L335) defines DebugSessionRegistry and a large private SessionRecord. Its method families include process/session creation and close, state/thread/register/stack/PDB inspection, memory and module operations, continue/step control, engine and logical breakpoint ownership, watchpoints, isolated worker routing, and sampled event telemetry.

Suggested modules in an incremental extraction:

- debugger/process_catalog.cppm: scoped Windows process enumeration and process-picker data conversion.
- debugger/event_telemetry.cppm: finite event-kind classification, per-session repetitive-event sampling, bounded counters, and suppression logging. Give it an explicit telemetry state value so policy does not depend on the registry's private nested record.
- debugger/breakpoint_ownership.cppm: logical owner groups and retry-safe reconciliation of persisted/listing breakpoints. Keep engine handles and session selection in the registry.
- Only after those boundaries are stable, introduce debugger/session_state.cppm and move operation groups into debugger/session_inspection.cppm and debugger/session_execution.cppm. Session state currently couples all operations, so this is a larger design change; do not copy methods into separate files while they still reach into private SessionRecord fields.

The existing [debugger README](../runtime/rpc/debugger/README.md) and RPC README should link any new modules. Keep the focused debugger DTO, worker, and trace tests registered in the same RPC test target.

### 3. Legacy analysis adapter

[legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm#L170) combines the operation coordinator with conversion of legacy PDB records into canonical core types and references.

Proposed files:

- project/analysis/legacy_pdb_type_importer.cppm: map the PDB TPI graph, arrays, composites, pointers, typedefs, and per-type file bindings. The converter begins around [legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm#L1007).
- project/analysis/legacy_prototype_importer.cppm: convert committed CodeView function prototypes and exact child type indexes into core signatures; the current helpers start around [legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm#L702).
- project/analysis/legacy_reference_adapter.cppm: promote complete-profile analyzer-owned references, map reference/access kinds, and build option/reference fingerprints; current methods begin around [legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm#L1609).
- Keep LegacyAnalysisAdapter responsible for staging verified external inputs, configuring/running the legacy analysis profile, enforcing provider partitions, and assembling the durable output.

Use mapper classes that return immutable core DTOs and accept the parsed PDB/result records by reference. This removes legacy conversion details from orchestration without creating a second source of truth for project state. Preserve skipped-type counts and deterministic IDs/bindings.

### 4. Generated function artifact builder

[function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L69) has one large artifact build operation that emits generated C, High-P-Code values/operations, source-map ranges, and symbol entries. Its tail also contains independent local-declaration and markup helpers.

Proposed files:

- source/generated_function_source_map_builder.cppm: map decompiler markup, operation addresses, debug statements, source anchors, and editable ranges to exact generated-source spans. Keep stable identity and smallest-covering-range rules in this component.
- source/local_declaration_rewriter.cppm: locate one function-local declaration, parse balanced array/pointer suffixes, replace only the type/declarator, and preserve initialization and surrounding formatting.
- source/high_pcode_projection.cppm: serialize stable SSA value/operation IDs, categories, storage kinds, readable labels, and protocol ranges.
- Keep GeneratedFunctionArtifactBuilder as a thin coordinator that applies project naming/type overlays and assembles GeneratedFunctionArtifact.

The current comments mark these seams in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L1295), [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L1344), and [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L1503). Add direct unit tests beside [rpc_tests.cppm](../runtime/rpc/tests/rpc_tests.cppm) or the owning integration module for range collisions, arrays, and stable IDs.

### 5. SQLite projection store and event-history presentation

[sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm#L19) handles durable projection transactions and indexed reads, then includes a second large group that decodes event payload schemas and builds event-history fields, search text, titles, and descriptions.

Proposed files:

- storage/event_history_presenter.cppm: decode known schemas, build readable event summaries/search terms, and produce safe fallback descriptions for unknown event kinds.
- storage/event_history_queries.cppm: own bounded history pages, filters, selected payload reads, and the exact prior-event lookups needed to describe changed type state. Inject the store query as a callback or provide a small read-only repository interface so the presenter does not gain direct SQLite ownership.
- Keep SqliteProjectionStore responsible for transactions, projection rows, checkpoint/recovery, and database connection lifetime.

The current implementation's human-readable history behavior has dedicated rules in [runtime/storage/AGENTS.md](../runtime/storage/AGENTS.md) and test coverage in [event_history_description_tests.cppm](../runtime/tests/event_history_description_tests.cppm). Preserve sequence-bounded prior-state reads and opaque-payload fallbacks when splitting it.

### 6. Project session and automatic analysis

[project_session.cppm](../runtime/project/project_session.cppm#L57) owns the complete project session. In addition to open/close and mutation commits, it queues event-triggered automatic analysis through a bounded mailbox, schedules delta waves, and dispatches decompilation work.

Recommended boundary:

- project/analysis/automatic_analysis_coordinator.cppm: own trigger mailbox deduplication, byte/event bounds, scheduling, delta-wave draining, and stale revision retry policy. Supply the coordinator with a host interface/callbacks for current revision, analyzer execution, and event commit.
- Optionally project/decompilation_scheduler.cppm: own bounded worker-pool submission and ordered result consumption if a separate caller can own task lifetime and cancellation.
- Leave ProjectSession as lifecycle and resource composition root. Preserve close-versus-analysis cancellation, single active coordinator state, and commit serialization documented by the current member invariants around [project_session.cppm](../runtime/project/project_session.cppm#L1004) and [project_session.cppm](../runtime/project/project_session.cppm#L1511).

This is a medium-priority extraction because moving only methods would not reduce coupling; the mailbox state and close protocol must move together.

### 7. Function RPC service and oracle report builder

[functions.cppm](../runtime/rpc/service/functions.cppm#L82) owns the endpoint service, but lines around 742-1204 build deterministic Markdown reports, local call relationships, escaped table values, P-Code text, and report summaries. This report renderer is a clear stateless/borrowed-input collaborator.

Proposed file: service/function_oracle_report.cppm, containing FunctionCallRelationships and FunctionOracleReportBuilder. Keep RPC parameter validation and function endpoint dispatch in functions.cppm; pass one immutable project snapshot and generated-source callback to the report builder.

Relevant coverage includes [rpc_tests.cppm](../runtime/rpc/tests/rpc_tests.cppm#L393) and the report integration cases in [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm#L1954). The package responsibilities are documented in [service/README.md](../runtime/rpc/service/README.md).

### 8. Software model projection

[software_model_projection.cppm](../runtime/projections/software_model_projection.cppm#L134) combines revisioned query snapshots with event application and rollback. A query module already exists at [query.cppm](../runtime/projections/software_model/query.cppm), so the public read-view path has already been partly separated.

Possible next file: projections/software_model/event_applier.cppm, containing event-family reduction from the current apply-one-event path. First introduce an explicit SoftwareModelProjectionState value that owns the event-indexed maps and applied-event set; then pass that state to event handlers. Keep idempotence, replay order, batch rollback, and revision advance within a single atomic boundary. This is not a safe text-only split and should follow tests that inject an invalid event mid-batch and verify full rollback.

### 9. Type RPC service

[types.cppm](../runtime/rpc/service/types.cppm#L63) combines type DTO rendering/parsing with type CRUD, file binding moves, dependency impact, and generated-source invalidation.

Possible files:

- service/type_descriptor_codec.cppm: canonical type summary/editor DTO conversion, wire-kind parsing, and descriptor validation.
- service/type_file_binding_service.cppm: safe generated-header paths, ordered member rebinding, empty binding removal, and affected-path calculation.
- Leave mutation ordering and ProjectFacade commits in TypeRpcService unless a clear command transaction interface is established.

This is a smaller and lower priority split than the report renderer or event-history presentation.

## Large Test Modules

These tests are included because their line counts exceed the production code of many modules and they have clear feature-family boundaries. Existing test targets are registered through module file sets, so new source modules can first remain in the same executable.

| Test module | Lines | Suggested split |
|---|---:|---|
| [backend_service_integration_tests.cppm](../runtime/rpc/tests/backend_service_integration_tests.cppm) | 7,166 | Split into project/analysis, function/listing, generated source/types, runtime patch, and debugger/trace integration modules. |
| [runtime_tests.cppm](../runtime/tests/runtime_tests.cppm) | 3,103 | Split worker pool, event-store recovery, project-model currentness, and scheduler/trigger contracts. |
| [rpc_tests.cppm](../runtime/rpc/tests/rpc_tests.cppm) | 1,706 | Move protocol/parameter tests, source/artifact service tests, HTTP/server tests, JSON tests, and debugger/listing wire tests into topical modules. |

### RPC integration tests

The test bodies start after roughly 1,140 lines of shared fixture and helper code. Avoid copying this setup into every new module. Extract a documented integration_test_support.cppm module exporting the backend integration fixture and bounded helper contracts, then place test groups in:

- project_analysis_integration_tests.cppm: project initialization, event history, and analyzer execution (current tests near lines 1142-1412).
- function_listing_integration_tests.cppm: PDB naming, oracle report, function/CFG/High-P-Code/listing, markers, and settings cases (near 1413-2791).
- generated_source_type_integration_tests.cppm: source maps, symbol edits, generated headers, type CRUD/impact, and source mutation cases (near 2792-4858).
- runtime_patch_integration_tests.cppm: runtime-patch source, type/layout integration, launch/attach, and injected-module cases (near 3749-6668; move cases according to actual shared fixture dependencies).
- debugger_trace_integration_tests.cppm: live debugger and recorded-trace RPC cases (near 6098-7153).

These ranges overlap because some runtime-patch assertions also exercise source and type behavior. Split by owning scenario and fixture requirements, not by blindly cutting at a line number. Register each new module in [runtime/rpc/tests/CMakeLists.txt](../runtime/rpc/tests/CMakeLists.txt) and add the family map to [tests/README.md](../runtime/rpc/tests/README.md).

### Runtime tests

The current file mixes worker/event-context checks, event-log and retained-blob crash recovery, project-model partition paging, and analysis-scheduler/trigger contracts. Proposed modules are:

- workers_runtime_tests.cppm for worker-pool ordering, capacity, shutdown, and telemetry context (early test block around lines 264-473).
- event_store_runtime_tests.cppm for append-only log framing, retained-blob integrity, crash recovery, and retry guarantees (around lines 752-2066).
- project_model_runtime_tests.cppm for revision snapshots and bounded partition/enumeration currentness (around lines 2099-2857).
- analysis_scheduler_runtime_tests.cppm for scheduler rejection, cancellation, exception containment, and trigger registry/coalescing (around lines 2870-3103).

Existing specialized files such as [analysis_input_tests.cppm](../runtime/tests/analysis_input_tests.cppm), [external_input_currentness_tests.cppm](../runtime/tests/external_input_currentness_tests.cppm), and [event_history_description_tests.cppm](../runtime/tests/event_history_description_tests.cppm) are already separated. Add new file names to [runtime/tests/CMakeLists.txt](../runtime/tests/CMakeLists.txt) and update [runtime/tests/README.md](../runtime/tests/README.md).

### RPC unit tests

The RPC test module already has obvious destinations for many groups: [json_tests.cppm](../runtime/rpc/tests/json_tests.cppm) is registered separately, so move JSON parser cases there; move generated-source artifact/repository/report cases under service/source tests; and place HTTP parser/auth, server telemetry/mutation classification, and debugger DTO cases in transport/debugger test modules. Keep method metadata and parameter contract cases close together. Update [runtime/rpc/tests/CMakeLists.txt](../runtime/rpc/tests/CMakeLists.txt) and [tests/README.md](../runtime/rpc/tests/README.md) with the final split map.

## Secondary Watch List

These runtime files are large enough to monitor but are not first-wave candidates based on size alone:

| File | Lines | Why defer or retain |
|---|---:|---|
| [append_only_log.cppm](../runtime/event_store/append_only_log.cppm) | 987 | File framing, durable commit, and torn-tail recovery share transactional invariants; split only around independent codec/recovery collaborators. |
| [mutations.cppm](../runtime/rpc/service/source/mutations.cppm) | 899 | Source edit validation and invalidation sequencing form one transaction; avoid separating steps without preserving order. |
| [analysis_scheduler.cppm](../runtime/analysis/analysis_scheduler.cppm) | 876 | Scheduler state and cancellation/currentness decisions are tightly related. |
| [analysis_coordinator.cppm](../runtime/project/analysis/analysis_coordinator.cppm) | 856 | Commit serialization and stale revision policy are one lifecycle boundary. |
| [model_fingerprint.cppm](../runtime/projections/software_model/model_fingerprint.cppm) | 846 | Canonical key and fingerprint formats are compatibility-sensitive; split only when separate public responsibilities are clear. |
| [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) | 820 | Type/global header rendering is already one cohesive service. |
| [http_server.cppm](../runtime/rpc/http_server.cppm) | 802 | Request parsing, authentication, and response framing are related transport invariants; separate only if implementations can stay independently testable. |
| [search.cppm](../runtime/rpc/service/search.cppm) | 800 | Search endpoints share a query snapshot and request context; consider only after a distinct indexing/query service emerges. |

## Recommended Refactor Sequence

1. Let the owner of the current snapshot-target and recorder RPC extraction finish and validate it; both modules are already listed in the RPC CMake file set and service README in the observed worktree.
2. Extract FunctionOracleReportBuilder from functions.cppm. This has a clear borrowed-input boundary and a direct unit test.
3. Extract EventHistoryPresenter from sqlite_projection_store.cppm while keeping all sequence-bounded prior-state reads and SQLite writes in the store.
4. Extract PDB type/prototype importers from LegacyAnalysisAdapter and keep the execution adapter as coordinator.
5. Decompose GeneratedFunctionArtifactBuilder into focused collaborators; protect the exact-range, stable-ID, and array rewrite behavior with existing RPC integration coverage.
6. Split the three large test modules by feature family, using shared fixture modules rather than duplicated setup.
7. Consider stateful extractions from BackendService, DebugSessionRegistry, ProjectSession, and SoftwareModelProjection only after their state and locking contracts have named interfaces.

## Cross-Cutting Constraints

- Keep each primary class complete in one .cppm module. Do not split a class definition across module files; extract a separate collaborator with explicit ownership and a narrow API.
- Register every new module in the relevant CMake module file set and update the existing package README. If a new subdirectory is introduced, add its own English README with parent/child/build/test navigation.
- Keep runtime behavior, request lock lifetime, event/revision ordering, cancellation, callback ownership, and RPC field shapes unchanged.
- Preserve structured telemetry context and existing operation spans when moving runtime logic. A refactor that changes runtime boundaries needs focused telemetry/context-propagation coverage.
- Keep event-history behavior aligned with runtime/storage/AGENTS.md and its dedicated tests.
- If RPC method or error behavior changes, follow [runtime/rpc/AGENTS.md](../runtime/rpc/AGENTS.md) and update [API.md](../runtime/rpc/API.md).
- No Ghidra feature is being ported in this audit; no GHIDRA_PORT.md update is implied.

## Execution Timeline

- 2026-10-15 20:29:41 UTC — Began the audit and created this report before repository investigation.
- During the audit — Enumerated core/runtime .cppm files and recorded sizes; inspected module method boundaries, test names, relevant CMake file sets, package READMEs, and the existing event-history/RPC guidance.
- During the audit — Found an in-progress backend-service extraction already present in the worktree. Kept it untouched and based the candidate count on the current tree.
- During the audit — The parallel refactor added the recorder RPC module and updated CMake/README registration. Recounted backend_service.cppm after the worktree changed; the latest observed count is 5,939 lines.
- Before completion — Wrote the decomposition recommendations and checked repository references and worktree state.

## Implementation Details

- This Markdown file is both the requested audit deliverable and the required execution report. It records the candidate inventory, target module names, responsibilities, dependency boundaries, test families, build/documentation updates, and recommended order.
- No production source or build configuration was edited. The only task-owned file is this report.
- Relevant repository files are linked throughout the findings. The runtime RPC and runtime test module lists are in [runtime/rpc/CMakeLists.txt](../runtime/rpc/CMakeLists.txt), [runtime/rpc/tests/CMakeLists.txt](../runtime/rpc/tests/CMakeLists.txt), and [runtime/tests/CMakeLists.txt](../runtime/tests/CMakeLists.txt).

## Problems and Resolutions

- The first line-count command used System.IO.Path.GetRelativePath, which the installed older PowerShell/.NET runtime does not provide. It failed during inventory and emitted repeated method invocation errors. Replaced it with a path substring relative to the current directory and counted physical lines with System.IO.File.ReadAllLines. The failed command took about one second end-to-end; it did not change files.
- The first report-edit script after the parallel changes failed with a PowerShell parser error caused by an apostrophe in a hash-table literal. A second scripting attempt failed before execution due to an unescaped JavaScript template delimiter. Both commands made no edits and took under one second each; a simpler PowerShell replacement script succeeded afterward.
- The concurrent backend-service refactor changed the file again during the audit. Recounted it from 6,353 to 5,939 lines, checked the focused diff and latest RPC CMake/README references, and recorded the in-progress status without editing the other task.

## Validation

- Passed: recursive source inventory with Get-ChildItem -Path @('core', 'runtime') -Filter '*.cppm' -Recurse -File and System.IO.File.ReadAllLines; recorded top module counts in the inventory table. A targeted recount updated backend_service.cppm from 6,353 to 5,939 lines after the separate worktree edits.
- Passed: inspected method and test boundaries with rg -n for documented declarations and TEST/TEST_F cases in the largest source/test modules.
- Passed: inspected runtime/rpc/CMakeLists.txt, runtime/rpc/tests/CMakeLists.txt, runtime/tests/CMakeLists.txt, runtime package READMEs, and runtime/storage/AGENTS.md for file-set and documentation dependencies.
- Passed: after the worktree advanced, confirmed snapshot_targets.cppm and trace_recording_rpc.cppm are listed in the RPC CMake file set and documented in the service README.
- Passed: checked git status and backend_service.cppm diff so existing concurrent edits were identified and preserved.
- Not run: builds, tests, formatter, and static analysis. This task changes no code; the purpose was source decomposition planning.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 8 minutes, from 2026-10-15 20:29:41 UTC to 2026-10-15 20:37 UTC, based on tool timestamps. No C++ build or test commands were run; their duration and run count are both zero for this audit.
- Time breakdown (estimated from the tool-call sequence): source investigation and recounting about 5.5 minutes; report writing and link/status review about 2.5 minutes; building/testing 0 minutes; waiting 0 minutes.
- Validation run counts: recursive inventory had one failed attempt and one successful full count; a targeted backend recount was run once after the parallel edits changed that file. Source-boundary and test-name scans covered the selected modules once each, then backend anchors were rescanned once after line shifts. CMake/README references were checked twice as the parallel refactor advanced; Markdown links and anchors passed twice. Three commands failed: the initial line-count attempt spent about one second failing because of API availability, and two report-edit attempts each failed in under one second (a PowerShell parser error and a JavaScript syntax error). No failed command changed files; the corrections succeeded without repeated polling.
- Used focused source inventory, declaration scans, test-name scans, and affected CMake/README inspection. No full build or full test suite was warranted for a read-only audit.
- No agent/worktree conflicts or duplicated work were created by this task. A separate in-progress task edited backend_service.cppm while the audit was underway; I left its source and documentation changes alone and refreshed the inventory.
- For a similar audit, use File.ReadAllLines from the first inventory command on older Windows PowerShell hosts and check git status before interpreting large source files. Group source review by module boundaries and inspect test registries in the same pass.

## Final Outcome

- Completed the requested core/runtime size audit with nine primary runtime production candidates and three oversized test modules.
- Core has no production module above the 1,000-line threshold; no core split is recommended on line count alone.
- Provided proposed destination filenames and responsibilities for each primary candidate, the required CMake/test/README updates, and a staged order that prioritizes low-coupling seams.
- No code refactoring was performed. Existing backend-service changes remain unmodified; CMake and README registration are present in the latest observed worktree, while the separate task report still shows validation pending.



