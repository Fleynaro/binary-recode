# Fast GZF Migration Implementation Plan

## Task Statement

Analyze the [previous GTA5 bottleneck report](2026-10-27_16-04-05_investigate-gta5-migration-bottlenecks.md) against current migration source and produce a detailed, actionable plan for the fastest correct implementation. Consider parallel transformation, bounded caches, SQL batches, batch events and reducers, direct streaming into the ordinary event log and canonical SQLite projection, and improvements or replacements for the temporary source SQLite index. Find redundant passes, N+1 queries, linear lookup loops, and potential quadratic work. Evaluate temporary synchronous OFF and other bulk-load settings with recovery and durability requirements. Describe alternative implementations and practical experiments when measurement is needed to select one.

Migration must end with the same normalized entities, event history, object storage, SQLite query paths, task queue, listing, and generated-source behavior as ordinary analysis. No migration-only durable tables or separate post-migration runtime model are allowed. Every supported entity must retain its meaning; performance gains must not be achieved by silently dropping source facts.

This deliverable is the implementation plan and its source/query-plan evidence. The proposed implementation and comparative migration runs are explicitly future work. No product code was changed during this planning task.

## Recommended Design

Implement a bounded pipeline that converts native GZF records into provider-neutral typed batches and streams them to the ordinary project event coordinator. Use one ordered project writer, reusable worker pools for CPU preparation, the existing canonical reducers, and SQLite as the final query store. Remove production NDJSON staging. Preserve the temporary expanded Ghidra database because its B-trees require random access and expansion already takes only about 2.4 seconds.

Before changing serialization or replacing the source index, fix three confirmed sources of avoidable complexity: an unindexed function query during listing rank maintenance, project-wide chunk cleanup for every chunk, and repeated copies of a growing scope set. Also replace per-namespace receiver-type table scans and eliminate full instruction decoding merely to count listing rows.

The initial implementation should preserve existing individual domain events and existing listing/reference batch events. The physical event store already batches up to 16,384 envelopes. Introduce a new generic domain batch event only if profiling after these fixes shows that per-entity envelopes remain a material cost. A different event schema is a more invasive correctness change than a bulk reducer.

### Target pipeline

~~~mermaid
flowchart TD
    A["Validate archive and reserve fresh destination"] --> B["Expand GZF to temporary disk-backed GBF"]
    B --> C["Prepare compact relationship metadata and primary input"]
    C --> D["Create ordinary project; keep generation gated"]
    C --> E["Read source tables in dependency order"]
    E --> F["Reusable workers: source record to typed canonical facts"]
    F --> Q["Byte-bounded ordered queue with backpressure"]
    Q --> G["Prepare ordinary event batches and immutable objects"]
    G --> H["Append ordered event frame"]
    H --> I["Single SQLite writer: canonical batch reducers"]
    I --> J["Publish checkpoint and bounded invalidations"]
    J --> K["Finalize rank/search indexes and validate coverage"]
    K --> L["Publish completed project and seed up to 500 generation tasks"]
~~~

