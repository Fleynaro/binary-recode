# Runtime C++ Module Inventory and Smart Split Plan

> Snapshot date: 2026-11-03. Scope is exclusively the existing .cppm files under runtime/. Counts reflect the current working tree, including edits already in progress.

## Task Statement

Study only the C++ module interface files (.cppm) under the repository's runtime/ directory. Count their source lines, inspect the larger modules and their responsibilities, and prepare a detailed, practical plan for splitting modules into smaller modules where the current responsibilities and dependencies support a clean boundary. The requested outcome is an evidence-based Markdown report and plan; this task does not request source changes. The user clarified that CPPM files outside runtime/ are out of scope.

## Executive Summary

- runtime/ currently contains 181 .cppm files and 138,538 logical source lines, including blank lines and comments.
- Production modules account for 115 files and 103,894 lines. Runtime tests account for 66 files and 34,644 lines.
- 26 production modules have at least 1,000 lines. Six production modules exceed 4,000 lines; the largest is the source RPC adapter at 10,010 lines, followed closely by the SQLite projection store at 9,968 lines.
- The largest source modules have real responsibility seams. The report recommends splitting a small number of them around existing interfaces and invariants, while keeping cohesive storage engines and formats intact even when they exceed 1,000 lines.
- Source materialization is already being extracted in the current working tree. That work is the right first boundary: source rendering and typed source-map algorithms now have a service target, while runtime keeps project/query capture, task and filesystem orchestration, and RPC adaptation. The next step should reduce the remaining source RPC adapter around those responsibilities rather than recreate rendering logic.
- No source code, CMake, tests, or existing documents were changed for this investigation. This report is the only task-created artifact.

## Measurement Method and Scope

The inventory enumerated files with PowerShell Get-ChildItem -LiteralPath runtime -Recurse -File -Filter *.cppm. Each count is the number of logical lines returned by System.IO.File.ReadAllLines; blank lines and comments count. The method counts a final non-newline-terminated line as a line. Counts describe files present in the current working tree, not the last commit. This matters because several source-materialization extraction changes are already in progress.

A module was classified as a test module when its path contains a runtime tests directory, including nested project/tests and rpc/tests. The other .cppm files are classified as production modules. This classification is for reporting only; it does not change CMake target membership.

## Current Shape of runtime/

| Area | .cppm files | Lines |
|---|---:|---:|
| rpc production | 48 | 45,677 |
| storage | 16 | 24,526 |
| project production | 10 | 12,271 |
| projections | 7 | 8,182 |
| decompilation_index | 2 | 4,045 |
| event_store | 4 | 3,043 |
| task_queue | 2 | 2,824 |
| analysis | 8 | 1,695 |
| api | 2 | 524 |
| workers | 5 | 630 |
| event_bus | 1 | 193 |
| dispatcher | 4 | 109 |
| resources | 5 | 162 |
| runtime.cppm | 1 | 13 |
| rpc/tests | 43 | 18,054 |
| project/tests | 4 | 2,616 |
| tests | 19 | 13,974 |
| **Total** | **181** | **138,538** |

The three largest production areas—RPC, storage, and project—contain 82,474 lines, about 79% of production .cppm source. Within RPC, service/backend_source_rpc.cppm is the biggest file. Within storage, sqlite_projection_store.cppm is by far the biggest.

All 181 modules are listed with exact counts in Appendix A. The large production-module review is in Appendix B; large test-module findings are in Appendix C.

## Existing Architecture and Useful Boundaries

The package map in [runtime/README.md](../runtime/README.md) already separates workers, event history, storage, projections, event bus, task queue, decompilation index, project composition, and command dispatch. That structure is a useful basis for module-level splits.

Production .cppm files are registered through four relevant build compositions: [runtime/CMakeLists.txt](../runtime/CMakeLists.txt), [runtime/project/CMakeLists.txt](../runtime/project/CMakeLists.txt), [runtime/rpc/CMakeLists.txt](../runtime/rpc/CMakeLists.txt), and [runtime/workers/CMakeLists.txt](../runtime/workers/CMakeLists.txt). The RPC test module file set is in [runtime/rpc/tests/CMakeLists.txt](../runtime/rpc/tests/CMakeLists.txt), while runtime test modules are listed in [runtime/tests/CMakeLists.txt](../runtime/tests/CMakeLists.txt). A module split therefore needs to register every new .cppm in the owning file set and keep module imports valid. A new static library is only warranted when the dependency boundary changes; a new module file inside an existing target is the smaller first step.

Many RPC endpoints already live in feature-specific services. [runtime/rpc/service/README.md](../runtime/rpc/service/README.md) documents function, listing, type, project, search, analysis, and task-queue services. The central [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) still has substantial endpoint presentation and migration code. The source support README likewise distinguishes source-materialization algorithms from runtime orchestration.

The worktree shows an active extraction from runtime RPC code to [services/source_materialization/README.md](../services/source_materialization/README.md) and its module tree. Current edits add the service imports to backend_source_rpc.cppm and move renderer, source-map, text-transform, and type-rendering responsibilities into the service. The runtime source README describes the remaining source tree, artifact, lifecycle, filesystem, mutation, and RPC responsibilities. This is existing work, not a change made by this report.

## Criteria for a Smart Split

A large line count is a signal to inspect a module, not a sufficient reason to split it. A proposed split should have:

1. A coherent responsibility that can be named independently, such as durable migration normalization, event reduction, source-tree orchestration, or listing rank maintenance.
2. A narrow, explicit boundary with inputs and outputs that can be tested independently.
3. A stable ownership relationship for locks, transactions, caches, and revision-pinned reads.
4. A dependency direction that does not introduce cycles or force unrelated callers to import a broad implementation module.
5. A clear owning CMake target and updated README navigation.
6. A focused validation plan for compilation, relevant tests, and resource bounds where the split touches project opening, SQLite, or user-facing RPC.

Do not split by table, DTO, or arbitrary line range if a transaction or invariant spans those pieces. Named C++ modules add interface and BMI edges; creating several tiny modules can increase build coupling without reducing conceptual complexity. Splitting a module alone does not prove lower runtime latency, lower memory, or faster builds.

## Recommended Sequence

### Stage 0 — Finish and stabilize the in-progress materialization boundary

Treat the existing Source Materialization Service extraction as the first architectural slice. Complete its current integration and document which pure rendering, composition, and typed map behavior the service owns versus which project and RPC behavior remains in runtime. Keep runtime as the bounded input collector, durable-artifact/task coordinator, file publisher, and established RPC adapter.

After the current slice settles, check whether the remaining GeneratedFunctionArtifactBuilder still combines durable JSON restoration with High-Pcode RPC DTO creation and runtime-specific source identity. If those responsibilities remain coupled, extract the artifact restore/DTO adapter from the source service caller. Do not add another renderer or move a project-wide catalog into the service.

