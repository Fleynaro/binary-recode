# Storage, Entity, and Event Audit

## Task Statement

Prepare a detailed, source-grounded report of how the project currently stores its entities and data, including instructions, functions, global variables, symbols, and other relevant entity types. Inventory the available events and explain their granularity and payloads. Analyze the SQLite projection for coverage, data loss, duplication, and excess storage, including whether high-level p-code DFG/CFG data is persisted. Give particular attention to how binary instructions are represented and persisted today, and assess whether emitting one event per instruction would create unacceptable overhead for binaries containing millions of instructions. Frame the findings to support upcoming data-storage optimization work, including possible separate binary-file storage for instructions. This is an investigation and documentation task; do not change runtime behavior.

## Execution Timeline

- 2026-10-16 21:09:57 UTC: Created this report before repository investigation.
- 2026-10-16 21:10-21:13 UTC (approx.): Read the existing event/SQLite inventory, the unified SQLite reference follow-up, and current event, loader, reducer, and schema sources. Verified prior reports against current code rather than treating them as authoritative.
- 2026-10-16 21:13-21:15 UTC (approx.): Traced instruction event creation, append batching, SQLite write amplification, replay/recovery, generated-function artifact caching, and entity-field serialization. Identified current serialization gaps and a quadratic event-deduplication path.
- 2026-10-16 21:15-21:17:34 UTC: Drafted the focused storage-cost and completeness audit, checked its links and required sections, and reviewed the working-tree scope. No runtime code changes were made.

## Implementation Details

This report is a source audit and optimization baseline. The broader event and SQLite table catalog already exists in [Project Events and the SQLite Projection](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md); this report adds the instruction-at-scale, redundancy, graph-persistence, and actual-serialization-completeness analysis. Current source was treated as truth where older architecture prose describes a broader planned contract.

Primary implementation anchors: [instruction event builder](../core/events/code_events.cppm), [function event builder](../core/events/function_events.cppm), [instruction/function domain values](../core/domain/instruction.cppm), [primary loader](../runtime/project/loading/primary_binary_loader.cppm), [legacy promotion adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm), [append-only log](../runtime/event_store/append_only_log.cppm), [event codec](../runtime/event_store/event_codec.cppm), [SQLite schema and reducers](../runtime/storage/sqlite_projection_store.cppm), [reference projection](../runtime/storage/reference_projection.cppm), [SQLite statement wrapper](../runtime/storage/sqlite_connection.cppm), [in-memory model](../runtime/projections/software_model_projection.cppm), [projection replay coordinator](../runtime/projections/projection_coordinator.cppm), and [High-Pcode artifact builder/cache](../runtime/rpc/service/source/function_artifact_builder.cppm), [generated artifact type](../runtime/rpc/service/source/generated_function_artifact.cppm), [generated source repository](../runtime/rpc/service/source/generated_source_repository.cppm).

### 1. Executive findings

- `ListingStateChanged` is a durable **one-event-per-instruction-snapshot** contract. It is not one event per p-code operation. The loader and legacy-analysis adapter build one draft for each unique instruction address they promote into project state.
- Those instruction events are batched: the loader submits a vector in one `ProjectSession::commit`; the log encodes the batch into one physical frame; SQLite wraps the whole batch in one `BEGIN IMMEDIATE` transaction. This avoids one file flush and one SQLite transaction per instruction, but it does **not** avoid per-instruction event envelopes, SQL writes, indexes, memory copies, sequence numbers, or bus iteration.
- For each newly persisted instruction, SQLite currently writes a full event payload, a history row and search-index entries, and a current `instructions` row. It also writes an applied-event identity and advances the checkpoint. A direct call/jump can add a reference row. The event payload itself is also retained in `events.log`; the current instruction row duplicates several payload facts.
- A six-million-instruction promotion therefore implies at least six million durable event-history cards and six million instruction upserts, plus millions of payload, applied-event, FTS, and key rows. Transaction batching helps commit latency but does not make this representation compact.
- More seriously, `AppendOnlyLog::append` linearly searches both the existing history and the already-staged events for each draft. A large batch of unique instruction events therefore has a quadratic duplicate-check path. This is a static source finding, not a benchmark; it should be removed or measured before benchmarking any six-million-row persistence design.
- The project input bytes remain in the external binary named by the project descriptor. They are not copied into SQLite or the event log. Per-instruction bytes are separately copied into event payloads as hexadecimal text and into the SQLite instruction row as hexadecimal text.
- SQLite has no p-code operation, high-p-code DFG, or high CFG tables. The low-level operation count alone is in `ListingStateChanged`; the operations are not. The **base function CFG** is included in `FunctionStateChanged` payloads. The decompiler's **High-Pcode graph and High CFG** are produced in a `GeneratedFunctionArtifact` and retained in the process-local generated-source cache; they are not persisted in SQLite or in the generated C/C++ source files.
- SQLite is not currently the read source for ordinary instructions, functions, symbols, memory regions, or data types. The runtime query model reconstructs these in memory from the event log. Production SQLite reads in this area serve event history/details and references. Thus several SQL subject tables are extra materialized copies today, while the event history and current in-memory model remain separately retained.
- The projection is not a complete serialization of every current domain field. Several omitted fields are recoverable neither from the SQL summary row nor from the corresponding event payload. `data_objects` has a declared table and query contract but no current producer/reducer; the in-memory query returns an empty set.

