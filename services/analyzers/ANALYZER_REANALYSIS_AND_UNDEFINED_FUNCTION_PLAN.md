# Plan: Repeatable Analysis and Undefined-Function Coverage

## Purpose and ordering

This document plans two capabilities in the requested order:

1. Make the existing analyzer pipeline repeatable on a newly created, ReCode-analyzed, or Ghidra-migrated project. Initial analysis and every later run use one task-backed execution path.
2. Add a late analyzer that discovers plausible unreferenced function entries and ensures every already-decoded instruction in executable memory belongs to at least one function.

The first capability is a prerequisite for the second. The undefined-function analyzer needs a reliable view of migrated and previously analyzed project state, durable background execution, idempotent publication, and a way to revisit a selected analyzer without replaying all historic events.

## Scope and terminology

- **Reanalysis run** means an explicit user-requested run of selected analyzers over the current project state. Its scope can be the full project or a selected address range. An analyzer selection and its settings are captured at enqueue time and remain fixed for that run.
- **Analysis state** means the canonical current facts in ReCode's event-backed project and SQLite projection: memory regions, instructions, functions and bodies, references, symbols, data, types, and other projected records. It does not mean a second in-memory copy of every row.
- **Candidate/undefined function** means a durable ReCode function whose entry is inferred with lower confidence than a call target, entry point, imported symbol, or other explicit function declaration. It is a ReCode classification, not an assertion that Ghidra has a matching persisted entity.
- **Coverage guarantee** means that every current instruction row in executable memory is covered by at least one current function body after the coverage pass succeeds. It does not assert that every executable byte has been decoded, or that a heuristic boundary is the original source-level function boundary.

The planning scale is approximately 200,000 functions, 10 million instructions, and 500,000 references. A full reanalysis scan is allowed to take longer than an RPC response because it is background work. Its memory use must remain proportional to bounded pages, a bounded analysis working set, and compact address ranges, not the total number of project records.

## 1. Repeatable Analyzer Runs

### 1.1 Current implementation and gaps

The existing call path is split across a modern native scheduler and a compatibility pipeline:

- [`ProjectSession::analyze_impl`](../../runtime/project/project_session.cppm) owns lifecycle state, rejects overlapping analysis, creates an `OperationControl`, and lends the project commit lane to the coordinator. It releases and reacquires the session mutex around long analyzer work and commits.
- [`AnalysisCoordinator::run`](../../runtime/project/analysis/analysis_coordinator.cppm) captures a revision-stamped [`AnalysisSnapshot`](../../core/contracts/analyzer.cppm), runs the native [`AnalysisScheduler`](../../runtime/analysis/analysis_scheduler.cppm), checks whether its declared inputs are still current, and publishes accepted mutations through the session commit callback. Native analyzers read model rows through the pinned [`IProjectQuery`](../../core/contracts/project_query.cppm), but the current coordinator binds `snapshot.memory` to the live `PeImage`, even though the session already has a project-backed `ProjectMemoryProvider`.
- When it runs the full profile, the coordinator reads the append-only event log from revision 1 to rebuild native trigger input. This makes the full-run input grow with project history. A rerun should be driven by the current model and requested address ranges, not by replaying the entire history.
- [`LegacyAnalysisAdapter::run`](../../runtime/project/analysis/legacy_analysis_adapter.cppm) reparses the primary input with the PE loader and creates a new legacy [`AnalysisContext`](shared/src/analyzer_context.cppm) for every call. That context retains instruction, function, and reference collections in memory. The adapter consults the pinned query for selected merge and preservation decisions, but does not hydrate the complete migrated/projected listing into the context. This PE-oriented path is not itself a migration-neutral context and cannot safely assume that a Ghidra-migrated project's input is a PE or that its imported listing/references are present in the new context.
- [`PrimaryBinaryLoader`](../../runtime/project/loading/primary_binary_loader.cppm) already persists initialized PE virtual-memory regions as immutable `project-memory` objects and emits region descriptors/object references into the event log and SQLite projection. GZF migration normalizes initialized memory blocks into the same project-memory representation ([project README](../../runtime/project/README.md)). [`ProjectMemoryProvider`](../../runtime/project/project_session.cppm) reads those bytes by bounded object-store range reads using the current region query. It is constructed for the session, but is not yet the memory provider passed to the analysis snapshot.
- On session reopen, [`ProjectSession::open`](../../runtime/project/project_session.cppm) recovers the event projection and constructs that project-memory provider, but does not restore the PE image or Sleigh decoder into `image_`/`decoder_`. Analysis setup must therefore explicitly rebind runtime providers from current project metadata before accepting a queued run; calling the initial PE load command again is not a valid restoration strategy because that command parses and seeds the binary as a load operation.
- [`AnalysisRpcService::start`](../../runtime/rpc/service/analysis.cppm), dispatched as `analysis/start` by [`BackendService`](../../runtime/rpc/backend_service.cppm), currently runs the callback before returning a completed response. The existing request already carries analyzer IDs and settings, and the service publishes progress while that synchronous request is active.
- The runtime already owns a durable SQLite task queue and dispatcher: [`sqlite_task_queue.cppm`](../../runtime/task_queue/sqlite_task_queue.cppm) supports serializable payloads, persistent coordinator tasks, task leases, retry/restart, and queue concurrency; [`dispatcher.cppm`](../../runtime/task_queue/dispatcher.cppm) executes handlers on worker capacity. [`ProjectSession`](../../runtime/project/project_session.cppm) currently composes task queues for runtime work, but analyzer runs do not use that durable queue.
- The configuration UI and progress plumbing already exist in [`GlobalSearchView`](../../../re-vscode/extension/src/globalSearchView.ts), [`extension.ts`](../../../re-vscode/extension/src/extension.ts), [`backendClient.ts`](../../../re-vscode/extension/src/backendClient.ts), and the analyzer lifecycle webview. The extension already requests `analysis/catalog` and submits `analysis/start` with analyzer IDs/settings.