### Stage 1 — Split the largest runtime modules around existing seams

1. Split backend_source_rpc.cppm into a thin source RPC facade plus one or two runtime collaborators:
   - A source-project/tree coordinator for pinned metadata preparation, shared header inventory, generated tree status, and bounded header publication. It should call the existing SourceMaterializationService and GeneratedSourceTreeService instead of implementing renderers.
   - A source-layout RPC coordinator for file layout and entity-location operations, if those handlers can be moved with a narrow project facade and repository context.
   - Keep JSON contract validation and source-map response adaptation at the RPC edge. Reuse the service-owned mapping and the existing mapping/resolution modules; do not create duplicate mapping algorithms.

   The clearest current seams are the source metadata/fingerprint cache, the workspace/source-tree operations, type/global header input and publication, file-layout handlers, and source-map/read-resolution handlers. Start with the source-project/tree coordinator because it gathers the many header and tree responsibilities in one place. Leave source mutations in their existing SourceMutationCoordinator unless they develop an independent lifecycle.

2. Split sqlite_projection_store.cppm internally while preserving SqliteProjectionStore as the IProjectionStore facade:
   - Move listing-rank hierarchy and its bounded backfill/dirty-row maintenance into a ListingRankIndex collaborator.
   - Move projection DDL, schema checks, and disposable projection repair into a schema/lifecycle collaborator.
   - Keep event-to-row projection writes and the public store adapter together initially; consider separating event-history indexing/presentation only after its connection and transaction boundary is clear.

   The listing-rank code is a natural internal responsibility because it already has explicit scope, block, superblock, megablock, and gigablock operations. These helpers must use the caller's current write transaction when invoked during projection updates; no helper may commit a partial event batch. Keep all relevant work incremental and indexed.

3. Split project_session.cppm into composition plus migration/task collaborators:
   - Move normalized migration-entity validation, promotion, preparation, and the bounded MigrationNormalizationPool to a dedicated migration-normalization module. The helpers form a continuous responsibility before the ProjectSession definition.
   - Move durable decompilation task payload types and task-lane orchestration into a project task coordinator. Keep dependency fan-out bounded and durable; ProjectSession should own its lifetime and connect callbacks to the serialized project commit lane.
   - Keep event append, projection application, project lock ownership, and command serialization in ProjectSession. Do not split commit choreography away from the session's consistency boundary.

4. Split software_model_projection.cppm only after defining a shared state boundary:
   - Separate event reduction/rebuild from immutable query snapshot construction.
   - Extract the bounded ListingViewRowsCache as a supporting module only if the new query object owns it.
   - Preserve one revision fence and atomic publication of in-memory state and SQLite-backed query views. A reducer module must not publish a revision independently from the projection facade.

   This is a meaningful but higher-risk design change: the current SoftwareModelProjection implements both IProjection and IProjectQuery and holds the revision, lock, entity maps, and query providers together.

5. Reduce backend_service.cppm by continuing endpoint-family ownership rather than merely wrapping every method in a new class:
   - Move MigrationEntityPipe, MigrationExtractionThread, MigrationTemporaryFile, and migrate_project orchestration into a project-migration RPC collaborator with a narrow context for the selected project and progress callback.
   - Route remaining listing/function/query DTO work through the existing ListingRpcService and FunctionRpcService where the RPC contract already has that ownership. Avoid growing either service into a second all-purpose backend module.
   - Keep process lifetime, service construction, serialized request lock, open/close orchestration, and central dispatch in BackendService.

### Stage 2 — Split selected medium-sized modules only where APIs support it

- [runtime/storage/sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm), 4,078 lines: Keep the current bounded, revision-pinned query contract. If extracted, separate address/entity lookup and typed hydration from project-model enumeration/text search behind one shared reader snapshot. Use query-plan checks to confirm the new boundaries still select bounded indexed reads.
- [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm), 2,827 lines: Separate the PDB/CodeView type-graph converter and signature conversion from legacy analyzer execution and event-draft publication. Keep partial-vs-complete profile identity and canonical input staging behavior documented in [runtime/project/analysis/README.md](../runtime/project/analysis/README.md).
- [runtime/rpc/service/source/function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm), 2,256 lines: Revisit after Stage 0. Source C++ rendering is now service-owned; split remaining durable artifact restoration and High-Pcode presentation DTO construction only if their types and tests can be moved without making the service depend on RPC JSON.
- [runtime/rpc/service/search.cppm](../runtime/rpc/service/search.cppm), 1,308 lines: This module combines global search/paging, marker/watchpoint deletion, symbol references, and function dependencies. Separate global search from source-reference/dependency reads if their contexts and query contracts remain distinct; keep each response bounded and snapshot-pinned.
- [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm), 2,888 lines: Consider separating listing read/page projection from bookmark, settings, and breakpoint mutations only if those operations can share the same narrow snapshot/marker context without a broad context object.

### Stage 3 — Keep cohesive modules intact unless new evidence shows a seam

The following modules are large enough to review but already have one strong owner or invariant. Do not split them just to reduce the biggest line counts:

- [runtime/event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm), 2,765 lines: append, sequence/idempotency indexing, checksummed frame validation, and torn-tail recovery belong to one single-writer event-history lifecycle. A recovery scanner extraction may be considered later if it can share the exact frame and index invariants.
- [runtime/decompilation_index/dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm), 2,699 lines: artifact publication, reverse edges, generation fencing, and coverage/backfill state share durable transaction rules. Keep these together until a transaction-level interface can be demonstrated.
- [runtime/task_queue/sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm), 2,425 lines: enqueue/coalescing, gated mutation work, leases, retries, task parent/child state, and status/history share atomic row-transition invariants. Avoid splitting one transactional repository into many table-shaped modules.
- [runtime/storage/sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm), 2,362 lines: revision-pinned bounded listing queries, chunk decoding, and cache budget are one coherent read service.
- [runtime/storage/sqlite_connection.cppm](../runtime/storage/sqlite_connection.cppm), 1,456 lines: connection lifecycle, pragma control, reusable statements, and bounded query telemetry form the SQLite foundation. Statement implementation already has its own module.
- [runtime/storage/reference_projection.cppm](../runtime/storage/reference_projection.cppm), 1,428 lines: analyzer references and listing-derived flow references share one projected reference schema and atomic replacement path.
- [runtime/storage/objects/object_store.cppm](../runtime/storage/objects/object_store.cppm), 1,373 lines: pack writer, reader, checksum, compression, and range verification define one object format and should evolve together.
- [runtime/decompilation_index/decompilation_snapshot.cppm](../runtime/decompilation_index/decompilation_snapshot.cppm), 1,346 lines: it contains a plausible extractor/builder seam, but defer it until the artifact and dependency interfaces settle; avoiding a second snapshot representation is more important than reducing its size.
- [runtime/rpc/service/types.cppm](../runtime/rpc/service/types.cppm), 1,720 lines, and [runtime/rpc/service/source/mutations.cppm](../runtime/rpc/service/source/mutations.cppm), 1,148 lines: type CRUD and source mutations have common validation, revision, and invalidation semantics. Keep those service boundaries while they remain coherent.
- [runtime/rpc/service/trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm), 1,659 lines, and [runtime/rpc/service/pcode_snapshot_rpc.cppm](../runtime/rpc/service/pcode_snapshot_rpc.cppm), 1,318 lines: each file owns one end-to-end snapshot workflow at the RPC boundary. Size alone does not justify a split.
- [runtime/rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm), 2,131 lines: endpoints cover a related function lifecycle (metadata, prototypes, CFG/instructions, decompiler output and edits). Revisit only if function report generation becomes independently owned.
- [runtime/rpc/service/source/generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm), 1,296 lines: cache budgeting, stable artifact reads, file publication, and generated-root reconciliation are documented as one repository lifecycle in [runtime/rpc/service/source/README.md](../runtime/rpc/service/source/README.md).
- [runtime/storage/listing/instruction_chunk.cppm](../runtime/storage/listing/instruction_chunk.cppm), 1,110 lines: deterministic format model, reader, and validation should remain together.