### 2. Current storage topology

~~~mermaid
flowchart LR
    Input[External binary at project binaryPath]
    Descriptor[.recode/project.json and runtime project config]
    Loader[PE loader / Sleigh / legacy analysis]
    Drafts[EventDrafts: one ListingStateChanged per promoted instruction]
    Log[events.log: append-only framed batches]
    Blobs[event-blobs/: content-addressed payloads over 1 MiB]
    SQLite[projection.sqlite: history, payload copy, current rows, references]
    RAM[SoftwareModelProjection: instructions, functions, symbols, types]
    Refs[SQLite references_projection]
    Artifacts[recode/functions and globals: generated C/C++ files]
    Graph[GeneratedFunctionArtifact: process-local High P-code / High CFG cache]

    Input --> Loader
    Descriptor --> Loader
    Loader --> Drafts
    Drafts --> Log
    Log -. only event payloads over threshold .-> Blobs
    Drafts --> SQLite
    Drafts --> RAM
    Drafts --> Refs
    Loader --> Artifacts
    Artifacts --> Graph
~~~

`ProjectSession::open` opens/recoveries the event log, opens SQLite, and replays from sequence 1 through `ProjectionCoordinator::rebuild`. The event log is the authoritative history; `projection.sqlite` is rebuildable. Current paths are project-directory `events.log`, `event-blobs/`, and `projection.sqlite`, plus `.recode/project.json` for project descriptor data and the project-root `recode/` tree for generated source artifacts. The binary is external and named by `binaryPath`.

The event log's default inline payload threshold is 1 MiB. Larger individual payloads are SHA-256-addressed under `event-blobs/`; the physical event frame then contains a reference. There is no general compression. A normal instruction event is well below this threshold, so its encoded payload is inline. The retained-blob mechanism is primarily relevant to large analyzer reference-set events, not to the usual instruction record.

### 3. Entity inventory and current coverage