Parallelism is between independent preparation stages and across records inside bounded batches. Multiple writers competing for one SQLite file are not the proposed optimization. SQLite supports one simultaneous write transaction; CPU preparation can be parallel without competing database writers. [SQLite transaction documentation](https://www.sqlite.org/lang_transaction.html)

## Baseline and Corrections to the Earlier Report

The interrupted GTA5 run is an incomplete baseline. It cannot establish completed migration time, cold-open latency, or post-import correctness.

| Observed value | Interpretation |
|---|---|
| 226,845,847-byte GZF to 738,213,888-byte source database in about 2.419 s | DEFLATE expansion is a small measured component. |
| Source index: 22 tables, 1,281,567 rows, about 45.48 s | Relevant, but not enough to explain the entire run. |
| Instructions: 6,382,139 rows, about 74.034 s | Existing native decode is already parallel. |
| Functions: 169,884 rows, about 240.870 s | Transform time was about 240,007.7 ms; emission only 664.4 ms. |
| Snapshot: 16,524,698 records, 8,524,046,333 bytes | More than 17 GB of logical write-plus-read traffic before parsing costs, without counting source DB and final projection. Physical disk traffic may differ because of OS caching. |
| Mixed 16,384-event batch: about 453.455 s append-to-publish | Includes about 430.002 s to the SQLite warning boundary and another 23.453 s to publication. |
| Function-only 16,384-event batch: about 65.065 s append-to-publish | Bulk insertion alone has not removed expensive derived work. |
| Event-log revision 65,961; published projection revision 49,577 at stop | One 16,384-event gap; migration was not complete. |
| Backend samples about 716-893 MB | Sampled values, not a verified memory high-water mark. |

Stage spans overlap. Do not add their durations or assign an entire coarse interval to SQL.

Current code confirms several optimizations already exist:

- Source SQLite uses journal_mode OFF, synchronous OFF, a 64 MiB cache, disk-backed temporary sorting, deferred secondary-index creation, and prepared source lookups. See [source-index initialization](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3909) and [finish_writes](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3295).
- Source rows have indexes for table/key, table/row order, parent/row order, and function parameters. Adding a generic source-key index is not new work.
- Functions, types, symbols, data objects, type memberships, history, and FTS already have batch paths in [persist_batch](../runtime/storage/sqlite_projection_store.cppm#L1104). Function fields and history preparation also have parallel paths.
- Instruction extraction uses isolated Sleigh workers; function extraction already uses worker-local read-only SQLite connections. [Extractor workers](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L397)
- The importer currently promotes strings into DataObject events and references into AnalyzerReferenceSetPart events. [Promotion dispatch](../runtime/project/project_session.cppm#L639), [canonical import dispatch](../runtime/project/project_session.cppm#L2455). The earlier port-status wording about unsupported strings/references is stale.
- Bookmarks follow a different inspected path: RPC accumulates a JsonValue array and later assigns listing_state_.bookmarks. That is not the same canonical importer path. Its persistence/reopen semantics must be checked before calling bookmark migration complete. [Bookmark accumulation](../runtime/rpc/backend_service.cppm#L2596), [assignment](../runtime/rpc/backend_service.cppm#L2797)
- In persistent mode, software-model chunk apply does not rebuild every core::Instruction. It still loads the chunk, visits every record, checks snapshot extensions, erases legacy point entries, and updates ownership. The repeated work is real, but it is narrower than a second full instruction promotion. [Chunk apply](../runtime/projections/software_model_projection.cppm#L3720)
- events.log append currently reports stream_flush_only. The previous report's use of “durable” must not be read as a verified device/power-loss flush guarantee. Objects also use a stream flush in the inspected write path. [Log flush](../runtime/event_store/append_only_log.cppm#L507), [object write](../runtime/storage/objects/object_store.cppm#L943)

## Confirmed Findings and Complexity

Notation: F = functions, I = instructions, T = types, U = distinct namespaces needing receiver resolution, C = listing chunks, S = affected 16 KiB address scopes, B = bounded event batches, P_f = parameters of one function. Complexity refers to actual inspected access patterns, not a measured share of wall time.

### F01. Full function-table scan for each rank scope

[rebuild_listing_scope_row_count](../runtime/storage/sqlite_projection_store.cppm#L2438) executes:

    SELECT CAST(entry_address AS TEXT),COUNT(*)
    FROM functions
    WHERE space=? AND entry_address BETWEEN ? AND ?
    GROUP BY entry_address ORDER BY entry_address;

The current schema creates functions_by_name but no index on functions(space,entry_address). [Schema](../runtime/storage/sqlite_projection_store.cppm#L402), [index definitions](../runtime/storage/sqlite_projection_store.cppm#L568)

An isolated SQLite 3.50.4 diagnostic reproducing these declarations returned:

    current: SCAN functions
             USE TEMP B-TREE FOR GROUP BY
    with proposed index:
             SEARCH functions USING COVERING INDEX functions_by_space_entry
             (space=? AND entry_address>? AND entry_address<?)

This is schema-level evidence, not a benchmark against the backend's packaged SQLite or the GTA5 database.

**Current growth:** O(S * F) row visits for one dirty-scope drain, with further repetitions as functions/symbols arrive in later batches.

**Implementation:** Add the ordinary projection index functions(space,entry_address). Alternatively use the already indexed function_current_by_entry table if its current-row, space, unsigned-address, and duplicate-entry semantics are proven identical. Prefer the simple index first. Use query plans on the real projection to choose the final path.

**Expected benefit and costs:** Removes unrelated functions from each scope query. At 200,000 functions, estimated extra index storage is roughly 5-12 MiB, dependent on SQLite pages/keys; measure dbstat/page counts. No project-sized RAM index. Do not claim a wall-time multiplier before measuring.

### F02. Rank counting fully decodes instructions

[Rank reconstruction](../runtime/storage/sqlite_projection_store.cppm#L2499) constructs a fresh SqliteListingQuery for each dirty scope and calls visit_scope_records. That visitor calls decode_record for every effective record. [Visitor](../runtime/storage/sqlite_listing_query.cppm#L408), [decode_record](../runtime/storage/sqlite_listing_query.cppm#L2062). The rank code needs addresses and lengths, yet it promotes full snapshot payloads into instructions.

**Current growth:** O(I_scope * payload size), object reads and allocations for every recomputation. Fresh per-scope query objects do not preserve a useful local decoded cache across rank calls.

**Implementation:** Add a common effective-boundary visitor that uses the same publication, candidate, overlay, deletion, and precedence rules but yields address/length/candidate metadata without mnemonic, operand, p-code, or full snapshot promotion. Use it for rank computation. Do not substitute raw entry_count: overlays, alternatives, unknown gaps, headers, and symbol/data rows affect exact counts.

**Further improvement:** Distinguish dirty instruction coverage from dirty headers/symbols. A function rename that does not change entry/count should not trigger instruction re-decoding or a full rank rebuild. Keep exact global scrollbar semantics.

### F03. Project-wide orphan deletion runs per chunk

[persist_listing_chunk_event](../runtime/storage/sqlite_projection_store.cppm#L3682) executes for each chunk:

    DELETE FROM listing_chunks WHERE project_id=? AND publication_id NOT IN
      (SELECT publication_id FROM listing_active_publications WHERE project_id=?);

**Current growth:** Repeated O(C) project work can approach O(C squared) across publications, regardless of lookup indexing.

**Implementation:** Capture superseded publication IDs before replacing their exact active-scope bindings; delete only those candidates after all statements in the ordered batch, with a NOT EXISTS guard against remaining active uses. Deduplicate a bounded batch set of retired IDs. Prefer an indexed lookup on existing listing_chunks/listing_active_publications keys. New inserts should not need a global orphan search.

**Invariants:** Several scopes may share a publication; never delete an object reference still active elsewhere. A replacement followed by a re-publication in the same batch must follow event sequence. Physical object GC remains separate from logical manifest deletion.

### F04. Repeated copying of a growing ownership set

[apply_listing_chunk_locked](../runtime/projections/software_model_projection.cppm#L3818) copies the entire existing set of scope starts for one owner, inserts one scope, then replaces the map row. [ChangeJournal](../runtime/projections/software_model_projection.cppm#L2898) retains previous nodes until commit. [listing_chunk_scopes](../runtime/projections/software_model_projection.cppm#L2832) is an actual caller-facing ownership enumeration used for invalidation, so its semantics cannot simply be removed.

**Current growth:** For C same-owner publications, cumulative set copying is O(C squared). The undo journal retains the old independently copied sets within a batch. Illustratively, 4,096 cumulative sets contain about 8.4 million tree nodes; at an estimated 40-64 bytes/node this alone is about 320-512 MiB, excluding allocator overhead. This is an estimate, not a measured allocation count.

**Implementation:** Journal individual membership insertions/removals using existing node-handle undo helpers or a small purpose-specific undo record. Copy only the changed member, preserve rollback, and keep a stable parent container for captured references. For durable queries, consider a bounded/paginated SQLite ownership query; do not change detached-model behavior accidentally.

**Target growth:** O(C log C) total membership updates and O(number of changed memberships) journal retention, rather than retaining a prior full set per event.

### F05. Implicit receiver resolution scans two complete type tables

[member_receiver_pointer_type](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L6480) scans Composite Data Types and then Pointers for each uncached qualified thiscall namespace. Receiver caches are worker-local and share an entry limit with other path caches. Cached negative/ambiguous results help only after a lookup on that reader.

**Current growth:** O(sum of uncached namespaces per worker * (T_composites + T_pointers)), with JSON parsing of the scanned rows. This can become quadratic when the number of namespaces grows with type count.

**Implementation:** During the existing type metadata pass, construct qualified-class -> unique type and (referenced type,category) -> unique pointer lookups. Store ambiguity as an explicit state. Build once and share immutable data with workers; use a byte cap and indexed spill for oversized catalogs. Preserve category matching, duplicate ambiguity, negative results, and the rule that only a matching thiscall gets an implicit receiver.

**Target:** One O(T) preparation pass and O(1) expected or O(log T) lookup per function. Measure its actual share of the 240-second function stage.

### F06. Namespace/category paths repeatedly walk parent chains

[Namespace resolver](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L7687) and [category resolver](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L6073) cache only the requested completed path. They query each ancestor separately. Worker-local bounded caches duplicate resolution; when caps are reached, new keys repeatedly fall back.

**Current growth:** O(U * depth) indexed lookups per reader; not automatically O(F squared). Long repeated parent chains and cache saturation amplify cost.

**Implementation:** Memoize intermediate parents during one cycle-checked traversal, share immutable resolved paths for namespace/category metadata, and retain explicit negative results. Use an iterative graph resolver with unseen/visiting/resolved states. Namespace canonicalization must retain PDB-root/anonymous-category behavior and depth/cycle diagnostics.

### F07. Indexed child lookups still create per-owner work

[for_each_function_parameter_record](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3820) seeks parameters for one owner; [type child lookup](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3780) does similarly for components, enum values, and function parameters. The complete empty-owner cache already avoids many empty function seeks.

The diagnostic confirmed source key and parent queries use indexes. Parameter selection on the empty reproduced schema chose the generic parent index, not its partial parameter index; real statistics and distribution must be inspected before forcing an index.

**Implementation:** Fetch children for the bounded parent batch with one ordered set query or a merge traversal, then expose per-parent spans to transforms. Reuse parent/type identity metadata. Preserve source ordinal/tie ordering, signed-key aliases, and all child rows.

**Target:** O(number of parents + matching children) row processing, with bounded batch seeks. Embedded indexed N+1 does not carry network latency, so measure before replacing a satisfactory seek path.

### F08. Whole normalized JSONL staging duplicates conversions and I/O

[RPC snapshot writer](../runtime/rpc/backend_service.cppm#L2537) wraps every payload in another JSON object; [prepare_migration_entity](../runtime/project/project_session.cppm#L600) later parses the full envelope and payload DOM, including source provenance arrays not required for canonical promotion.

**Implementation:** Feed owned batches directly into project import; initially parse provider JSON once from the existing callback, then replace that hot boundary with a provider-neutral typed variant. Keep JSON as the existing durable event representation where required. Removing a transient JSON transport does not require changing event encoding.

**Savings:** Removes the measured 8.524 GB intermediate file and its write/read pass in this run. No promise that all extraction time disappears: native field JSON and canonical event serialization remain until separately addressed.

### F09. File and memory bytes pass through large hexadecimal JSON

[Primary file acceptance](../runtime/rpc/backend_service.cppm#L2572) reads original_bytes_hex into a temporary executable. Source staging also stores original/modified FileBytes and initialized memory BLOBs. [Index schema](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L3915)

**Implementation:** Use the ordinary artifact/object byte sink in bounded segments (for example 1 MiB) and stream the primary input digest. Avoid whole-file hex strings. Preserve both original executable bytes and saved modified memory/overlay facts using existing input/memory contracts. The expanded GBF remains on disk.

**Resource effect:** Hex needs two text characters per byte before JSON overhead. Removing that transport avoids a large largest-record allocation; still measure the lower-level chained-buffer decoder, which can return one large source record.

### F10. Rank work repeats across entity-family batches

[Dirty-scope triggers](../runtime/storage/sqlite_projection_store.cppm#L414) enqueue scopes for functions, symbols, instructions, and publications; [persist_batch](../runtime/storage/sqlite_projection_store.cppm#L1863) drains them before each commit. Instruction, function, then symbol phases can recompute the same scope several times. Even name-only updates enqueue scope work.

**Implementation:** First fix F01/F02 and tighten triggers to rank-relevant column changes. For a fresh project build, accumulate the existing canonical dirty-scope work and finalize it once in bounded pages before readiness. Use the existing rank-ready/backfill state, with explicit incomplete-state behavior; never expose a stale exact scrollbar as ready. Ordinary live edits still update affected counts atomically.

### F11. Active object-manifest hashing materializes all publications per changed batch

[current_object_manifest_identity](../runtime/storage/sqlite_projection_store.cppm#L3371) queries all active publications, materializes rows, builds a full canonical string, and hashes it. [Batch use](../runtime/storage/sqlite_projection_store.cppm#L1898)

**Current growth:** O(C) memory/work per manifest-changing batch; repeated batches add repeated project scans. Existing-project validation also calls this path.

**Implementation:** As an immediate bound, stream the SQL cursor into SHA-256 instead of one string; this bounds RAM but does not remove O(C) work. For final scalability, maintain canonical per-scope/bucket digests and a small deterministic tree/root updated only for changed bindings. This is a generic projection integrity index, not migration data. It requires resolver/version changes, replay tests, and a documented trust model; do not replace the current digest with an ad hoc XOR or silently weaken object checks.

### F12. The larger projection cache is set and restored per batch

[MigrationProjectionCacheRestore use](../runtime/storage/sqlite_projection_store.cppm#L1240) changes cache policy during persist_batch and restores it after commit. This can discard hot pages between consecutive migration batches and repeatedly reconfigure the connection.

**Implementation:** Scope a bounded bulk-build cache policy to the entire exclusive build session, then restore normal settings on completion/error. Test cancellation and exception paths. Capture SQLite cache hit/miss/spill/write counters; a configured cap is not evidence of actual residency.

### F13. Several parallel pools already exist, but phases remain barriers

Source workers, snapshot-normalization workers, event-field decoding, and history preparation each have their own execution setup. Some projection preparation launches threads per batch. [Normalization pool](../runtime/project/project_session.cppm#L693), [event-field preparation](../runtime/storage/sqlite_projection_store.cppm#L1365), [history preparation](../runtime/storage/sqlite_projection_store.cppm#L1584)

**Implementation:** Reuse one import-scoped worker scheduler with explicit CPU permits and byte-bounded work. Overlap source conversion for batch n+1 with canonical write/reduce for batch n. Do not overlap independent 15/16/16-worker pools without a shared cap.

### F14. Metadata-only output is still normalized and progress can count skips

The importer increments unsupported counts for families outside its dispatch, while pending progress counts can still advance. [Unsupported dispatch](../runtime/project/project_session.cppm#L2469). Opaque database_record/reference_storage families are emitted although they have no equivalent canonical entity.

**Implementation:** Define a required capability/mapping matrix. Do not emit raw auxiliary rows as successful entity migrations when only their relationships are needed. Normalize manager metadata directly into real entities once. Persist every fact that has a core representation, report unsupported facts explicitly, and reject missing required families. A speed improvement caused by importing less data fails acceptance.

### F15. Small repeated work and correctness issues worth addressing after the large costs

- Input digest and decoder fingerprint are recomputed for each instruction scope although invariant for the import. Hoist them. [Scope flush](../runtime/project/project_session.cppm#L2242)
- Parameters are sorted in source extraction and sorted again during function promotion. Preserve a validated ordered contract and avoid the redundant sort when safe. O(P_f log P_f), usually small, not a project-wide quadratic claim.
- Canonical function promotion parses parameter facts only inside the return_type_id branch. Verify the case of saved parameters with an unknown/default return type; do not invent void to make it pass. [Function promotion](../runtime/project/project_session.cppm#L200)
- Source snapshot identity is currently based on file size/mtime. For streaming retry/deduplication, derive a real content identity while reading/unpacking and a real primary-input digest while writing its bytes; do not add another full scan just to hash them. [Source identity](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm#L8234)
- Event envelopes are sorted in multiple bounded consumers; use an already-ordered fast path after verifying sequence monotonicity, keeping the existing general path for idempotent mixed appends. O(B log B) here is not the main scalability defect.
- Event-store idempotency and batch-allocation growth remain measurement items. The earlier H12 has insufficient evidence to justify redesigning event identity before profiling.

## Repeated-Pass Inventory

| Pass or duplication | Keep, combine, or remove |
|---|---|
| GZF validation and DEFLATE expansion to GBF | Keep integrity checks. Reuse validated inspection. Preserve disk random access. |
| Source manager-table staging | Keep initially; narrow typed data and improve joins before replacing the whole index. |
| FROM-reference counting and later extraction | Current reference-set parts require total count. Keep until a versioned completion/count contract or compact counted spool replaces it. Progress alone does not justify a full pass. |
| String classification preflight, then Data extraction | Combine classification/counting with the actual Data pass if totals can remain unknown until family end; otherwise reuse compact classification metadata. |
| Type-file grouping prepass, datatype lookup pass, later type materialization | Combine compact metadata creation where possible. Header sharding depends on group cardinality; do not remove this dependency without an equivalent deterministic grouping strategy. |
| Namespace/category ancestors per function/type | Resolve unique nodes once, preserve cycle detection. |
| Receiver Composite/Pointers scans per namespace/worker | Replace with shared typed lookup; F05. |
| Source raw fields -> JSON payload -> NDJSON -> DOM -> core model | Remove NDJSON; then remove provider JSON from the hot path with typed batches. |
| core::Instruction -> snapshot fields -> chunk encode -> load -> snapshot fields | Prepare once per bounded chunk; use shared canonical validation and bounded prepared-view reuse, retaining verification during replay. |
| Chunk decode for SQLite, rank, and model apply | Keep one verified immutable chunk view per in-flight batch; rank needs boundaries only; durable model apply needs validated metadata/invalidation. |
| Dirty rank rebuild after each family batch | Defer only fresh-build derived maintenance; finalize once before readiness. |
| Whole active manifest fingerprint per chunk batch | Incremental generic integrity root; F11. |
| Per-chunk global orphan cleanup | Target retired IDs; F03. |
| Per-chunk cumulative set copy | Membership journal; F04. |
| Full source-tree/decompilation setup before import | Bootstrap only required metadata/input; keep task gate closed; seed limited queue after finalization. |


## Implementation Steps

All steps below are planned. A checked-in plan is not evidence that any optimization has been implemented or benchmarked.

### P0. Establish correctness and measurable stage boundaries

- [ ] Freeze a source-to-core coverage matrix before comparing speeds. Use existing domain contracts for functions/signatures/body ranges, types and members, type files, symbols/globals, strings/data objects, references, comments/bookmarks, memory/input, and other supported facts. List unsupported Ghidra-only metadata separately.
- [ ] Correct stale port-status documentation for strings/references. Trace bookmark save/reopen and map it through the existing bookmark persistence contract; if the core lacks a necessary ordinary entity, document that gap rather than invent a migration table.
- [ ] Record source rows, normalized facts, canonical events/items, projected current rows, and skipped/error counts separately. Multiple events per fact and multiple source rows per fact are legitimate; define the accounting relation for each family.
- [ ] Add stage spans before changes: source raw read, selected-field decode, relationship resolution, typed promotion, chunk assembly/encode/store, event encode/append/flush, SQL row preparation, each reducer, SQL step, FTS, rank scopes/records, manifest hashing, commit, model apply/journal, notification, and finalization.
- [ ] Add per-batch scalar counters: rows/bytes, number of SQL statements/VM steps/full-scan steps/sorts, allocations when available, source lookup hits/misses, receiver table rows visited, scope-set memberships copied, chunk loads/decodes, queued bytes, worker CPU/wait, lock wait/hold, and process peak private bytes/working set.
- [ ] Aggregate telemetry once per bounded batch/family. Progress notifications should be time-throttled (initial trial: 100-250 ms) and coalesced, with mandatory phase transitions/errors. Do not create a span per instruction or every minor progress increment.

Expected cost: small bounded counters and batch spans. Do not repeat the previous 12,963 mostly transport-span trace. Capture stage durations from existing telemetry first; new instrumentation must explain CPU time outside SQL.

### P1. Remove proven complexity defects before replacing infrastructure

Implement F01, F03, and F04 first, then F02 and F10. These changes apply to normal projection/replay, not a GZF-specific durable schema.

1. Add/validate the function entry index or equivalent selective current-function query.
2. Retire only superseded chunk manifests; remove global orphan deletion from the per-chunk loop.
3. Change scope ownership rollback to member updates. Never capture a reference into a parent set that another journal action can destroy; journal parent creation/removal explicitly.
4. Add the effective-boundary visitor shared by rank and listing semantics. It must include sparse overlays, cross-scope instruction coverage, alternative candidates, and hidden/undefined rows.
5. Deduplicate dirty scopes and distinguish boundary changes from header/text-only changes. In fresh-build mode, finalize derived rank in bounded pages once after facts are available.
6. Hoist invariant fingerprints and share one validated chunk view with downstream reducers.

Expected benefit: removes O(S*F), repeated O(C) cleanup, O(C squared) set copying, and unnecessary full instruction promotion. RAM should decrease; the function index adds modest persistent disk. These are stronger first experiments than increasing thread count.

### P2. Make source normalization proportional to data actually joined

Build compact immutable metadata during existing source passes:

| Lookup | Key -> value | Construction and use |
|---|---|---|
| Namespace/category graph | numeric ID -> parent ID, name, path/invalid state | Resolve each unique node once with cycle detection; reuse intermediate results. |
| Receiver class | normalized category/namespace + class name -> unique class ID or ambiguous | One composite-type pass; replace per-namespace table scans. |
| Receiver pointer | referenced type ID + category ID -> unique pointer ID or ambiguous | One pointer pass; preserve the current ambiguity rule. |
| Type identity/display facts | numeric ID -> canonical ID, name, kind, size/fact-state | Extend/reuse existing complete datatype lookup; do not keep full descriptor DOMs merely to answer scalar lookups. |
| Function metadata | function ID -> compact symbol facts and contiguous range/parameter spans | Reuse the existing function cache with typed facts instead of repeated raw JSON arrays. |
| Children for active parent batch | owner ID -> spans of components/enum values/parameters | One selective parent-batch query or sorted merge; release when batch finishes. |

Use ordinary numeric IDs internally where the source schema defines them; preserve signed/unsigned bit-pattern distinctions and canonical IDs at the boundary. Intern repeated strings only inside a byte-budgeted arena. Do not create one unrestricted unordered_map per table or one copy per worker.

Start with the existing source SQLite fallback for metadata exceeding the shared 256 MiB allowance. A complete cache can answer negative lookup without SQL; an incomplete cache must not infer absence. Count both states. Reuse prepared statements and reader connections for the lifetime of the extraction.

One raw Ghidra row may contain many fields. Prefer one selected-field decode per row, producing typed facts with views valid for that batch. Repeated field_value scans and conversions should be measured by row kind. A linear parse of bounded fields is not inherently quadratic; the confirmed receiver-table scan is the first algorithm to replace.

### P3. Remove NDJSON from the production import path

The current [IProjectMigrator callback](../core/contracts/migration.cppm#L107) already supports streaming entities. The architectural blocker is orchestration: [backend_service](../runtime/rpc/backend_service.cppm#L2754) currently creates/opens the project only after extraction has returned its manifest and primary executable.

Implement this in two milestones, then retain one production pipeline:

**Milestone A: direct existing-envelope consumption.** Introduce an import builder/sink in the project layer. Feed existing MigrationEntity objects into it through the callback without writing/reading a file. Validate each JSON payload once and prepare batches while extraction continues. This isolates disk staging removal from the larger typed-contract change. It is a short-lived implementation checkpoint, not a permanent second volume-based path.

**Milestone B: typed common batches.** Replace the hot payload_json envelope with a provider-neutral batch of canonical facts or strongly typed migration DTOs built from existing core types. A batch carries source identity, family, sequence ordinal, owned storage, and progress counters. Ghidra-specific DB rows/types stay inside the GZF provider. Use a versioned source metadata/preamble plus the final manifest. Keep JSON only for explicitly requested diagnostic export or existing durable event payloads.

Bootstrap requirements:

1. Validate source and reserve an empty destination with exclusive build ownership.
2. Expand GBF, build needed metadata, obtain program/ABI metadata, and stream primary original bytes to ordinary artifact storage. Compute source/input digests while reading bytes.
3. Emit a preamble before high-volume facts. It contains validated program identity, primary artifact reference, source content identity, known/unknown family totals, and capabilities. The project can then initialize its ordinary session with decompilation/background generation gated.
4. Avoid the ordinary loader's redundant initial instruction seed during this controlled fresh import. Publish the saved Ghidra instructions once with the normal primary-binary owner and replacement semantics. Do not introduce a second candidate or a migration-only instruction source.
5. Normalize facts in dependency-aware phases: metadata/input; Data needed for named globals; datatype metadata/descriptors and type bindings; functions/signatures; instruction scopes; symbols/data; references and annotations. Exact order must follow core reducer requirements and preserve forward type references. Prefer stable IDs and batch-owned dependency facts over querying partially loaded final tables.
6. Retain the current reference-count pass initially because reference parts require a declared total. Later remove it only with a compatible count-at-completion event contract or a bounded compact reference spool.
7. Commit bounded canonical batches as they arrive. Backpressure stops extraction when the writer is slower.
8. Final manifest validates every required family and seals the source. A short/cancelled stream is an incomplete build, never a completed migration.

Cancellation, producer errors, callback errors, and writer failures must wake all workers and release all queue credits. Avoid holding ProjectSession::mutex_ for an entire multi-minute source scan. The project builder owns writes; short critical sections validate state and publish revisions. Progress must use a thread-safe/coalesced channel, without acquiring the same long-held lock.

Typed batches remove transient serialization without changing the durable events.log format. Do not switch the event log to a new binary library as a hidden part of this optimization.

### P4. Prepare canonical rows once, then reduce in bulk

Keep one common reducer implementation for normal events, replay, and import:

- Decode/validate bounded event input into reusable prepared views before opening the SQLite transaction where possible. Retain lifetimes for every SqliteTextView until SQLite binds it; do not return views into worker arenas that have been recycled.
- Parallelize pure work: field validation, canonical IDs, search/history descriptions, byte conversion, chunk encoding/compression, and row-array preparation.
- Use one SQLite writer, prepared statement reuse, bounded multi-row INSERT/UPSERT, and set-oriented current-row/index updates. Batch sizes must account for SQLite's variable limit and bytes, not only event count.
- Preserve ordering for repeated entity IDs: history records retain every event, current rows reflect the last event in sequence, and reference/chunk replacement semantics are not reordered across dependent events.
- Avoid delete-then-reinsert for unchanged index keys when a selective UPSERT can preserve the same semantics. For a known fresh build, omit deletes only if emptiness/no prior rows is guaranteed by a generic builder invariant. Replay/live replacement must remain correct.
- Prepare affected-function/type/symbol ID sets once; feed the same sets to FTS, rank invalidation, and caches.
- Use a verified prepared chunk view for SQLite flow projection and model apply during immediate commit. During history replay, reconstruct/verify it from the authoritative object. The hint cannot override the event bytes or authorize an unverified object.
- In persistent mode, advance the lightweight software-model checkpoint and directly affected metadata/cache state after successful SQLite commit. Do not rehydrate full function/type/parameter objects only to discard them. Keep full reducer behavior for detached projections and prove equivalence.

The existing flow-reference reducer already does multi-row deletes/inserts, caches address-space IDs inside the call, and inserts up to 128 reference rows per statement. [Flow batching](../runtime/storage/reference_projection.cppm#L619). Extend across bounded chunk batches if measurements justify it; do not reimplement it as millions of single-row calls. Preserve regular reference precedence/deduplication when saved Ghidra references and derived flow references overlap.

### P5. Bulk-build SQLite policy and final derived work

Use a generic fresh-projection build policy, not a permanent migration schema or a correlation-string-only heuristic. Existing normal tables are the output. The policy has explicit begin/finalize/abort lifecycle, bounded cache reservations, a recovery marker outside the unsafe projection, and normal settings restored before readiness.

Candidate experiments:

| Setting or technique | Proposed experiment | Constraints |
|---|---|---|
| synchronous OFF | Try for a disposable, unpublished fresh projection only | Requires the recovery/finalization protocol below. Ordinary project writes retain their normal durability policy. |
| journal_mode DELETE | Keep as initial build baseline | Respect the user's no-WAL requirement. Do not propose switching migration to WAL. |
| journal_mode OFF | Optional later comparison on a fully disposable projection | It also removes rollback protection; SQL/constraint failures must discard the entire build DB. Not the first OFF experiment. |
| BEGIN IMMEDIATE + bulk inserts | Already present; tune frame/row/byte sizes | One writer; cancellation/recovery between bounded commits. Avoid one giant all-project transaction. |
| Cache lifetime | Keep 256 MiB for the whole build; compare 128/256/512 MiB under the shared RAM budget | Release before background decompilation starts. More cache cannot fix F01-F05. |
| Page size | Compare current 16 KiB with 8/32 KiB for new DBs | Select before schema creation; include post-import query/index size results. No VACUUM of a finished GTA5 DB merely to change it. |
| Deferred secondary indexes | Build selected search/order indexes once after canonical row load | Retain PK/UNIQUE and required relationship/range indexes. A deferred index cannot be needed by the reducers currently running. |
| FTS maintenance | Compare current batch flush with one fresh-build FTS load from normalized search documents | Preserve exact search categories, case/Unicode/token semantics, and count finalization in total time. |
| Rank maintenance | Accumulate canonical dirty scopes and finish once by bounded scope pages | Exact scrollbar and row totals required before project readiness. |
| temp_store | Keep FILE first; compare MEMORY only under measured operation-level bounds | temp_store MEMORY has no convenient independent per-sort byte cap; do not assume cache_size caps it. |
| locking_mode EXCLUSIVE | Consider only for a private build file | Release before user-facing readers; avoid holding up normal RPC reads. |
| mmap | Compare existing policy with a concrete mapping ceiling | Virtual mapping size is not the same as private resident memory; record both. |
| SQL shapes | Reuse a small set of bounded multi-row statement sizes | Avoid a prepared-statement cache entry for every arbitrary row count and a giant string/parameter vector. |
| ANALYZE / PRAGMA optimize | Run only targeted analysis that improves measured plans | Verify runtime SQLite version; count its time. Avoid broad maintenance by habit. |

SQLite documents synchronous OFF as suitable for a recreatable new database, but an OS crash or power loss can corrupt it. Journal OFF additionally removes rollback guarantees. These settings need a disposable build and recovery protocol. [SQLite PRAGMA documentation](https://www.sqlite.org/pragma.html#pragma_synchronous)

#### Recovery protocol required for synchronous OFF

1. Before unsafe writes, publish an external fresh-build marker through the project's verified durable-file helper. Use a generic project-initialization/build state, not a new durable migration table.
2. Keep canonical objects and events authoritative. Inspect and strengthen device flush behavior if power-loss recovery is promised: current stream_flush_only does not establish that guarantee.
3. Build the same canonical SQLite schema in an unpublished build file. Do not weaken the normal projection durability contract by silently changing its enum globally.
4. A crash with the marker present means the projection is untrusted, even if its SQLite checkpoint looks current. Discard it and rebuild from verified events; if event/object data was not durably persisted, recover from the validated source or return an explicit incomplete-project error.
5. On successful finalization, finish SQL/index/rank/FTS work, verify required counts, restore normal synchronous settings outside a transaction, close/drain caches, and perform a verified OS-level file flush before atomic publication. Merely setting FULL after OFF is not a retroactive durability barrier.
6. Atomically publish the complete projection/checkpoint and ready descriptor, then retire the marker. Test crashes before and after each boundary. Never remove the marker before the files it protects are safely published.
7. Existing ready-project opening uses the prepared DB; it must not replay history, rebuild indexes, or run a full integrity scan. Recovery of an interrupted unsafe build is an explicit exceptional path.

A quick_check/full integrity check can be part of measured build finalization or a diagnostic test, but not hidden in every existing-project open. Any required final check counts toward the migration target.

### P6. Evaluate source-index alternatives after the algorithm fixes

The temporary source index is allowed: it is extraction-scoped and removed after the build. The final project still uses ordinary canonical SQLite tables. Replacing the temporary SQLite engine is not automatically faster than eliminating bad query patterns.

| Variant | Design | Expected gain | RAM/disk cost and risks | Decision |
|---|---|---|---|---|
| A: improved existing SQLite | Keep current staging; typed scalar columns, selected child batches, resolved graph metadata, prepared lookups, targeted statistics | Lowest implementation risk; reduces JSON parse and seeks | Existing disk staging; bounded 64 MiB owner + worker caches | First implementation baseline. |
| B: compact shared arrays | Sorted numeric-key arrays plus contiguous string/child arenas for selected metadata; binary search or measured hash lookup | Removes row-level SQL/JSON overhead on hot metadata | 256 MiB shared hard allowance; deterministic spill when full; no per-worker copies | Preferred next comparison. |
| C: source-native B-tree seeks | Add validated primary-key seek/range APIs over the expanded GBF and reuse Ghidra's existing keys | Avoids duplicating selected source tables into SQLite | Needs native key, indirect row, signed ID, cycle/corruption handling and a bounded page cache; random access can be slower | Prototype only for measured hot tables; use GHIDRA_SOURCE_DIR and update GHIDRA_PORT.md. |
| D: sorted disk locator index | Compact records such as table ID, numeric key, row locator/length; external sorted runs and bounded mmap/page cache | Much less staging text and cheap key lookup | Approximately 24-40 bytes/key before payload/secondary relations: 31-51 MB for 1.28 million keys; estimate. External sort memory capped at 64 MiB | Consider if staging remains dominant after A/B. |
| E: full in-memory SQLite or full DOM maps | Retain the whole source dataset/index in RAM | May reduce I/O | Dataset/provenance size grows without a useful small bound; multiplies peak memory and competes with decode/projection | Not selected. A bounded metadata-only in-memory table remains an experiment. |

For B, build vectors once, sort once, and share immutable views. A flat sorted index is O(log N) lookup; it is not a proof that hashing or SQLite is slower. Test cache-local sequential joins too. For C, do not introduce one native random disk lookup per instruction; use source-table streaming and small page caches.

For A, WITHOUT ROWID is worth testing only for compact composite-key tables. Large fields_json BLOB/text rows can make that layout worse; it also changes incremental BLOB access options. Do not convert all source tables blindly. [SQLite WITHOUT ROWID guidance](https://www.sqlite.org/withoutrowid.html)

### P7. Optional generic domain batch events

There are two different optimizations:

1. **Physical frames of ordinary events:** already supported, up to 16,384 envelopes and 64 MiB source payload per frame. Improve preparation/reduce and tune bytes first.
2. **One domain event containing many entity states:** new schema and semantic behavior. This could reduce IDs, envelopes, history metadata, field-map allocations, and dispatch cost if those remain significant.

Do not add a migration-only event that the ordinary runtime cannot process. A possible generic FunctionStatesPublished/TypeStatesPublished or common typed state-batch event must have:

- A versioned, byte/row-bounded payload or ordinary immutable object reference.
- Stable item IDs and deterministic ordinal/order, with per-item integrity and input identity.
- The same canonical row reducer for an individual event and an item of a batch.
- A way for current_entity_events and historical queries to identify an entity's item within the batch, not just an event ID. Current readers assume one state payload per event, so event_id + item ordinal or an equivalent generic locator must be propagated through snapshots, history, queries, and dependencies.
- Correct revision semantics, latest-item behavior for repeated IDs, idempotent retry, undo/replay, cancellation, search/history presentation, inspector fields, task invalidation, notifications, and failure atomicity.
- Bounded decode: never decompress/parse a million-item event to open one function. Object-backed batches need indexed items or modest fixed parts.
- No loss of per-entity history facts and no requirement to keep the full batch in RAM after commit.

Try this only after profiling the simpler design. An initial benchmark threshold is that envelope/history/dispatch overhead still consumes at least about 15-20% of completed migration time; this is an experiment selection rule, not a product configuration variable. Prefer an in-memory PreparedProjectionBatch optimization if it achieves the same effect without changing durable schema.

If batch events are adopted, update the event-history presenter per [storage AGENTS.md](../runtime/storage/AGENTS.md), event schemas, API/query locators, replay/version compatibility, and focused descriptions/history tests together.


## RAM, Disk, and Concurrency Budget

These are proposed admission limits for the planning baseline of 200,000 functions, 10 million instructions, and at least 500,000 references. Actual GTA5 contains roughly 3 million logical references, so reference batching must also be tested against that larger observed count. These are design budgets, not measured consumption guarantees.

| Shared working set | Initial allowance | Growth and release policy |
|---|---:|---|
| Immutable relationship/type/function metadata | 256 MiB | Byte-accounted shared arena; compact typed records; indexed disk fallback above cap; release after last dependent phase. |
| Source SQLite owner and active reader page caches | 128 MiB total | 64 MiB owner plus at most eight 8 MiB readers initially; if worker count changes, preserve the shared total. |
| Projection SQLite cache | 256 MiB | Whole-build lifetime; restore normal setting and release unused pages before generation queue starts. |
| Producer/consumer queues | 128 MiB combined | For example two 64 MiB byte-credit queues; never multiply a 64 MiB allowance by every worker. |
| Drafts, envelopes, field views, encoded event frame | 256 MiB combined | One frame in the writer, optional one prepared batch only if credits remain; account for simultaneous representations/capacity. |
| Immutable chunk views / object compression buffers | 96 MiB | Shared budget across workers and consumers; evict/release after projection; oversized chunks use a bounded serial slot. |
| Worker scratch arenas | 128 MiB total | Initially eight 16 MiB arenas; reset/recycle at batch end; no retained DOM per completed row. |
| Runtime, Sleigh, allocator and telemetry headroom | 512 MiB planning reserve | Measure separately; reduce worker/cache admission if this reserve is insufficient. |
| Sum of proposed categories | 1,760 MiB | About 1.72 GiB before the absolute process ceiling below. |

Target steady private-memory use below about 1.5 GiB; enforce a measured 2 GiB migration ceiling for the initial GTA5 experiment. The sum is an engineering allowance, not proof of RSS. Use one shared budget and actual process samples/high-water counters, reduce concurrency on pressure, and stop with a useful diagnostic if the budget cannot be honored. The user permits extra RAM during migration, but AGENTS.md still forbids an unbounded trade.

Worker baseline: one source reader/ordered coordinator, up to eight reusable CPU workers, and one canonical writer. Try 4/8/12 workers; use 16 only if CPU utilization, memory, and throughput justify it. Do not create one full pool for each simultaneously active phase. Sleigh translators need measured per-worker memory and correct thread ownership.

Batch baseline: 1,024-4,096 typed facts or 4-16 MiB, whichever arrives first. Event frames keep existing limits, initially try 8/16/32 MiB payload targets and 4,096/8,192/16,384 envelopes. These are a small experiment matrix, not all combinations by default. Stop scaling a batch when reduced setup overhead no longer offsets longer critical sections, cache pressure, or publication lag.

Disk lifecycle:

- Retain one expanded GBF, one source index if needed, canonical object packs, the event log, and canonical build projection. Eliminate the 8.524 GB NDJSON intermediate.
- For a locator-index prototype, cap external sort runs to 64 MiB RAM and reuse/delete owned runs as merges finish. Record total staging size and peak simultaneous disk use.
- Keep one large benchmark destination at a time; do not accumulate full GTA5 copies per experiment. Retain only the last successful project and explicitly requested diagnostics.
- Cleanup must use exact task-owned resolved paths and the repository's cleanup rules. Never remove unrelated projects or worktrees.
- Normal RAII cleanup does not handle kill/power-loss. Register owned temporary artifacts in the fresh-build attempt metadata; recover or retire only verified abandoned attempts at next start.
- Do not add automatic VACUUM/repack at the end without measuring its extra peak disk and time.

## Experiment and Selection Matrix

Use one source revision, one configuration, the same fixture/archive, the same telemetry setting, explicit cache-state labels, and a fresh destination for every timing comparison. Reopening an existing project is a separate experiment. Do not benchmark the launcher accidentally reopening the already migrated folder.

| Experiment | Change being tested | Evidence to record | Retain if |
|---|---|---|---|
| E0 | Current code after instrumenting stage boundaries | Completed small-fixture phase durations, query counts, bytes, peak memory, family conservation | Establishes reproducible correctness and timing baseline. |
| E1 | F01/F03/F04, then boundary-only rank | Scope query plans, scope-set copy count, retired-ID deletion count, SQL/model/rank times | Full scans/cumulative copies disappear and behavior/replay remain correct. |
| E2 | Receiver/path/child-batch normalization | Type rows visited per unique namespace, lookup hits/misses, functions/s, CPU utilization | Work scales with unique metadata and actual children. |
| E3 | Direct stream using existing entity envelopes | Snapshot bytes become zero; parse/serialize counts; extraction/writer overlap and blocked-queue time | Same canonical state with lower wall/disk cost and bounded peak memory. |
| E4 | Typed direct batches | Full provider JSON promotion count, allocations/bytes, rows/s | Clear gain beyond E3 with maintainable generic contract. |
| E5 | Full vs OFF disposable projection, build cache lifetime, deferred rank/FTS | SQL prepare/step/commit time, flush/write volume, finalization, crash recovery | Correct recovery and material completed-time improvement. |
| E6 | Source index A vs shared compact B, optionally native C | Stage build time + lookup time + total, temp bytes, private/mapped memory | Total improves including construction; not just microbenchmark lookup. |
| E7 | Prepared bulk reducer vs new generic batch event | Envelope/history/dispatch share and read/replay costs | New durable event schema has a demonstrated benefit worth its compatibility cost. |
| E8 | Selected combined pipeline on GTA5 | Full end-to-end time, stage traces, final row coverage, open and RPC latency | Correct completed migration and user-visible behavior meet requirements. |

Compare one meaningful variable at a time after the initial independent complexity fixes; keep the best coherent configuration. Parallel speedup is limited by the slowest stage and storage bandwidth. The intended pipeline model is:

    total = validation + unpack + necessary metadata/bootstrap
            + overlapped extraction/preparation/write critical path
            + required finalization/readiness

It is not legitimate to move mandatory SQLite/rank/FTS work after the completion notification to improve the headline time.

## Correctness and Performance Acceptance

### Entity and replay correctness

- All mapped functions retain names, source priorities, exact body ranges including non-contiguous ranges, external/no-return/variadic/inline flags, parameter names/ordinals/storage and signature fact states.
- Type graphs retain identities, recursive/forward references, component offsets, enum values, function types, typedefs, sizes/alignments, grouped header bindings, and the established winnt/winnt.h grouping. No empty wrapper-file explosion or ghidra_type placeholder output introduced.
- Globals retain names/types; string encoding/content/address and comments/bookmarks retain their actual supported persistence semantics.
- References retain address spaces, target forms, stack/external/operand facts, read/write kinds, source priorities, flow overrides and call/jump semantics. Do not delete non-flow source refs while optimizing derived-flow writes.
- Instructions remain the ordinary immutable chunk representation and SQLite manifests. No migration_entities or migration_imports tables, parallel listing copy, or duplicated primary-binary candidate.
- Rank and viewport results agree: headers, instructions, data, unknown bytes, references, p-code, exact scrollbar position, overlays and selection-to-decompiled-line mappings.
- Rebuilding SQLite from the resulting events.log and ordinary objects yields equivalent canonical state. Finalized batch preparation hints must not be necessary for replay.
- Failed/cancelled streams never publish a complete project. Idempotent retries, frame rollback, torn log tails, dangling objects, unsafe SQLite build recovery, and late publication failures remain correct.
- Reopen with no source GZF available uses the canonical project state. It does not depend on the temporary source index or JSON snapshot.

### Time and usability gates

- Small integration migration: target 5 seconds end to end, with interim 10-second milestone. Include schema/input creation, event log, SQLite, required derived indexes and readiness. Treat it as a measurement target; current evidence does not prove feasibility.
- GTA5: completed migration target under 10 minutes, including expansion, canonical history/projection, mandatory rank/search finalization and initial usable project state. If not met, record the unfinished phase at the cap and investigate the dominant measured stage.
- Existing GTA5 open: maximum 10 seconds per current AGENTS.md, measured from open request until core RPC and the initial bounded viewport are usable.
- Ordinary GET/mutation: average server-side latency below 1 second and every response within 3 seconds. Requested decompilation returns promptly via the existing queue and reports operation progress; completion time is measured separately.
- Admit up to RECODE_AUTO_FUNCTION_GENERATION_LIMIT=500 functions through the same durable queue after the import is ready. Do not wait for all 500 to finish to call the canonical project usable, but do not omit admission or silently hide mandatory projection work behind them.
- Restore/release migration caches before background decompilation competes for RAM. Explicitly selected functions retain interactive priority and reprioritize an already queued task.
- source/tree uses ordinary prepared artifacts and bounded queries; no late bulk hydration of every function merely to show the tree.
- Keep extraction and persistence progress visibly distinct. Show source-extracted, prepared, event-appended, SQLite-published, finalization state, and per-family committed counts; unsupported does not mean successfully imported.

## Focused Validation Plan

Do not add a GTA5 integration-test dependency. Automated correctness tests use the bundled small archive or synthetic focused fixtures; GTA5 is a manual scale/performance exercise.

### Unit and focused component coverage to add

1. Receiver metadata: same-name classes in different categories, ambiguous pointers, negative results, cycles, signed IDs, shared cache overflow/fallback, one metadata pass independent of function count.
2. Ownership journal: many same-owner chunks, replacement/unpublish/re-publish ordering, rollback at each changed membership, no cumulative set snapshots.
3. Targeted orphan retirement: shared publications survive; a publication replaced then reused in the same batch is not deleted.
4. Boundary-only rank agrees with the existing semantic result for overlays, candidate alternatives, cross-scope lengths, undeclared gaps, headers, duplicate-address functions, data, imported externals, and non-executable regions.
5. Typed stream: backpressure byte credits, input ownership, deterministic output ordering, out-of-order worker completion, large records, cancellation, producer/writer failure, and no queues retaining completed batches.
6. Canonical bulk rows: repeated entity IDs in one frame, stale/idempotent events, transaction failure, event-history consistency, FTS, current locators, reference precedence.
7. Fresh-build recovery: crashes around marker/log/object/projection/rename boundaries; restored settings; OFF database never trusted without a completed publication.
8. Replay equality and parameter preservation when a source return type is unknown. No invented defaults.

Check resource bounds through admission counters and allocation/copy counts, not brittle elapsed-time assertions in GoogleTest.

Existing focused commands to extend during implementation:

    cmd /c build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress:GzfTypeFileGroupingTest.*
    cmd /c build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.SqliteFunctionProjectionBatchUpdatesCurrentIndexesAtomically:RuntimeInfrastructureTest.ListingChunkPublicationReplacesScopesIdempotentlyAndReplays:RuntimeInfrastructureTest.ProjectionBatchValidationFailureRollsBackPriorRows:RuntimeInfrastructureTest.ProjectionSnapshotsObserveOnlyCompleteBatchRevisions
    cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationUsesCanonicalEntityAndListingProjections:BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive

Add new test names to these narrow filters as the relevant code changes. Do not run complete backend tests after each small performance edit; reserve a broader requested milestone for the coherent implementation.

### Manual runtime checks after a coherent build

1. Launch the small real migration with the existing frontend command from the frontend checkout. Coordinate the one intended backend/window before any restart; terminate only a verified task-owned process that is no longer needed.
2. Confirm TRACE configuration is actually active in startup telemetry, discover the intended instance through rpc-agent.bat, and preserve operation/trace IDs for all failed requests. Do not print bearer tokens.
3. Verify canonical counts and generated type/global/sdk directories, then test listing, data/code pages at several addresses, headers, xrefs, selection mapping, source tree, and a queued function opening.
4. Change a parameter name and type through the normal mutation path; verify targeted regeneration and changed search/decompilation state, then restore the fixture state.
5. Measure more than one small run after a stable implementation, label process/OS-cache state, and retain raw stage/RAM measurements. No claim from a single warm microbenchmark.
6. Run dev:extension:real:migration:gta5 only after the small path passes. Use a fresh destination to force migration; the existing convenience command may otherwise reopen the saved project. Do not delete the user's successful saved project to force a benchmark.
7. After successful GTA5 completion, reopen the same project in a new backend process and measure cold process open. Query representative global-search families, listing code/data regions, 20 varied functions, and local mutations. Requests must be bounded and measured through rpc-agent.bat.
8. Inspect correlated Grafana spans for refresh_model, source/tree, rank queries, queue work, and write dependencies. Confirm no hidden global rebuilding after a local edit.
9. If frontend code/contracts change during implementation, synchronize the RPC API/TypeScript contract, run relevant frontend tests, and finish by launching dev:extension:real:ready as required by AGENTS.md.

## Source Change Map

| Area | Planned responsibility |
|---|---|
| [core migration contract](../core/contracts/migration.cppm) | Common preamble, typed/bounded batch sink, capability and progress semantics; no Ghidra coupling. |
| [GZF extractor](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) | Compact metadata, receiver/path resolution, batched children, dependency order, typed output and bytes. |
| [GZF database reader](../services/migrators/ghidra/gzf/gzf_database_reader.cppm) | Native locator/seek prototype only if E6 justifies it; retain validation and bounded B-tree traversal. |
| [GZF project migrator](../services/migrators/ghidra/gzf/gzf_project_migrator.cppm) | Owned GBF lifetime, bootstrap/source identity, cancellation. |
| [project session](../runtime/project/project_session.cppm), [facade](../runtime/api/project_facade.cppm) | Import builder lifecycle, bounded event formation, ordinary queue and state ownership. |
| [migration RPC](../runtime/rpc/backend_service.cppm) | Orchestration/progress; remove snapshot-file production path; project bootstrap before fact streaming. |
| [SQLite projection](../runtime/storage/sqlite_projection_store.cppm) | Index, targeted cleanup, shared bulk reducers, exact rank, manifest root, scoped build policy. |
| [listing query](../runtime/storage/sqlite_listing_query.cppm) | Effective boundary visitor reusing candidate/overlay semantics. |
| [listing publisher](../runtime/storage/listing/instruction_chunk_publisher.cppm) | Bounded prepared chunk reuse; canonical object/event unchanged initially. |
| [software-model reducer](../runtime/projections/software_model_projection.cppm) | Membership journal, lightweight durable apply, preserved detached behavior. |
| [reference reducer](../runtime/storage/reference_projection.cppm) | Extend bounded shared bulk logic only where measured. |
| [SQLite connection](../runtime/storage/sqlite_connection.cppm) | Explicit fresh-build options/statistics; protect ordinary FULL/EXTRA write contract. |
| [event coordinator](../runtime/projections/projection_coordinator.cppm), [event log](../runtime/event_store/append_only_log.cppm) | Ordered append/persist/apply boundaries, verified durability and recovery, prepared batch handoff. |
| [GZF README](../services/migrators/ghidra/gzf/README.md), [port record](../services/migrators/ghidra/gzf/GHIDRA_PORT.md) | Accurate coverage, source references, lifecycle and memory/disk budgets. |
| [runtime storage README](../runtime/storage/README.md) | Build durability policy, new indexes and replay invariants. |
| [runtime RPC API](../runtime/rpc/API.md) | Update only if progress/async/result contract changes, with frontend contracts synchronized. |

Use existing vcpkg dependencies first. A native flat-array/index prototype needs no new library. If a later binary codec or container library is proposed, check current integration and use vcpkg; justify it with E6/E7 measurements. New C++ directories need module README files; new Ghidra behavior needs original GHIDRA_SOURCE_DIR comparison and updated port evidence.

## Mapping the Previous Hypotheses to This Plan

| Prior hypothesis | Current conclusion / action |
|---|---|
| H1 chunk projection/flow | Confirmed code work; F02/F08, P1/P4. Existing flow bulk inserts retained. |
| H2 orphan cleanup | Confirmed per-chunk project-wide DELETE; F03. |
| H3 software-model repeat | Confirmed narrower record validation plus newly identified cumulative set copy; F04. |
| H4 function-only cost | Existing bulk SQL confirmed; missing rank function index newly isolated; F01/F10. |
| H5 JSON staging | Confirmed; P3 removes production staging. |
| H6 unsupported families | Correct stale statement about strings/references; inventory real remaining mappings; F14/P0. |
| H7 repeated source scans | Inventory above; remove only passes whose information is available elsewhere. |
| H8 function transform | F05/F06/F07; profile actual hit distribution rather than infer exact share. |
| H9 synchronization | Source index already OFF; projection OFF only with P5 recovery. Current log stream flush limits the guarantee. |
| H10 session locking | Whole import lock confirmed; builder ownership and short publication locks in P3. |
| H11 post-import work | Still unmeasured in interrupted run; acceptance explicitly covers it. |
| H12 idempotency growth | Unproven low-priority profile item; no speculative rewrite. |
| H13 cache/RAM aggregate | Whole-build policy plus explicit shared byte budgets, P2/P5 and resource table. |

## Execution Timeline

- 2026-10-27 16:40:30 UTC: started in the main checkout; created this task/plan report and read the previous investigation and root rules.
- Inspected current core migrator contract, source staging/readers/workers/resolvers, normalization, project orchestration, event coordinator, event-log flush, canonical bulk reducers, listing rank/query/object paths, and model rollback code.
- Confirmed F01-F15 mechanisms and existing optimizations. Corrected the earlier mapping/durability interpretation in this plan rather than modifying the historical report.
- Ran one isolated in-memory SQLite query-plan diagnostic. It showed the rank function full scan and the covering index alternative; existing source-key/parent probes use source indexes.
- Consulted official SQLite transaction, PRAGMA, FAQ, and WITHOUT ROWID documentation for write concurrency, unsafe bulk-build policy, and index-layout alternatives.
- Wrote the staged implementation plan with alternatives, shared memory budgets, experiment gates, recovery protocol, and focused correctness/runtime validation.
- 2026-10-27 16:58:50 UTC: completed the plan text and began the final file/link/diff checks.
- 2026-10-27 16:59:14 UTC: final document validation passed: 66 relative file links and all referenced line anchors exist; all required report sections, 15 findings, and eight implementation stages are present. Only the new Markdown plan is unstaged.

## Implementation Details

Only this Markdown file was created by this task. Its plan is grounded in the current working tree at HEAD 2fa4bc8421e1e1c896a9e0e773a4a5fe40414d6c plus the pre-existing staged changes. Those staged code changes belong to earlier work and were not modified, reverted, committed, or benchmarked here.

The implementation recommendation is deliberate: fix proven repeated work first, then stream typed batches into ordinary reducers, then compare unsafe disposable projection settings and source-index alternatives. P6/P7 remain alternatives until measurements justify their complexity. This avoids pretending that every plausible optimization can improve the same bottleneck.

## Problems and Resolutions

- The earlier report mixed measured coarse batch boundaries with unverified causes. This plan distinguishes source-confirmed mechanisms, a schema-level query-plan result, and unmeasured runtime effects.
- Current GZF port documentation understates strings/reference persistence; source importer branches establish actual current behavior. The plan includes documentation and canonical coverage correction.
- The final GTA5 projection is not available as a completed timing/correctness baseline. No result from the stopped run is presented as a successful migration.
- Four source-search invocations included nonexistent module paths or literal Windows wildcard paths. They failed immediately and were corrected with rg --files/current paths; less than about 2 seconds combined command time, estimated from tool durations. These were search/setup errors, not product failures.
- Some broad source reads exceeded output budgets. Follow-up reads selected narrower methods. Future work should start with exact symbol locations and bounded excerpts.
- No running frontend/backend was launched or restarted, so this planning task introduced no process/file-lock conflict.

## Validation

Completed for this planning task:

- Source-level inspection of the linked modules and existing focused tests.
- One Python sqlite3 in-memory EXPLAIN QUERY PLAN diagnostic, SQLite 3.50.4, with no persistent data changes.
- Diagnostic output:

    rank_function_current: SCAN functions
                           USE TEMP B-TREE FOR GROUP BY
    source_key: SEARCH source_rows USING INDEX source_rows_by_key
    source_children: SEARCH source_rows USING INDEX source_rows_by_parent
    function_parameters: SEARCH source_rows USING INDEX source_rows_by_parent
    receiver_whole_table: SEARCH source_rows USING INDEX source_rows_by_table (table_name=?)
    rank_function_proposed: SEARCH functions USING COVERING INDEX functions_by_space_entry
                           (space=? AND entry_address>? AND entry_address<?)

The receiver result uses an index to select the table, but still visits every row of that selected table. The function-parameter planner may choose differently with real statistics. Neither this diagnostic nor the plan claims measured speedup on packaged SQLite/GTA5.

- Official SQLite documentation review. SQLite recommends grouping inserts into transactions to amortize commit overhead; the current implementation already does so, which is why the plan targets additional work. [SQLite FAQ](https://www.sqlite.org/faq.html#q19)
- Final document validation passed once: all seven required report sections, 66 relative file targets, every referenced source-line anchor, and no unfinished placeholders. The plan contains 15 findings and eight implementation stages. Final diff/status review confirmed that no product files were changed by this task.

No application build, unit/integration/e2e test, migration, frontend launch, or Grafana workload was run for this documentation-only task. Runtime correctness, latency, and peak-resource changes remain to be validated when the proposed implementation is made.

## Performance and Process Reflection

- Start: 2026-10-27 16:40:30 UTC. Completion: 2026-10-27 16:59:14 UTC. Total wall time: 18 minutes 44 seconds.
- Work: source/report analysis, one small query-plan experiment, official documentation verification, and plan writing. No build, migration, or test waiting time.
- Query-plan diagnostic: one run, about 0.18 seconds. It used a transient in-memory database and did not scan the user's large project.
- Final document/link/status validation: one run, about 0.30 seconds.
- Web documentation tools: two calls, about 11 seconds combined. Source reads/searches were short, generally below one second, with a few around five seconds.
- Activity estimates from recorded clock checkpoints: source/report/query-plan investigation about 8 minutes (16:40:30-16:48:19); plan writing about 9 minutes (to 16:57:29); remaining time on final source checks and document validation. These are checkpoint-based wall-time estimates, not CPU measurements.
- No subagents, extra worktrees, merges, or concurrent code edits were used. Existing staged changes were preserved.
- For faster implementation feedback, first group the independent F01/F03/F04 edits, compile their owning runtime target once, run focused replay/rank tests, and measure the small fixture. Keep the core typed-contract change as a separate coherent milestone to avoid repeatedly recompiling broad C++ module dependencies.

## Final Outcome

A source-grounded implementation plan is complete. It includes 15 concrete findings, corrections to the prior report, streaming bootstrap and batch ownership, bounded concurrency/caches, canonical bulk reduction, source-index alternatives, generic batch-event tradeoffs, SQLite OFF recovery requirements, resource estimates, and a focused experiment/validation sequence.

The fastest recommended path is P1/P2 complexity fixes followed by P3 typed streaming and P4/P5 canonical bulk projection. The no-intermediate-JSON design is feasible with an earlier metadata/input preamble; it does not require a separate post-migration storage model. Performance targets remain unverified until that implementation is built and measured.