## Appendix B — Large Production Module Review

The table gives every production .cppm at or above 1,000 lines and an explicit split decision. Appendix A provides the full inventory, including smaller modules.

| Module | Lines | Finding and recommendation |
|---|---:|---|
| [rpc/service/backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) | 10,010 | Split in stages. Source tree/metadata and header publication, layout RPC, and RPC mapping adaptation are distinct from pure rendering. Respect the materialization service already in progress. |
| [storage/sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) | 9,968 | Split internally around schema/lifecycle and listing-rank maintenance; keep event projection writes atomic behind the existing store facade. |
| [project/project_session.cppm](../runtime/project/project_session.cppm) | 6,783 | Split migration normalization and durable decompilation task coordination out of the session composition root. |
| [projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) | 6,150 | Separate event reduction from revision-pinned query snapshots after an explicit shared-state interface is designed. |
| [rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) | 5,666 | Move GZF migration RPC and remaining endpoint presentation to their existing feature service owners; preserve backend composition and request locking. |
| [storage/sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm) | 4,078 | Potential split between address/entity hydration and indexed model enumeration/text search, sharing a pinned reader. |
| [rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm) | 2,888 | Conditional split between bounded range/edge reads and settings/bookmark/breakpoint mutations. |
| [project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) | 2,827 | Extract PDB/CodeView type-graph conversion from legacy analyzer execution and output publication. |
| [event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm) | 2,765 | Keep cohesive for now; writer/recovery consistency is more important than reducing its size. |
| [decompilation_index/dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm) | 2,699 | Keep cohesive; artifact, dependency edge, coverage, and fencing updates share transactions. |
| [rpc/debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm) | 2,487 | Defer. The file owns live/replay session identity and operations; consider moving only host process discovery if that helper becomes independently used. |
| [task_queue/sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm) | 2,425 | Keep cohesive; queue transitions share leases, generation fences, and atomic transactions. |
| [storage/sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm) | 2,362 | Keep cohesive; bounded chunk queries and revision/cache handling have one read-service owner. |
| [rpc/service/source/function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) | 2,256 | Revisit after service extraction; separate durable decode and High-Pcode RPC projection from materialization if types allow. |
| [rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm) | 2,131 | Keep for now; one function RPC feature. Revisit report generation only if it can move behind a clear service contract. |
| [rpc/service/types.cppm](../runtime/rpc/service/types.cppm) | 1,720 | Keep; type summaries, CRUD, files, impact, and invalidation are one type API. |
| [rpc/service/trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) | 1,659 | Keep; one trace-driven snapshot request workflow. |
| [storage/sqlite_connection.cppm](../runtime/storage/sqlite_connection.cppm) | 1,456 | Keep; connection, pragma, statement-cache, and telemetry lifecycle are a shared low-level service. |
| [storage/reference_projection.cppm](../runtime/storage/reference_projection.cppm) | 1,428 | Keep; the shared reference projection is a useful atomic ownership boundary. |
| [storage/objects/object_store.cppm](../runtime/storage/objects/object_store.cppm) | 1,373 | Keep; validation, compression, publishing, and reads implement one immutable format. |
| [decompilation_index/decompilation_snapshot.cppm](../runtime/decompilation_index/decompilation_snapshot.cppm) | 1,346 | Defer possible extractor/builder split until snapshot and index DTOs stabilize. |
| [rpc/service/pcode_snapshot_rpc.cppm](../runtime/rpc/service/pcode_snapshot_rpc.cppm) | 1,318 | Keep; one snapshot-to-VM workflow with one RPC boundary. |
| [rpc/service/search.cppm](../runtime/rpc/service/search.cppm) | 1,308 | Split candidate: global search/paging versus source references, function dependencies, and marker/watchpoint deletes. |
| [rpc/service/source/generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) | 1,296 | Keep; cache, bounded artifact lookup, filesystem publication, and cleanup form one documented repository. |
| [rpc/service/source/mutations.cppm](../runtime/rpc/service/source/mutations.cppm) | 1,148 | Keep; semantic source mutations share revision and invalidation coordination. |
| [storage/listing/instruction_chunk.cppm](../runtime/storage/listing/instruction_chunk.cppm) | 1,110 | Keep; the reader and deterministic address-scoped chunk format should evolve together. |

## Detailed Ownership Notes for the Priority Splits

### Source RPC

The current source adapter imports the source-tree and source mapping helpers plus the new materialization service. It still owns project metadata/cache preparation, source tree and status operations, generated type/global file preparation, source file location/layout changes, function source-map RPC response assembly, type RPC context construction, and source mutation bridging.

A practical target is one runtime source-project coordinator that captures bounded, revision-pinned data and composes file outputs with the materialization service; a smaller RPC layer validates request/response shapes and delegates layout/mapping/mutation operations. Source/tree.cppm already has generated-file staging/reconciliation, so the project coordinator should call that module instead of creating a second filesystem publisher. Keep cache budgets and all catalog reads explicit and bounded.

### SQLite projection store

The store is not just a long event switch: it also manages projection open/rebuild, text search indexes and backfill, event-history records, entity rows, instruction-chunk publications, reference/listing readers, and a persistent multi-level listing rank index. The rank-related helpers have a clear lifecycle and concrete methods such as listing_rank_backfill_state, enqueue_listing_rank_backfill_scopes, rebuild_dirty_listing_rank_blocks, and rebuild_dirty_listing_rank_superblocks.