| Entity or state | Current representation | SQLite/event coverage and caveat |
|---|---|---|
| Project and primary input | `.recode/project.json` / runtime `ProjectConfig`; `ProjectCreated` and `ProjectInputsChanged` | Event history retains input ID, name, format, locator, digest, and byte size. Neither raw image bytes nor all `BinaryArtifact` fields are serialized in that event. SQLite has project bootstrap metadata, not a normalized artifact manifest table. |
| Raw binary and mapped image bytes | External file named by `binaryPath`; loader/provider uses it | Not stored in SQLite or `events.log`. Digest and size pin identity but do not provide the bytes. Project portability/replay of raw memory requires the external artifact to remain available. |
| Memory regions | `MemoryRegion`; one `MemoryStateChanged` per loaded region; in-memory map and `memory_regions` row | Event/row contain ID, address space, start/end, name, and R/W/X. Other domain fields (`initialized`, `headers`, `file_backed`, `artifact_range`, `provenance`) are not in this event schema. No memory-removal event is registered. |
| Instructions / listing | `Instruction`; one `ListingStateChanged` per promoted instruction; in-memory map and one current `instructions` row per entity ID | Payload preserves bytes, mnemonic, assembly, mask, simplified operand facts, direct flow facts, and operation count. It does not preserve the full `Instruction`/`InstructionOperand`/`PcodeSequence` value; see section 5. SQL row omits operands and also stores bytes/mask as text. |
| Functions and base CFG | `FunctionSnapshot`; one `FunctionStateChanged` per snapshot; in-memory map and a compact `functions` row | Full event payload contains body ranges, instruction starts, basic blocks, block ranges/membership/edges, and full signature/storage. SQL `functions` row is only identity, space, entry/end, name, status, and source. Several domain fields, including local `variables`, are not encoded by the event builder. |
| Parameters and function prototypes | `FunctionSignature` embedded in `FunctionStateChanged`; also used in `TypeStateChanged` for function-definition types | Signature fields, parameters, and return/parameter storage are in event payloads. No separate parameter table. |
| Local variables | Recovered during decompilation; `FunctionSnapshot::variables` exists; High-Pcode local-variable metadata is part of a generated artifact | No local-variable event or SQLite table. The `FunctionStateChanged` builder does not serialize `FunctionSnapshot::variables`. Generated local names/types and native storage are computed/cached with the function artifact; source edits may also live in generated source files or process-local overlays. |
| Global names/symbols | `Symbol`; `SymbolStateChanged` schema 3; in-memory map and compact `symbols` row | Event payload preserves kind, primary, external identity, source, priority, optional type, supersedes ID, address and address space. The SQL summary drops several of these fields; it also maps any addressed symbol's SQL space to `ram`, so use the payload for original address-space/provenance facts. |
| Global variables / typed data | PDB globals can be promoted as `SymbolKind::data`; symbols can refer to a `DataTypeId`; `DataObject` is a separate domain type | There is no durable `GlobalVariable` entity/table path equivalent to a typed listing object. The `data_objects` table has no current insert/update/delete reducer; `SoftwareModelProjection` returns an empty data-object collection. A PDB data symbol can survive while its typed value/range is not materialized as a `DataObject`. |
| References / XREFs | One `AnalyzerReferenceSetStateChanged` per complete producer/resource-scope replacement; direct call/jump rows derived from listing events | Analyzer event carries many references (up to 100,000 rows and 32 MiB). SQLite `references_projection` is the current queryable table with source/target indexes. Default sequential fallthrough is omitted; user-defined explicit fallthrough may remain. This is the main subject projection actively queried from SQLite. |
| Data types and type-file bindings | `TypeStateChanged`, `TypeFileStateChanged`, `TypeRemoved`, `TypeFileRemoved`; in-memory maps and SQL rows | Type descriptors and children are complete in event payloads and also packed as payload in `data_types` / `data_type_files`; no normalized child tables. SQL stores the current snapshot; prior snapshots remain in history. |
| Analysis run state | `AnalysisRunStateChanged`; `analysis_runs` | The SQL row is the latest run status. Each lifecycle transition remains in event history; per-progress ticks are transient. |
| Constants, switches, candidate facts, analyzer scratch data | Core/legacy analysis values and transient analyzer trigger context | No current named durable event/table reducer was found for these facts in the source paths audited. Do not infer durable project state from a domain value or analyzer trigger alone. |
| Decompiled C/C++ | Project-root `recode/functions/...` and `recode/globals/default.h`, plus a manifest | Generated source is a separate file artifact, not the SQLite entity projection. The manifest records source version and paths, not the High-Pcode graph. |
| High P-code, High CFG, decompiler graph | `GeneratedFunctionArtifact` and `GeneratedSourceRepository` cache | Process-local cache only. No SQLite schema/table and no persisted graph artifact were found. A restart requires graph regeneration even if generated source files exist. |
| Debugger process/session/events | Debugger session/runtime queues | Separate live session stream; not project events and not SQLite project state. |

### 4. Event inventory and granularity

#### Durable project-state events

These 12 named event types are the current core durable registry. Every committed event has its own ID and monotonically increasing project sequence, even when many envelopes share one append frame and SQL transaction.

