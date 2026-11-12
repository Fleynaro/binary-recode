# Dependency Index and Durable Runtime Task Queue

## User Intent (English translation)

In a separate worktree, prepare a maximally detailed English Markdown plan explaining how to address the following problem and requirements.

Today, changing an entity such as a variable or symbol name, a structure field name or type, an enum value, or a function prototype can force the backend to decompile every function so all generated state becomes current. The project may contain 200,000 functions, and even a one-percent recompilation is very expensive despite a worker pool. The project needs a fast way to find only the functions that depend on a changed entity, and compact database storage for those dependencies.

The dependency model must cover the entities on which decompiled functions can depend. It must handle globals, data types, structure fields, enum values, function calls, parameters, return types, and other relevant entities. References can help identify global accesses, but they do not by themselves solve structure-field dependencies. A typed field may be accessed through different globals, locals, or pointers, so a field change must find functions that use that exact field without expanding the query to every instance of the containing structure or every global that has that type. For example, before a global has a structure type, an access such as a load at global plus offset may depend on the global’s type; after a structure and field are known, a change to that field must find functions using the field itself, regardless of the base variable.

Whenever a function is decompiled or re-decompiled, persist its detailed result in a separate SQLite database file, not in the current project projection database. Persist serialized JSON for CFG and DFG so those reads can use stored data instead of triggering another decompilation. Persist the decompiler-inferred prototype when the function has no explicitly assigned prototype, and let function metadata read it from SQLite. Audit every other decompilation call site and make it reuse the database. Replace the current in-memory decompilation caches so SQLite is the durable source of cached artifacts. Build indexes in both directions, including function-to-artifact and entity-to-dependent-functions, for globals, types, fields, calls, parameters, return types, and other supported entities.

Provide both an ordinary backend method and an RPC method to query dependent functions. Integrate this query into every RPC mutation that can change an entity, and enqueue affected functions for refresh. The queue must survive a program crash while only some functions have been processed, so it cannot publish a false fully-current state.

Create a new runtime module for a general, SQLite-backed task queue. Initially it handles decompilation jobs, but its design must allow other expensive job kinds later. It must deduplicate the same function job, configure parallel workers per queue, and dispatch work to an available worker using round-robin selection for the first version. Keep worker-pool and asynchronous task concepts in runtime instead of core or services; the current decompiler service imports the worker pool and exposes asynchronous decompilation, and that boundary must be moved.

Create a separate, polished frontend queue visualization with dedicated RPC methods. It must show queued functions and when they are decompiling, remain transparent about queue state, and open from the Command Palette with a new command name of our choice. Design strong unit and integration tests. Add important missing concerns, explain likely problems and mitigations, and cite current source files. Design dependency tracking and the task queue together.

## User Clarifications

These later decisions refine the original request and are binding implementation constraints:

1. **Arbitrarily nested access paths:** preserve the full ordered path through nested structure fields, pointers, and arrays, such as p->field1->field2[23]. Store stable field identities at every depth, array index segments (constant or dynamic), and the resolved leaf type. Do not impose a fixed nesting-depth limit; terminate traversal from the bounded access expression and cycle-safe type resolution.
2. **Pending-only deduplication:** coalesce a duplicate function refresh only when an equivalent task is still pending. If it has already been claimed and is running, enqueue a pending successor instead of joining or dropping the new request. Repeated requests may update the pending successor to the latest desired input fingerprint/revision, while generation fencing prevents an older running result from replacing it.
3. **Queue before event history:** after mutation validation and revision checks, durably enqueue affected refresh work before appending the mutation to events.log. Hold those rows behind a dispatch gate until the append/projection attempt reaches a known boundary. If append fails, release the queued work as harmless redundant decompilation. If the process crashes, recover the event log and projection first, then release stranded gates. If queue insertion fails, do not append the mutation, because doing so could lose required refresh work.

## 1. Goal and completion criteria

The work described here is a future implementation plan, not an implementation. Its goal is to replace project-wide “decompile everything” reactions with indexed, durable, per-function work.

The implementation is complete when all of the following hold:

1. After dependency coverage is certified for a project revision, a mutation retrieves its impacted functions through indexed database lookups. It does not scan or materialize every function in memory.
2. A field-only change looks up a stable field identity. It does not traverse from that field to every object/global whose declared type contains it.
3. A change to a base global’s type can still find untyped or offset-based uses of that global, including accesses such as a load at global plus 0x30.
4. Each function’s latest artifact and dependencies are published atomically and are addressable in both directions. Explicit prototypes remain authoritative; inferred prototypes are durable and separately marked as inferred.
5. A duplicate function refresh is coalesced only while its task remains pending; a running task always gets a pending successor for newer or repeated work, and the older generation cannot overwrite the newer result.
6. Refresh work is durably enqueued before its event-log append. A crash before or after append cannot lose refresh work; abandoned gates release only after event-log/projection recovery, and a failed append may cause harmless extra decompilation.
7. RPC reads use stored artifacts after a cache hit and never start a second native decompilation for a read already served by the durable store. A cache miss creates one durable queue job or waits for the already existing job.
8. Core and service interfaces no longer own task scheduling, worker pools, or asynchronous task result types. Runtime owns scheduling and progress. Service work is invoked through synchronous domain contracts by runtime handlers.
9. The extension exposes a paginated, real-data queue view through typed RPC contracts and a Command Palette command.
10. Focused tests cover entity identity, exact field behavior, serialization, SQLite recovery, queue deduplication/leases/retries, mutation integration, UI contracts, and crash boundaries.
11. Measurements on a large synthetic project show index lookup and queue insertion scale with the matching rows, not with a repeated project-wide decompilation pass.

A fast dependency lookup is only safe when the index can prove its coverage. Unknown or not-yet-indexed functions must be visible as unknown coverage and handled conservatively; an empty query result must never be mistaken for a complete result when the index is incomplete.

## 2. Current code and architectural baseline