Keep the outward IProjectionStore and project query snapshots stable during the first refactor. Extract collaborators that accept the store's live connection and transaction context. A helper must not create its own transaction for part of an event batch. Keep the rank index updates transactionally aligned with the changed listing rows, and keep backfill resumable and bounded.

### Project session

Before ProjectSession's class definition, the module contains migration parsing and promotion helpers, PreparedMigrationEntity, MigrationNormalizationWorkerPool, and bounded parallel preparation. Inside the class it also owns durable task payload serialization, task queue/index lifecycle, migration stream import, analysis/decompilation startup, dependency/index backfills, event commit, projection/query lifetime, and command handling.

The first low-risk split is migration normalization: it has a focused input/output and the project session already invokes it. The next is durable task orchestration. Keep project revision, event-store/projection commit sequence, and lock handoff owned by ProjectSession so the existing invariant remains visible.

### Software-model projection

SoftwareModelProjection implements both projection reduction and query interfaces. The same module owns apply_batch/rebuild/rebuild_stream, current revision and pinned_snapshot, entity lookup/enumeration/query behavior, reference/entity/listing query handles, and listing page cache behavior.

The split is only safe after factoring shared entity state and a snapshot object. Preserve the rule that readers see either the prior complete revision or the new complete revision. Query snapshot handles must pin the same SQLite revision for entity, listing, and reference reads. A reducer module must not publish a revision independently from the projection facade.

### Backend RPC service

BackendService is intended as a composition root, but the current implementation still includes migration support classes, a large migrate_project path, several JSON DTO builders, listing data display, and endpoint methods in addition to handle dispatch. It already constructs FunctionRpcService, ListingRpcService, SearchRpcService, ProjectRpcService, TypeRpcService, and others.

Extract the migration path first because the GZF import reader, temporary-file path, progress pipe, and session import lifecycle are identifiable as one concern. For the rest, compare each direct BackendService route to the documented owning feature service before moving it; do not duplicate API validation or move request locks away from operations that require serialization. Keep [runtime/rpc/AGENTS.md](../runtime/rpc/AGENTS.md) API.md and frontend contract synchronization rules in view for implementation work.

### Legacy analyzer adapter

The adapter already has a separate input staging owner and explicit legacy profile behavior. A type graph converter is a good boundary because it transforms one PDB/CodeView model into canonical descriptors independently of when the legacy analyzer runs. Its result should remain event drafts or canonical types; it must not commit to the event store or bypass AnalysisCoordinator's project commit lane.

## Appendix C — Large Test-Module Findings

Large test files should be divided by test ownership, not by production line-count rules. Keep one registered runtime or RPC test executable where useful; adding a test module does not require creating a new test binary.

| Test module | Lines | Recommendation |
|---|---:|---|
| [runtime/tests/event_projection_runtime_tests.cppm](../runtime/tests/event_projection_runtime_tests.cppm) | 4,830 | Split into projection/replay/atomicity, listing chunks/ranks/references, and indexed entity-query groups. The current file has several coherent clusters of named tests. |
| [runtime/rpc/tests/integration/backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) | 2,326 | Move the canonical migration and GZF archive integration cases into a focused migration test module; leave project lifecycle, readiness, history, task queue, and dependency-index cases together as appropriate. |
| [runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) | 1,867 | Keep as one source-edit feature module initially. If build/debug locality is poor, divide by function edits, global/type changes, and grouped-file layout. |
| [runtime/tests/event_store_runtime_tests.cppm](../runtime/tests/event_store_runtime_tests.cppm) | 1,843 | Separate low-level SQLite connection tests from event-log append/recovery/idempotency tests, which already belong to distinct production modules. |
| [runtime/tests/task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm) | 1,528 | Divide durable queue-store tests from dispatcher/process-claim tests. The named RuntimeTaskQueueDispatcher suite is a clear separate fixture boundary. |
| [runtime/project/tests/project_tests.cppm](../runtime/project/tests/project_tests.cppm) | 1,370 | Separate legacy/PDB type promotion tests from project loading and decompilation-task lifecycle tests. |
| [runtime/rpc/tests/integration/backend_service_integration_tests.cppm](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm) | 1,100 | Keep. It is the shared exported BackendService integration fixture, not a collection of endpoint test cases; many focused test modules import it. |
| [runtime/rpc/tests/unit/function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm) | 1,007 | Split by the existing RuntimeRpcListing, RuntimeRpcFunction, and RuntimeRpcHighPcode test suites if test source navigation or compile diagnostics justify it. |

## Validation Plan for Future Implementation Slices

This task changes no code and does not run builds or tests. For each later split:

1. Register new .cppm modules in the existing owning target file set and update the closest package README. If a new module directory is created, add an English README.md there with links to the parent, children, sources, configuration, dependencies, build scripts, and tests.
2. Preserve each existing RPC contract and update API.md plus the frontend contract when a handler changes ownership or behavior.
3. Build the narrow owning target first: runtime for storage/projection modules, project for ProjectSession and legacy analysis modules, or rpc for RPC modules. Run the focused test executable or filter for changed behavior. Do not claim compileability or symbol navigation unless it is validated.
4. For projection, query, project-open, or large-view splits, inspect relevant SQLite query plans and verify limits, revisions, and target indexes remain intact. For project-open changes, measure cold-open through the first bounded view. For RPC changes, validate latency and response-size bounds against small and large projects or explain why the split is behavior-neutral and what evidence remains outstanding.
5. Review the diff for unchanged event atomicity, cache budgets, lifecycle ownership, and unchanged unrelated files before finishing.

## Problems and Resolutions

- The initial broad file discovery included CPPM files outside runtime/. The user clarified the intended scope; all counts and recommendations were restricted to runtime/**/*.cppm.
- A PowerShell/.NET version in this environment lacks System.IO.Path.GetRelativePath. The first inventory attempt counted lines but emitted blank paths and repeated errors. Replaced it with a root-prefix substring calculation and reran the complete inventory successfully.
- An import-extraction command treated rg output strings as Select-String match objects, producing null-value errors. Reran the import scan using the raw rg output.
- The first function-signature scan matched ordinary calls inside function bodies and produced noisy output. Replaced it with anchored declarations and explicit nodiscard signatures for the relevant modules.
- The first report write was launched from the parent directory; it was recreated in the repository's tasks/ directory and the exact accidental duplicate was removed. No source or user data was affected.
- Report assembly first used btoa, which is unavailable in the exec JavaScript runtime; a retry then exceeded the Windows command-length limit before starting PowerShell. Replaced the write with the patch tool; no report content was lost.
- The first final inventory verifier expected a plain table label instead of a Markdown link target and found zero rows. Corrected the pattern to match the actual linked rows; all 181 paths and counts then matched.
- Existing source-materialization changes make line counts and responsibilities a moving snapshot. The report records current working-tree counts and flags the extraction as existing in-progress work.