| Event | Granularity and producer | Persisted effect |
|---|---|---|
| `ProjectCreated` (schema 1) | One per new project history, on first session open | Shared event/history/checkpoint records only; project metadata bootstrap is separate. |
| `ProjectInputsChanged` (1) | One input-manifest snapshot for the primary binary load | Shared event/history only; does not copy raw bytes or populate a dedicated input table. |
| `MemoryStateChanged` (1) | One per mapped memory region | Upserts `memory_regions`; no corresponding remove event. |
| `ListingStateChanged` (1) | One per promoted instruction snapshot | Upserts `instructions`; also materializes a direct call/jump reference when applicable. Its idempotency key fingerprints source plus payload, so identical same-producer snapshots deduplicate, while changed content or producer gets another historical event. |
| `FunctionStateChanged` (1) | One complete-ish snapshot per function mutation/decode/signature | Upserts compact `functions`; the event payload contains body/CFG/signature data. There is no current function-removal event. |
| `SymbolStateChanged` (3) | One per import/export/PDB symbol snapshot | Upserts compact `symbols`; richer fields survive only in event payload. |
| `AnalyzerReferenceSetStateChanged` (2; schema 1 remains readable) | One complete set per producer and resource scope, not one event per reference | Replaces that owner's current rows in `references_projection`; event limits are 100,000 references and 32 MiB. |
| `TypeStateChanged` (2) | One complete type snapshot per type upsert/import | Upserts `data_types`; nested fields/members/parameters remain packed into payload. |
| `TypeFileStateChanged` (1) | One generated type-file binding snapshot | Upserts `data_type_files`; ordered type IDs remain in its payload. |
| `TypeRemoved` (1) | One explicit type deletion | Deletes the current `data_types` row; history remains. |
| `TypeFileRemoved` (1) | One explicit type-file binding deletion | Deletes the current `data_type_files` row; history remains. |
| `AnalysisRunStateChanged` (1) | A small lifecycle sequence such as started/completed, or failed/cancelled | Updates the latest `analysis_runs` row; history records every lifecycle event. |

The loader gathers seed-function instruction events and function events in a vector before one commit. Later, `LegacyAnalysisAdapter` walks its instruction map and adds one listing draft per instruction, then publishes promoted mutations through the analysis commit path. Lazy decompilation alone does not create one durable listing event per p-code operation.

#### Non-durable event-like traffic

- Analyzer triggers (`EventKind` / `AnalysisEvent`) are scheduling notifications, including memory/external/code/data/symbol/PDB/reference/function/flow/constant changes. They wake or inform analyzers; they are not the durable records listed above. Accepted outputs are promoted into durable project events only where a corresponding builder/reducer exists.
- `DebugEvent` kinds are process output, process created/exited, thread created/exited, module loaded/unloaded, breakpoint hit, watchpoint hit, exception, and execution stopped. These live in the debugger-session stream, not the project event log or SQLite projection.
- Analysis progress ticks and telemetry logs/spans are transient. Generic `MutationCommand` values can carry a string event type, but an unknown kind only gets shared event/history retention until a state reducer exists.

### 5. Instruction persistence in detail

`Instruction` holds an entity/address key, length, raw bytes, mnemonic, assembly, operands, instruction mask, architecture, flow metadata, a `PcodeSequence`, and provenance. `listing_state_changed` currently encodes these event fields:

- `id`, address `space`, decimal `address`, and `length`;
- `mnemonic` and formatted `assembly`;
- instruction `bytes` and `instruction_mask` as lowercase hexadecimal strings (2 characters per byte);
- simplified `operands` as delimiter-separated numeric kind/scalar/object facts;
- `flow_kind`, `flow_fallthrough`, `flow_terminal`, and one direct `flow_target` except for return operations;
- `pcode_count`, but not the p-code operations;
- producer identity in the event envelope (`sleigh` or `legacy-analyzer` in the main ingestion paths).

The SQLite `instructions` table stores one current row per instruction entity with `space`, `address`, `length`, `mnemonic`, `assembly`, hex `bytes`, hex `instruction_mask`, flow fields, `pcode_count`, and `source_service`. It does not normalize operand objects. The complete encoded event payload is separately stored in `projection_events.payload` for history inspection. The original file remains at `binaryPath`.

Serialization is not a lossless encoding of `Instruction`:

- `Instruction::architecture` is not in the event payload.
- `FlowInfo::indirect_target` is not serialized; the builder emits only `flow.target`.
- Operand text, scalar width/signedness/relocation metadata, explicit address/register views, and operand value masks are not retained by `encode_operands`. The replay decoder synthesizes a 64-bit unsigned scalar when one is present.
- `PcodeSequence::operations` is reduced to a count. The replayed instruction's p-code sequence is empty apart from its instruction address; p-code must be decoded/provided again when needed.
- The serialized byte and mask forms use hex text. For each instruction byte, the event payload contributes two ASCII bytes in the event log, another two in `projection_events.payload`, and another two in `instructions.bytes`, before SQL row/index overhead. These are distinct from the one original byte in the external binary.

Therefore “the full payload is in SQLite” does not mean every original `Instruction` field is in SQLite. It means SQLite keeps the complete payload that the current event builder chose to encode. Several full domain fields were already omitted before persistence.