These boundaries are useful and should be extended rather than replaced with a second analyzer implementation. The architectural gap is orchestration and input-state access, not the existence of a callable analyzer pipeline.

### 1.2 One canonical project state for PE, migration, and reruns

The project already has a useful persisted model for repeatable analysis. Keep its responsibilities explicit so the raw PE file, mapped bytes, and decoded model are not treated as competing mutable sources:

1. **Immutable input artifact:** the original PE bytes are captured and verified through [`InputArtifactManifestStore`](../../runtime/project/input_manifest.cppm) and the object store. This identifies the imported source and supports provenance or format-specific metadata. It is not the current address-space listing.
2. **Canonical mapped program memory:** current memory regions, permissions, and initialized ranges are projected as `MemoryRegion` rows. Their bytes live in content-addressed `project-memory` objects; the event log stores descriptors and object references, not byte arrays. Both the PE loader and GZF migration feed this same representation. Runtime instruction decode and other address-based byte reads must use [`ProjectMemoryProvider`](../../runtime/project/project_session.cppm), which joins the current `IProjectQuery` region lookup to a bounded object-store range read.
3. **Canonical analysis model:** instructions/listing chunks, functions and bodies, references, symbols, data, types, and other current entities are recorded by the event-backed project and queried through SQLite. The event log is durability/history; SQLite is its current query projection. Reruns read the pinned projection, not the event log from revision one and not an independent copy of all rows in a legacy context.

This is one logical program state exposed by a run-scoped view: a revision-pinned `IProjectQuery`, its matching project-memory provider, architecture/decoder handles, resource identities, and any bounded format-specific metadata. It does **not** mean copying every entity into RAM or copying bytes into SQLite/event payloads.

For a new PE project, the PE loader remains a one-time import/load stage: parse the captured artifact, establish virtual regions, publish their byte objects and region descriptors, and seed the initial entry/export listing. After those facts commit, the initial analyzer profile starts through the same run task and against the same project-backed view used by every subsequent run. The load/seeding stage is not re-executed by “Run Analyzers.”

For a later run on that PE project, on a reopened ReCode project, or on a Ghidra-migrated project, pin the current model revision and read its memory regions/bytes from the project query plus object store. Do not invoke the PE load command, re-seed entry/export functions, rebuild the projection, or reparse event history. `ProjectSession::open` must restore only the bounded runtime dependencies needed by analysis (architecture, decoder configuration, memory-provider/query handles, and any required loader metadata) from persisted project metadata/resources. That restoration must not walk the listing or hydrate all functions/instructions/references.

Refactor the analysis boundary so native `AnalysisSnapshot::memory` and the compatibility `AnalysisContext` both use the same project-backed address-space provider. Preserve PE-specific analyzer inputs as an immutable metadata provider/read set, separate from address-based byte reads. Where a legacy analyzer currently depends on `PeImage` for raw or mapped bytes, migrate it to `IMemoryProvider`; where it needs PE directories, relocations, or exception metadata, supply those facts through a bounded metadata interface captured from the same artifact identity. Do not keep a second analyzer implementation for reruns. For migrated projects, imported memory/listing facts are immediately queryable through the common view; PE-only metadata is available only when the migration/provider retained it and must be declared as an analyzer dependency.

There is one physical duplication to account for: the current project keeps the original file artifact and also writes initialized mapped regions to `project-memory` objects. They have different address/offset semantics and the mapped view is the runtime authority, so they are not two mutable models; however, file-backed PE sections can make the object-store bytes redundant. Keep this correct canonical provider first. As a separate measured storage optimization, consider representing unchanged mapped ranges as bounded slices into the captured artifact object, with explicit zero-fill and overlay handling for synthesized or modified bytes. Do not put raw or mapped byte arrays into SQLite or append-only event payloads, and do not adopt slice indirection until exact mapped reads, archive imports, overlays, integrity checks, and large-project disk growth are validated.

The intended full rerun has no rerun-only analyzer subset: `scope=all` scans all current eligible memory/model ranges with the same selected implementations, dependencies, and captured settings as the initial analyzer profile. A caller may explicitly request a range scope or a selected analyzer profile. Bounded pages, caches, work checkpoints, cancellation, and analyzer-declared input requirements control resource use; they must not silently truncate a full-scope request. Existing analyzer semantics and configured limits remain the same in first and later runs, and the undefined-function coverage claim remains limited to **already-decoded** executable instructions.

### 1.3 What to reuse from Ghidra

Use the original source under `${GHIDRA_SOURCE_DIR}` as behavioral evidence for scheduling semantics:

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java`, especially `reAnalyzeAll(AddressSetView)`, feeds selected ranges back into the existing block, code, data, function, and signature task families. `null` or an empty set means the whole current `program.getMemory()` address set. It does not clear, reload, or reconstruct the program.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java`, `AnalysisTaskList.java`, and `AnalysisTask.java` coalesce work as address sets and dispatch analyzers through their normal callbacks at their normal priority.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisPlugin.java` schedules the user action in the background. `Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java` documents analyzer ordering. This project should likewise execute off the UI/RPC request path and preserve normal ordering.
- On PE import, `Ghidra/Features/Base/src/main/java/ghidra/app/util/opinion/PeLoader.java` creates `FileBytes` once and maps headers/sections into initialized memory blocks. `MemoryBlockUtils.createInitializedBlock(..., FileBytes, offset, ...)` lets blocks refer to that captured byte source; padding/unmapped cases use initialized zero-fill or uninitialized blocks. The loaded memory/listing is then part of the same persisted Program state that analyzers query on later reanalysis.

Ghidra's open `Program`/ProgramDB already owns the current memory map, listing, functions, references, options, and related state. `reAnalyzeAll` does not deserialize a separate per-analyzer context or invoke the PE loader again; it schedules normal analyzers over the existing address set. ReCode should match this lifecycle without adopting ProgramDB: its recovered SQLite projection plus object-backed memory is the durable program view. Use [`IProjectQuery::pinned_snapshot`](../../core/contracts/project_query.cppm) and its bounded range/cursor APIs as the model view, and bind memory reads to the matching revision. `AddressRangeSet` is the right scope representation; do not turn a broad selection into a vector containing one address for every instruction.

Ghidra-specific limits also matter: `AutoAnalysisManager.scheduleWorker` coordinates normal UI analysis, but its source warns that headless/tool-less execution does not coordinate arbitrary threads. ReCode must own its own project lock, queue serialization, revision checks, cancellation, and task recovery rather than relying on a Ghidra concurrency assumption.

### 1.4 Target architecture: one runner, two ways to produce scope

Introduce one versioned analysis-run request and one execution entry point used by all analysis sources:

```text
Initial profile ─────┐
Manual reanalysis ────┼─> AnalysisRunRequest -> durable task -> AnalysisCoordinator -> same analyzers
Automatic delta ─────┘                                  │
                                             pinned ProjectQuery + bounded range work