## Execution Timeline

- 2026-11-03 01:15:49 UTC — Started the analysis and created the execution report before investigating.
- 2026-11-03 01:16 UTC — Narrowed scope to runtime after the user's clarification; discovered existing runtime edits and preserved them.
- 2026-11-03 01:18 UTC — Re-ran the full recursive line-count inventory; confirmed 181 modules and 138,538 lines.
- 2026-11-03 01:19 UTC — Inspected runtime and package READMEs, CMake module file sets, storage/RPC instructions, large-module imports and public responsibilities, and source-materialization extraction state.
- 2026-11-03 01:20 UTC — Reviewed test-module suites and identified candidate test grouping boundaries.
- 2026-11-03 01:22 UTC — Completed the split matrix and validation guidance; no source/build/test changes made.
- 2026-11-03 01:26 UTC — Cross-checked the generated Appendix A against the filesystem: all 181 paths and line counts matched.
- 2026-11-03 01:27 UTC — Checked all 249 Markdown links in the report; none are broken.

## Implementation Details

Created this investigation report and split plan in [this report](2026-11-03_01-15-49_runtime-cppm-split-plan.md). The analysis covers the complete recursive runtime .cppm inventory, line counts by directory and file, all production modules at or above 1,000 lines, the largest test modules, current service ownership, and build-target registration points.

The strongest boundaries found are source project/tree orchestration, SQLite listing-rank maintenance and schema lifecycle, project migration normalization, durable task coordination, reducer versus query snapshot ownership, GZF migration RPC, and a PDB type-graph converter. Append-only history, task transitions, dependency-index mutations, object formats, and listing chunk codecs have shared consistency rules and should remain cohesive.

## Validation

- Exact inventory pipeline (PowerShell): $root=(Get-Location).Path.TrimEnd([char]92); Get-ChildItem -LiteralPath runtime -Recurse -File -Filter *.cppm | ForEach-Object { $relative=$_.FullName.Substring($root.Length+1).Replace([char]92,[char]47); [pscustomobject]@{Path=$relative;Lines=[System.IO.File]::ReadAllLines($_.FullName).Length} } | Sort-Object Path. Result: 181 files, 138,538 lines.
- Recomputed production and test totals: 115 production files / 103,894 lines; 66 test files / 34,644 lines.
- Grouped files by runtime subdirectory and verified the directory totals sum to 181 files and 138,538 lines.
- Parsed Appendix A and compared every listed path and line count with runtime/**/*.cppm. Result: 181 listed, 0 missing, 0 extra, 0 count mismatches.
- Checked relative Markdown links from tasks/ using Test-Path. Result: 249 links, 0 broken.
- Inspected module imports with rg over large production modules and reviewed CMake file sets in runtime, project, RPC, worker, and test targets.
- Inspected test declarations in the eight test modules at or above 1,000 lines to distinguish actual test collections from the 1,100-line shared integration fixture.
- Inspected git status and runtime diff summary to avoid mistaking in-progress source-materialization changes for changes made by this task.
- Builds and tests: not run; this is a read-only investigation and report task. No tests were added.

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 11 minutes 32 seconds from 01:15:49 UTC to 01:27:21 UTC. Investigation and source review took about 6 minutes 2 seconds; report writing and final consistency checks took about 5 minutes 30 seconds; no build, test, or external waiting time.
- Validation command counts: full runtime inventory and LOC count was run successfully twice after correction; production/test and directory aggregation ran once; import scans ran once successfully after a scripting correction; large-module signature scans were run in focused batches; large test declarations were scanned once. No build or test command was run.
- Failed/exploratory command overhead: unavailable Path.GetRelativePath caused one inventory attempt with repeated per-file errors (estimated under 5 seconds); the rg output type mismatch caused one import scan to fail (estimated under 2 seconds); a broad declaration scanner emitted noisy call-site matches (estimated about 5 seconds); btoa failed before the report write (under 1 second); a long shell payload exceeded the process command limit (under 1 second); and the first appendix verifier used the wrong Markdown-link pattern (about 0.4 seconds). Each was corrected and the final checks passed. Durations are estimates except where the command runner returned an elapsed time.
- The initial parent-directory report write was corrected immediately; its duplicate was removed before the analysis proceeded.
- The final path/count/link verification took 0.9 seconds according to the command runner.
- Parallel agents/worktrees: none. No file conflicts, rebases, or duplicated source changes.
- A similar review would be faster by using a small reusable inventory script with path and line-count compatibility from the start, and by beginning with the narrowed runtime path rather than repository-wide discovery.

## Final Outcome

The detailed inventory and evidence-based split plan are complete in this file. It covers every runtime .cppm by line count and prioritizes cohesive boundaries for the largest modules. The plan treats the source-materialization extraction already in progress as the first step, recommends targeted follow-on splits, and explicitly names several large modules that should stay intact because their transaction or format invariants are cohesive.

No implementation or test files were changed. Remaining work is to select and implement the recommended split phases, then validate each affected CMake target and focused tests. Performance-impacting changes to opening, SQL queries, large views, or RPC paths will still require the repository's corresponding latency, index, memory, and bounded-work evidence.

## Appendix A — Complete runtime .cppm Line-Count Inventory

Counts are current logical line counts using the method above. Files are sorted by path.