### 6. SQLite projection: what is stored and where duplication occurs

The current logical SQLite schema has 16 declared project tables (including the FTS virtual table and key table):

| Role | Tables | Notes |
|---|---|---|
| Checkpoint and identity | `project_metadata`, `projection_checkpoint`, `applied_events` | The latter stores event ID/sequence/type, overlapping metadata also present in other tables. |
| Full event payload and presentation history | `projection_events`, `event_history` | `projection_events.payload` duplicates event payload bytes held by `events.log` (or its retained blob). `event_history` has one card per event, presentation/search fields, and envelope metadata. |
| History search | `event_history_fts_v2`, `event_history_fts_v2_keys` | Trigram FTS indexes bounded descriptive fields such as mnemonic and assembly; five B-tree history indexes support recent and exact-filter pages. This adds index cost per event. |
| Current entity summaries | `memory_regions`, `instructions`, `functions`, `symbols`, `analysis_runs`, `data_types`, `data_type_files`, `data_objects` | Some rows are deliberately compact and lose no recoverable payload facts if the event payload has them. `data_objects` is currently unpopulated. |
| Queryable references | `references_projection` | Typed current reference rows and composite source/target indexes. Analyzer references are set-replaced; listing call/jump facts are derived from listing events. |

The runtime currently uses in-memory `SoftwareModelProjection` for normal instruction/function/symbol/type reads. A source search found no production `SELECT` from the ordinary entity tables; current SQLite query paths use the checkpoint, event-history/detail/payload tables, and reference table. This makes current entity tables a second durable representation that may be valuable as a portable materialized model, but currently they are not the primary runtime query store.

Per newly persisted event, `persist_event_in_transaction` inserts `applied_events`, `projection_events`, and `event_history`; checks event-history FTS-key existence; inserts FTS and key rows for a new event; applies the entity reducer; and updates the checkpoint. For a listing event, the reducer upserts `instructions` and may insert a direct flow reference. Each parameterized `SqliteConnection::execute` prepares, binds, steps, and finalizes a statement and starts a child SQLite telemetry span. The enclosing batch transaction amortizes transaction commits, not these per-event operations.

Redundancy has distinct purposes: `events.log` is authoritative replay history; `projection_events` supplies selected payloads to the event inspector; `event_history` and FTS support searchable event cards; `instructions` is a current-state row; and the in-memory model serves current project queries. These copies are explainable, but they make a large instruction history expensive. A future deletion/simplification of one copy must preserve the associated use: replay, history search/detail, current listing, or address/reference lookup.

The instruction-related storage is append-only in history but overwrite-current in the subject table. If a later producer or changed payload creates a new idempotency key for the same instruction ID, the older event and history card remain, while `instructions` is updated to the newest snapshot. Different source services are part of the listing idempotency fingerprint, so equal bytes from different producers can create separate historical payload copies.

### 7. Does the projection lose anything?

**No, the SQLite subject tables alone are not a complete model.** Some of their missing columns are available in `projection_events.payload`, while the event builder itself omits other domain facts. The following distinctions matter:

1. **Summary-only SQL row, recoverable from event payload:** function body/CFG/signature; symbol kind/provenance/external identity/type/supersession; instruction operand facts that were actually serialized; nested type children. These are not normalized/queryable from their subject tables, but the retained event payload can reconstruct the encoded facts.
2. **Domain facts omitted by current event schemas:** `Instruction::architecture`, `FlowInfo::indirect_target`, rich operand text/masks/register views/scalar metadata, memory-region initialized/file-backed/artifact metadata, `FunctionSnapshot::variables`, `external`, `thunk_target`, and `stack_frame`; not all `BinaryArtifact` fields. These cannot be reconstructed from the current event payload by the current reducer. Some may be project-derived or unused today, but the persistence gap should be explicit before any schema is treated as a full snapshot.
3. **Entity path declared but not implemented:** `DataObject` and the SQL `data_objects` table have no current durable event/reducer; data-object enumeration returns an empty page/vector. Global data names may exist as symbols, but a typed address-range/value object is not thereby present.
4. **Derived data intentionally not durable:** low/high p-code operations, High-Pcode value/operation graphs, high CFG, and generated source-map internals are regenerated/cached rather than event-sourced. This is not automatically a correctness loss if inputs, decoder, and decompiler identity remain available, but it costs repeated work and means a graph cannot be fetched offline from SQLite.
5. **Facts that are transient by design:** analyzer triggers, progress, debugger events, and analyzer scratch facts are not current project history unless separately promoted to a supported state event.

