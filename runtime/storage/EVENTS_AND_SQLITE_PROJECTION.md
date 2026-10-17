# Project Events and the SQLite Projection

This guide describes the implementation visible in the current source tree: the durable project events, where each is created, what its payload means, and how it is materialized in SQLite. It also inventories the projection tables, explains what each stores, and calls out where a relational row is only a summary of the original event.

## 1. The model in brief

The core event modules define 13 named durable project event types. They represent state changes, not arbitrary notifications. A loader, project command, or analysis path creates an EventDraft. AppendOnlyLog assigns an event ID and sequence and appends the batch to events.log. The coordinator then persists a rebuildable view in projection.sqlite, updates the in-memory model, and notifies event-bus subscribers.

The append-only history is authoritative. SQLite is a replaceable projection that can be rebuilt from that history. SQLite stores each committed event in several useful forms: applied identity and checkpoint, a local payload copy for event inspection, an indexed history card, and—only for event types with a reducer—a compact current-state row.

Not every durable event creates a row in a subject table. ProjectCreated and ProjectInputsChanged are recorded in the event history but have no dedicated subject-table reducer. Conversely, data_objects is declared in SQLite, but no current event reducer populates it.

## 2. Three different meanings of “event”

| Family | Declaration | Purpose | In events.log / SQLite event history? |
|---|---|---|---|
| Durable project-state events | core/events/*.cppm and EventEnvelope | Record replayable facts about project state | Yes |
| Analyzer triggers | services/analyzers/shared/src/analyzer_types.cppm, EventKind / AnalysisEvent | Schedule analyzers and pass affected addresses/change kinds | No. These are transient notifications; accepted outputs become durable project events |
| Debug-session events | core/domain/debugger.cppm, DebugEvent | Deliver process output, stops, exceptions, thread/module changes, breakpoints, and watchpoints | No. These belong to a debugger session stream |

Analysis progress and telemetry logs/spans are separate as well. Progress ticks reach observers while work is running, but they do not each become AnalysisRunStateChanged events. The durable history records run lifecycle state.

## 3. From a change to SQLite

~~~mermaid
sequenceDiagram
    autonumber
    actor Caller as Command / loader / analyzer
    participant Session as ProjectSession
    participant Coordinator as ProjectionCoordinator
    participant Log as AppendOnlyLog (events.log)
    participant SQLite as SqliteProjectionStore
    participant Model as SoftwareModelProjection
    participant Bus as EventBus

    Caller->>Session: Create EventDraft (type, aggregate, payload, correlation)
    Session->>Coordinator: commit(drafts, expected_revision)
    Coordinator->>Log: append(project, drafts)
    Log-->>Coordinator: EventBatch with EventId and global_sequence
    Note over Log: History is authoritative; large payloads may be stored in content-addressed blobs
    Coordinator->>SQLite: persist_batch(batch)
    Note over SQLite: One BEGIN IMMEDIATE / COMMIT transaction covers the batch
    SQLite->>SQLite: Event rows + history + reducer + one batch checkpoint
    Coordinator->>Model: apply_batch(batch)
    Coordinator->>Bus: publish(batch)
    Bus-->>Caller: Subscribers receive committed envelopes (at-least-once)
~~~

The order matters: the authoritative log is committed first, then SQLite, then the in-memory projection, then subscriber delivery. If SQLite fails after append, the event is already committed to history. The coordinator reports committed_projection_pending; recovery should retry with the same idempotency keys or rebuild from history. A SQLite batch transaction does not leave the checkpoint halfway through a failed batch.

~~~mermaid
flowchart LR
    subgraph Producers[Change producers]
        Open[Project open]
        Loader[PE loader and Sleigh decode]
        Commands[ProjectSession commands]
        Analysis[AnalysisCoordinator and legacy adapter]
    end
    Draft[EventDraft in core/events]
    Log[events.log: authoritative history]
    Blob[Immutable SHA-256 payload blobs]
    Persist[SqliteProjectionStore.persist_batch]
    Common[Shared event rows: applied_events / projection_events / event_history]
    Reduce[Reducer selected by event_type]
    Entity[Current-state tables]
    Model[In-memory SoftwareModelProjection]
    Bus[EventBus and subscribers]

    Open --> Draft
    Loader --> Draft
    Commands --> Draft
    Analysis --> Draft
    Draft --> Log
    Log -. payload above inline limit .-> Blob
    Log --> Persist
    Persist --> Common
    Persist --> Reduce --> Entity
    Persist --> Model --> Bus
~~~

EventBus publishes already committed envelopes to subscribers, such as the automatic-analysis scheduler. SQLite is not the event bus and does not persist its transient scheduling queue.

## 4. Envelope and payload

Before append, an event is an EventDraft. After append, it is an EventEnvelope with store-assigned event_id, global_sequence, created_at, payload_length, and checksum. It also carries project, aggregate_kind, aggregate_id, event_type, schema_version, correlation, optional causation, source_service, and idempotency_key. The envelope identifies what changed, which aggregate it concerns, who produced it, and where it falls in order; the payload holds the values needed to rebuild state.

Most built-in payloads use a deterministic compact key=value; encoding. Backslash, semicolon, and equals signs inside values are escaped. Lists and nested structures use indexed keys such as field.0.name or block.1.range.0.start. AnalyzerReferenceSet uses the same low-level field encoding but has its own schema validation and row/byte limits. The event-log envelope is separately encoded as length-delimited binary fields; it does not serialize C++ object layout.

Large payloads may be referenced by SHA-256 in the log while the bytes live in an immutable retained-blob store. The payload is read and verified before reduction. SQLite projection_events.payload keeps a copy for inspecting a selected event; event_history is for searchable list rows and does not contain payload bytes.

correlation_id connects an event to its request or run. causation_id optionally identifies an earlier cause; they are distinct. operation_id is optional in event history: the presenter reads it from a payload field when a writer supplies one. It is not automatically the same as correlation_id.

## 5. Durable event registry

| Event type (schema) | Where and when it is created | Meaning | SQLite subject-state effect |
|---|---|---|---|
| ProjectCreated (1) | ProjectSession::open when revision is zero after replay | Start of a new project history | Shared event/history rows only; project_metadata is initialized separately |
| ProjectInputsChanged (1) | PrimaryBinaryLoader before publishing initial PE facts | Identity and manifest of the primary binary input | Shared event/history rows only |
| MemoryStateChanged (1) | PrimaryBinaryLoader, once per loaded MemoryRegion | Address space, range, name, and R/W/X permissions | Upsert memory_regions |
| ListingStateChanged (1) | Initial Sleigh decode; also LegacyAnalysisAdapter promotion of instructions | Snapshot of a decoded instruction | Upsert instructions |
| InstructionOverrideChanged (1) | ProjectSession typed instruction-edit command from `instruction/override` or legacy `instruction/delete` | Address-scoped replacement, undefinition, mask/context, alternative, or revert/restore action with stable candidate and optional base-publication precondition | Insert or toggle one row in `listing_instruction_overlays`; update only that address's derived direct-flow reference |
| FunctionStateChanged (1) | Sleigh seeds, legacy-analysis promotion, and ProjectSession create/rename/signature commands | Complete function snapshot | Upsert compact functions row |
| SymbolStateChanged (3) | PE loader imports/exports; legacy adapter PDB symbols | Current symbol snapshot, including classification and provenance | Upsert compact symbols row |
| AnalyzerReferenceSetStateChanged (2; schema 1 remains readable) | LegacyAnalysisAdapter after a completed profile with a complete output set | Replace one producer’s entire reference set for one resource scope | Replace rows in references_projection for that owner/scope |
| TypeStateChanged (2) | ProjectSession type upsert; PDB type/signature import in legacy adapter | Complete type snapshot and child descriptions | Upsert data_types |
| TypeFileStateChanged (1) | ProjectSession type-file commands; PDB header bindings in legacy adapter | Generated type-file binding snapshot | Upsert data_type_files |
| TypeRemoved (1) | ProjectSession::remove_data_type | Remove the current type while retaining the history fact | Delete data_types row; event history remains |
| TypeFileRemoved (1) | ProjectSession::remove_data_type_file | Remove the current generated-file binding | Delete data_type_files row; event history remains |
| AnalysisRunStateChanged (1) | AnalysisCoordinator and AnalysisRunTerminalGuard | Analysis-run lifecycle state | Upsert analysis_runs |

All named events also pass through the shared event identity, payload, history, and checkpoint tables. Unknown or new event types can pass through this common path too; without a reducer they do not change a subject-state table.

### 5.1. ProjectCreated

ProjectSession::open creates this event after opening the event log and attempting a full replay. If the resulting revision is zero, it creates ProjectCreated with aggregate_kind=project, aggregate_id=<project id>, source_service=runtime, and payload project=<project id>. It records the start of event history; it is not the command that creates the project directory or SQLite file.

SqliteProjectionStore::open inserts project_metadata(project_id, state='ready') before events are reduced. There is no ProjectCreated branch in the SQLite entity reducer: this event receives the shared applied_events, projection_events, event_history, FTS, and checkpoint records. The project_metadata row is therefore not the reducer effect of ProjectCreated.

### 5.2. ProjectInputsChanged

project_inputs_changed is called from PrimaryBinaryLoader after the PE loader resolved bytes from the project-local verified materialization and checked that the memory provider opened bytes with the same digest and size. The envelope uses aggregate_kind=project, aggregate_id=<project id>, and source_service=pe_loader; its idempotency key is based on the artifact SHA-256. The original locator remains provenance only; `.recode/runtime/input-manifest.v1` binds the artifact to its immutable object and records loader mapping facts.

The payload contains artifact, name, format, locator, sha256, and size. It records the input identity, not the binary bytes. There is no project_inputs SQLite table, and this event does not update project_metadata; the checksummed file manifest and object pack live under `.recode/runtime/` outside the event projection.

### 5.3. MemoryStateChanged

PrimaryBinaryLoader creates one event for each MemoryRegion in the loaded image. The envelope uses aggregate_kind=memory, the region ID as aggregate_id, and source_service=pe_loader. The payload fields are id, space, start, end, name, r, w, and x.

SQLite maps these values to memory_regions(entity_id, space, start_address, end_address, name, readable, writable, executable). Permission flags become 0/1; a conflict on entity_id updates the same current row. There is no MemoryRemoved reducer in the current event set.

### 5.4. ListingStateChanged

listing_state_changed serializes a decoded Instruction. During initial load, PrimaryBinaryLoader creates it after Sleigh decodes the seed-function body. During legacy analysis, LegacyAnalysisAdapter converts legacy instruction results to the core model and publishes them. source_service comes from instruction.provenance, defaulting to sleigh when empty. The payload includes ID/address/space, length, mnemonic, assembly, bytes and instruction mask in hex, operands, flow kind/fallthrough/terminal/target, and p-code operation count. Its idempotency key includes producer and a content fingerprint.

SQLite upserts instructions by entity_id. The relational row stores space, address, length, mnemonic, assembly, bytes, instruction_mask, flow fields, pcode_count, and source_service. Operands are not split into SQL columns; they remain in projection_events.payload. This reducer does not itself materialize analyzer reference sets; references use their own complete-set contract.

### 5.5. InstructionOverrideChanged

`instruction_override_changed` records one user edit to a candidate from an immutable chunk publication. Its payload carries a stable override ID, operation, logical address, module, base producer/candidate/publication, resulting candidate identity, and only the fields needed by that operation. Replacement and alternative events hold one decoded instruction snapshot; mask and context operations store only their sparse values; `revert` and `restore` name the prior override whose active state changes. The SQLite reducer checks the active base publication inside the event transaction and rejects stale writes with a conflict before committing projection rows. Reusing an override ID is rejected by the overlay table's primary key, while a retry of the same event is handled by event idempotency.

`listing_instruction_overlays` is a sparse secondary layer over immutable `listing_chunks`. A revision-pinned candidate query merges active rows by exact address and candidate scope in global event order. It preserves overlapping alternatives and returns all interpretations in stable order. The selected flow projection is recomputed from the base chunk plus active operations for that address, so undefinition removes a stale direct edge and reverting a replacement can restore the base edge. The in-memory software model records each edit address and invalidates only function snapshots touching a 16-byte boundary neighborhood; their instruction membership and blocks are cleared, and function metadata exposes `listingStateStale` so clients can identify invalidated CFGs. The RPC also removes generated source artifacts for affected functions, while undo/redo drops all generated source artifacts because its original affected address may no longer be present in the current query view.

### 5.6. FunctionStateChanged

function_state_changed builds a function snapshot. Main sources are initial Sleigh seed functions (source=sleigh), functions/signatures promoted from legacy analysis, and ProjectSession commands CreateFunction, RenameFunction, and AssignFunctionSignature (typically source=user for creation and signature assignment; rename passes command.source).

The payload is much richer than the SQL functions row. It includes ID, space/entry/name/namespace/status/no_return, indexed body ranges, instruction starts, basic-block topology (IDs, kinds, ranges, instructions, successors, and predecessors), the full signature, and return/parameter storage. The end field remains as a compact maximum-body endpoint for compatibility.

SQLite reduces the snapshot to functions(entity_id, space, entry_address, end_address, name, status, source_service). This is a compact current index, not the complete CFG/signature model. The full serialized snapshot stays in projection_events.payload. There is no FunctionRemoved reducer.

### 5.7. SymbolStateChanged

The core builder writes schema 3: symbol ID, optional address/space, external identity, name, namespace, kind, primary flag, source, priority, optional data_type, and supersedes. The PE loader calls it for imports and exports; the legacy adapter publishes global PDB names. The builder sets envelope source_service=symbol. The specific provenance category is payload.source (for example import, pdb, or user), so source_service does not necessarily equal the symbol’s origin.

SQLite materializes entity_id, space, address, name, namespace, and priority. The reducer sets SQL space to ram when an address exists and to an empty string when it does not; it does not read address_space from the payload. kind, primary, external_identity, source, data_type, and supersedes remain in projection_events.payload rather than separate symbols columns. For provenance/address-space questions, inspect the full event payload, not only the SQL summary row.

### 5.8. AnalyzerReferenceSetStateChanged

This is the complete-reference-set contract. The builder requires nonempty scope, producer, producer version, and input fingerprint; validates stable row IDs and provenance; sorts rows; rejects duplicate IDs; and limits one event to 100,000 references and 32 MiB. Schema 2 stores scope, producer_id, producer_version, read_set_fingerprint, and indexed reference rows with kind, origin, location subtype, offset, shift, and location name. The decoder continues to accept schema-1 rows and their original stable IDs.

LegacyAnalysisAdapter emits it only when the output covers the complete declared profile (complete_profile). An incomplete run does not publish an empty set, so it cannot erase a prior valid result. The reducer deletes only rows owned by the exact pair (producer_id, resource_scope), then inserts the new complete set. A valid empty set intentionally clears that owner/scope; other producers and scopes remain.

Each SQL row records stable entity_id, owner, scope, producer version/input fingerprint, source/target addresses and spaces, kind/access, optional target entity/operand, primary/source flags, flow override, stack/location offsets, shift, origin, location subtype/name, external/entry-point flags, and provenance. The schema is created and additively migrated on open; owner, source-address, and target-address indexes support scoped replacement and both address lookup directions. The reducer validates event type/version and requires source_service=legacy_analysis and aggregate_kind=analyzer_reference_set.

### 5.9. TypeStateChanged, TypeFileStateChanged, and removals

TypeStateChanged (schema 2) carries a complete DataTypeDescriptor: ID/path/name/namespace/kind/size/alignment/signedness, element type/count, source archive, declaration/comment/file ID, source priority, and DTO revision. Structure fields, enum values, and function-signature parameters are encoded under indexed keys with stable child IDs. Replay therefore does not need to call a PDB/archive service again.

SQLite upserts data_types(entity_id, name, kind, size, payload, revision). name/kind/size are indexed summary fields; the full payload is kept in payload. The revision column here stores global event sequence, not necessarily the DTO revision inside the payload. Child fields/enums/parameters are not normalized into child tables yet.

TypeFileStateChanged records ID, relative_path, readonly, DTO revision, type count, and type.0...type.N. SQLite stores entity_id, relative_path, full payload, and event sequence in data_type_files. Sources include ProjectSession commands and PDB type-file binding promotion by the legacy adapter.

TypeRemoved and TypeFileRemoved are tombstone events: the history retains the deletion fact while the current row is removed. SQLite TypeRemoved deletes from data_types; TypeFileRemoved deletes from data_type_files. The SQLite TypeRemoved branch does not rewrite existing data_type_files payloads, so their embedded type lists are not automatically updated by that SQL delete. SoftwareModelProjection is a separate reducer and may perform additional in-memory binding updates.

### 5.10. AnalysisRunStateChanged

AnalysisCoordinator records started before executing a run, superseded when discarding a stale snapshot, and completed after publishing results. AnalysisRunTerminalGuard attempts to record failed when a run exits incomplete, or cancelled during cooperative cancellation/project shutdown. Ordinary progress ticks are not written to event history.

SQLite upserts analysis_runs(run_id, status, sequence). This row is the latest status for a run; sequence is the latest lifecycle event. The full sequence of transitions remains in event_history.

## 6. Tables in projection.sqlite

The tables have different roles: envelope/audit tables support recovery and event history; subject-state tables hold compact current values.

### 6.1. Shared event rows and projection checkpoint

| Table | Key/columns | Purpose |
|---|---|---|
| projection_checkpoint | PK project_id; sequence | SQLite projection sequence. Upsert takes the maximum old/new sequence |
| applied_events | PK event_id; sequence; event_type | Records application of each envelope ID and its order/type |
| projection_events | PK event_id; sequence; event_type; source_service; payload | Local copy of event metadata and complete payload; supplies payload to the history inspector |
| project_metadata | PK project_id; state | Project bootstrap row; open() creates state=ready independently of ProjectCreated |

applied_events records application, not payload. projection_events is a local payload copy for projection/history use, but authoritative replay reads the append-only log.

### 6.2. Subject-state tables

| Table | Main contents | Events that change it |
|---|---|---|
| memory_regions | entity_id, space, range, name, readable/writable/executable | MemoryStateChanged upsert |
| instructions | Legacy entity_id, address/space, length, text/bytes, mask, flow, p-code count, source | ListingStateChanged upsert; new chunk publications do not add per-instruction rows |
| functions | entity_id, space, entry/end, name/status/source | FunctionStateChanged upsert |
| symbols | entity_id, space/address, name, namespace, priority | SymbolStateChanged upsert |
| analysis_runs | run_id, current status, latest sequence | AnalysisRunStateChanged upsert |
| data_types | entity_id, name/kind/size, full payload, sequence revision | TypeStateChanged upsert; TypeRemoved delete |
| data_type_files | entity_id, relative_path, full payload, sequence revision | TypeFileStateChanged upsert; TypeFileRemoved delete |
| references_projection | entity_id, producer/scope, typed source/target facts, provenance, event ordering | AnalyzerReferenceSetStateChanged scoped replacement; ListingStateChanged direct call/jump materialization |
| listing_scopes | Project/binary module, producer, address space, aligned bounds, scope version, visibility, provenance | Current chunk-backed scope resolution; schema version recorded in listing_schema_versions |
| listing_chunks | Publication and candidate identity, object reference, entry count, publication sequence | Immutable chunk-object metadata referenced by active publications |
| listing_active_publications | Active publication per project/scope/candidate with address sort key | Replaced atomically by ListingChunkPublished or invalidation reducers; indexed by project, scope, address space, and start key |
| listing_instruction_overlays | Sparse user operations keyed by project and override ID, indexed by address and candidate scope | InstructionOverrideChanged insert; revert/restore update active flag and event order without rewriting the base chunk |
| listing_chunk_scopes | Compatibility ownership mapping from producer/candidate scope to object identity | Retained while old ownership readers and cleanup logic migrate to the active manifest |
| listing_schema_versions | Project-local listing manifest schema version | Guards additive schema evolution and refuses unsupported future versions |
| data_objects | entity_id, address, type, value | Table exists, but current sqlite_projection_store.cppm has no INSERT/UPDATE/DELETE reducer |

data_objects should be distinguished from instructions. The domain and in-memory query model know DataObject, but the current SQLite event reducer has no registered DataObjectStateChanged (or equivalent) event. The table declaration alone does not show that the current pipeline writes rows there.

Chunk-backed listing publications use the schema-versioned `listing_scopes`, `listing_chunks`, and
`listing_active_publications` manifest alongside the legacy `listing_chunk_scopes` ownership index. The manifest maps
active producer/candidate publications to immutable object references, scope versions, visibility, provenance, and
publication sequence. `listing_instruction_overlays` adds only edited candidate snapshots or sparse mask/context
fields and preserves stable candidate IDs through history toggles. `sqlite_listing_query.cppm` pins a read-only transaction at the projection checkpoint, verifies
objects on demand, and returns bounded forward/reverse pages, inclusive address-space range reads, or every candidate
interval covering one point. It preserves overlapping alternatives and reports a scope-local undecoded gap. New chunk
records do not create per-instruction `instructions` rows; old `ListingStateChanged` events continue to populate that
legacy read view. Chunk reduction and sparse overlay changes extract, replace, or clear direct-flow references in the
same write transaction. RPC exposes the candidate provider through `listing/candidatePage`, `listing/candidateRange`,
and `listing/candidateAddress`, and writes edits through `instruction/override`.

### 6.3. History, search, and payload inspection

event_history has one card per (project_id,event_id). Its columns are project_id, event_id, sequence_key, created_key, aggregate_kind, aggregate_id, event_type, schema_version, correlation_id, causation_id, source_service, idempotency_key, payload_length, checksum, search_text, title, summary, description, and operation_id. It does not contain payload bytes.

The event_history_recent, event_history_kind_recent, event_history_source_recent, event_history_target_recent, and event_history_operation_recent B-tree indexes support newest-first pages and exact filters. sequence_key and created_key are zero-padded decimal text, preserving exact unsigned 64-bit ordering without relying on signed SQLite INTEGER range.

event_history_fts_v2 is an FTS5 trigram index over search_text for substring matching. project_id and event_id are UNINDEXED there. event_history_fts_v2_keys is a normal key table that supports indexed idempotency checks. FTS is rebuildable from event_history.search_text.

List pages do not load payload. event_history_detail joins a selected event card to projection_events and reads at most substr(payload, 1, 65536). For known field schemas, the presenter decodes a bounded field view; for large reference sets, it shows the header and up to four examples. A truncated payload is marked partial; unknown types are marked opaque/unsupported. The event itself remains in the payload store.

Human-readable title/summary/description values are derived presentation fields, not new authoritative facts. For known events, the presenter uses facts established by the payload; unknown kinds receive cautious generic wording. Type descriptions may compare a prior event for the same aggregate at a lower sequence. Replay can refresh these descriptions without changing event payloads.

~~~mermaid
flowchart TD
    Project[project_id]
    Project --> Metadata[project_metadata]
    Project --> Checkpoint[projection_checkpoint]
    Project --> History[event_history]
    History --> Applied[applied_events]
    History --> EventCopy[projection_events]
    History --> FTS[event_history_fts_v2]
    FTS --> FTSKeys[event_history_fts_v2_keys]
    EventCopy --> Payload[complete event payload]
    Payload --> Memory[memory_regions]
    Payload --> Instructions[instructions]
    Payload --> Functions[functions]
    Payload --> Symbols[symbols]
    Payload --> Analysis[analysis_runs]
    Payload --> Types[data_types]
    Payload --> TypeFiles[data_type_files]
    Payload --> Refs[references_projection]
    Payload -. no current reducer .-> DataObjects[data_objects]
~~~

This diagram shows logical flow, not physical SQL foreign keys. Current CREATE TABLE statements do not declare foreign keys between event history and subject tables; the write code and replay maintain consistency.

### 6.4. Full reference row shape

The logical references_projection columns are entity_id, producer_id, resource_scope, producer_version, read_set_fingerprint, source_space, source_address, source_address_key, target_space, target_address, target_address_key, target_entity, operand_index, kind, origin, location_kind, offset_present, reference_offset, shift_present, reference_shift, location_name, primary_reference, source_reference, flow_override_present, flow_override_space, flow_override_address, flow_override_kind, flow_override_target_present, flow_override_target_space, flow_override_target_address, stack_offset, external, entry_point, access, provenance, order_sequence, and order_index. Exact decimal address keys preserve unsigned offsets independently of SQLite's signed integer affinity; optional target/operand/offset/shift/override facts use presence flags where defined and empty text for absent values where the schema has no separate presence column. Composite source and target indexes include event ordering, in addition to the entity primary key and producer/scope replacement index. The table does not declare a foreign key to event_history.

## 7. Limits that matter when reading the projection

1. projection_events keeps the complete payload while subject tables often keep only a summary. functions lacks full body ranges/CFG/signature columns; symbols lacks several classification fields; instructions does not normalize operands.
2. ProjectCreated and ProjectInputsChanged appear in event history but have no subject reducer. Unknown kinds behave similarly until a reducer is added.
3. data_objects exists in schema without a current event reducer. A domain/query type does not by itself prove a durable SQLite path.
4. references_projection contains analyzer-owned complete sets and direct call/jump references derived from ListingStateChanged. Ordinary fallthrough is implicit and omitted unless its origin is explicitly user-defined.
5. Type deletion removes current state but keeps applied_events, projection_events, and event_history.
6. project_metadata.state=ready is SQLite bootstrap state, not the ProjectCreated reducer result.
7. Type fields, enum members, signature parameters, and file membership remain packed in payloads rather than normalized child tables.
8. MutationCommand permits an event_type string. If a type is unknown to the SQLite presenter/reducer, the common event/history path can retain it without a specialized entity mutation.

## 8. Analyzer triggers and debugger events are separate

### Analyzer triggers

recode::analyzer::EventKind currently includes memory_added, external_added, external_changed, external_entry_added, code_added, data_added, data_archive_added, address_table_added, embedded_media_added, symbol_added, pdb_symbol_added, pdb_type_added, reference_added, function_added, function_changed, flow_changed, and constant_added. AnalysisMutation/AnalysisEvent carry an address, sequence, removal flag, and coalesced-batch metadata. These are not the same names as durable MemoryStateChanged or ListingStateChanged: a trigger wakes an analyzer; a validated result is committed as one or more project EventDrafts.

### Debug session events

core::DebugEvent has separate kinds: process_output, process_created, process_exited, thread_created, thread_exited, module_loaded, module_unloaded, breakpoint_hit, watchpoint_hit, exception, and execution_stopped. They travel through the debugger RPC/session event queue and have no reducer in projection.sqlite.

### Generic analyzer commands

MutationCommand carries event_type, aggregate_kind, aggregate_id, source_service, and payload. AnalysisCoordinator wraps those values in an EventDraft; without inspecting a specific producer, this should not be counted as another named core event. A new command kind needs schema/decoder and the required in-memory and SQLite reducers if it should have current materialized state. Otherwise, it remains in the shared history.

## 9. Replay, atomicity, and recovery

When opening a project, ProjectSession opens events.log, opens/migrates projection.sqlite, then calls ProjectionCoordinator::rebuild. Rebuild reads history from revision 1, reconstructs the in-memory model, and persists the committed events back into the projection store. It does not run the PE loader, analyzers, or decompiler again: event payloads must contain the values needed for reconstruction.

For a regular commit, SQLite persists the whole batch in `BEGIN IMMEDIATE`, writes event/history/entity rows, advances `projection_checkpoint` once to the maximum persisted sequence, and commits one transaction. The authoritative event log was flushed first. The coordinator then applies the batch to the in-memory model and publishes it to EventBus; it does not issue a redundant PASSIVE WAL checkpoint after each batch. SQLite's default 1000-page PASSIVE auto-checkpoint remains enabled, and projection rebuild requests one final PASSIVE checkpoint after replay.

The projection writer keeps `journal_mode=WAL` and `synchronous=FULL`. In WAL mode, FULL requests a WAL sync at each transaction commit, so SQLite commits are durable across application or system crashes when the VFS, operating system, filesystem, and storage hardware honor sync and locking requests. The append-only event log remains authoritative and SQLite remains disposable/rebuildable; a failure after the event-log append but before SQLite commit still returns `committed_projection_pending`. Tuning runs may select `EXTRA`, which is no stronger than FULL in WAL mode, but may not select NORMAL or OFF because either would weaken the commit durability contract. Page-size changes apply only when creating a new database, and the benchmark records the effective settings returned by the live writer. See [SQLite's synchronous PRAGMA documentation](https://www.sqlite.org/pragma.html#pragma_synchronous) and [WAL auto-checkpoint documentation](https://www.sqlite.org/pragma.html#pragma_wal_autocheckpoint).

### Legacy listing migration and compatibility

After the normal event replay, `ProjectSession::open` scans remaining `ListingStateChanged` current rows in aligned 256 KiB address scopes. For each scope it hashes the ordered source sequence, complete legacy event payload, and selected provenance; publishes a standard version-one immutable listing chunk with producer `legacy-listing-migration-v1` and candidate `legacy-selected-v1`; then verifies the object, every compatibility snapshot, and exact-address query results. Historical events and their payloads stay untouched. Migration checkpoints are written with the chunk publication in the same SQLite event transaction. Only after verification does a second SQLite transaction mark the checkpoint verified and delete legacy instruction rows for that exact address scope. The in-memory legacy rows are then released for that scope.

| Project or executable state | Open behavior | Compatibility status |
|---|---|---|
| Legacy event log with old `ListingStateChanged` rows and no migration checkpoint | Replay restores the old selected model; migration publishes and verifies each scope before deleting its SQLite rows. | Supported; old event details remain queryable. |
| Interrupted migration with an object but no committed publication | The unreferenced immutable object is ignored; legacy rows remain and the scope is published again. | Resumable; object garbage collection is not part of migration. |
| Interrupted migration after publication/checkpoint but before cleanup | The matching source digest reuses the recorded publication, verifies it again, then finalizes cleanup. | Idempotent and resumable. |
| Reopen after verified cleanup or rebuild after deleting `projection.sqlite` | Replay reconstructs the old history and migration publications; SQLite checkpoints and current views are rebuilt from authoritative history and objects. | Supported; historical detail remains available. |
| Mixed legacy rows and already chunk-backed scopes | Only remaining legacy scopes are migrated; existing producer publications and user overlays retain their independent identities. | Supported by per-scope source digests and publication ownership. |
| Future unsupported `listing_schema_versions` value | Store open returns an unsupported-schema diagnostic before project recovery. | Rejected explicitly; no silent downgrade. |
| Chunk-aware version-one executable | The migration uses the existing `ListingChunkPublished` schema and additive SQLite columns/tables, leaving the manifest schema version at one. | On-disk formats are readable by the T10 chunk-aware baseline; older executables predating chunk events are not supported. |

The stable source mapping is the ordered old event sequence plus its exact serialized instruction snapshot and provenance; the migration input digest identifies that selected scope. The published object's content identity and standard publication event identity make retries deterministic. Direct-flow references are rebuilt through the existing listing-flow producer from the selected instruction facts. SQLite remains disposable, so rollback or rebuild never depends on the deleted legacy rows: the immutable old events plus referenced chunk objects contain the recoverable state.

Practical consequences:

- The source guarantee is the event log, not SQLite.
- Deleting a current subject row does not delete its event history.
- After an append succeeds but projection persistence fails, retry with the same batch/idempotency identity or rebuild from history; do not issue a new command for the same action.

## 10. Source links and change checklist

- Event types and payload builders: [core/events README](../../core/events/README.md), [events.cppm](../../core/events/events.cppm), [event.cppm](../../core/events/event.cppm), and the neighboring typed event modules.
- Store/projection contracts: [event_store.cppm](../../core/contracts/event_store.cppm), [projection.cppm](../../core/contracts/projection.cppm), [event_bus.cppm](../../core/contracts/event_bus.cppm).
- Event IDs, sequence, encoding, replay: [append_only_log.cppm](../event_store/append_only_log.cppm), [event_codec.cppm](../event_store/event_codec.cppm), [replay.cppm](../event_store/replay.cppm).
- Commit, apply, and notify: [projection_coordinator.cppm](../projections/projection_coordinator.cppm), [project_session.cppm](../project/project_session.cppm), [event_bus.cppm](../event_bus/event_bus.cppm).
- Event generators: [primary_binary_loader.cppm](../project/loading/primary_binary_loader.cppm), [analysis_coordinator.cppm](../project/analysis/analysis_coordinator.cppm), [legacy_analysis_adapter.cppm](../project/analysis/legacy_analysis_adapter.cppm).
- SQLite schema/reducers/history presenter: [sqlite_projection_store.cppm](sqlite_projection_store.cppm) and [reference_projection.cppm](reference_projection.cppm); in-memory reducer: [software_model_projection.cppm](../projections/software_model_projection.cppm).
- Analyzer trigger and debugger models: [analyzer_types.cppm](../../services/analyzers/shared/src/analyzer_types.cppm), [debugger.cppm](../../core/domain/debugger.cppm).
- Focused coverage: [event_history_description_tests.cppm](../tests/event_history_description_tests.cppm), [runtime_tests.cppm](../tests/runtime_tests.cppm), [software_model_reference_tests.cppm](../project/tests/software_model_reference_tests.cppm), [project_tests.cppm](../project/tests/project_tests.cppm), [event_codec_tests.cppm](../../core/tests/event_codec_tests.cppm).

When adding or changing a durable event, update the builder/schema, in-memory reducer, SQLite mapping/DDL/migration, history field decoder and presentation, replay behavior, and focused tests. The local [runtime/storage/AGENTS.md](AGENTS.md) specifically requires updating the history presenter and focused tests when an event kind, payload, or state effect changes.