| Module | Lines |
|---|---:|
| [runtime/analysis/analysis.cppm](../runtime/analysis/analysis.cppm) | 7 |
| [runtime/analysis/analysis_run.cppm](../runtime/analysis/analysis_run.cppm) | 26 |
| [runtime/analysis/analysis_scheduler.cppm](../runtime/analysis/analysis_scheduler.cppm) | 833 |
| [runtime/analysis/analysis_snapshot.cppm](../runtime/analysis/analysis_snapshot.cppm) | 12 |
| [runtime/analysis/analyzer_registry.cppm](../runtime/analysis/analyzer_registry.cppm) | 129 |
| [runtime/analysis/read_set_currentness.cppm](../runtime/analysis/read_set_currentness.cppm) | 607 |
| [runtime/analysis/trigger_coalescer.cppm](../runtime/analysis/trigger_coalescer.cppm) | 42 |
| [runtime/analysis/trigger_index.cppm](../runtime/analysis/trigger_index.cppm) | 39 |
| [runtime/api/api.cppm](../runtime/api/api.cppm) | 5 |
| [runtime/api/project_facade.cppm](../runtime/api/project_facade.cppm) | 519 |
| [runtime/decompilation_index/decompilation_snapshot.cppm](../runtime/decompilation_index/decompilation_snapshot.cppm) | 1346 |
| [runtime/decompilation_index/dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm) | 2699 |
| [runtime/dispatcher/command_contract.cppm](../runtime/dispatcher/command_contract.cppm) | 5 |
| [runtime/dispatcher/command_dispatcher.cppm](../runtime/dispatcher/command_dispatcher.cppm) | 74 |
| [runtime/dispatcher/dispatcher.cppm](../runtime/dispatcher/dispatcher.cppm) | 5 |
| [runtime/dispatcher/handlers.cppm](../runtime/dispatcher/handlers.cppm) | 25 |
| [runtime/event_bus/event_bus.cppm](../runtime/event_bus/event_bus.cppm) | 193 |
| [runtime/event_store/append_only_log.cppm](../runtime/event_store/append_only_log.cppm) | 2765 |
| [runtime/event_store/event_codec.cppm](../runtime/event_store/event_codec.cppm) | 245 |
| [runtime/event_store/event_store.cppm](../runtime/event_store/event_store.cppm) | 7 |
| [runtime/event_store/replay.cppm](../runtime/event_store/replay.cppm) | 26 |
| [runtime/project/analysis/analysis_coordinator.cppm](../runtime/project/analysis/analysis_coordinator.cppm) | 980 |
| [runtime/project/analysis/legacy_analysis_adapter.cppm](../runtime/project/analysis/legacy_analysis_adapter.cppm) | 2827 |
| [runtime/project/input_manifest.cppm](../runtime/project/input_manifest.cppm) | 629 |
| [runtime/project/loading/primary_binary_loader.cppm](../runtime/project/loading/primary_binary_loader.cppm) | 676 |
| [runtime/project/project.cppm](../runtime/project/project.cppm) | 9 |
| [runtime/project/project_config.cppm](../runtime/project/project_config.cppm) | 69 |
| [runtime/project/project_manager.cppm](../runtime/project/project_manager.cppm) | 122 |
| [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) | 6783 |
| [runtime/project/project_state.cppm](../runtime/project/project_state.cppm) | 93 |
| [runtime/project/runtime_core.cppm](../runtime/project/runtime_core.cppm) | 83 |
| [runtime/project/tests/analysis_coordinator_retry_tests.cppm](../runtime/project/tests/analysis_coordinator_retry_tests.cppm) | 191 |
| [runtime/project/tests/input_manifest_tests.cppm](../runtime/project/tests/input_manifest_tests.cppm) | 286 |
| [runtime/project/tests/project_tests.cppm](../runtime/project/tests/project_tests.cppm) | 1370 |
| [runtime/project/tests/software_model_reference_tests.cppm](../runtime/project/tests/software_model_reference_tests.cppm) | 769 |
| [runtime/projections/analysis_projection.cppm](../runtime/projections/analysis_projection.cppm) | 35 |
| [runtime/projections/diagnostics_projection.cppm](../runtime/projections/diagnostics_projection.cppm) | 34 |
| [runtime/projections/projection_coordinator.cppm](../runtime/projections/projection_coordinator.cppm) | 783 |
| [runtime/projections/projections.cppm](../runtime/projections/projections.cppm) | 8 |
| [runtime/projections/software_model/model_fingerprint.cppm](../runtime/projections/software_model/model_fingerprint.cppm) | 863 |
| [runtime/projections/software_model/query.cppm](../runtime/projections/software_model/query.cppm) | 309 |
| [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) | 6150 |
| [runtime/resources/compiler_spec_cache.cppm](../runtime/resources/compiler_spec_cache.cppm) | 29 |
| [runtime/resources/fid_cache.cppm](../runtime/resources/fid_cache.cppm) | 29 |
| [runtime/resources/resource_lease.cppm](../runtime/resources/resource_lease.cppm) | 27 |
| [runtime/resources/resource_manager.cppm](../runtime/resources/resource_manager.cppm) | 48 |
| [runtime/resources/sla_cache.cppm](../runtime/resources/sla_cache.cppm) | 29 |
| [runtime/rpc/analyzer_test_fixture.cppm](../runtime/rpc/analyzer_test_fixture.cppm) | 261 |
| [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm) | 5666 |
| [runtime/rpc/backend_service_refresh.cppm](../runtime/rpc/backend_service_refresh.cppm) | 87 |
| [runtime/rpc/debugger/dto.cppm](../runtime/rpc/debugger/dto.cppm) | 379 |
| [runtime/rpc/debugger/trace_sessions.cppm](../runtime/rpc/debugger/trace_sessions.cppm) | 184 |
| [runtime/rpc/debugger_sessions.cppm](../runtime/rpc/debugger_sessions.cppm) | 2487 |
| [runtime/rpc/debugger_worker.cppm](../runtime/rpc/debugger_worker.cppm) | 475 |
| [runtime/rpc/high_pcode_simplifier.cppm](../runtime/rpc/high_pcode_simplifier.cppm) | 438 |
| [runtime/rpc/http/authentication.cppm](../runtime/rpc/http/authentication.cppm) | 28 |
| [runtime/rpc/http/request_parser.cppm](../runtime/rpc/http/request_parser.cppm) | 191 |
| [runtime/rpc/http_server.cppm](../runtime/rpc/http_server.cppm) | 802 |
| [runtime/rpc/json.cppm](../runtime/rpc/json.cppm) | 500 |
| [runtime/rpc/protocol/error.cppm](../runtime/rpc/protocol/error.cppm) | 37 |
| [runtime/rpc/protocol/methods.cppm](../runtime/rpc/protocol/methods.cppm) | 148 |
| [runtime/rpc/protocol/parameters.cppm](../runtime/rpc/protocol/parameters.cppm) | 129 |
| [runtime/rpc/server.cppm](../runtime/rpc/server.cppm) | 557 |
| [runtime/rpc/service/analysis.cppm](../runtime/rpc/service/analysis.cppm) | 791 |
| [runtime/rpc/service/backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) | 10010 |
| [runtime/rpc/service/backend_state.cppm](../runtime/rpc/service/backend_state.cppm) | 286 |
| [runtime/rpc/service/decompilation_index.cppm](../runtime/rpc/service/decompilation_index.cppm) | 203 |
| [runtime/rpc/service/events.cppm](../runtime/rpc/service/events.cppm) | 315 |
| [runtime/rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm) | 2131 |
| [runtime/rpc/service/listing.cppm](../runtime/rpc/service/listing.cppm) | 2888 |
| [runtime/rpc/service/listing_row.cppm](../runtime/rpc/service/listing_row.cppm) | 90 |
| [runtime/rpc/service/pcode_snapshot_rpc.cppm](../runtime/rpc/service/pcode_snapshot_rpc.cppm) | 1318 |
| [runtime/rpc/service/project.cppm](../runtime/rpc/service/project.cppm) | 231 |
| [runtime/rpc/service/runtime_patch.cppm](../runtime/rpc/service/runtime_patch.cppm) | 842 |
| [runtime/rpc/service/search.cppm](../runtime/rpc/service/search.cppm) | 1308 |
| [runtime/rpc/service/snapshot_targets.cppm](../runtime/rpc/service/snapshot_targets.cppm) | 580 |
| [runtime/rpc/service/source/artifact_change_set.cppm](../runtime/rpc/service/source/artifact_change_set.cppm) | 51 |
| [runtime/rpc/service/source/function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) | 2256 |
| [runtime/rpc/service/source/generated_function_artifact.cppm](../runtime/rpc/service/source/generated_function_artifact.cppm) | 255 |
| [runtime/rpc/service/source/generated_global_symbol.cppm](../runtime/rpc/service/source/generated_global_symbol.cppm) | 12 |
| [runtime/rpc/service/source/generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) | 1296 |
| [runtime/rpc/service/source/mapping.cppm](../runtime/rpc/service/source/mapping.cppm) | 196 |
| [runtime/rpc/service/source/mutations.cppm](../runtime/rpc/service/source/mutations.cppm) | 1148 |
| [runtime/rpc/service/source/resolution.cppm](../runtime/rpc/service/source/resolution.cppm) | 603 |
| [runtime/rpc/service/source/text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) | 16 |
| [runtime/rpc/service/source/tree.cppm](../runtime/rpc/service/source/tree.cppm) | 613 |
| [runtime/rpc/service/source/type_rendering.cppm](../runtime/rpc/service/source/type_rendering.cppm) | 14 |
| [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) | 479 |
| [runtime/rpc/service/trace_analysis_rpc.cppm](../runtime/rpc/service/trace_analysis_rpc.cppm) | 521 |
| [runtime/rpc/service/trace_recording_rpc.cppm](../runtime/rpc/service/trace_recording_rpc.cppm) | 552 |
| [runtime/rpc/service/trace_test_snapshot_rpc.cppm](../runtime/rpc/service/trace_test_snapshot_rpc.cppm) | 1659 |
| [runtime/rpc/service/types.cppm](../runtime/rpc/service/types.cppm) | 1720 |
| [runtime/rpc/snapshot_abi.cppm](../runtime/rpc/snapshot_abi.cppm) | 177 |
| [runtime/rpc/tests/fixtures/runtime_patch_analyzer_test_dll.cppm](../runtime/rpc/tests/fixtures/runtime_patch_analyzer_test_dll.cppm) | 84 |
| [runtime/rpc/tests/fixtures/runtime_patch_test_dll.cppm](../runtime/rpc/tests/fixtures/runtime_patch_test_dll.cppm) | 64 |
| [runtime/rpc/tests/integration/backend_service_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm) | 685 |
| [runtime/rpc/tests/integration/backend_service_debugger_tests.cppm](../runtime/rpc/tests/integration/backend_service_debugger_tests.cppm) | 389 |
| [runtime/rpc/tests/integration/backend_service_integration_tests.cppm](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm) | 1100 |
| [runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm](../runtime/rpc/tests/integration/backend_service_pcode_snapshot_tests.cppm) | 206 |
| [runtime/rpc/tests/integration/backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) | 2326 |
| [runtime/rpc/tests/integration/backend_service_query_tests.cppm](../runtime/rpc/tests/integration/backend_service_query_tests.cppm) | 988 |
| [runtime/rpc/tests/integration/backend_service_report_tests.cppm](../runtime/rpc/tests/integration/backend_service_report_tests.cppm) | 386 |
| [runtime/rpc/tests/integration/backend_service_runtime_patch_tests.cppm](../runtime/rpc/tests/integration/backend_service_runtime_patch_tests.cppm) | 636 |
| [runtime/rpc/tests/integration/backend_service_search_tests.cppm](../runtime/rpc/tests/integration/backend_service_search_tests.cppm) | 665 |
| [runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_artifact_tests.cppm) | 491 |
| [runtime/rpc/tests/integration/backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm) | 932 |
| [runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) | 1867 |
| [runtime/rpc/tests/integration/backend_service_trace_tests.cppm](../runtime/rpc/tests/integration/backend_service_trace_tests.cppm) | 177 |
| [runtime/rpc/tests/integration/backend_service_transport_tests.cppm](../runtime/rpc/tests/integration/backend_service_transport_tests.cppm) | 157 |
| [runtime/rpc/tests/integration/backend_service_type_edit_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_edit_tests.cppm) | 796 |
| [runtime/rpc/tests/integration/backend_service_type_file_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_file_tests.cppm) | 477 |
| [runtime/rpc/tests/integration/backend_service_type_model_tests.cppm](../runtime/rpc/tests/integration/backend_service_type_model_tests.cppm) | 525 |
| [runtime/rpc/tests/integration/integration_attach_target.cppm](../runtime/rpc/tests/integration/integration_attach_target.cppm) | 74 |
| [runtime/rpc/tests/integration/integration_debug_session_cleanup.cppm](../runtime/rpc/tests/integration/integration_debug_session_cleanup.cppm) | 44 |
| [runtime/rpc/tests/integration/integration_http_rpc_client.cppm](../runtime/rpc/tests/integration/integration_http_rpc_client.cppm) | 100 |
| [runtime/rpc/tests/integration/integration_listing_breakpoint_cleanup.cppm](../runtime/rpc/tests/integration/integration_listing_breakpoint_cleanup.cppm) | 39 |
| [runtime/rpc/tests/integration/integration_project_directory.cppm](../runtime/rpc/tests/integration/integration_project_directory.cppm) | 40 |
| [runtime/rpc/tests/integration/integration_runtime_patch_directory.cppm](../runtime/rpc/tests/integration/integration_runtime_patch_directory.cppm) | 48 |
| [runtime/rpc/tests/integration/integration_runtime_patch_handle.cppm](../runtime/rpc/tests/integration/integration_runtime_patch_handle.cppm) | 41 |
| [runtime/rpc/tests/integration/integration_runtime_patch_process.cppm](../runtime/rpc/tests/integration/integration_runtime_patch_process.cppm) | 48 |
| [runtime/rpc/tests/integration/integration_test_helpers.cppm](../runtime/rpc/tests/integration/integration_test_helpers.cppm) | 279 |
| [runtime/rpc/tests/integration/pdb_symbol_resolver.cppm](../runtime/rpc/tests/integration/pdb_symbol_resolver.cppm) | 217 |
| [runtime/rpc/tests/unit/debugger_json_tests.cppm](../runtime/rpc/tests/unit/debugger_json_tests.cppm) | 127 |
| [runtime/rpc/tests/unit/debugger_pcode_tests.cppm](../runtime/rpc/tests/unit/debugger_pcode_tests.cppm) | 418 |
| [runtime/rpc/tests/unit/function_listing_tests.cppm](../runtime/rpc/tests/unit/function_listing_tests.cppm) | 1007 |
| [runtime/rpc/tests/unit/generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm) | 781 |
| [runtime/rpc/tests/unit/generated_source_repository_tests.cppm](../runtime/rpc/tests/unit/generated_source_repository_tests.cppm) | 555 |
| [runtime/rpc/tests/unit/http_protocol_tests.cppm](../runtime/rpc/tests/unit/http_protocol_tests.cppm) | 234 |
| [runtime/rpc/tests/unit/json_tests.cppm](../runtime/rpc/tests/unit/json_tests.cppm) | 40 |
| [runtime/rpc/tests/unit/project_endpoint_tests.cppm](../runtime/rpc/tests/unit/project_endpoint_tests.cppm) | 110 |
| [runtime/rpc/tests/unit/rpc_tests.cppm](../runtime/rpc/tests/unit/rpc_tests.cppm) | 27 |
| [runtime/rpc/tests/unit/runtime_patch_artifact_tests.cppm](../runtime/rpc/tests/unit/runtime_patch_artifact_tests.cppm) | 98 |
| [runtime/rpc/tests/unit/runtime_patch_test_directory.cppm](../runtime/rpc/tests/unit/runtime_patch_test_directory.cppm) | 36 |
| [runtime/rpc/tests/unit/scoped_rpc_project.cppm](../runtime/rpc/tests/unit/scoped_rpc_project.cppm) | 58 |
| [runtime/rpc/tests/unit/trace_recording_tests.cppm](../runtime/rpc/tests/unit/trace_recording_tests.cppm) | 428 |
| [runtime/rpc/tests/unit/transport_server_tests.cppm](../runtime/rpc/tests/unit/transport_server_tests.cppm) | 254 |
| [runtime/rpc/trace_recording.cppm](../runtime/rpc/trace_recording.cppm) | 511 |
| [runtime/rpc/transport.cppm](../runtime/rpc/transport.cppm) | 236 |
| [runtime/runtime.cppm](../runtime/runtime.cppm) | 13 |
| [runtime/storage/cache_budget.cppm](../runtime/storage/cache_budget.cppm) | 398 |
| [runtime/storage/format_versions.cppm](../runtime/storage/format_versions.cppm) | 40 |
| [runtime/storage/listing/instruction_chunk.cppm](../runtime/storage/listing/instruction_chunk.cppm) | 1110 |
| [runtime/storage/listing/instruction_chunk_directory.cppm](../runtime/storage/listing/instruction_chunk_directory.cppm) | 198 |
| [runtime/storage/listing/instruction_chunk_publisher.cppm](../runtime/storage/listing/instruction_chunk_publisher.cppm) | 439 |
| [runtime/storage/objects/object_identity.cppm](../runtime/storage/objects/object_identity.cppm) | 18 |
| [runtime/storage/objects/object_store.cppm](../runtime/storage/objects/object_store.cppm) | 1373 |
| [runtime/storage/reference_projection.cppm](../runtime/storage/reference_projection.cppm) | 1428 |
| [runtime/storage/retained_blob_store.cppm](../runtime/storage/retained_blob_store.cppm) | 426 |
| [runtime/storage/sqlite/statement.cppm](../runtime/storage/sqlite/statement.cppm) | 220 |
| [runtime/storage/sqlite_connection.cppm](../runtime/storage/sqlite_connection.cppm) | 1456 |
| [runtime/storage/sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm) | 4078 |
| [runtime/storage/sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm) | 2362 |
| [runtime/storage/sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) | 9968 |
| [runtime/storage/sqlite_reference_query.cppm](../runtime/storage/sqlite_reference_query.cppm) | 769 |
| [runtime/storage/sqlite_runtime_configuration.cppm](../runtime/storage/sqlite_runtime_configuration.cppm) | 243 |
| [runtime/task_queue/dispatcher.cppm](../runtime/task_queue/dispatcher.cppm) | 399 |
| [runtime/task_queue/sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm) | 2425 |
| [runtime/tests/analysis_input_tests.cppm](../runtime/tests/analysis_input_tests.cppm) | 516 |
| [runtime/tests/analysis_scheduler_runtime_tests.cppm](../runtime/tests/analysis_scheduler_runtime_tests.cppm) | 291 |
| [runtime/tests/cache_budget_tests.cppm](../runtime/tests/cache_budget_tests.cppm) | 139 |
| [runtime/tests/decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm) | 943 |
| [runtime/tests/decompilation_snapshot_runtime_tests.cppm](../runtime/tests/decompilation_snapshot_runtime_tests.cppm) | 221 |
| [runtime/tests/event_history_description_tests.cppm](../runtime/tests/event_history_description_tests.cppm) | 371 |
| [runtime/tests/event_projection_runtime_tests.cppm](../runtime/tests/event_projection_runtime_tests.cppm) | 4830 |
| [runtime/tests/event_store_runtime_tests.cppm](../runtime/tests/event_store_runtime_tests.cppm) | 1843 |
| [runtime/tests/external_input_currentness_tests.cppm](../runtime/tests/external_input_currentness_tests.cppm) | 289 |
| [runtime/tests/fixed_result_analyzer.cppm](../runtime/tests/fixed_result_analyzer.cppm) | 62 |
| [runtime/tests/instruction_chunk_tests.cppm](../runtime/tests/instruction_chunk_tests.cppm) | 398 |
| [runtime/tests/object_store_runtime_tests.cppm](../runtime/tests/object_store_runtime_tests.cppm) | 435 |
| [runtime/tests/persistence_child_process.cppm](../runtime/tests/persistence_child_process.cppm) | 153 |
| [runtime/tests/project_model_runtime_tests.cppm](../runtime/tests/project_model_runtime_tests.cppm) | 784 |
| [runtime/tests/retained_blob_runtime_tests.cppm](../runtime/tests/retained_blob_runtime_tests.cppm) | 615 |
| [runtime/tests/runtime_tests.cppm](../runtime/tests/runtime_tests.cppm) | 64 |
| [runtime/tests/sqlite_ram_mode_tests.cppm](../runtime/tests/sqlite_ram_mode_tests.cppm) | 248 |
| [runtime/tests/task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm) | 1528 |
| [runtime/tests/worker_pool_runtime_tests.cppm](../runtime/tests/worker_pool_runtime_tests.cppm) | 244 |
| [runtime/workers/cancellation.cppm](../runtime/workers/cancellation.cppm) | 5 |
| [runtime/workers/progress.cppm](../runtime/workers/progress.cppm) | 52 |
| [runtime/workers/task.cppm](../runtime/workers/task.cppm) | 146 |
| [runtime/workers/worker_pool.cppm](../runtime/workers/worker_pool.cppm) | 419 |
| [runtime/workers/workers.cppm](../runtime/workers/workers.cppm) | 8 |