`FunctionStateChanged` should be read as a replayable snapshot of the fields encoded by its builder, not a byte-for-byte serialization of every `FunctionSnapshot` member. The current storage guide is mostly accurate about its SQL summary, but it does not call out every domain-field omission. [`docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md) describes a broader planned event contract (for example, typed data/remove operations within `ListingStateChanged` and stack-variable fields within `FunctionStateChanged`); those lines are not an accurate description of the current named event builders. Future storage changes should bring that design text into alignment or mark it clearly as aspirational.

### 8. High-Pcode DFG/CFG storage answer

- **SQLite:** no High-Pcode DFG/value/operation graph tables and no High CFG block/edge tables were found in the current schema. There is no persisted per-instruction low-Pcode operation table either.
- **Event log:** `ListingStateChanged` records only `pcode_count`. `FunctionStateChanged` stores the base function CFG (body ranges, instruction membership, and basic-block edges), not the decompiler's High CFG or data-flow graph.
- **Memory:** `FunctionArtifactBuilder` constructs JSON arrays for High-Pcode operations, values, instructions, locals, High CFG blocks/edges, and provenance. `GeneratedSourceRepository` stores generated artifacts in its in-process map. Its persistent manifest tracks source version and source/header paths; generated C/C++ files and headers are persisted separately, but the graph is not.
- **Operational consequence:** reading High-Pcode after restart can require another decompilation. Full-source generation can also leave many graph-bearing artifacts in process memory until invalidation/clear; the cache is separate from SQLite storage and should be profiled independently.

### 9. Six-million-instruction cost assessment

At six million promoted instructions, the current structure implies at least:

- 6,000,000 individual `ListingStateChanged` envelopes with IDs, sequences, timestamps, event metadata, idempotency keys, and payloads;
- 6,000,000 event rows in `applied_events`, 6,000,000 complete payload rows in `projection_events`, 6,000,000 searchable cards in `event_history`, 6,000,000 instruction current-state rows, and corresponding FTS/key/index entries;
- one event-log member per event, despite the fact that many members share one batch frame;
- per-event reducer/checkpoint work and, for direct calls/jumps, added reference rows;
- per-event EventBus iteration/callback opportunity; one batch publish still loops over every envelope;
- in-memory retained log records, a current instruction map, function membership/CFG snapshots, and an event-history rebuild/read vector.

There is no one `fsync` or SQLite transaction for each instruction in the current batch path: the initial loader makes one listing commit, `encode_batch` creates one framed payload for that append, and SQLite makes one transaction for the batch. This distinction reduces fixed commit overhead, but each instruction still incurs a record in all per-event structures. Six million events also turns a user-facing project event log into millions of “Update instruction” cards.

The append implementation currently tests each draft against all committed records with `find_if(records_)` and against all drafts already staged in the current batch with `find_if(staged_events)`. With unique new listing events, the second scan alone is quadratic in the batch size; repeated analysis commits also linearly scan the entire existing history per new draft. A hash/set index for idempotency keys is a prerequisite for meaningful large-batch benchmarking.

Other peak-memory multipliers are visible in the current code: event drafts are held by the caller; append copies envelopes into its return batch and staged vector; it builds a serialized batch string; committed records are copied into `records_`; SQLite projection payloads are written; and `SoftwareModelProjection::apply_batch` stages copies of the current entity maps to preserve all-or-nothing in-memory application. On reopen, recovery reads the whole `events.log` into a byte vector and retains decoded/hydrated envelopes; full rebuild reads from sequence 1 into another event vector, reconstructs RAM, and persists the full history again. These are architectural scale risks from code shape, not measured memory numbers for a project-store run.

A prior GTA V analyzer report records a working/partial analysis result of approximately 6.18 million instructions, so this scale has appeared in the repository's analysis work. Those analyzer-report counts are not evidence that all of those records were committed as `ListingStateChanged` events or that a project SQLite database reached a particular size. No real project database or storage-size benchmark was supplied for this investigation.

### 10. Optimization directions for the next design task

These are options to evaluate, not changes made in this task.

1. **Fix event identity lookup first.** Maintain a hash index for committed/staged idempotency keys (and preserve collision/content validation). This removes the current quadratic bottleneck for a large event batch.
2. **Measure representative persisted bytes and work.** Record event count, event payload bytes, encoded frame bytes, per-table bytes/row counts, WAL growth, SQLite statement count/duration, projection-apply duration, recovery/rebuild duration, and peak working set. Run bounded 10k/100k/1M instruction experiments before extrapolating to six million.
3. **Reduce instruction event granularity for bulk initial decode.** Consider a versioned chunk/scope replacement event that stores packed instruction arrays for an address range or bounded decoded chunk, with explicit producer, resource digest, decoder identity, checksum, and stable chunk key. Keep interactive/user edits as small events. Define repair/removal and partial retry semantics before using bulk replacement.
4. **Store bytes in binary form.** A SQLite BLOB or compact sidecar encoding removes hex's 2x representation for instruction bytes and masks. If the primary binary is the source, use digest-pinned content addressing and a validated offset mapping; do not rely on an unversioned external path if projects must remain portable/replayable.
5. **Choose one owner for bulky instruction payloads.** Candidate: a compressed, immutable listing segment/index file keyed by binary digest and decoder/config version, with SQLite storing segment/offset/range indexes and mutable overlays. Another option is to retain SQLite rows but stop duplicating full instruction payloads in `projection_events`. Any choice must preserve history-detail needs or route them to the authoritative log/blob store.
6. **Keep event history semantically useful.** A bulk listing event or a small number of chunk events is more useful than millions of event cards. Keep per-instruction history only for meaningful later changes, or represent the initial decode as a named batch/operation with bounded per-row detail.
7. **Avoid per-event repeated setup.** Reuse prepared SQLite statements, batch inserts, update checkpoints once per batch, and avoid exporting one telemetry span per trivial row-level statement. Keep aggregate batch spans and bounded counts/timings.
8. **Make rebuild incremental or snapshot-based.** Current open reads and replays from sequence 1 and materializes the whole history in memory. A validated snapshot plus tail replay, or streaming bounded batches, can cap startup memory/time while retaining the log as authority.
9. **Explicitly decide which durable entities are required.** Either implement `DataObjectStateChanged`/typed-data projection and complete function/local facts, or mark those fields as derived/non-durable. Remove unused subject tables only after confirming their intended public/query contract.
10. **Keep high-p-code graphs derived by default.** Since they are large, version-dependent, and reproducible from pinned binary+decoder+decompiler inputs, avoid adding them to SQLite by default. If repeat decompilation cost justifies persistence, use a separate versioned cache/sidecar with size bounds, content invalidation, and eviction rather than mixing graph payload into every project event.

## Problems and Resolutions

- The first broad combined source search emitted too much output and was truncated. Follow-up searches were narrowed to the event registry, log/store methods, and specific source ranges; the existing storage inventory was then read in sections.
- The initial repository-wide `rg` probe also included a nonexistent `features` directory and searched report/snapshot trees, so it returned a missing-path diagnostic and excessive output. Later probes targeted `core`, `runtime`, and the storage guide.
- A composed PowerShell `rg` command failed before source inspection because shell parsing treated regex metacharacters/pipeline syntax as an invalid command (`An empty pipe element is not allowed`, followed by parse errors). No subprocess ran and no source/worktree files were affected. The same questions were answered with smaller, separately quoted ripgrep searches.
- A follow-up patch to this report used stale context and was rejected without changing the file (under 1 second, estimated). The update was reapplied against the current lines and succeeded.
- A prior task filename was guessed incorrectly during the first reference pass; `Get-ChildItem tasks` identified the correct report name (`2026-10-15_21-22-15_event_projection_inventory.md`). No files were changed by that failed read.
- The checkout already contained an unrelated modified SQLite-reference task report. It was left untouched. The only intended working-tree addition for this task is this report.
- No actual project directory/database was provided. Consequently, storage bytes, WAL size, exact event payload-size distribution, write throughput, and peak memory for project replay remain unmeasured; recommendations distinguish static code findings from performance measurements.

## Validation

- Source/document cross-checks covered `core/events/*.cppm`, `core/domain/{instruction,function,flow,operand,variable,memory_region,data_object,reference,data_type}.cppm`, `runtime/project/loading/primary_binary_loader.cppm`, `runtime/project/analysis/legacy_analysis_adapter.cppm`, `runtime/event_store/{append_only_log,event_codec}.cppm`, `runtime/storage/{sqlite_projection_store,reference_projection,retained_blob_store,sqlite_connection}.cppm`, `runtime/projections/{projection_coordinator,software_model_projection}.cppm`, and generated-function RPC/cache modules.
- Existing inventory cross-check: `Get-Content tasks/2026-10-15_21-22-15_event_projection_inventory.md`; confirmed its 12 durable event types and 16 declared tables against current source.
- Focused current-source searches included `rg -n 'ListingStateChanged|promoted_mutations.push_back.*listing|listing_commit_span|materialized_addresses' runtime/project/loading/primary_binary_loader.cppm runtime/project/analysis/legacy_analysis_adapter.cppm`, `rg -n 'find_if\(records_|find_if\(staged_events|encode_batch\(|records_\.insert|std::vector<std::uint8_t> bytes' runtime/event_store/append_only_log.cppm`, and `rg -n 'BEGIN IMMEDIATE|INSERT OR IGNORE INTO applied_events|INSERT OR IGNORE INTO projection_events|INSERT INTO event_history\(|INSERT INTO instructions\(|projection_checkpoint\(project_id' runtime/storage/sqlite_projection_store.cppm`. These confirmed one event per promoted instruction, one SQLite transaction per batch, per-event rows, full-file recovery read, and the quadratic deduplication scan.
- `rg -n 'FROM (instructions|functions|symbols|memory_regions|data_types|data_type_files|analysis_runs)|JOIN (instructions|functions|symbols|memory_regions|data_types|data_type_files|analysis_runs)' runtime --glob '*.cppm' --glob '*.cpp'` found no production SELECT against those ordinary entity tables; the only matches were delete statements. This supports the conclusion that current RPC queries use the in-memory model for those entities.
- `rg -n 'CREATE TABLE IF NOT EXISTS|CREATE VIRTUAL TABLE|CREATE INDEX|pcode|dfg|cfg' runtime/storage/sqlite_projection_store.cppm runtime/storage/reference_projection.cppm` found no p-code/DFG/CFG graph tables.
- `rg -n '6,185,347|6,185,196' tasks/2026-10-14_01-23-28_gta5_analyzer_recovery.md` found prior partial analyzer-workset counts; they are explicitly not treated as persisted-project database counts.
- No build, tests, formatter, or static-analysis tools were run. This task changes documentation/investigation output only, and the user did not request tests.
- Final PowerShell review found all seven required sections, all twelve durable event names, 17 valid relative links, and no trailing-whitespace lines. The working-tree review showed this report as the only new file; the pre-existing modified SQLite-reference task report was left untouched. Exact on-disk database sizing was intentionally not claimed without a supplied live project database.

## Performance and Process Reflection

- Total wall-clock duration: approximately 7 minutes 37 seconds, from 2026-10-16 21:09:57 to the final review at 21:17:34 UTC.
- Estimated active work: about 3.5 minutes investigating existing docs/source, 2.5 minutes tracing instruction/event/SQLite/replay paths, and 1 minute drafting and validating the report. Command wait time was under about 20 seconds total; there were no external-service waits.
- Read-only source searches generally completed in under 1 second to a few seconds; one grouped multi-file source read took about 10.6 seconds. The final PowerShell report check took 0.36 seconds. Most earlier nested command durations were not captured individually, so their times are estimates rather than benchmarks.
- One malformed PowerShell search composition failed immediately (under 1 second, estimated) and was replaced with scoped searches. One guessed report path failed immediately and was corrected by listing filenames. The broad first search was truncated and cost roughly 1 minute of extra narrowing/inspection.
- Build/test commands run: 0; each test/build duration and run count is therefore not applicable. The focused source checks were appropriate because the requested outcome is a report and runtime behavior was not modified.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work. One pre-existing modified task report was preserved.
- Similar investigations would be faster by starting with the canonical storage guide, immediately splitting event payload serialization from SQL materialization, capturing nested tool durations in the first command batches, and reviewing append/replay complexity before drafting the narrative.

## Final Outcome

- Completed the source cross-check and finalized this report at 2026-10-16 21:17:34 UTC.
- No runtime behavior was changed. The report identifies current durable and transient entity paths, all named durable event kinds and separate event-like streams, SQLite coverage and duplication, instruction serialization gaps, the absence of persisted High-Pcode DFG/CFG, and specific storage optimization candidates.
- Remaining limitation: no actual project database was available, so no size/throughput/working-set measurements were made. The six-million analysis count cited from the existing GTA V report is a partial analyzer workset, not a persisted database measurement.