```

The request should contain only bounded, serializable values:

- a unique analysis-run ID;
- selected analyzer IDs and a normalized, validated settings object;
- scope mode (`initial`, `all`, `ranges`, or committed-event delta) and any normalized address ranges;
- the request's project revision and resource/configuration identity;
- a schema version and correlation/trace identity.

Capture and validate the effective analyzer configuration before enqueue. A manual request is a deliberate new run, even when it selects the same profile twice; it must not silently coalesce with an earlier completed task. If an identical request is already pending and the caller explicitly opts into join behavior, it may join that pending run. A changed selection or settings always produces a distinct run identity.

Extend [`AnalysisCoordinator`](../../runtime/project/analysis/analysis_coordinator.cppm) into the one shared runner for initial, manual full/range, and automatic delta work. Each analyzer continues through its existing scheduling engine: native `IAnalyzer` implementations use [`AnalysisScheduler`](../../runtime/analysis/analysis_scheduler.cppm), while `services/analyzers` compatibility modules use the [`AutoAnalysisManager`](shared/src/analyzer_manager.cppm) owned by the legacy adapter. Initial and reanalysis must invoke these same implementations and managers; do not add a second copy of any feature algorithm. Their difference is how each manager receives scope and current input facts:

1. **Initial run:** after the one-time loader has committed its memory map and entry/export seed facts, start the configured analyzer profile as a full-scope task over the current query and memory view. Use explicit initialization scope/seed metadata to make the analyzers eligible; do not rebuild that scope by replaying the whole event log.
2. **Reanalysis run:** start from current projected rows in the selected ranges, make selected analyzers eligible even if there is no new event, and invoke their ordinary analysis entry points against those current facts.
3. **Incremental delta:** retain the current event-triggered behavior for automatic edits, but put it through the same project-scoped admission/serialization boundary as manual runs.

Add an explicit `AnalysisScope`/work-item contract to [`core/contracts/analyzer.cppm`](../../core/contracts/analyzer.cppm) and the native scheduler rather than fabricating a huge event history to force callbacks. Add the corresponding range-seed path to the legacy manager. The request should carry merged `AddressRangeSet` ranges and a mode describing whether these are initialization, all-current-state, selected-range, or delta inputs. Extend `AnalyzerInput` and the legacy context only with bounded, declared query slices needed by each analyzer. Keep event triggers as a valid reason to run an analyzer, but do not require old events to be re-created just to re-run it.

For a manual run, selected analyzers are force-scheduled in dependency/priority order. Prerequisites describe required earlier analyzer phases and input families, not hidden user-selection changes: if a prerequisite is disabled, preserve that user choice and report the missing evidence or lower confidence rather than silently enabling unrelated analyzers. If an analyzer requires a bounded input it cannot read, fail that stage with a diagnostic; do not mark it complete.

### 1.5 Reconstruct current state without a full RAM clone

Do not implement rerun by loading every `FunctionSnapshot`, `Instruction`, `Reference`, symbol, type, and global into the existing legacy maps at once. At the planning baseline, that would duplicate millions of SQLite rows, reference indexes, instruction P-Code, and reverse maps in RAM. It would also make the analysis state stale as soon as the project revision changes.

Instead, make the per-run context a revision-stamped **overlay over the current project query**:

- Keep the pinned `AnalysisSnapshot` and project query as the canonical read view for the work item's revision. Use the existing project-query methods for exact lookups, bounded address batches, instruction/function cursor pages, and reference pages. The query contract caps project-model enumeration pages at 512 rows; respect that bound or introduce a separately bounded typed page if benchmarks show that a larger page is useful.
- Refactor analyzer helpers that currently access whole containers such as `AnalysisContext::instructions()`, `functions()`, and `references()` to request the exact range, source/target batch, function body, or small index they need. Read only the fields used by the selected analyzer. The analyzer context may hold a bounded overlay of newly decoded/changed rows and a bounded memo/cache, with an explicit byte budget, eviction policy, and per-worker concurrency budget.
- For mutable analysis, stage changes in an overlay and emit domain mutations. Do not mutate the pinned `IProjectQuery`; the query stays immutable. Queries in one run must read its revision plus that run's own already-accepted overlay changes where later analyzer phases depend on them.
- Use indexed pages/cursors for full-scope scans. Do not call project-wide convenience methods such as `IProjectQuery::functions()`, `instructions()`, or `data_objects()` from the request path or to construct a full analysis context.
- Do not hash or enumerate an entire collection on every local mutation. Reuse the existing typed read-set/currentness machinery in [`read_set_currentness.cppm`](../../runtime/analysis/read_set_currentness.cppm), and declare precise address-range, function, or reference-source partitions. If a broad analyzer genuinely depends on a full collection, represent that dependency as a revision/family watermark or bounded enumeration token and validate it once at publication.
- Reuse the revision-matched project-memory and decoder providers for byte reads and disassembly. Reanalysis must not reparse the raw binary to reconstruct current memory/model state, replay the event log, or rebuild the SQLite projection. If an analyzer needs format-specific facts, bind the already captured metadata resource by identity rather than treating a fresh PE parse as its project state.

This state view is how ReCode should reproduce Ghidra's “same Program, rerun analyzers” behavior without ProgramDB: the project projection is the persistent context, while `AnalysisContext` becomes the bounded, per-run mutation overlay and helper layer. It preserves analyzer logic as the single implementation; it changes how that logic reads/writes state, not what a separate rerun implementation does.

### 1.6 Task-queue execution, locking, and recovery

Add an analysis lane to the runtime task-queue composition in [`ProjectSession`](../../runtime/project/project_session.cppm), using [`TaskRequest`](../../runtime/task_queue/sqlite_task_queue.cppm), [`DurableTaskDispatcher`](../../runtime/task_queue/dispatcher.cppm), and the existing worker pool:

1. Configure the analysis lane with concurrency `1` per project. Initial full runs, manual reruns, and any automatic delta that can mutate analyzer state share that admission boundary. The durable queue record, rather than a request-local future, owns queued/running/retry status.
2. Store only the versioned request, range/cursor checkpoint, progress counters, and small diagnostics in the queue/runtime sidecar. Never put full instruction, reference, or function batches in the task payload. If the current generic queue record cannot checkpoint bounded progress, add a generic bounded progress/checkpoint field or an analysis-owned sidecar table keyed by run ID.
3. `analysis/start` validates the request, records/enqueues a new task, wakes the analysis dispatcher, and returns promptly with `analysisId`, durable `taskId`, and `status: queued` (or `running` if claim is immediate). Its server-side request cost is O(1) plus bounded validation/queue SQL. The RPC must not wait for the analysis to finish.
4. The task handler resolves a fresh pinned query at each stable work boundary, runs selected analyzers with a bounded working set, commits bounded mutation pages under the project commit lane, records progress, and yields/requeues when the work budget is reached. Large runs are resumable by deterministic range and keyset cursor; a process restart resumes or safely restarts a unit of work using idempotent publication.
5. Use the existing lifecycle mutex only for run admission, closing/revision transitions, and short commit sections. Never hold a SQLite write transaction while decoding or running an analyzer. Keep the current release/reacquire behavior of [`AnalysisCoordinator`](../../runtime/project/analysis/analysis_coordinator.cppm), cancellation through [`OperationControl`](../../runtime/workers/task.cppm), and revision/read-set checks. If inputs changed during a page, discard/retry only that bounded page or the directly affected scope; do not publish stale mutations.
6. Project close stops new claims, requests cancellation, waits for the active handler to release pinned readers, and then closes the projection and providers. Queue lease/recovery logic handles a process crash. A cancelled or failed run records a terminal diagnostic and can be explicitly restarted; it must not appear completed just because its task row was admitted.
7. Decide explicitly whether newly queued manual runs wait behind an active run or return a conflict. The recommended default is one visible queued run per explicit user action, executed serially, with an option to cancel/reorder through existing task controls. Do not rely only on `ProjectStatus::analyzing`, because a run may be queued before it starts.

The existing [`AnalysisRunStateChanged`](../../core/events/analysis_events.cppm) lifecycle events can continue to describe started/completed/failed/cancelled/superseded states. A task ID/run ID must be stable across worker retries, while every manual rerun receives a new run identity. Durable task history and checkpoints belong in the runtime sidecar; analysis facts remain in the authoritative event log and SQLite projection.

### 1.7 RPC and VS Code flow

Keep the existing analyzer catalog and configuration dialog; change how its selection is submitted and observed:

- Keep `analysis/catalog` as the source for supported analyzer IDs, defaults, and setting schemas. Keep `analysis/start` as the start RPC and extend its bounded request with optional scope/ranges. Back-end validation remains centralized in [`AnalysisRpcService`](../../runtime/rpc/service/analysis.cppm).
- Change `analysis/start` from “run and return completed” to “enqueue and return accepted.” Publish progress from the task worker using the existing analyzer progress DTO and run/operation identity. Persist the latest bounded task progress so the frontend can recover status after reconnect.
- Add or reuse a bounded `analysis/status`/task-status read keyed by run ID. It should query one task row and one progress row by indexed identity; it must not list every task or analyzer result. Use existing task control APIs for cancellation/restart where possible. Update [`runtime/rpc/API.md`](../../runtime/rpc/API.md), protocol metadata, generated RPC schema/client contracts, and integration tests together.
- Add a VS Code command-palette action such as **ReCode: Run Analyzers…** or **ReCode: Reanalyze Project…** in [`extension/package.json`](../../../re-vscode/extension/package.json) and [`extension/src/extension.ts`](../../../re-vscode/extension/src/extension.ts). It should open the existing analyzer-settings view/dialog in [`extension/src/globalSearchView.ts`](../../../re-vscode/extension/src/globalSearchView.ts), not introduce a second settings form. The user selects IDs/settings and scope, presses Analyze, and sees queued/running/completed status in the current progress surface.
- Preserve the initial `dev:extension:analysis` launch path: it should submit the full configured profile through the same enqueue API. “Initial” is a scope value, not a second execution implementation. For migration mode, the project is already populated; the user can open the same dialog, select only the desired analyzer(s), and start a reanalysis task.
- On successful completion, retain the existing generated-source refresh behavior after the new analysis facts have been committed. The extension currently listens for `analysis/start` write completion in [`extension/src/extension.ts`](../../../re-vscode/extension/src/extension.ts); move that refresh to a terminal success notification or task-completion event so it does not run at enqueue time.

### 1.8 Idempotent output and preservation rules

Every analyzer must treat existing rows as input and propose only missing or materially changed facts:

- Stable function identity remains based on the function's project ID/entry semantics in [`core/domain/function.cppm`](../../core/domain/function.cppm). Creating the same entry twice is a no-op or a conflict with the existing owner; it is never a second entity with a run-specific ID.
- Existing user/imported names, prototypes, types, globals, and stronger provenance win over a weaker analyzer proposal. Keep analyzer ownership/provenance so only the scope produced by an analyzer that actually ran may be replaced or withdrawn.
- Existing exact references are deduplicated by their stable source/target/kind/operand identity and analyzer provenance. Do not replace a full-project reference set with the partial output of one selected analyzer. Reuse the scoped reference publication logic in [`legacy_analysis_adapter.cppm`](../../runtime/project/analysis/legacy_analysis_adapter.cppm) or improve it without changing its producer ownership contract.
- Reducers and event creation must compare canonical content before appending state-change events. A second no-change run must not create duplicate functions/references/types or churn project revision solely due to re-publishing identical facts.
- When a changed analyzer setting invalidates output, invalidate only that analyzer's output scope and directly dependent artifacts. An omitted analyzer's outputs stay present. Do not globally delete functions/globals/types before rerun.
- Imported Ghidra facts are valid current facts. A ReCode analyzer may enrich them, but a weak inference does not overwrite their names, signatures, body ownership, or types.

### 1.9 Implementation sequence and gates

1. **Contract and queue spike:** define the versioned run request, durable task kind, lane concurrency, accepted response, task progress/status, and cancellation behavior. Add a focused integration proving that two requests are accepted without blocking RPC and are serialized by project.
2. **Common scope-aware scheduler:** add explicit selected-analyzer reanalysis scope to `AnalysisSnapshot`/`AnalyzerInput` and force-dispatch behavior to `AnalysisScheduler`. Keep normal event-triggered calls. Test that both sources call the exact same analyzer implementation and priority ordering.
3. **Query-backed legacy context:** inventory each legacy analyzer's whole-container reads. Replace them with bounded ProjectQuery reads or a bounded page overlay; begin with function, instruction, reference, symbol, and data facts used by analyzers selected in the initial and rerun profiles. Do not claim compatibility for a profile until each enabled analyzer's input dependencies are covered.
4. **Streamed mutation publication:** stage/commit output in bounded pages, preserve provenance, use revision/read-set checks, and write task cursors/progress. Remove full-history replay from the full-profile path; use range/current-state scans to determine work.
5. **Route all run types:** route initial `analysis/start`, manual selected profiles, and automatic deltas through the same analysis lane/runner. Remove the synchronous “analysis complete” assumption from `AnalysisRpcService::start`.
6. **VS Code command and status:** register the command-palette entry, invoke the existing dialog, submit the queued request, and present task progress/completion. Refresh generated sources only on terminal success.
7. **Migrate analyzer by analyzer:** add query-backed accessors and equivalent behavior tests for each currently supported analyzer. Do not keep a separate “initial” copy and “reanalysis” copy of a feature algorithm.

The queue/RPC and query-backed context gates come before declaring reruns available for Ghidra-migrated projects. If an analyzer requires a globally hydrated collection that has not yet been converted, return a clear unsupported-input diagnostic for that analyzer selection; do not pretend the selection is a complete reanalysis.

### 1.10 Validation and acceptance criteria

- **Repeatability:** run the same selected profile twice against an unchanged project. The second run finishes, creates no duplicate functions/references/types/globals, preserves existing user/imported facts, and produces no content-only event churn.
- **PE create/reopen/repeat:** create and initially analyze a PE project, close and reopen it, then run the same full or selected profile multiple times. Each run must use the same current memory/model view, must not re-run load/seeding, must retain the existing entities, and must discover one newly added test fact on a later run.
- **New-fact discovery:** add or import one new instruction, reference, function, or type after the first run; rerun only the relevant analyzer; verify it adds the missing row and retains unrelated entities.
- **Migrated project:** import the existing Ghidra migration fixture, run one selected analyzer with all others disabled, and prove its query sees migrated functions/instructions/references and project-backed memory without rebuilding the projection. If that analyzer declares PE metadata as a required input, prove the migration retained that metadata or return the analyzer's explicit missing-input diagnostic.
- **Selection/settings:** exercise different analyzer ID sets and settings; confirm task payload identity, progress, and output reconciliation match the captured selection. Explicitly verify partial runs do not withdraw outputs belonging to disabled analyzers.
- **Concurrency:** submit two manual runs, an automatic delta, a project edit, and project close while a run is active. Assert a single mutation lane, no stale publication, bounded cancellation, and correct lease/retry recovery after a worker failure/reopen.
- **Bounded memory:** at 200k functions / 10M instructions / 500k references, measure peak RSS and runtime working-set size. The extra working set must be capped by configured pages/caches and concurrent workers, not proportional to all entity rows. Record page sizes, cache budgets, spill/checkpoint disk use, eviction, and cleanup.
- **Opening and request latency:** existing project open still meets its <10-second requirement because opening only reads task state and bounded project metadata. `analysis/start` and status/cancel RPCs return in <1 second on average and within the 3-second hard limit; full analysis duration is reported as background-task duration.
- **SQL:** inspect `EXPLAIN QUERY PLAN` for function/instruction/reference range and cursor queries, test large representative fixtures, and ensure no project-wide sort/materialization is hidden in an RPC handler or open path.
- **Focused automated coverage:** extend [`runtime/project/tests/analysis_coordinator_retry_tests.cppm`](../../runtime/project/tests/analysis_coordinator_retry_tests.cppm), [`task_queue_runtime_tests.cppm`](../../runtime/tests/task_queue_runtime_tests.cppm), [`runtime/rpc/tests/integration/backend_service_analysis_tests.cppm`](../../runtime/rpc/tests/integration/backend_service_analysis_tests.cppm), plus extension command/client tests. Run only the focused CMake/CTest and frontend tests while iterating; run the relevant project and RPC suites at the final milestone.

## 2. Undefined-Function Coverage Analyzer

### 2.1 Ghidra behavior and ReCode's deliberate difference

Ghidra's `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/util/UndefinedFunction.java` is not a durable “undefined function” record created by an analyzer. It is an ephemeral function-like view used to infer a likely entry for already-disassembled code. It first uses a `SimpleBlockModel`, then an isolated-entry model; its simple path walks eligible incoming control-flow predecessors to a block that appears to be an entry, excludes call flow because a call destination starts another function, and represents the result with a one-address body.

Persisted Ghidra functions are created through the ordinary function manager/command path, for example `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java`. The separate `${GHIDRA_SOURCE_DIR}/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java` is pattern-driven: it checks candidate bytes, listing code, function ownership, references, and body overlap before requesting real function creation. It is not a generic guarantee that all code belongs to a function.

ReCode should borrow the useful entry heuristic and scheduling behavior, but intentionally go further: persist an ordinary ReCode function with explicit inferred provenance and confidence, then guarantee ownership coverage for every executable instruction row. This is a ReCode feature, not an equivalent port of a Ghidra analyzer. The module's `GHIDRA_PORT.md` must say so and document the reused and deliberately different behavior.

Other Ghidra source references for the scheduling/ordering comparison are:

- `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AutoAnalysisManager.java`
- `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisScheduler.java`
- `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AnalysisTaskList.java`
- `${GHIDRA_SOURCE_DIR}/Ghidra/Features/Base/src/main/java/ghidra/app/services/AnalysisPriority.java`
- `${GHIDRA_SOURCE_DIR}/Ghidra/Features/BytePatterns/src/main/java/ghidra/app/analyzers/FunctionStartAnalyzer.java`

### 2.2 Existing implementation to extend

The closest ReCode starting point is [`services/analyzers/function_start_search`](function_start_search/README.md):

- [`function_start_search.cppm`](function_start_search/src/function_start_search.cppm) already ports Ghidra's pattern-based candidate discovery and defers disassembly/function creation at explicit priorities. Its post-code and post-data phases run at priority 898; its function-constrained phase runs at 498.
- [`analyzer_manager.cppm`](shared/src/analyzer_manager.cppm) owns legacy analyzer ordering, option gating, initial memory/range seeds, callback reentry, progress, and cancellation. [`analyzer_context.cppm`](shared/src/analyzer_context.cppm) owns candidate, instruction, function, reference, and mutation helpers.
- [`AnalysisOptions`](shared/src/analyzer_types.cppm) feeds the existing settings catalog. [`services/analyzers/CMakeLists.txt`](CMakeLists.txt) lists and links analyzer targets; [`analyzer_builtin.cpp`](analyzer_builtin.cpp) contains the built-in registration adapter. The new module must be added to both boundaries and its own CMake target.
- Existing precedent tests are in [`function_start_search_tests.cppm`](function_start_search/tests/function_start_search_tests.cppm); the module also has a [`GHIDRA_PORT.md`](function_start_search/GHIDRA_PORT.md) and test binaries/oracle scripts under [`tests/data`](function_start_search/tests/data/README.md).

The new analyzer should be a separate optional module, `services/analyzers/undefined_function`, with its own English `README.md`, tests, CMake registration, and detailed `GHIDRA_PORT.md`. Do not overload `FunctionStartAnalyzer`: pattern evidence and residual coverage are different responsibilities and need separate enablement, progress, diagnostics, and correctness criteria.

### 2.3 Proposed semantics and result classification

Use two explicit result classes so the requirement is achievable without mislabeling a heuristic as certainty:

1. **Inferred entry:** a candidate with positive evidence that an uncovered instruction begins a function or independent entry block. Record evidence such as indirect call/jump target, address-valued data reference, exception/unwind entry, exported/entry metadata, an isolated CFG root, or recognized function-start pattern. The candidate is still weaker than an imported or user-defined function.
2. **Residual coverage owner:** a deterministic synthetic function created only because decoded executable instructions remain uncovered after higher-confidence candidates are accepted. Its provenance/status records “coverage fallback” and “boundary uncertain.” This is the coverage guarantee; it must not be described as a high-confidence semantic function discovery.

`FunctionSnapshot` already has a stable entry key, body ranges, instruction starts, source, and `analysis_status` in [`core/domain/function.cppm`](../../core/domain/function.cppm). Decide during implementation whether those fields can represent `undefined/inferred` and `undefined/fallback` without ambiguity. If consumers need to filter inferred functions or show confidence/evidence, add explicit classification/evidence fields through the domain model, event codec, reducer, SQLite projection, RPC DTO, and listing UI. Because ReCode is development-stage, a project-format/schema change does not require a legacy development-data reader or migration unless a production retention requirement is introduced; document the project recreation/reset step if the new schema makes existing local projects unusable.

Use a deterministic entry-derived entity ID. Give generated labels a stable unknown-function spelling based on address, but do not replace a user/imported symbol or signature. Retain evidence as a bounded list or compact bit flags plus the top supporting addresses; do not store an unbounded explanation graph on a function row. Expose evidence/confidence in UI only if the project model and RPC can carry it without making listing queries unbounded.

### 2.4 Fast discovery and complete-coverage algorithm

The analyzer runs after instruction decoding and reference-producing passes. Its cost for a full-project run is necessarily proportional to the executable instruction rows and relevant references because it must prove coverage. The fast path is an indexed sequential scan and set-oriented lookup, not a repeated project-wide search for every instruction.

#### Phase A: enumerate only executable decoded code and find uncovered starts

1. Get executable memory ranges from the current project/memory-region query. Normalize and merge adjacent ranges as address intervals. Do not enumerate bytes or scan non-executable regions.
2. Page the project instruction projection in stable address order, restricted to those ranges. Prefer a purpose-built `uncovered_executable_instruction_page(range, cursor, limit)` query that returns only the columns needed by this analyzer (address, length, flow kind/target/fallthrough, region identity) and anti-joins current function body ownership. The existing [`ProjectQuery` cursor and range-page contracts](../../core/contracts/project_query.cppm) and [`SoftwareModelProjection`](../../runtime/projections/software_model_projection.cppm) are the implementation boundary. The current maximum project-model page is 512 rows; keep pages at or below that contract unless a separately bounded, measured internal page is introduced.
3. Use the instruction cursor index and function-body/range ownership index in one set-oriented SQL query. If the existing index cannot answer the anti-join efficiently, add the narrowest index/materialized owner lookup required and update it incrementally with function-body projection changes. Do not use `functions()` plus `instructions()` and build a project-wide RAM ownership map.
4. For each bounded instruction page, fetch incoming/outgoing control-flow or data references in one batched range/address query using the reference target/source indexes. Do not issue one query per instruction. Ignore non-executable addresses and non-code reference kinds as control-flow edges; retain data-pointer references only as weaker candidate evidence.
5. Keep only one bounded page, its compact predecessor/successor facts, a short cross-page boundary state, and a bounded candidate page in RAM. Fetch full P-Code or bytes only for a candidate that requires re-decode/verification.

#### Phase B: rank entry candidates without treating every XREF as a function

For each uncovered decoded instruction, apply deterministic evidence and ownership checks:

- Strongest available signals are an indirect-call/indirect-branch target that resolves to this executable instruction, recognized function-start signature, exception/unwind entry, or explicit loader/export entry metadata. These signals raise confidence but still must pass the existing body-overlap and executable-instruction checks.
- A code pointer/data reference into an uncovered block is weaker evidence. It can nominate a candidate, but a jump table, callback table, address constant, or data reference to a basic block is not sufficient proof on its own.
- Build block boundaries from instruction flow: a gap, a non-fallthrough terminator, a direct branch target, a flow target with a distinct predecessor, an existing function boundary, or an accepted candidate boundary. Treat call flow separately from intraprocedural branch flow; a call edge is evidence for its destination but does not make the caller own that destination.
- For CFG-root evidence, consider incoming non-call control flow from the already-decoded graph. A block with no eligible in-component predecessor is a plausible entry. Follow only the admissible predecessor types established by the Ghidra oracle; do not infer a new function from a block reachable solely as an ordinary branch target from an existing function.
- Deduplicate candidates by address and merge their evidence. Reject candidates inside an existing function body, at a data-only location, at an invalid instruction boundary, or in conflict with a stronger imported/user entry. If two inferred entries would claim the same instruction, apply a deterministic priority and preserve separate entry evidence without overlapping ownership.
- Reuse `Function Start Search` matches and candidate telemetry as inputs/evidence rather than running its XML search twice. A pattern match remains its own provenance, while the coverage analyzer can accept an already-created function as current ownership.

#### Phase C: materialize bodies and close the coverage invariant

1. Process candidate entries in stable address order. Query current owner/function state again immediately before creation; task pages may have committed earlier candidates or another allowed mutation may have changed this range.
2. Starting from a candidate, use existing decoded flow and bounded predecessor/successor queries to collect its unowned body. Stop at an existing function boundary, another accepted inferred entry, an inter-function call edge, a non-fallthrough terminal, an unmapped gap, or an ownership conflict. Preserve exact instruction-start membership and coalesced instruction-byte body ranges. Do not use a single broad interval that accidentally claims another function or data.
3. Create the ordinary function row only if the entry and chosen body are still valid and unowned. Record inferred/fallback source and evidence, use stable IDs, and leave stronger symbols/signatures/types untouched. Publish created functions in bounded event/commit pages using the same project commit lane and task run.
4. Run an indexed coverage reconciliation over executable instruction rows. Any instruction still lacking an owner is grouped into a deterministic residual component using decoded CFG adjacency, fallthrough continuity, and range gaps. Create a low-confidence fallback owner for each component (splitting at known entries/terminators/overlaps), then repeat the indexed check for only the changed ranges.
5. Terminate successfully only when the current revision has zero uncovered executable instruction rows in the requested scope. If rows cannot be assigned because the imported model is malformed, a memory range is unavailable, conflicting owners cannot be reconciled, or cancellation/resource limits prevent completion, leave the task incomplete/failed with exact bounded diagnostics and uncovered counts. Never label an incomplete pass as coverage-complete.

The fallback is necessary because static analysis cannot determine true function boundaries in all binaries. A stream of instructions with erased references, flattened control flow, overlapping code/data, obfuscation, or missing memory cannot always distinguish one function from several. The acceptance guarantee is therefore precise: **all currently decoded executable instructions are function-owned after a successful pass; some owners may be explicitly marked as inferred or fallback**. This is stronger and more honest than claiming every recovered boundary is semantically certain.

#### Work, memory, and disk bounds

- Full coverage discovery is O(I + R) row visits for I decoded instructions and R relevant references, plus indexed ownership lookups; candidate graph expansion is bounded by the reachable instructions/edges for each candidate. Range/index seeks add logarithmic lookup work. A selected-address-range run scales with rows and references in that range plus boundary facts, not unrelated code.
- At the large-binary baseline, page through up to 512 slim instruction rows and a bounded reference batch at a time. Do not retain all 10M instruction records or 500k references. Define a concrete byte limit for the candidate page/overlay and an LRU or release-at-page-boundary policy. Account for simultaneous task workers (analysis lane concurrency is one) and decoder scratch in peak RSS measurements.
- Prefer SQLite's indexed existing rows and durable per-run keyset cursor. If CFG traversal needs a spill/worklist, store compact addresses/edge state in an explicitly scoped temporary SQLite table or task checkpoint and clean it on completion, cancellation, and supersession. Measure worst-case disk growth; avoid an unbounded duplicate copy of all instructions or references. A streaming scan with a handful of boundary records is preferred where it preserves CFG correctness.
- The coverage query must use `EXPLAIN QUERY PLAN` to prove instruction keyset/range and function-body ownership indexes are used. Benchmark cold and warm scans on representative data; report wall time, rows/sec, peak RSS, page count, and any spill bytes. No broad scan happens during project open or in an RPC handler.
- Store only committed function facts and minimal task progress durably. No permanent “uncovered instruction” table is needed if the projection query can compute the anti-join by indexed range ownership. If a persistent coverage watermark is later added, update it transactionally with body changes and verify it against the source tables.

### 2.5 Priority, events, and repeated invocation

Add an `undefined_function_coverage` option and register the analyzer with the legacy analyzer catalog/manager, option mapping, progress reporting, and module build. Update [`analyzer_builtin.cpp`](analyzer_builtin.cpp), [`AnalysisOptions`](shared/src/analyzer_types.cppm), option gating in [`analyzer_manager.cppm`](shared/src/analyzer_manager.cppm), and catalog/request mapping in [`runtime/rpc/service/analysis.cppm`](../../runtime/rpc/service/analysis.cppm). The settings dialog consumes the catalog through [`App.tsx`](../../../re-vscode/webview/src/components/App.tsx) and [`GlobalSearchView`](../../../re-vscode/extension/src/globalSearchView.ts). The run should be in the late portion of the pipeline: after selected disassembly, call/reference, constant-propagation, and function-start/post-code/post-data phases have had a chance to materialize code and xrefs. Existing `FunctionStartSearch` uses priority 402 for the main byte search and 898 for post-code/post-data callbacks; these values show why a “late” slot must be chosen against the complete registry rather than guessed in isolation. Add explicit prerequisites for analyzer phases whose results are consumed and test that registry dependency ordering is valid.

If the coverage analyzer creates functions, those function-added/body-changed events may trigger function analysis. Use the normal `AutoAnalysisManager` reentry queue at the correct priority and run until the task has no eligible work. Do not recursively re-run the coverage algorithm for every single row; coalesce changed ranges and process a bounded fixed-point batch. Candidate creation is idempotent, so a later full/manual re-run sees the existing function and only fills genuinely uncovered instructions.

Run modes:

- **Initial full profile:** late analyzer sees the code and references discovered earlier in that same task. Coverage is checked over all decoded instructions in executable memory.
- **Migrated project, only this analyzer enabled:** query imported instructions, current functions/bodies, executable regions, and references from the opened project. It does not depend on another analyzer being enabled in this run.
- **ReCode project rerun:** same inputs as a migrated project plus ReCode provenance. Existing function rows are reused; only missing candidate/fallback functions are committed.
- **Selected address range:** process only range-overlapping instructions plus bounded CFG/owner boundary context. Report the range in progress and the number of uncovered rows remaining in that scope.

If other selected analyzers add instructions or references after the coverage phase, the shared scheduler must enqueue those changed ranges and rerun dependent phases; the task is complete only after the final coverage reconciliation. If a later phase cannot be re-entered, move coverage after it or mark the coverage check incomplete rather than depending on registration accident.

### 2.6 Tests and rollout

Add focused unit and integration coverage in the new module and the existing analyzer/runtime suites:

- Candidate selection for an instruction with no incoming references, a weak data pointer, a direct branch predecessor, an indirect call/jump reference, an existing function owner, an existing user/imported entry, a jump table target, and an invalid/non-executable target.
- Body splitting at call, return, non-fallthrough branch, ordinary branch target, gap, second candidate entry, and existing function body. Assert exact instruction ownership and no accidental overlap.
- A synthetic CFG where Ghidra's transient `UndefinedFunction` suggests a root, plus an explicit documented divergence where ReCode materializes the root persistently. Use the existing Ghidra test/oracle style under [`function_start_search/tests/data`](function_start_search/tests/data/README.md) where the result is meaningful.
- Fallback closure with several uncovered fragments; assert every executable instruction row has a function owner and non-executable instructions are outside the coverage guarantee.
- Idempotence: run the analyzer twice with identical inputs, then add one instruction/reference and run again. Assert stable IDs, no duplicate events/entities, no replacement of stronger names/signatures, and discovery of the new row.
- Reanalysis on a migrated project with only this analyzer selected; assert it reads the migrated current query, produces expected function rows, returns through the task lifecycle, survives cancellation/retry, and updates the UI only on terminal completion.
- Large fixture or synthetic SQLite workload at 200k functions / 10M instructions / 500k references. Verify zero uncovered rows after success, indexed plans, bounded RAM, cleanup of temporary work, rows/sec, and RPC admission/status latency.

Before enabling the analyzer by default, run a corpus audit against Ghidra and representative native binaries. Track candidate precision separately from coverage completion: false-positive inferred entries need triage and threshold/evidence tuning, while coverage fallback count is an explicit diagnostic, not a hidden pass/fail failure. If the fallback count is unexpectedly high, report it and inspect the source of missing entry evidence, but retain the ownership guarantee for the pass to be called complete.

### 2.7 Acceptance criteria

- It runs after relevant decode/reference discovery and can also be selected alone on a populated migrated project.
- It adds no second copy of the function-start pattern search and it does not require direct call references to find every candidate.
- It uses indirect/control-flow evidence for plausible entries, with confidence/provenance that distinguishes inferred from fallback coverage owners.
- It creates no duplicate functions and does not overwrite stronger imported or user facts when run repeatedly.
- After successful completion, an indexed query finds zero decoded instructions in executable memory that are not covered by a function body in the requested scope.
- It reports semantic uncertainty and any incomplete coverage explicitly; it never presents a heuristic fallback as a proven original function boundary.
- Full-scope execution remains bounded in RAM, uses indexed SQLite queries and bounded mutation batches, and runs as durable background work. Project open and the start/status RPCs remain bounded.