| Concern | Current implementation and consequence |
|---|---|
| Project persistence | ProjectSession::open creates events.log, an object store, and projection.sqlite under ProjectConfig::directory. The project event log is authoritative; the projection is a rebuildable materialized view. The new database must be a separate sidecar and must not inherit the projection’s “discard and rebuild automatically” corruption policy. See [project_config.cppm](../runtime/project/project_config.cppm), [project_session.cppm](../runtime/project/project_session.cppm), [storage README](../runtime/storage/README.md), and [event/projection design](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md). |
| Current worker scheduling | [worker_pool.cppm](../runtime/workers/worker_pool.cppm) owns a bounded in-memory priority queue, a bounded deferred lane, thread lifecycle, cancellation state, and telemetry. It does not persist work, expose a project task history, or recover unfinished work after process exit. [RuntimeCore](../runtime/project/runtime_core.cppm) owns one process-wide pool shared with project sessions. |
| Task types at core/service boundaries | Task, WorkPriority, ExecutionMode, operation state, and cancellation contracts are currently in [operation.cppm](../core/contracts/operation.cppm). Asynchronous interfaces also appear in [decompiler.cppm](../core/contracts/decompiler.cppm), [analyzer.cppm](../core/contracts/analyzer.cppm), [pcode_decoder.cppm](../core/contracts/pcode_decoder.cppm), [function_id.cppm](../core/contracts/function_id.cppm), [debugger.cppm](../core/contracts/debugger.cppm), [trace_recorder.cppm](../core/contracts/trace_recorder.cppm), [trace_analysis.cppm](../core/contracts/trace_analysis.cppm), and [runtime_library_loader.cppm](../core/contracts/runtime_library_loader.cppm). Runtime users also include [analysis_scheduler.cppm](../runtime/analysis/analysis_scheduler.cppm), [sleigh_service.cppm](../services/sleigh/sleigh_service.cppm), [function_id_service.cppm](../services/function_id/function_id_service.cppm), and analyzer services. This is a wider contract migration than changing the decompiler alone. |
| Decompilation boundary | [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) currently imports the runtime worker pool and returns a core Task. [project_session.cppm](../runtime/project/project_session.cppm) exposes single-function and batched decompilation using that task API. The existing synchronous native path is a starting point for a runtime job handler, but pool submission belongs outside the service. |
| Function artifacts and in-memory caches | [GeneratedFunctionArtifact](../runtime/rpc/service/source/generated_function_artifact.cppm) holds C source, recovered signature, High P-Code/SSA DTOs, High CFG, source mappings, globals, and local bindings. [GeneratedSourceRepository](../runtime/rpc/service/source/generated_source_repository.cppm) stores these in a process-local, budgeted LRU. [BackendSourceState](../runtime/rpc/service/backend_state.cppm) separately stores recovered signatures, source overlays, source-generation state, and name/type maps. [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) generates native output on an artifact cache miss. These caches are not durable authority and are cleared with the backend process. |
| Existing lazy decompilation call sites | function/get delegates to function_metadata; when the project signature is missing, that path calls recoverable_function_signature, which may build a generated artifact and decompile. function/prototype/set may decompile to recover native parameter names. Source mutations may decompile to recover a missing signature. source/tree uses batched/background generation. source/refreshEntity, decompiler/get, and highPcode/get may build artifacts on a miss. Trace-test snapshot helpers also call the facade. See [functions.cppm](../runtime/rpc/service/functions.cppm), [backend_service.cppm](../runtime/rpc/backend_service.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [source mutations](../runtime/rpc/service/source/mutations.cppm), and [trace snapshot RPC](../runtime/rpc/service/trace_test_snapshot_rpc.cppm). The job handler must become the one runtime-owned native decompilation entry point. |
| Existing CFG and DFG APIs | cfg/get is a project/listing CFG built from stored function blocks or decoded instruction flow. There is no RPC named dfg/get. The current High P-Code endpoint is highPcode/get; it returns High P-Code operations, values/uses, instructions, local variables, and native High CFG. The frontend’s DFG viewer uses this High P-Code graph. Keep these representations distinct: the decoded CFG, native High CFG, and DFG are not interchangeable. See [functions.cppm](../runtime/rpc/service/functions.cppm), [RPC API](../runtime/rpc/API.md), [decompiler graph notes](../services/decompiler/HIGH_PCODE_DFG_CFG.md), [decompiler README](../services/decompiler/README.md), and [DfgViewer.tsx](../../re-vscode/webview/src/components/DfgViewer.tsx). |
| Existing references | Core references already encode access kinds, read/write direction, target addresses/entities, operand indexes, offsets, and location kinds. SQLite offers source- and target-address indexes. These are valuable seeds and fallbacks, but do not directly identify a stable structure-field identity from a type-aware pointer expression. See [reference.cppm](../core/domain/reference.cppm), [reference_projection.cppm](../runtime/storage/reference_projection.cppm), and [sqlite_reference_query.cppm](../runtime/storage/sqlite_reference_query.cppm). |
| Existing entity model | Stable identities already exist for functions, symbols, data types, fields, enum values, and parameters. Structure fields and enum values have stable child IDs in the canonical descriptor. These should be the basis for dependency keys rather than display names or addresses alone. See [function.cppm](../core/domain/function.cppm), [symbol.cppm](../core/domain/symbol.cppm), [data_type.cppm](../core/domain/data_type.cppm), and [function_signature.cppm](../core/domain/function_signature.cppm). |
| Mutation and generated source | The RPC layer currently has type/source mutation services that refresh models, invalidate source artifacts, rebuild headers, and return changed file lists. Some source overrides and rename maps live in BackendSourceState; API documentation explicitly calls some overlays process-local. This is incompatible with crash-safe durable queue work unless changes are durably represented or captured in a durable immutable task input. See [types.cppm](../runtime/rpc/service/types.cppm), [source mutations](../runtime/rpc/service/source/mutations.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), and [RPC API](../runtime/rpc/API.md). |
| Frontend architecture | The extension already has typed contracts, an extension-host analysis-panel provider and message bridge, and React graph viewers. This gives the queue view an established place to live. Keep transport and VS Code APIs in the extension host; React should consume validated contracts. See [shared contracts](../../re-vscode/contracts/src/index.ts), [extension.ts](../../re-vscode/extension/src/extension.ts), [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts), [protocolBridge.ts](../../re-vscode/extension/src/protocolBridge.ts), [webview RPC client](../../re-vscode/webview/src/lib/rpcClient.ts), [webview store](../../re-vscode/webview/src/state/store.ts), and [App.tsx](../../re-vscode/webview/src/components/App.tsx). |
| Adjacent graph design | [The isolated global DFG design](./global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md) is a proposed design, not an implemented dependency service. This task should define compatible stable access/entity identities and avoid building a second competing whole-program graph. It must not assume that proposal is already available. |

## 3. Recommended architecture and ownership

### 3.1 One project runtime-state sidecar

Create one durable SQLite sidecar per project, for example runtime.sqlite under ProjectConfig::directory. It is physically separate from projection.sqlite; it contains runtime job state, decompiler artifacts, dependency indexes, and invalidation/outbox progress. A single sidecar allows a successful decompilation’s artifact/index replacement and its task completion status to commit in one SQLite transaction.

Do not attach the new schema to the replaceable projection. The projection can be rebuilt from the event log and is allowed to be discarded when its schema is unsupported. The durable queue cannot be silently discarded. Give the sidecar its own application ID, user_version, transactional migrations, integrity diagnostics, WAL configuration, and recovery policy. Use the existing SQLite wrapper and package integration in [sqlite_connection.cppm](../runtime/storage/sqlite_connection.cppm) and [vcpkg.json](../vcpkg.json). The manifest already includes SQLite, nlohmann JSON, zlib, and zstd. Benchmark JSON size before enabling compression; if needed, persist a codec identifier and format version alongside zstd-compressed JSON.

Keep one latest successful artifact per function/input fingerprint by default. Keep queue history separately with a documented retention policy. Do not evict dependency rows needed for correctness. Old artifacts can be pruned only after a newer complete artifact and its dependency set have committed. No database-size claim should be made until measuring representative projects with large functions and graphs.

### 3.2 Logical components

Use separate runtime responsibilities while keeping their transaction boundary explicit:

- **Runtime task queue:** owns queue definitions, task records, deduplication, claims/leases, retries, dispatch policy, worker lifecycle, progress, and queue inspection.
- **Decompiler artifact store:** owns serialized decompilation results, generated source/graph artifacts, inferred signatures, fingerprints, and artifact freshness.
- **Dependency index:** owns stable entity keys, per-function dependency rows, access summaries, coverage state, and reverse lookups.
- **Runtime state database/session:** owns the shared SQLite connection/transaction interface that lets queue completion atomically publish the artifact and replacement dependency rows.

The initial persistent task kind is decompilation. A handler registry keyed by a stable task-kind string and payload schema version lets future heavyweight kinds be added without putting task variants into core. The generic queue schema must not embed decompiler-specific fields; function identity and fingerprint are resource/deduplication metadata, while the versioned task payload contains handler inputs.

The queue and database are runtime concepts. A sensible module layout is a new runtime/task_queue/ module for queue, dispatcher, and worker-lifecycle contracts, plus a runtime-owned artifact/index module under runtime/ for function snapshots and dependency queries. If the implementation elects to consolidate the tables behind one runtime-state module, preserve the same logical ownership. Every newly created C++ module directory needs an English README with links to its parent, children, source, build configuration, and tests. Update the runtime and worker documentation as the old standalone worker pool is folded into queue ownership.

### 3.3 Artifact envelope and identity

The durable artifact identity must include at least:

- Project ID and primary image content identity.
- Stable function entity ID, address space, and entry address.
- Function-body/instruction input fingerprint.
- Relevant project model revision and per-entity input fingerprints.
- Architecture, compiler-spec, Sleigh/language, and decompiler artifact-schema fingerprints.
- Source/override revision for durable user-authored names, local/global types, and explicit prototype state.

Do not use the project’s global revision as the only cache key: an unrelated label or bookmark edit should not invalidate every function. Compute a function-local input fingerprint from its body, function facts, directly consumed entity revisions, ABI/provider settings, and applied overrides. Store both the project snapshot revision for provenance and the narrower digest used for reuse.

Use a versioned JSON envelope with named fields for the portable decompilation payload, generated source artifact, CFG/High CFG/DFG representations, inferred prototype and origin, dependency summary, input fingerprint, and integrity digest. Serialize domain fields explicitly. Do not write native pointers, Funcdata/Varnode/operation pointers, process-local handles, or transient native addresses into durable identity. The current High P-Code graph guidance already documents portable JSON and architecture/schema validation; reuse that boundary where it fits, and make the rejected/unsupported graph cases explicit. See [HIGH_PCODE_DFG_CFG.md](../services/decompiler/HIGH_PCODE_DFG_CFG.md) and [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm).

The core [Decompilation value](../core/domain/decompilation.cppm) already contains generated C, high P-Code text, raw instructions, prototype assumptions, markup, varnode and operation provenance, instruction mappings, recovered signature and locals, switches, evidence, diagnostics, and High CFG records. The generated source artifact adds source maps and symbol/local bindings. Decide and test which of these are required for each existing RPC consumer; do not persist only C text and then reintroduce native decompilation in a less obvious endpoint.

## 4. Dependency entity catalog and matching rules

A dependency is a typed relation from one function artifact to an entity facet. Use facet-sensitive keys so a display-name edit, field-layout edit, ABI edit, and body edit can have different impact policies.

| Entity family | Stable dependency key | Example dependent functions and mutation facets |
|---|---|---|
| Local function identity/body | Project + function entity ID; body/input digest | The function itself depends on its body, instructions, function name/declaration, thunk target, no-return fact, and function-level annotations used during rendering. Body edits invalidate that function’s artifact; name-only edits may require only source materialization. |
| Function signature/prototype | Function entity ID + facet; stable parameter ID/ordinal | The function depends on its own signature. Callers that resolve a direct call depend on the callee’s return type, parameter types/storage, calling convention, variadic/no-return/inline facts, and any callee summary that changes caller output. Parameter name/comment changes normally affect the callee declaration/body map, not every caller. |
| Direct call/callee relation | Stable caller function ID + call-site origin + resolved callee ID | Direct callers and tail-call sites depend on the called function’s ABI and relevant behavior facts. Store caller-to-callee and callee-to-caller indexes. Track unresolved/indirect call sites separately so later target discovery can invalidate only callers that may be affected. |
| Global data symbol | Stable symbol/entity ID; fallback address-space + canonical address | A function using a global depends on its name, storage/address identity, type, and any constant/data facts used by decompilation. Record read/write direction and accessed byte ranges. An untyped access at a constant offset remains indexed by the global base plus normalized offset. |
| Data object / memory location | Stable object identity or address-space range and version | Code that reads/writes analyzed data bytes or string/table contents can be affected by value or layout edits. Keep bytes/read/write facts distinct from symbolic type dependencies. |
| Data type | Stable DataTypeId + facet | A function depends on types in its signature, mapped locals, globals, type casts, data accesses, and rendered declarations. Use direct type-use edges; use a type-reference graph only for mutation facets whose semantics require a closure. |
| Structure/union field | Stable DataTypeId + stable field ID | Functions depend directly on a member they resolve or render. A field key does not include the global/base variable that happened to lead to it. This is what prevents a field mutation from fanning out through every instance. |
| Enum and enum member | Stable DataTypeId + stable enum-value ID | Record recognized enum member/value uses and whether a change affects only rendered names or the interpretation/value of operations. A raw integer literal whose association is unknown must not be reported as a proven enum-member dependency. |
| Function-definition / typedef / nested type | Stable DataTypeId and child IDs | Functions using the typedef or signature depend on its direct identity. For by-value layout changes, follow the type containment/reference edges needed to identify consumers; do not turn a field mutation into an all-instances query. |
| Local, parameter, and return symbols | Stable function-scoped entity ID and facet | A local variable name/type/storage edit normally affects its owning function. A parameter type/ordinal/storage change can also affect callers through the prototype dependency; parameter name-only changes generally do not. Inferred return and parameters remain distinct from a user-assigned prototype. |
| Import/external function | Stable external symbol/library identity, resolved target when available | Functions with imported call sites depend on the imported signature and non-returning/calling-convention facts. Preserve unresolved import state rather than inventing an ABI. |
| Listing/instruction override and code bytes | Image identity + address/range + publication/candidate identity | A change to bytes, function ownership, instruction override, or active listing candidate can invalidate functions whose body or decoded access/call facts intersect that range. |
| Architecture/compiler/language/decompiler configuration | Stable configuration fingerprint + facet | A change to language, compiler specification, ABI rules, loader image identity, or decompiler schema can invalidate a broad class or all artifacts. Make broad invalidation explicit and observable; do not disguise it as an entity-index miss. |
| Source comments and generated-file membership | Stable function/type/file identity + presentation facet | Source-only comments and generic file membership may refresh materialized source without needing a new native data-flow computation. Keep presentation dependencies so mixed source files and maps remain coherent. |

### 4.1 Access facts and exact field semantics

Capture explicit access facts while the decompiler’s native result and provider metadata are available. The extraction should combine:

1. core::Decompilation raw instructions, Low-P-Code and High-P-Code operation provenance, varnode storage/provenance, call-target facts, and generated artifact symbol/local bindings.
2. Revision-pinned project references and listing data as candidate seeds and cross-checks.
3. The exact type descriptors and field identities from the project query used by that decompilation.

A normalized access fact should record function ID, instruction address and P-Code ordinal, read/write/read-write direction, width, address space, address-expression form, optional base symbol/global ID, normalized byte/bit offset, optional resolved DataTypeId and field ID/path, confidence/provenance, and the artifact revision. Use stable source location and field identity; do not persist native High-P-Code sequence IDs as cross-revision identities because those are local to one decompilation.

Apply these rules:

1. **No structure type on the global:** record a dependency on the global entity and the observed offset/range. If a later mutation assigns the global a structure type, query the global key and refresh functions that used it. A targeted one-time access resolver may map those stored offsets onto the newly assigned field layout.
2. **Known structure field:** record a direct dependency on the stable field key, independently of the global or pointer base. The field index must include functions where the field is accessed through a global, a local copy, a register, a parameter, or another pointer.
3. **Field-only edit:** query only that field key plus the direct facet-specific consumers. Do not walk from the containing type to all fields and then to every global/object of that type.
4. **Type assignment/removal or structure layout edit:** query the affected base symbol/type use and the relevant unresolved offset-based accesses. If a field offset or size change shifts following fields, include all affected field identities/layout ranges. Do not treat a name-only field edit like a full layout change.
5. **Nested composites and arrays:** preserve an ordered, unbounded-by-policy access path through every nested field, pointer dereference, and array index (including constant index 23 in p->field1->field2[23]). Store each stable field identity along the path, index segments (constant or dynamic), leaf type, byte/bit range, and confidence. Resolve each segment against the preceding field type, retaining union alternatives. Cycle-safe type traversal must not impose a fixed field-depth limit.
6. **Unknown alias or unresolved field:** retain an explicit uncertain dependency bucket and provenance. A fallback may schedule only the functions in that bucket for the affected access class or require a targeted scan. It must never silently return an incomplete empty result. A broad project fallback is a last-resort correctness mode, reported with its reason and candidate count.

The entity dependency table and any finer access-site table should be separate. Most queries need one deduplicated row per function/entity/facet. Retain per-site offsets only where they support untyped-global matching, field resolution, audits, or diagnostics. This avoids storing one large duplicated dependency record for every repeated load/store.

### 4.2 Calls, prototypes, and transitive effects

Build direct caller/callee rows from captured call P-Code and canonical function/reference facts. Include direct calls, recognized tail calls, thunks, imports, and indirect calls with candidate targets and evidence. Store caller and callee indexes.

Use a change-impact policy rather than blindly walking the transitive call graph:

- A callee’s parameter type/storage, return type, calling convention, variadic, inline, and no-return changes can affect its known direct callers and the callee itself.
- Parameter names/comments are normally callee declaration/source-map changes only.
- A function body change that leaves its prototype and exported summary unchanged need not automatically decompile every caller.
- If the project later adds summaries such as purity, side effects, constant return, or propagated non-returning behavior, give each a separate dependency facet and explicit propagation policy.
- Recursive and mutually recursive functions must deduplicate as a set. Do not recursively enqueue without a visited key.
- When an indirect target set changes, query recorded call-site candidate/unresolved keys. If the target remains unknowable, report the imprecision and use only the bounded unresolved-call bucket relevant to that change.

## 5. Dependency index and database schema

Use compact normalized keys rather than duplicating long entity strings on every edge. A possible logical schema is:

| Table | Purpose and key indexes |
|---|---|
| runtime_meta | Sidecar schema version, project/image identity, index format version, last consumed project event sequence, current decompiler/provider fingerprint, and migration state. |
| functions | Stable function row ID, project entity ID, address-space/address key, current input fingerprint, artifact generation, dependency coverage state, and published generation. Unique function identity and address lookup. |
| entities | Compact integer entity key, entity kind, stable canonical identity, facet/subkey, and current version/fingerprint. Unique kind + canonical identity + facet. |
| function_dependencies | Deduplicated function/entity/facet/access rows. Primary key by function/entity/facet; reverse index by entity/function and function index by function/entity. |
| access_sites | Optional compact per-site records for base global/offset, field resolution, read/write, bit/byte range, and provenance. Index by base entity/offset and by field entity/function. |
| function_artifacts | Latest portable JSON artifact envelope or compressed JSON payload, schema/codec, input digest, project snapshot revision, generated-source version, inferred prototype origin, graph kind, byte length, and checksum. Unique function plus input generation. |
| queues | Project queue identity, task-kind family, enabled state, concurrency limit, dispatch policy, priority/fairness parameters, and revision. |
| tasks | Durable task ID, queue ID, kind and payload schema, status, function identity, requested input fingerprint/revision, priority and sequence, attempts/backoff, lease owner/expiry, worker lane, progress stage, dispatch-gate batch ID, timestamps, result artifact key, and bounded sanitized error. Pending rows coalesce; running rows do not. |
| queue_batches | Durable pre-append invalidation batch, owning session, target event revision, gated/released state, and creation/release timestamps. Task rows and their batch are inserted before events.log append; gates prevent workers from observing pre-mutation projection state. |
| worker_leases | Optional process/worker heartbeat and currently claimed task metadata for queue visualization and stale-owner recovery. Treat worker IDs as process-local leases, not permanent affinity. |

The concrete schema is subject to measurement, but it must provide both directions without scanning the project. Use deterministic address encoding that preserves full unsigned address width; do not store a 64-bit address through a lossy SQLite signed integer conversion. Existing references already use packed address keys; reuse the established representation where it fits.

Write a new artifact, all of its dependency rows, and its successful task transition in a short transaction after native computation finishes. First build the complete replacement artifact and dependency set outside the SQLite write transaction. Then use a generation compare-and-swap and replace rows atomically. If validation, serialization, or commit fails, keep the previous complete artifact/index and leave the job retryable or failed with a clear diagnostic.

Use existing WAL/FULL durability assumptions and short write transactions. Never hold a SQLite write lock through native decompilation. Use bounded busy retries and explicit SQLITE_BUSY diagnostics; do not retry indefinitely. Concurrent readers should continue to see the previous committed artifact until the full replacement commits.

## 6. Index completeness and existing-project bootstrap

This is a correctness gate, not an optional optimization. Recording dependency rows only after each future decompilation leaves old or not-yet-decompiled functions invisible to a mutation query.

Use a coverage record at project and function level:

- **complete:** every relevant access category for the function has a current index under the active extractor/schema version.
- **partial:** known dependencies are present, but some provider facts or access classes are missing.
- **unknown:** function/index has not been examined.
- **stale:** body, type provider, data/reference projection, extractor, or artifact fingerprint changed after indexing.

For an existing project, build a cheap initial dependency inventory from already persisted instruction/P-Code/reference facts where possible, then fill type-aware access summaries in a background, bounded pass. The pass should avoid full native C decompilation when low P-Code and model facts are enough. If exact field classification genuinely requires native decompiler output, measure that separately and make the cold-start tradeoff visible instead of promising a free complete index.

During bootstrap, each entity query returns coverage alongside its count. Before claiming an edit is precisely scoped, either:

1. Wait for the relevant access-class coverage to complete; or
2. Query all unindexed/uncertain functions through a bounded resumable scan and enqueue only those that match; or
3. Use an explicitly conservative fallback whose reason and scope are visible to the user.

Persist a keyset cursor and extractor version for resumable backfill. New/changed functions update their dependency rows in the same transaction as their artifact. Analyzer changes that alter a function body or active listing candidate mark only overlapping function/index rows stale. Publish progress and unresolved coverage to the queue UI.

Never infer “no dependents” from “no dependency rows” while coverage is incomplete. The UI and mutation RPC should distinguish a verified zero-impact result from an incomplete index.

## 7. Durable task queue behavior

### 7.1 Queue, task, and handler contracts

The queue manager is runtime-owned and parameterized by a task-kind handler registry. Initial registration is only for decompilation. Each handler defines a stable kind ID, payload schema version, validation, input-fingerprint logic, execute operation, idempotent result-publish operation, and bounded result/error metadata. Unknown task kinds remain inspectable but cannot be executed until their handler is installed.

A queue has a configurable concurrency limit and a dispatch-policy identifier. Use a shared runtime executor with per-queue limits rather than creating an unbounded thread pool per queue. This provides independent queue capacity without multiplying native threads for every open project. Maintain a process-wide cap as well as per-queue caps.

### 7.2 State machine

Use explicit states and legal transitions:

- pending → running after an atomic claim.
- running → completed only in the transaction that publishes the current artifact and dependencies.
- running → retry_wait for retryable failures, with bounded exponential backoff and jitter.
- retry_wait → pending when its delay expires.
- running → pending after its lease expires and a different runtime instance reclaims it.
- pending/retry_wait → cancelled for a user- or project-requested cancellation.
- running may accept a cancellation request, but its result must be rejected if its input generation has become stale; do not assume native work can be interrupted safely at every stage.
- failed is terminal after a configured attempt limit or a non-retryable input/schema error. Provide an explicit retry action after remediation.
- superseded records that a newer desired fingerprint replaced a queued generation. Do not delete this history before the replacement is visible.

Track created, claimed, started, last-progress, completed, and retry timestamps. Store attempt count, worker/process lease, current stage, and a bounded sanitized last error. A queue task must never be marked complete merely because its worker returned; artifact publication must have succeeded for the still-current input fingerprint.

### 7.3 Deduplication and stale work

Use a canonical deduplication key that includes project, task kind, function identity, and requested input fingerprint or generation.

- If an equivalent function task is pending, coalesce into that row. When its desired fingerprint/revision differs, update the pending row to the newest requested generation while retaining its queue identity.
- If the matching function task is running, never join it or discard the new request; create a pending successor. Further requests coalesce into that pending successor until it is claimed.
- A completed artifact matching the requested fingerprint satisfies a read only when no newer running/pending generation exists.
- An older running result is rejected by generation compare-and-swap. The pending successor becomes eligible after the running lease completes or expires.
- Keep a partial unique index for pending function tasks, not for running rows, so a running task and its pending successor can coexist safely.
- Do not deduplicate distinct function IDs merely because they share an address; the function entity identity and active image must both be checked.

### 7.4 Crash recovery and multi-process behavior

On project open:

1. Open and migrate the sidecar without modifying or replacing the project projection.
2. Verify the sidecar’s application/schema identity and integrity. If the sidecar is corrupt, quarantine it and report that the cache/queue is unavailable; do not silently create an empty database and claim work is safe.
3. Recover events.log and the projection to a consistent head before releasing any queue batches left gated by a prior process. If the mutation event is present, the recovered projection includes it; if absent, releasing the row causes only redundant work.
4. Recover expired worker leases; return abandoned running tasks to pending or retry_wait according to attempt policy.
5. Compare artifacts/index rows with current project input fingerprints and mark stale entries.
6. Resume incomplete invalidation fan-out and coverage scans from persisted cursors.
7. Start queue dispatch only after project/provider inputs are available.

Use short SQLite claim transactions or BEGIN IMMEDIATE with an indexed candidate query and conditional state update. Include a process owner token and lease expiry so two backend instances cannot execute the same claimed row. Heartbeat long-running work at bounded intervals. Keep WAL, busy-timeout, sync, locking, and checkpoint policies explicit. If multiple VS Code windows open the same project directory, both can inspect the queue while only one owns each active task lease.

The event log and runtime sidecar are separate files, so the queue insertion precedes rather than follows the event append. Within the serialized project commit lane, validate the event and expected revision, insert a durable gated batch plus pending tasks in the sidecar, then append to events.log and apply the projection. Release the gate after the projection is visible. If append fails without advancing history, release it as a harmless no-op refresh. If history advances but projection publication fails, leave it gated until reopen recovery catches up. On process restart, recover history/projection before releasing all stranded pre-append batches. If durable queue insertion fails, abort the event append so the project cannot record a mutation whose dependent work was never captured.

Some current rename/type overlays are process-local. Before treating their queue work as crash-safe, either persist those edits as canonical project events or store a durable immutable override revision that the worker can reload after restart. Do not serialize a pointer to a map in BackendSourceState or assume that an in-memory overlay still exists.

### 7.5 Dispatch and worker selection

Implement a dispatcher interface with RoundRobin as the first policy. It should:

1. Query only a bounded number of eligible tasks.
2. Respect each queue’s worker limit and the global process limit.
3. Select the next available worker lane in round-robin order. If a lane is busy, try the next idle lane; do not queue work onto an already occupied lane.
4. Use deterministic enqueue sequence within equal priority and apply aging or weighted fairness so a continuous stream of interactive jobs cannot starve background work indefinitely.
5. Persist the selected worker/process lease and dispatch result for observability, but treat lane assignment as ephemeral across restarts.
6. Leave backlog in SQLite rather than copying hundreds of thousands of task payloads into RAM.

Keep an injectable cost-estimator seam for future scheduling from prior decompilation durations, instruction counts, body size, P-Code count, or graph complexity. Do not implement speculative complexity prediction in the first release. The existing decompiler documentation reports that a process-wide native mutex currently serializes the unsafe native boundary; multiple configured queue workers may therefore wait on a single native slot instead of increasing throughput. Measure this before recommending worker counts above one. If native execution remains serialized, separate queue/producer parallelism from safe native execution concurrency and report the effective cap.

## 8. Move asynchronous scheduling into runtime

Treat removal of core/service task abstractions as an explicit architecture migration, not a cleanup local to the decompiler.

1. Split stable operation identity/correlation values from runtime controls. Move Task<T>, futures/promises, WorkPriority, execution policy, OperationControl, cancellation state, worker ownership, and queue status to runtime contracts. Core may retain plain domain identities and synchronous input/output values.
2. Make decompiler computation a synchronous service boundary that accepts an immutable request and returns Result<Decompilation>. The runtime queue handler is the only code that submits it to a worker and persists the result. Remove the decompiler service’s worker-pool import.
3. Migrate other core interfaces that currently return Task: analyzers, P-Code decoder batches, function identification, trace recording/analysis, runtime-library loading, and debugger control contracts. Their work is invoked synchronously by runtime-owned schedulers/adapters. Audit every Task, WorkPriority, and WorkerPool import rather than assuming decompilation is the only leak.
4. Keep asynchronous transport and native lifecycle where they belong: the RPC server/extension may remain asynchronous; a debugger engine’s event loop and callback thread may remain runtime-owned. Do not persist ephemeral continue/step/pause controls as decompilation queue jobs. Services/core should describe domain operations, not queueing policy.
5. Put cancellation and progress at the runtime boundary. A queued job can be cancelled before claim; a running native decompilation can be marked cancel-requested and its result discarded if stale. Add safe internal cancellation checkpoints only if the service can support them without importing runtime scheduler types.
6. Refactor batch source generation into streaming queue submission plus bounded result consumption. Do not keep a project-sized vector of futures or completed Decompilation objects alive.
7. Update all CMake module imports and architectural docs so services cannot accidentally import runtime/task_queue or runtime worker APIs. Keep any runtime executor internal to the queue manager.

This migration can be staged behind adapters, but the final public core and service interfaces must not retain the runtime-owned Task/async scheduling contract requested in the intent.

## 9. Mutation and invalidation flow

For each mutation RPC, build a typed change descriptor before the canonical commit. It contains entity kind and stable identity, changed facets, old/new input fingerprint, target revision, semantic or presentation-only classification, and refresh category.

Recommended flow:

1. Validate the RPC input, entity identity, event schema, and expected project revision in the serialized commit lane.
2. Build the typed mutation descriptor from the pre-mutation snapshot. Query reverse dependencies using exact entity facets and stream results by keyset page; do not materialize a project-sized list.
3. Resolve coverage or a conservative fallback. In one sidecar transaction, create a durable gated queue batch and insert/coalesce pending tasks for every affected function and requested generation. Queue rows must exist before events.log is touched. If this transaction fails, abort the project mutation.
4. Append the mutation event(s) to events.log, then persist/apply the projection as today. Workers cannot claim tasks attached to the still-gated batch, so they cannot decompile against the old projection.
5. Once the projection reflects the committed event, release the batch and wake dispatch. If the append failed without advancing the event head, release the batch anyway for harmless redundant work. If the log advanced but projection application failed, retain the gate until startup recovery replays the log.
6. On reopen, recover events.log and the projection before releasing gates stranded by a crash. This handles crashes both before append (extra work against unchanged state) and after append (refresh against recovered state).
7. Return mutation revision/status plus durable batch ID, coverage state, matched/queued/coalesced counts, and queue state. Do not wait for all decompilations or return every function ID in the RPC response.
8. Let runtime workers compute and atomically publish artifacts/dependencies. A running task remains running; any new refresh request creates or updates a pending successor rather than joining the running task.


Audit at least: function/prototype/set; source rename, type, enum-value, bit-field-size, comment, and refresh methods; type create/update/delete and generic source-file member reassignment/removal; instruction replacement/override/delete; changes to global/local/parameter variable bindings; analysis updates to functions, references, symbols, data objects, and call targets; and project architecture/compiler/language/image replacement. Use the current method inventory in [protocol/methods.cppm](../runtime/rpc/protocol/methods.cppm) and [RPC API](../runtime/rpc/API.md).

Do not treat every mutation alike. Name/comment edits may need only source/header/map regeneration from the stored artifact. Type width, layout, ABI, body, memory-value, or call-target changes may require native recomputation. The first release can route all exact dependent functions through one decompilation job kind if that is the safest semantics, but classify facets now so source-only refresh can later reuse native results without changing the dependency key schema. This avoids paying the native decompiler cost for edits that only change presentation.

## 10. Artifact reads and cache removal

The SQLite artifact store is the durable cache of decompilation-derived state. Make every consumer use it before considering native work:

- **function/get:** use an explicit function signature from the canonical project snapshot when present. Otherwise read the latest inferred signature for the matching function/input fingerprint from SQLite. Include whether it is explicit, inferred, missing, stale, or pending. Do not synchronously decompile in the metadata handler.
- **function/prototype/set:** use persisted native parameter-name/ordinal mappings when available. The prototype write should not trigger a throwaway decompile simply to recover names. If no artifact exists, use stable ordinal fallback names and enqueue one artifact job.
- **cfg/get:** continue to return the decoded/project CFG from canonical project data or a stored graph snapshot; it must not call the native decompiler just to build low CFG. Keep its graph version distinct from the native High CFG.
- **highPcode/get:** deserialize the stored High-P-Code/DFG DTO and High CFG from the sidecar. Preserve full/simplified modes; simplification can run over the cached JSON graph without native decompilation.
- **decompiler/get, source-map/source-resolution, and generated source handlers:** use the stored generated function artifact and publish filesystem files from that artifact. No direct fallback to facade decompile.
- **Source-tree background generation:** enumerate functions in bounded pages, consult the artifact store, and enqueue only missing/stale functions. It must not launch a separate private async decompilation loop.
- **Trace snapshot/report helpers:** read the same artifact or submit a durable decompilation request; remove their alternate direct calls.
- **Tests/CLI:** may retain an explicitly synchronous direct entry point when they intentionally test the native service, but production RPC and runtime source paths must not bypass the queue/store.

Remove the decompilation-result LRU and recovered-signature map as correctness caches after the durable reader is in use. A small, bounded in-memory object cache may remain only as an optional performance read-through layer if it cannot cause a cache miss to invoke native decompilation or override the SQLite fingerprint. Do not keep duplicate full graph/source payloads in several process-local maps. Existing listing/P-Code caches serve different query layers; inventory them separately and do not delete unrelated caches without measuring their contracts.

For a cache miss, define the endpoint behavior instead of silently falling back to native work. Preferred behavior is to enqueue/deduplicate a durable job and return pending/stale status plus task identity when the API permits. Where existing clients require a completed source document, runtime RPC orchestration can wait on that same durable job and return the existing response once complete. It must join the queue job rather than creating a second direct decompilation. Update the shared API contract additively and retain old response fields for ready artifacts.

## 11. RPC and frontend design

### 11.1 RPC methods

Add typed methods in [protocol/methods.cppm](../runtime/rpc/protocol/methods.cppm), document them in [API.md](../runtime/rpc/API.md), and add matching method/parameter/result types and runtime validators in [shared contracts](../../re-vscode/contracts/src/index.ts).

Recommended initial methods:

- **dependency/affectedFunctions:** takes a stable entity kind/ID, optional facet, page size, and cursor. Returns dependent function IDs/addresses/reasons for one bounded page, total count if known, coverage completeness, and continuation metadata. Internal mutation code uses the same dependency-index service but streams rows directly into the queue without serializing all IDs through JSON.
- **taskQueue/status:** returns per-queue configuration, pending/running/retry/failed counts, active worker leases, project coverage/backfill status, and a monotonic queue revision.
- **taskQueue/list:** bounded keyset-paginated task rows, filterable by state, queue, task kind, and function. Rows include stable task/function ID, display name/address, state, priority, attempts, queued/start/elapsed timestamps, worker lane, current high-level stage, source/input revision, and sanitized last error.
- **taskQueue/get:** one detailed task record and its retry/lease history within a bounded size.
- Optional controls for the first release: **taskQueue/retry** for terminal retryable jobs and **taskQueue/cancel** for pending work. A running cancel is cooperative/stale-result protection, not a promise to interrupt native execution immediately.

For 200,000 functions, never return the entire queue in one response. Provide stable keyset cursors, maximum page sizes, bounded error text, and explicit terminal-history retention. status is cheap and does not select full task payloads. Do not expose raw serialized decompilation payloads in queue-list RPCs.

### 11.2 Queue visualization

Add a dedicated analysis panel and a discoverable command:

- Command ID: recode.openTaskQueue
- Command Palette title: **ReCode: Show Task Queue**

Use the existing extension-host panel and protocol bridge patterns in [analysisPanels.ts](../../re-vscode/extension/src/analysisPanels.ts), [protocolBridge.ts](../../re-vscode/extension/src/protocolBridge.ts), and [extension.ts](../../re-vscode/extension/src/extension.ts). Register the contributed command in [extension/package.json](../../re-vscode/extension/package.json). Build a dedicated React component in webview/src/components/ and expose it through [App.tsx](../../re-vscode/webview/src/components/App.tsx), or use a separate webview entry only if the existing panel architecture cannot host it cleanly. Add the cross-boundary types first.

The view should show:

- Queue summary cards for pending, running, retrying, completed, and failed counts; concurrency limit; live worker count; and dependency-index coverage.
- A virtualized, paginated task table with function name/ID, entry address, queue state, stage, attempt count, enqueue/start/elapsed times, assigned worker, source fingerprint/revision, and last sanitized error.
- Clear stale/blocked/incomplete-index states and whether a mutation’s result is fully covered or awaiting backfill.
- Filters for state and function text, refresh/pause, and navigation to the selected function/source/CFG.
- Task details, retry/cancel actions when supported, and a visible stale-generation explanation when an older attempt is discarded.
- Backend-offline and project-closed states; do not show fake example queue rows.

The backend currently has stdio notification paths for analysis progress and write completion, while HTTP remains request/response. For the first queue view, bounded polling of taskQueue/status plus keyset taskQueue/list is a simple compatible option. Poll only while the panel is visible, use a modest interval/backoff, and refresh immediately after a local mutation or queue action. If a push notification is added, route it through the existing extension-host bridge and validate it at the webview boundary; do not invent a second transport.

Large queues require virtualization and bounded caches. Use stable task/function IDs rather than list indexes or names. Keep extension-host/React responsibilities separate and do not let React call VS Code APIs or transport directly.

## 12. Telemetry, diagnostics, and operations

Structured telemetry is required for each changed runtime boundary. Add spans and bounded logs for:

- sidecar open/migration/recovery/integrity failure;
- dependency extraction and coverage/backfill, with function/access/entity counts and uncertainty categories;
- reverse dependency query, returned count, query mode, duration, and coverage completeness;
- mutation outbox consumption and task fan-out counts;
- queue submission/dedup, claim wait, queue delay, worker index, attempt, stage, and terminal outcome;
- decompilation input fingerprint and result category, but never raw binary/source/graph payload;
- artifact JSON serialization/deserialization, compressed/uncompressed bytes, schema/codec, digest validation, atomic commit, and stale-generation rejection;
- frontend queue snapshot/list requests and user actions through the established extension-host telemetry bridge.

Use the current shared telemetry API and limits in [OBSERVABILITY.md](../docs/OBSERVABILITY.md), [telemetry.cppm](../observability/cpp/telemetry.cppm), and frontend [telemetry.ts](../../re-vscode/extension/src/telemetry.ts). Keep function addresses and entity IDs as bounded span attributes where they are already considered safe; do not turn arbitrary IDs, errors, source, or graph contents into indexed labels.

User-facing diagnostics should say whether an artifact is missing, stale, queued, retrying, failed, or unavailable because of an incompatible/corrupt database. Include remediation for a failed migration or sidecar file access. Never report a mutation as fully refreshed while dependent work remains pending.

## 13. Test plan

Design tests before implementing each phase. The following coverage is expected.

### 13.1 Core/runtime unit tests

| Area | Scenarios and assertions |
|---|---|
| Stable entity keys | Same stable IDs produce identical keys across rename/reopen; function addresses preserve full unsigned range and address space; empty/legacy child IDs get a deterministic migration strategy. |
| Access extraction | Global read, write, read-write, multiple offsets, interior addresses, direct symbol and untyped address accesses; exact instruction/P-Code provenance; access width and confidence retained. |
| Structure fields | Nested field paths of arbitrary depth; pointer and array traversal including p->field1->field2[23]; stable field IDs at each level; dynamic indexes; same leaf field through different bases; exact field mutation excludes nonusers and unrelated instances; untyped global offsets are found by a later base-global type change. |
| Type/layout edges | Nested structs, unions, typedefs, arrays, bitfields, explicit offsets, overlapping/partial accesses, field rename versus field type/width/offset change, structure size/alignment changes, and stable child IDs through reordering. |
| Enum/prototype/call dependencies | Enum value/name distinction; explicit versus inferred signature; parameter name versus parameter type; return type/calling convention/no-return/variadic changes; direct calls, tail calls, thunks, recursion, imports, unresolved indirect calls, and changed target sets. |
| Index replacement | Re-decompiling one function removes obsolete dependency rows and inserts the new set in one transaction; bidirectional queries agree; duplicate sites coalesce; rollback leaves the prior artifact and index intact. |
| Coverage | Unknown/partial/stale coverage cannot be reported as zero impact; backfill cursor resumes; extractor-version changes mark stale rows; conservative fallback includes only the unresolved category. |
| JSON artifact codec | Round-trip C, inferred prototype, CFG, High CFG, DFG/SSA arrays, mappings, locals, globals, and source metadata; reject unsupported schema/architecture/digest; ensure no process-local pointer/address data is serialized. Test compressed and uncompressed envelope handling if both are supported. |
| SQLite durability | Schema creation/migration, full-width address keys, WAL/busy behavior, two-reader/one-writer access, interrupted replacement transaction, sidecar corruption diagnostic, and preservation of projection/event-log files. |
| Queue dedup/state machine | Concurrent same-function pending requests coalesce to one row; a running same-function task always permits a pending successor; a newer request updates only the pending successor; distinct fingerprints/generations are fenced; legal and illegal transitions, retry/backoff, cancellation, and stale publication. |
| Lease and pre-append recovery | Crash before event append, after append before projection apply, after apply before gate release, append failure, queue insertion failure, expired lease, process owner replacement, restart recovery-before-release, and concurrent managers. No mutation is appended when its durable queue batch could not be written. |
| Dispatch | Round-robin over available worker lanes, skip busy lane, per-queue and process-wide concurrency caps, priority fairness/aging, no whole-backlog RAM loading, and deterministic order for equal priority. |

Place tests beside the new runtime module under runtime/task_queue/tests/ and artifact/index module tests under their owning runtime module. Register each with the focused runtime test target and CTest. New test/module directories need English README files. Reuse the project’s shared report snapshot workflow only for checked-in Markdown outputs; do not add golden files for behavior better expressed as structured assertions.

### 13.2 Backend integration tests

Use a real project fixture through the project/runtime or RPC integration seam:

1. Decompile one function, close and reopen the project, then verify function/get, decompiler/get, cfg/get, and highPcode/get use the SQLite artifact without a second native decompilation.
2. Verify an explicitly assigned prototype wins over the inferred stored prototype. Remove/reset the explicit prototype and verify the inferred version is returned with an inferred origin.
3. Build a small fixture with two globals of one structure type and a field used through both bases plus an unused third instance. Change one field type and assert only exact field users enqueue; assert there is no fan-out to every structure instance.
4. Start with an untyped global and offset-based loads/stores. Assign a structure type and verify those base-global users are found. Then change only a field and verify field-index queries no longer expand through the global.
5. Change a direct callee’s parameter/return ABI and verify the callee and only the relevant callers are queued; test recursion, tail-call, and unknown indirect-call fallback.
6. Exercise rename, type, enum value, bit-field size, function prototype, type create/update/delete, and instruction override RPCs. Check durable outbox, exact affected count, queue dedup count, source version, and asynchronous stale status.
7. Inject crashes/failures after canonical mutation but before fan-out, after a task claim, during serialization, between artifact and index writes, and after artifact commit but before task acknowledgement. Reopen and verify the invalidation resumes and no incomplete state is reported complete.
8. Race an older decompile with a newer mutation and verify generation compare-and-swap prevents the old result becoming current.
9. Verify migration from an existing project with a disposable projection and no sidecar. Projection recovery remains independent, and first-run index coverage is honest.
10. Use a large synthetic fixture (at least the target scale in the performance environment, approximately 200,000 function rows) to measure reverse-index query time, fan-out insert throughput, peak memory, database bytes per function/dependency, sidecar open/recovery time, and queue UI pagination. Confirm no mutation path decompiles all functions merely to discover dependencies.

Candidate existing locations include [project tests](../runtime/project/tests/project_tests.cppm), [reference tests](../runtime/project/tests/software_model_reference_tests.cppm), [worker pool tests](../runtime/tests/worker_pool_runtime_tests.cppm), [RPC integration tests](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm), and [RPC project tests](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).

### 13.3 Frontend tests

- Extend shared contract validation and [WebviewRpcClient tests](../../re-vscode/webview/tests/rpcClient.test.ts) for pagination, malformed queue rows, stale queue revision, and bounded errors.
- Add pure tests for queue status grouping, elapsed-time rendering, cursor refresh, stable selection, and stale/superseded states.
- Add React tests for empty, loading, running, failed, incomplete coverage, backend offline, pagination, filtering, and task detail. Verify virtualization for large row counts.
- Extend [extension-host tests](../../re-vscode/extension/test/extensionHost.test.ts) and [protocol bridge tests](../../re-vscode/extension/tests/protocolBridge.test.ts) for command registration, RPC forwarding, panel lifecycle, and backend notifications.
- Extend the mock backend contract so it remains replaceable by the real backend; never add production fake queue data.
- Add one focused real-backend integration/E2E flow only where the command-palette-to-panel lifecycle cannot be proven by lower-level tests. Reuse existing real-backend E2E conventions such as [real-backend damage tests](../../re-vscode/e2e/real-backend-damage.test.ts) and type-edit flows. Do not make the complete UI suite the development loop.

## 14. Implementation phases and exit gates

### Phase 0 — Contract and source audit

Inventory all production Task, WorkPriority, worker-pool imports, direct facade decompile calls, cache owners, mutation RPCs, and derived graph readers. Freeze the entity/facet taxonomy, sidecar path, input fingerprint fields, missing-index policy, and RPC pending behavior. Record baseline decompile counts and latency for one function and a representative mutation. Document that current highPcode/get is the DFG-capable endpoint and distinguish it from cfg/get.

**Exit gate:** every decompilation call site and core/service async interface has an owner and migration disposition; no dependency completeness assumption remains undocumented.

### Phase 1 — Runtime sidecar and typed dependency index

Create the versioned sidecar store and transaction API. Implement entity-key normalization, forward/reverse dependency rows, access-site representation, coverage markers, query pagination, and unit tests. Add a source-of-truth mutation outbox/replay design. Keep the old behavior behind the existing path until the index can certify coverage.

**Exit gate:** exact field tests pass; reverse lookup uses declared indexes; incomplete coverage is detectable; a failed replacement transaction leaves the old complete rows.

### Phase 2 — Artifact JSON persistence and read path

Serialize the portable decompilation/generated artifact envelope, store CFG/High CFG/DFG JSON, persist inferred signatures, validate fingerprints/schema, and atomically publish artifacts and dependency rows. Add reopen tests. Change function metadata, source generation, prototype edits, and graph/source RPC reads to use the durable store. Remove duplicate full-payload LRU/signature maps only after all consumers are migrated.

**Exit gate:** repeated reads and project reopen prove zero additional native decompilations for a matching artifact; schema mismatch/cold miss has explicit behavior.

### Phase 3 — Durable runtime queue

Implement queue registry, durable task rows, unique active dedup keys, claims/leases, retries, task history, per-queue concurrency, process-wide cap, round-robin dispatcher, and runtime telemetry. Make decompilation the first handler. Test crash recovery and stale generations before changing mutation RPC semantics.

**Exit gate:** claim and publication survive process restart; same-function pending requests coalesce while running work retains a pending successor; an older result cannot replace newer output.

### Phase 4 — Mutation fan-out and completeness backfill

Connect the pre-append commit hook to exact dependency queries and bounded durable queue insertion. Hold tasks behind a per-batch dispatch gate until event/projection outcomes are known; recover stranded gates after log replay. Persist process-local semantic overrides or task inputs. Add resumable initial coverage/backfill and conservative incomplete-index handling.

**Exit gate:** all mutation families have an impact policy; every committed relevant event has refresh work enqueued before its log append; failed queue writes prevent the event append; crash recovery releases gated work only after projection recovery; cold projects cannot report a false zero-impact result.

### Phase 5 — Move task/async contracts into runtime

Refactor ProjectSession, ProjectFacade, decompiler, decoder, analyzers, function ID, debugger/trace adapters, and service imports. Runtime owns durable and transient scheduling. Remove task/future/worker concepts from core/service interfaces, update CMake module dependencies, and retain synchronous service unit-test entry points.

**Exit gate:** source search finds no Task, WorkPriority, or runtime worker-pool dependency in core/services; runtime tests prove behavior remains responsive and bounded.

### Phase 6 — Queue RPC and frontend

Publish typed queue/dependency APIs, extension-host bridge, command contribution, and a dedicated virtualized React panel. Add backend-offline, incomplete-coverage, retry, stale, and multi-project states. Instrument polling and queue actions.

**Exit gate:** Ctrl+Shift+P → **ReCode: Show Task Queue** opens live queue state, follows pagination, and navigates to a selected function without fabricated data.

### Phase 7 — Large-project and recovery validation

Run focused backend/frontend tests, crash injection, multi-process queue claims, sidecar migration, and 200k-function benchmarks. Tune payload compression, indexes, batching, and polling from measurements. Document schema/format upgrades, database backup/recovery, and queue retention.

**Exit gate:** measured targeted invalidation is proportional to dependency hits and fan-out; memory is bounded independently of total backlog; no failure path reports stale output as complete.

## 15. Risks, open decisions, and mitigations

| Risk or unresolved point | Why it matters | Recommended handling |
|---|---|---|
| Index is incomplete on existing projects | A missing row can silently omit a dependent function. | Persist coverage, bootstrap cheaply, expose uncertainty, and use a bounded conservative fallback until coverage is certified. |
| Field identities are unstable or missing in imported descriptors | Matching field names or ordinal positions can break after rename/reorder. | Prefer stable DataTypeField.id; define deterministic legacy synthesis plus migration and mark layout-sensitive keys stale. Never key only by field spelling. |
| Pointer alias and offset analysis is imprecise | A load may not map to a unique global or field. | Persist access provenance/confidence and unresolved buckets. Use low-P-Code, type context, and reference facts together; never claim exactness for unresolved aliases. |
| Layout changes affect more than one field | A size/offset change can shift later members or alter pointer arithmetic. | Classify mutation facets; query type-layout consumers and changed field ranges for layout edits, while keeping rename-only field queries exact. |
| Enum constants become raw literals | Value changes may have no stable symbol reference in compiled code. | Record enum associations while type/decompiler evidence exists. If absent, keep uncertainty explicit and define a limited typed-constant fallback rather than scanning every function. |
| Prototype change reaches callers | Refreshing only the callee leaves call expressions or ABI assumptions stale. | Persist call-site/callee edges and separate parameter-name facets from ABI/value facets; handle recursion and indirect calls with a visited set. |
| Project revision changes during a long job | An old result can publish after a mutation. | Capture a versioned immutable input/fingerprint and compare-and-swap before atomic publication. Retain a successor generation for newer input. |
| Event log and sidecar are separate databases/files | A post-append queue insert can be skipped by a crash; a pre-append worker can read the old projection. | Insert gated tasks before append, hold gates until projection visibility, release on append failure as redundant work, recover the projection before releasing abandoned gates, and reject the mutation when queue persistence fails. |
| Process-local name/type overlays disappear on crash | A durable job could replay using inputs that no longer exist. | Promote semantic edits to durable project events or persist immutable override versions before enqueue. |
| Queue DB is mistaken for a disposable projection | Existing projection recovery may delete/recreate its own file. | Use a distinct filename, application ID, schema migration and error path; never route the queue through projection reset logic. |
| SQLite writes contend under large fan-out | 200k affected rows can hold the writer too long. | Stream keyset pages, insert in bounded transactions with resumable cursor checkpoints, and keep WAL write lock out of native work. |
| Multiple VS Code instances open one project | Duplicate claims or stale writer state are possible. | Atomic claim/lease, owner token, expiration, busy timeout, generation checks, and multi-process integration tests. |
| Exactly-once execution is promised incorrectly | A crash can happen after computation but before acknowledgement. | Specify at-least-once execution, idempotent output commit, unique active keys, and durable history. |
| Sidecar size grows with graphs and source maps | High-P-Code, provenance, C source, and mappings can be large. | Store one current artifact, normalize shared data, benchmark zstd with JSON, avoid duplicated caches, track bytes, and define safe pruning of superseded payloads. Do not prune current dependencies/artifacts required for correctness. |
| More workers may not mean more throughput | The current native decompiler has a process-wide mutex at a sensitive boundary. | Measure actual native overlap; set safe effective concurrency, make queue lane capacity independent, and do not promise parallel speedup until that lock is addressed safely. |
| Queue fairness/starvation | Interactive tasks could permanently delay background reindexing or vice versa. | Preserve deterministic round-robin and priority but include aging/weighted fairness, queue limits, and wait-time telemetry. |
| Synchronous service migration is broad | Analyzer, debugger, decoder, and trace contracts also expose task-like APIs. | Audit all listed interfaces, move runtime execution adapters in phases, distinguish durable heavy jobs from transient debugger commands, and use compile-time dependency checks. |
| Source files and SQLite artifact disagree after crash | A generated file may be old while the database is current, or vice versa. | Treat files as materialized output; version them by artifact generation, write temp+rename after database commit, and reconcile on reopen. Expose pending publication state. |
| RPC/API compatibility | Current clients expect completed source and mutation file lists. | Add fields/statuses compatibly where possible; define pending responses before implementation; update mock and real contract tests together. |
| Invalidation is broader than needed | Recompiling all dependents for name/comment changes still wastes native time. | Store dependency facets and classify work as source-only versus native recompile. Ship correct targeted recompile first, then optimize render-only changes using stored graphs. |
| Disk full, permissions, schema mismatch, corruption | Queue writes are required for mutation safety. | Fail mutations clearly or mark them committed-with-durable-outbox-pending; never return fully refreshed. Preserve/quarantine the sidecar, give recovery guidance, and reconcile from authoritative events when possible. |
| UI snapshots overwhelm RPC or memory | Queue size may itself be hundreds of thousands of tasks. | Keep list/status separate, use keyset pagination and virtualized rendering, filter server-side, poll only while visible, and do not send task payloads/source/graph JSON. |

Decisions to settle at Phase 0 are: exact sidecar path, whether JSON is compressed from the first schema version, queue task history retention, API behavior on cold graph reads, which semantic overlays must become durable, and whether the first implementation supports multiple backend processes consuming one project queue. Recommended defaults are ProjectConfig::directory/runtime.sqlite, versioned JSON with a codec field, current artifact plus bounded terminal task history, one durable process lease per claimed task, and explicit pending status for cold reads.

## 16. Performance and operational acceptance

Report actual measurements rather than unsupported timing promises. At minimum record:

- Dependency rows and access sites per function, DB bytes per function, JSON bytes per artifact before/after compression, and index build throughput.
- Reverse lookup latency for zero, small, and large match sets, including exact field and base-global queries.
- Fan-out insertion time and SQLite writer-lock duration at 200k affected functions; peak memory must not grow as if all task payloads/results were loaded at once.
- Queue claim/dispatch overhead, queue delay, effective native concurrent decompilations, retry overhead, and fairness under mixed priorities.
- Artifact JSON encode/decode time, read-cache hit behavior, source publication cost, and reopen/recovery time.
- Frontend status/list RPC volume, polling overhead, rendering time for a large page, and bounded memory while paging.

Correctness acceptance is stricter than speed: once coverage is complete, targeted entity queries must use reverse indexes; the field-only fixture must exclude nonusers and unrelated instances; task count must equal impacted unique function/fingerprint pairs; the database must not claim a generation complete until its artifact, dependency rows, and required source materialization are current.

## 17. Source reference index

This list complements inline links and provides the main investigation entry points for implementation.

### Backend model, storage, and runtime

- [ProjectConfig and sidecar ownership](../runtime/project/project_config.cppm), [ProjectSession](../runtime/project/project_session.cppm), [RuntimeCore](../runtime/project/runtime_core.cppm), and [ProjectManager](../runtime/project/project_manager.cppm).
- [Core operation/task contract](../core/contracts/operation.cppm), [decompiler contract](../core/contracts/decompiler.cppm), [analyzer contract](../core/contracts/analyzer.cppm), [decoder contract](../core/contracts/pcode_decoder.cppm), [function ID contract](../core/contracts/function_id.cppm), [debugger contract](../core/contracts/debugger.cppm), [trace contracts](../core/contracts/trace_recorder.cppm) and [trace analysis](../core/contracts/trace_analysis.cppm).
- [Worker pool](../runtime/workers/worker_pool.cppm), [worker docs](../runtime/workers/README.md), [runtime tests](../runtime/tests/worker_pool_runtime_tests.cppm), and [runtime CMake](../runtime/CMakeLists.txt).
- [SQLite connection](../runtime/storage/sqlite_connection.cppm), [projection store](../runtime/storage/sqlite_projection_store.cppm), [reference schema](../runtime/storage/reference_projection.cppm), [reference query](../runtime/storage/sqlite_reference_query.cppm), [entity query](../runtime/storage/sqlite_entity_query.cppm), [storage README](../runtime/storage/README.md), and [event/projection design](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md).
- [Function model](../core/domain/function.cppm), [symbol model](../core/domain/symbol.cppm), [data-type model](../core/domain/data_type.cppm), [signature model](../core/domain/function_signature.cppm), [reference model](../core/domain/reference.cppm), and [decompilation artifact model](../core/domain/decompilation.cppm).

### Decompiler and RPC

- [Decompiler service](../services/decompiler/decompiler_service.cppm), [service docs](../services/decompiler/README.md), [High P-Code/DFG/CFG guide](../services/decompiler/HIGH_PCODE_DFG_CFG.md), [decompiler implementation](../services/decompiler/src/decompiler_impl.cppm), and [service provider tests](../services/decompiler/tests/decompiler_service_provider_tests.cppm).
- [Function RPC](../runtime/rpc/service/functions.cppm), [backend RPC dispatcher/metadata](../runtime/rpc/backend_service.cppm), [source RPC/artifact access](../runtime/rpc/service/backend_source_rpc.cppm), [generated artifact DTO](../runtime/rpc/service/source/generated_function_artifact.cppm), [generated artifact repository](../runtime/rpc/service/source/generated_source_repository.cppm), [mutation handlers](../runtime/rpc/service/source/mutations.cppm), [type RPC](../runtime/rpc/service/types.cppm), [protocol method registry](../runtime/rpc/protocol/methods.cppm), and [RPC API reference](../runtime/rpc/API.md).
- [RPC unit tests](../runtime/rpc/tests/unit/), [backend integration tests](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm), and [project RPC integration tests](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).
- [Adjacent isolated global DFG proposal](./global-dfg/RECODE_GLOBAL_ISOLATED_DFG_DESIGN.md), explicitly treated as future design rather than current implementation.

### Frontend and shared boundary

- [Shared RPC contracts](../../re-vscode/contracts/src/index.ts), [extension activation/commands](../../re-vscode/extension/src/extension.ts), [extension contributions](../../re-vscode/extension/package.json), [analysis panel provider](../../re-vscode/extension/src/analysisPanels.ts), [protocol bridge](../../re-vscode/extension/src/protocolBridge.ts), [frontend RPC client](../../re-vscode/extension/src/backendClient.ts), and [telemetry bridge](../../re-vscode/extension/src/telemetry.ts).
- [Webview RPC client](../../re-vscode/webview/src/lib/rpcClient.ts), [shared app state](../../re-vscode/webview/src/state/store.ts), [App component](../../re-vscode/webview/src/components/App.tsx), [CFG viewer](../../re-vscode/webview/src/components/CfgViewer.tsx), [DFG viewer](../../re-vscode/webview/src/components/DfgViewer.tsx), [webview RPC tests](../../re-vscode/webview/tests/rpcClient.test.ts), [store tests](../../re-vscode/webview/tests/store.test.ts), [extension-host tests](../../re-vscode/extension/test/extensionHost.test.ts), and [protocol-bridge tests](../../re-vscode/extension/tests/protocolBridge.test.ts).

## 18. Validation expectations for the future implementation

This planning task does not implement or run the future feature’s tests. During the later implementation, follow the repository’s focused validation rules: build the changed runtime/decompiler/RPC targets and run the unit and integration tests listed above; run focused frontend unit/type checks and one smallest useful real-backend panel flow; inspect CTest registration and the final diff; do not substitute a full-project build or test suite for targeted validation.

Before merging the future feature, update runtime, storage, RPC, decompiler, and frontend documentation. Every new C++ module directory must have its own README. Every changed runtime boundary must include structured telemetry and context propagation. Keep new environment variables out of the design unless a real configuration requirement justifies them; if one is added during implementation, document it in the root environment-variable table.
