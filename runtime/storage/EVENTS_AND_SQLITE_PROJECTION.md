# Project Events and the SQLite Projection

This guide describes the implementation visible in the current source tree: the durable project events, where each is created, what its payload means, and how it is materialized in SQLite. It also inventories the projection tables, explains what each stores, and calls out where a relational row is only a summary of the original event.

## 1. The model in brief

The core event modules define 25 named durable project event types. They represent state changes, not arbitrary notifications. A loader, project command, or analysis path creates an EventDraft. AppendOnlyLog assigns an event ID and sequence and appends the batch to events.log. The coordinator then persists a rebuildable view in projection.sqlite, updates the in-memory model, and notifies event-bus subscribers.

The append-only history is authoritative. SQLite is a replaceable projection that can be rebuilt from that history. SQLite stores each committed event's applied identity and compact searchable history metadata; only event types with a reducer also produce a current-state row. Event payload bytes remain in the authoritative event log or its immutable retained-payload objects.

Not every durable event creates a row in a subject table. ProjectCreated and ProjectInputsChanged are recorded in the event history but have no dedicated subject-table reducer. Typed-data candidates have snapshot and tombstone reducers and current query pages.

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
    alt Fresh canonical migration frame and durable reader available
        Coordinator->>Model: advance verified SQLite checkpoint
        Note over Model: Keep the revision cursor; do not duplicate imported entity rows in RAM
    else Ordinary commit or populated in-memory model
        Coordinator->>Model: apply_batch(batch)
    end
    Coordinator->>Bus: publish(batch)
    Bus-->>Caller: Subscribers receive committed envelopes (at-least-once)
~~~

The order matters: the authoritative log is committed first, then SQLite, then the in-memory projection, then subscriber delivery. If SQLite fails after append, the event is already committed to history. The coordinator reports committed_projection_pending; recovery should retry with the same idempotency keys or rebuild from history. A SQLite batch transaction does not leave the checkpoint halfway through a failed batch.

For a fresh canonical migration, SQLite remains the queryable current-state source after the batch commits. When `SoftwareModelProjection` has no materialized entity rows, or already uses a durable-only head, the coordinator may advance its read-head cursor from the exact newly committed SQLite checkpoint and leave the entity maps empty. A populated in-memory model and ordinary event batches use the regular reducer. Migration does not build a project-sized RAM copy beside the SQLite projection. Operations that need prior Listing chunk scopes read those owner-specific rows through the checkpoint-pinned SQLite manifest.

### Existing-project open

`ProjectSession::open` opens SQLite before `AppendOnlyLog`. If the projection checkpoint and newest `event_history` row agree, the event store restores its head and walks only physical frame headers/counts to construct a bounded sequence-to-frame map. It skips frame payload bodies, does not decode every envelope, and does not rebuild per-event ID/idempotency maps in RAM. Event IDs and idempotency keys are resolved through SQLite (`event_history` primary key and the partial `event_history_idempotency` B-tree); an event detail read then locates and checksum-verifies only the containing log frame. The in-memory frame list is capped at 65,536 entries (about 10 MiB at the current frame-record layout). Canonical migration frames are limited by both 16,384 events and 48 MiB of payload. At the ten-million-event planning baseline, the count ceiling gives about 611 frames; extrapolating the measured GTA5 average of 5,225 events/frame gives about 1,915 frames, roughly 0.1–0.3 MiB of frame metadata. Unusual logs with more than 65,536 very small frames use the existing full-recovery path, which has higher I/O and per-event-index RAM costs.

For the current GTA5 project, prior telemetry measured 956,136 envelopes in 183 frames and about 10.8 seconds in full event-history recovery. The checkpoint path reads approximately 32 bytes per frame (about 5.7 KiB total), instead of reading/decode-checksumming the 591,842,750-byte log; each selected frame is still validated on demand. This defers detection of corruption in an unused frame until that frame is read. A missing/inconsistent checkpoint, mismatched history head, unsupported frame header, torn tail, or explicit retained-payload eager-verification option uses the full checked recovery path. That path remains authoritative for rebuilding SQLite and repairing only an incomplete final frame.

The partial idempotency B-tree is created additively for older projections. Its first creation scans existing `event_history` rows and adds disk usage proportional to nonempty idempotency keys; a rough 100–160 bytes per indexed row means approximately 1–1.6 GiB at ten million keys. The index remains online during chunked imports because append retries must query it between persisted batches. Subsequent opens do not rebuild it. The new frame map itself is in RAM only; no physical event offsets or event payload bytes are duplicated in SQLite.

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
    Common[Shared event rows: applied_events / event_history]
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
    Log -. selected event ID lookup .-> Persist
    Persist --> Common
    Persist --> Reduce --> Entity
    Persist --> Model --> Bus
~~~

EventBus publishes already committed envelopes to subscribers, such as the automatic-analysis scheduler. SQLite is not the event bus and does not persist its transient scheduling queue.

## 4. Envelope and payload

Before append, an event is an EventDraft. After append, it is an EventEnvelope with store-assigned event_id, global_sequence, created_at, payload_length, and checksum. It also carries project, aggregate_kind, aggregate_id, event_type, schema_version, correlation, optional causation, source_service, and idempotency_key. The envelope identifies what changed, which aggregate it concerns, who produced it, and where it falls in order; the payload holds the values needed to rebuild state.

Most built-in payloads use a deterministic compact key=value; encoding. Backslash, semicolon, and equals signs inside values are escaped. Lists and nested structures use indexed keys such as field.0.name or block.1.range.0.start. AnalyzerReferenceSet uses the same low-level field encoding but has its own schema validation and row/byte limits. The event-log envelope is separately encoded as length-delimited binary fields; it does not serialize C++ object layout.

Large payloads may be referenced by SHA-256 in the log while the bytes live in an immutable retained-blob store. Standalone `AppendOnlyLog` opens verify every committed reference by default, in batches of at most 128 references and at most four concurrent readers, with a 64 MiB combined payload-read budget. Project sessions defer this cold-payload scan on open: a current SQLite checkpoint can be reused without reading every event body, and each selected event detail still verifies its frame and retained payload. If the checkpoint is stale and recovery replays history, replay hydrates and verifies payloads before applying them. This trades eager detection of an unused damaged blob for a fast, bounded-memory open; the first operation that needs that blob reports its integrity error. Read-only blob verification uses independent file handles and can overlap safely because published payload objects are immutable. SQLite `event_history` stores only bounded search and presentation metadata; no physical offset or event payload is persisted. Only the decoded field sample remains bounded.

correlation_id connects an event to its request or run. causation_id optionally identifies an earlier cause; they are distinct. operation_id is optional in event history: the presenter reads it from a payload field when a writer supplies one. It is not automatically the same as correlation_id.

## 5. Durable event registry

| Event type (schema) | Where and when it is created | Meaning | SQLite subject-state effect |
|---|---|---|---|
| ProjectCreated (1) | ProjectSession::open when revision is zero after replay | Start of a new project history | Shared event/history rows only; project_metadata is initialized separately |
| ProjectInputsChanged (1) | PrimaryBinaryLoader before publishing initial PE facts | Identity and manifest of the primary binary input | Shared event/history rows only |
| MemoryStateChanged (2) | PrimaryBinaryLoader, once per loaded MemoryRegion | Address space/range, name, permissions, initialization, header/file mapping facts, artifact range state, and provenance | Upsert memory_regions |
| ListingStateChanged (2) | Initial Sleigh decode; also LegacyAnalysisAdapter promotion of instructions | Complete typed operand and flow snapshot plus decoder metadata | Upsert compact instructions and direct-flow rows |
| DataObjectStateChanged (1) | ProjectSession `DefineData` | One typed-data interpretation with explicit fact and candidate-selection states | Upsert data_objects and current-entity event reference |
| InstructionOverrideChanged (1) | ProjectSession typed instruction-edit command from `instruction/override` or `instruction/delete` | Address-scoped replacement, undefinition, mask/context, or revert/restore action for the sole instruction, fenced by its base publication | Insert or toggle one row in `listing_instruction_overlays`; update only that address's derived direct-flow reference |
| ListingChunkPublished (1) | Listing chunk publisher after the immutable object is staged | Publish one producer-owned instruction scope and its object identity; duplicate starts are rejected | Replace the active scope publication and derive direct-flow rows |
| ListingChunkUnpublished (1) | Listing chunk publisher when a scope is invalidated | Remove the active publication for one producer-owned scope | Clear the active scope publication and its derived direct-flow rows |
| FunctionStateChanged (5; v4 readable) | Sleigh seeds, legacy-analysis promotion, and ProjectSession create/rename/signature/committed-variable commands | Compact function snapshot with stable namespace ID, C++-safe `name`, original `source_name` provenance, exact body ranges, CFG topology, optional signature, thunk/external/stack-frame facts, and committed variables | Upsert canonical function name, exact body-range candidates, and prototype identity |
| SymbolStateChanged (5; v4 readable) | PE loader imports/exports; legacy adapter PDB and general analyzer symbols | Current symbol snapshot with stable namespace ID, classification, provenance, and canonical global name | Upsert compact symbols row and indexed global-name owner |
| SymbolRemoved (1) | LegacyAnalysisAdapter when a complete profile omits a prior analyzer symbol | Tombstone for one current symbol identity | Delete the symbols row, symbol-search posting, and current-entity event reference |
| BookmarkStateChanged (1) | GZF importer, legacy analyzer promotion, or `listing/bookmark/create` and `listing/bookmark/update` | Complete bookmark snapshot: ID, Listing entry, address space/address, color, comment, name, category, source, and modification time | Upsert `listing_bookmarks`; maintain bookmark trigram search index, deferred to one set-oriented rebuild during bulk migration |
| BookmarkRemoved (1) | `listing/bookmark/delete` | Tombstone for one project bookmark ID | Delete its `listing_bookmarks` row and FTS posting |
| AnalyzerReferenceSetStateChanged (2) | LegacyAnalysisAdapter after a completed profile with a complete output set | Replace one producer’s entire reference set for one resource scope | Replace rows in references_projection for that owner/scope |
| AnalyzerReferenceSetPart (1) | AnalysisCoordinator while publishing a complete profile | Stage one bounded row slice under a run-specific set ID | Insert hidden rows and part digest metadata; queries keep using the prior active scope |
| AnalyzerReferenceSetManifest (1) | AnalysisCoordinator after every part commits | Activate one exact ordered part collection | Verify part order, count, metadata, and payload digests; switch the owner/scope head and remove old rows in the same event transaction |
| TypeStateChanged (4; v3 readable) | ProjectSession type upsert; PDB type/signature import in legacy adapter | Complete type snapshot with stable namespace ID, a C++-safe `name`, original `source_name` provenance, and child descriptions | Upsert canonical type name |
| TypeFileStateChanged (1) | ProjectSession type-file commands; PDB header bindings in legacy adapter | Generated type-file binding snapshot | Upsert data_type_files |
| TypeRemoved (1) | ProjectSession::remove_data_type | Remove the current type while retaining the history fact | Delete data_types row; event history remains |
| TypeFileRemoved (1) | ProjectSession::remove_data_type_file | Remove the current generated-file binding | Delete data_type_files row; event history remains |
| NamespaceCreated (1) | ProjectSession namespace creation and normalized entity writes | Stable namespace ID and its initial current path | Insert one `project_namespaces` row with its final path component under namespace-ID, current-path, and namespace-search indexes |
| NamespaceRenamed (1) | `source/renameNamespace` through ProjectSession | Stable namespace ID, expected current path, and replacement path | Update the bounded subtree by stable IDs; duplicate current paths fail the unique index |
| AnalysisRunStateChanged (1) | AnalysisCoordinator and AnalysisRunTerminalGuard | Analysis-run lifecycle state | Upsert analysis_runs |

### Active persisted format versions

The active versions are centralized in [`format_versions.cppm`](format_versions.cppm) and
[`schema_registry.cppm`](../../core/events/schema_registry.cppm). `events.log` accepts physical frame version 2 only;
retained payload references use the `EVT2` descriptor. Immutable object packs use `REOBJPK1`, major version 1, minor
version 0, and codec revision 1. The recognized namespace payload schemas are `instruction-chunk` version 1 and
`binary-input` version 1. The portable primary-input manifest is version 1. SQLite uses `PRAGMA user_version=18` for
the active table/index layout and checkpoint resolver version 14. An unversioned, unsupported, corrupt, or incomplete
SQLite projection is disposable and rebuilt from the active event log. Unsupported event, object, or manifest formats
fail clearly and require recreating the project from its primary inputs; no old storage-format decoder, upcaster, or SQL
row migration is provided.

The active event registry requires every draft, replayed envelope, and SQLite write to use one registered event type and its exact active schema version. Unknown event types and superseded versions fail with a recreate-from-primary-inputs diagnostic; they cannot be silently recorded as a completed projection. Accepted events pass through the shared identity, payload, history, and checkpoint tables.

### 5.1. ProjectCreated

ProjectSession::open creates this event after opening the event log and attempting a full replay. If the resulting revision is zero, it creates ProjectCreated with aggregate_kind=project, aggregate_id=<project id>, source_service=runtime, and payload project=<project id>. It records the start of event history; it is not the command that creates the project directory or SQLite file.

SqliteProjectionStore::open inserts project_metadata(project_id, state='ready') before events are reduced. There is no ProjectCreated branch in the SQLite entity reducer: this event receives the shared applied_events, event_history, FTS, and checkpoint records. The project_metadata row is therefore not the reducer effect of ProjectCreated.

### 5.2. ProjectInputsChanged

project_inputs_changed is called from PrimaryBinaryLoader after the PE loader resolved bytes from the project-local verified materialization and checked that the memory provider opened bytes with the same digest and size. The envelope uses aggregate_kind=project, aggregate_id=<project id>, and source_service=pe_loader; its idempotency key is based on the artifact SHA-256. The original locator remains provenance only; `.recode/runtime/input-manifest.v1` binds the artifact to its immutable object and records loader mapping facts.

The payload contains artifact, name, format, locator, sha256, and size. It records the input identity, not the binary bytes. There is no project_inputs SQLite table, and this event does not update project_metadata; the checksummed file manifest and object pack live under `.recode/runtime/` outside the event projection.

### 5.3. MemoryStateChanged

PrimaryBinaryLoader creates one event for each MemoryRegion in the loaded image. The envelope uses aggregate_kind=memory, the region ID as aggregate_id, and source_service=pe_loader. The payload also records initialized/header/file-backed flags, explicit artifact-range knowledge state and values, and provenance.

SQLite maps the complete row to `memory_regions`, including initialization, header/file mapping, artifact-range state and values, and provenance. Permission and classification flags become 0/1; a conflict on entity_id updates the same current row. There is no MemoryRemoved reducer in the current event set.

### 5.4. ListingStateChanged

`listing_state_changed` serializes a decoded Instruction. During initial load, PrimaryBinaryLoader creates it after Sleigh decodes the seed-function body. During analysis, LegacyAnalysisAdapter converts instruction results to the core model and publishes them. Schema 2 preserves ID/address/space, length, mnemonic/assembly, bytes and mask, architecture, explicit provenance, every operand's text/kind/scalar interpretation/address/register descriptor/value mask/object facts, and complete direct/indirect flow targets including address spaces. It records the p-code operation count; p-code operations remain derived from the pinned bytes and decoder. Its idempotency key includes producer and a content fingerprint.

SQLite upserts instructions by entity_id and indexes current events by address. The relational row stores compact address/text/byte/flow summaries; typed operands and complete flow targets remain in the authoritative event payload or immutable chunk snapshot. This reducer does not itself materialize analyzer reference sets; references use their own complete-set contract.

### 5.5. DataObjectStateChanged and DataObjectRemoved

`DefineData` records one stable candidate identity and an inclusive address range. Different identities may overlap, so data interpretations and code/data conflicts remain available together. The command selects the submitted interpretation without deleting alternatives. The payload stores type and value `FactState`, display/value text, display flags, provenance, and candidate/selected state. Unknown, unavailable, explicitly empty, present, and deleted facts therefore have separate representations.

SQLite stores typed range keys and all current fields in `data_objects`; `current_entity_events` points to the authoritative snapshot used by `IProjectQuery::data_objects()` and bounded enumeration pages. String-valued rows maintain an external-content FTS5 trigram index over `display` and `value` in the same event transaction. The FTS index stores postings while the existing `data_objects` row remains the source for result text, avoiding a second full copy of string contents. `RemoveDataObject` appends a one-ID tombstone and deletes both the candidate row and its string-search postings. Event history retains the removal, and replay applies the same index update or deletion.

### 5.6. InstructionOverrideChanged

`instruction_override_changed` records one user edit to the sole instruction at an address in an immutable chunk publication. Its payload carries a stable override ID, operation, logical address, module, and immutable base publication identity, plus only the fields needed by that operation. Replacement events hold one schema-two typed instruction snapshot; mask and context operations store only their sparse values; `revert` and `restore` name the prior override whose active state changes. The SQLite reducer checks the active base publication inside the event transaction and rejects stale writes with a conflict before committing projection rows. Reusing an override ID is rejected by the overlay table's primary key, while a retry of the same event is handled by event idempotency.

`listing_instruction_overlays` is a sparse secondary layer over immutable `listing_chunks`. A revision-pinned instruction query applies active rows at the exact address in global event order to the one immutable base instruction. Duplicate starts or overlapping instruction coverage are rejected as corrupt state instead of being ranked or selected. The flow projection is recomputed from the base chunk plus active operations for that address, so undefinition removes a stale direct edge and reverting a replacement can restore the base edge. The in-memory software model records each edit address and invalidates only function snapshots touching a 16-byte boundary neighborhood; their instruction membership and blocks are cleared, and function metadata exposes `listingStateStale` so clients can identify invalidated CFGs. The RPC also removes generated source artifacts for affected functions, while undo/redo drops all generated source artifacts because its original affected address may no longer be present in the current query view.

### 5.7. FunctionStateChanged

function_state_changed builds a function snapshot. Main sources are initial Sleigh seed functions (source=sleigh), functions/signatures promoted from legacy analysis, and ProjectSession commands CreateFunction, RenameFunction, and AssignFunctionSignature (typically source=user for creation and signature assignment; rename passes command.source).

Schema 4 is active; schema 3 remains readable, and unsupported versions or extra fields are rejected. The payload includes ID, space/entry, a C++-safe `name`, the original `source_name` provenance, namespace/status/no_return, external-linkage state, thunk-target state and identity, optional stack-frame storage, exact indexed body ranges, CFG block IDs/kinds/ranges/edges, the complete optional signature and parameter storage, and a deterministic prototype ID. It also records only committed user-approved variables with name/type/storage/live-range states and values; transient inferred HighVariable metadata remains derived. Instruction starts and per-block instruction membership are derived from listing rows and ranges, so they are not repeated in each function event. `end` is a derived maximum-body endpoint used for candidate pruning, not an alternate body representation. Initial function discovery and analyzer publication stage at most 128 automatic events per commit; user edits remain separate per-entity events.

SQLite reduces the snapshot to `functions(entity_id, space, entry_address, end_address, name, status, source_service)`, where `name` is canonical, `function_current_by_range` rows for each exact body range, and `function_current_prototypes` for the signature ID and current event revision. `function_current_by_name` retains full namespace and canonical name. Overlapping candidates remain separate rows, and disjoint ranges do not claim their gaps. This is a compact query index, not a second CFG/signature payload. The authoritative complete snapshot and source spelling stay in event history. There is no FunctionRemoved reducer.

### 5.8. SymbolStateChanged

The core builder writes active schema 4: symbol ID, optional address/space, external identity, C++-safe name, original source-name provenance, global collision metadata, namespace, kind, primary flag, source, priority, optional data_type, and supersedes. Schema 3 remains readable. Unsupported versions and extra fields are rejected. Automatic PE symbols are published in bounded batches of 128 while preserving one event per symbol. The PE loader calls it for imports and exports; the legacy adapter publishes global PDB names. The builder sets envelope source_service=symbol. The specific provenance category is payload.source (for example import, pdb, or user), so source_service does not necessarily equal the symbol’s origin.

SQLite materializes entity_id, the actual address space, address, canonical name, namespace path, stable namespace_id, and priority. `symbols_by_current_name(name,namespace_id,entity_id)` supports exact symbol/global name resolution against current namespace identities, while composite namespace/space/address indexes support full-scope address lookup. Namespace ownership remains the complete durable namespace string and stable namespace ID carried by each event. kind, primary, external_identity, source, data_type, supersedes, and original source spelling remain in the authoritative event payload rather than separate symbols columns. Ordinary symbol queries use only the canonical name; the explicit raw event inspector is the provenance fallback.

`SymbolRemoved` carries only the stable symbol ID. It removes that current row and its trigram posting while preserving prior symbol snapshots and the tombstone in history. Its history description states only that the symbol left current project state. Generic analyzer symbol IDs begin with `symbol.legacy-analysis.<producer-hash>.`; each run reconciles only prefixes for analyzers that executed, while a complete profile sweeps the legacy prefix for renamed or retired producers.

### 5.9. AnalyzerReferenceSetStateChanged

`AnalyzerReferenceSetStateChanged` remains a complete one-event replacement for bounded sets and keeps its 100,000-row/32 MiB envelope limit. The scalable analysis path emits nonempty `AnalyzerReferenceSetPart` payloads with at most 4,096 references and at most 4 MiB each, then a manifest containing the exact ordered SHA-256 payload digests, total row count, owner, version, and read-set fingerprint. Empty complete output uses a zero-part manifest. The current active schemas are listed in [`schema_registry.cppm`](../../core/events/schema_registry.cppm).

LegacyAnalysisAdapter prepares references only when the output covers the complete declared profile (`complete_profile`). It moves the completed legacy reference vector into the commit lane, sorts it by stable source/call-site facts, and converts/encodes one bounded part at a time. The coordinator commits small part batches and publishes the manifest last. Incomplete runs and canceled multipart publications do not erase or expose a prior valid result.

Each SQL row records stable entity_id, owner, scope, publication ID, producer version/input fingerprint, source/target addresses, integer address-space IDs, kind/access, optional target entity/operand, primary/source flags, flow override, stack/location offsets, shift, origin, location subtype/name, external/entry-point flags, and provenance. The active schema is created on open; an unversioned, superseded, or incomplete SQLite database is discarded and rebuilt from the event log. Address-space names live once in a project dictionary; fixed-width big-endian BLOB keys preserve unsigned offset equality and ordering. Source and target composite indexes include the space ID, packed address, event order, entity ID, and kind. The reference table uses a composite `(set_id, entity_id)` key so staged and active rows with the same semantic ID can coexist until activation. `reference_scope_heads` selects the active set, and `reference_set_parts` records manifest-verifiable metadata. Direct listing-flow rows use the empty set ID and a distinct `listing_flow_projection` producer; code replacement and overlay cleanup remove only those derived rows. The reducer validates event type/version and requires `source_service=legacy_analysis` and `aggregate_kind=analyzer_reference_set` for all analyzer-set events.

### 5.10. TypeStateChanged, TypeFileStateChanged, and removals

TypeStateChanged (schema 3) carries a complete DataTypeDescriptor: ID/path/canonical C++ name/source-name provenance/namespace/kind/size/alignment/signedness, element type/count, source archive, declaration/comment/file ID, source priority, and DTO revision. Schema 2 remains readable; its `name` is normalized on replay and serves as the best available source spelling. Structure fields, enum values, and function-signature parameters are encoded under indexed keys with stable child IDs. Replay therefore does not need to call a PDB/archive service again.

SQLite upserts data_types(entity_id, name, kind, size, payload, revision). `name` is the canonical C++-safe identifier; kind/size and name are indexed summary fields. `payload` is deliberately empty because revision-pinned entity queries hydrate the authoritative event by ID, avoiding a second nested descriptor copy. The in-memory projection stores each descriptor as an immutable shared value, so detached snapshots copy its pointer rather than every nested field and parameter. Type edits still publish self-contained snapshots; the current query contract has no compact delta chain, and no measured workload justifies adding its replay and checkpoint rules. The revision column here stores global event sequence, not necessarily the DTO revision inside the payload. Child fields and original source spelling remain inside authoritative type events; ordinary type DTOs and history fields omit `source_name`, while the explicit raw event inspector remains the recovery path. A separate disposable search document index records only bounded searchable text and row identities for each current type and field.

TypeFileStateChanged records ID, relative_path, readonly, DTO revision, type count, and type.0...type.N. SQLite stores entity_id, relative_path, an empty payload placeholder, and event sequence in data_type_files; ordered membership is normalized into current_type_file_members. Sources include ProjectSession commands and PDB type-file binding promotion by the legacy adapter.

TypeRemoved and TypeFileRemoved are tombstone events: the history retains the deletion fact while the current row is removed. SQLite TypeRemoved deletes from data_types; TypeFileRemoved deletes from data_type_files. SQLite TypeRemoved deletes matching current_type_file_members rows; SoftwareModelProjection applies the matching in-memory binding update.

`NamespaceCreated` allocates an opaque project-local namespace ID from the next project revision and operation ordinal, then records its current C++ path. The ID is independent of the path and is replayed from the event. `NamespaceRenamed` carries the stable ID, expected current path, and new path; SQLite selects at most 4096 namespace rows from the indexed current-path subtree, stages their paths transactionally, and applies the new paths without rewriting entity snapshots. Current names are hydrated by NamespaceId on bounded entity reads. Namespace create/rename events advance type and symbol cache watermarks so the native decompiler discards descriptors containing old display names. Renames invalidate dependent artifacts for the selected namespace and its bounded descendant IDs. Duplicate current paths fail the unique index, while a freed path can be assigned to a new ID.

Global type search reads `data_type_search_documents` and its FTS5 trigram companion `data_type_search_fts`. Each current type and field has one row pointing to the owning type event; field values are indexed as searchable text without duplicating the complete descriptor. GZF migration emits ordinary `TypeStateChanged` events, so migrated types use these same indexes and bounded query pages. The indexes live in the disposable SQLite projection and are rebuilt from `events.log`. FTS postings and searchable text grow in proportion to imported types and fields; query memory remains limited to one bounded result page and its unique parent descriptors.

Prototype recovery also uses `data_type_search_by_unqualified_name(project_id,name,type_id)` when generated C omits a type's archive namespace. It reads at most two exact-name candidates and returns a type only when that spelling is unique across namespaces; ambiguous names remain unresolved. The partial index excludes field rows and is deferred during bulk projection construction, then rebuilt during finalization. At the observed GTA5 scale of 82,216 non-field type rows, its raw key payload is about 6.7 MB before SQLite B-tree overhead; estimate about 20 MB at 200,000 non-field type rows. The query keeps no process-wide RAM cache and changes work from a scan of every current type name to an indexed exact-name lookup.

Empty type/field search uses `data_type_search_page_documents`, a compact current-row sidecar carrying result identity, category, owning type, and the stable event-time sort key, plus `data_type_search_category_counts`, which stores exact per-category counts. `TypeStateChanged` and `TypeRemoved` update these rows in the same SQLite reducer transaction; count triggers maintain the small summary during ordinary edits. Search reads at most 16 summary rows, then uses `data_type_search_page_by_recent(project_id, category, created_key DESC, result_id ASC)` to fetch at most the requested page size from each applicable category. The outer grouping ranks only this bounded candidate set, so empty type search costs O(C log N + C·L log(C·L)) with C ≤ 16 categories and page size L, and retains O(C·L) rows. It does not scan all search documents or hydrate all current type events. During migration the recent-order index and count triggers are deferred; finalization builds the index once and derives exact counts with a project-scoped GROUP BY. Existing projections receive a one-time set-based SQL backfill when opened, without materializing rows in RAM or replaying event history. The sidecar and ordering B-tree use persistent disk proportional to current type/field rows; at the observed 221,394-document GTA5 scale, budget roughly 45–100 MB. There is no process-wide RAM cache. The migration still avoids per-row maintenance of the deferred ordering B-tree.

Migration finalization must also populate `data_type_search_page_documents` after type query-index updates were deferred during bulk import. It uses one set-based join from current type search documents to current event pointers, then creates the ordering B-tree, exact category counts, and insert/delete triggers. Sidecar schema version 1 identifies legacy or unfinished state and receives the same one-time SQL backfill on open; version 2 opens check only the state row and schema markers, without traversing project data. This keeps the import free of per-field sidecar writes while ensuring empty type/field pages remain complete.

GZF migration publishes generated headers after the bulk index finalizer. Header publication can append current type-file binding events and advance the current type-event pointers after the first sidecar build, so the backend rebuilds the type/field page projection once more after all migrated headers are published and before the project becomes ready. This is a project-scoped SQL join and count rebuild; it does not hydrate documents into process memory. The additional pass is limited to migration finalization and is not part of ordinary project open or search requests.

### 5.11. AnalysisRunStateChanged

AnalysisCoordinator records started before executing a run, superseded when discarding a stale snapshot, and completed after publishing results. AnalysisRunTerminalGuard attempts to record failed when a run exits incomplete, or cancelled during cooperative cancellation/project shutdown. Ordinary progress ticks are not written to event history.

SQLite upserts analysis_runs(run_id, status, sequence). This row is the latest status for a run; sequence is the latest lifecycle event. The full sequence of transitions remains in event_history.

## 6. Tables in projection.sqlite

The tables have different roles: envelope/audit tables support recovery and event history; subject-state tables hold compact current values.

### 6.1. Shared event rows and projection checkpoint

| Table | Key/columns | Purpose |
|---|---|---|
| projection_checkpoint | PK project_id; sequence | SQLite projection sequence. Upsert takes the maximum old/new sequence |
| applied_events | PK event_id; sequence; event_type | Records application of each envelope ID and its order/type |
| project_metadata | PK project_id; state | Project bootstrap row; open() creates state=ready independently of ProjectCreated |
| projection_runtime_metadata | PK key; value | Small idempotent markers for one-time repair/backfill of disposable projection accelerators |

applied_events records application, not payload. event_history stores searchable summary metadata without payload bytes and has a partial index on `(project_id, idempotency_key, sequence_key)` for nonempty keys. Event details are resolved on demand from the authoritative event log by stable event identity; the event-history primary key supplies the sequence, and the bounded in-memory physical-frame map selects the frame to verify.

### 6.2. Subject-state tables

| Table | Main contents | Events that change it |
|---|---|---|
| memory_regions | entity_id, space, range, name, readable/writable/executable, initialized/header/file mapping facts, artifact range state/value, provenance | MemoryStateChanged upsert |
| instructions | entity_id, address/space, length, text/bytes, mask, flow summary, p-code count, source | ListingStateChanged upsert; chunk publications do not add per-instruction rows |
| functions | entity_id, space, entry/end, name/status/source | FunctionStateChanged upsert |
| symbols | entity_id, address space/address, name, namespace path/ID, priority, kind/source, bounded global-search text | SymbolStateChanged upsert and SymbolRemoved tombstone; `symbols_by_namespace_name(namespace_id,name,entity_id)` narrows qualified symbol search to selected namespace IDs |
| symbol_search_fts | FTS row identity, symbol name, and global identity/address text | Trigram-accelerated import/export/global substring search; updated atomically with the current symbol row |
| analysis_runs | run_id, current status, latest sequence | AnalysisRunStateChanged upsert |
| data_types | entity_id, name/kind/size, empty payload placeholder, sequence revision | TypeStateChanged upsert; TypeRemoved delete |
| data_type_files | entity_id, relative_path, empty payload placeholder, sequence revision | TypeFileStateChanged upsert; TypeFileRemoved delete |
| project_namespaces | project, stable namespace ID, original and current paths, final path component, last namespace revision | NamespaceCreated/NamespaceRenamed; unique by ID and current path, with subtree, qualified-path-prefix, and final-component-prefix indexes |
| current_entity_events | project, aggregate family, entity identity, selected event ID and stable sequence keys | Latest full-snapshot event pointer for functions, symbols, memory regions, typed-data candidates, types, and type files; point reads resolve one type-file binding, while a partial recent-order index serves current symbol pages |
| function_current_by_entry | project, space, exact entry, body end, entity identity, event ID and sequence | Function entry/body lookup and deterministic candidate pages; multiple entity IDs at one entry remain distinct |
| function_current_by_range | project, space, exact start/end keys, range ordinal, entity identity, event ID and sequence | Exact containment candidates across disjoint ranges, overlapping candidates, and shared tails |
| function_current_by_name | project, entity identity, exact name, current namespace path and stable namespace ID, event ID and sequence | Exact-name search; `function_current_by_name_namespace` supports name-first lookup, while `function_current_by_namespace_name(project_id,namespace_id,name,entity_id)` narrows qualified searches and namespace-scope expansion |
| function_current_prototypes | project, entity identity, signature ID, event ID and sequence | Compact lookup of the current function prototype identity without duplicating signature payloads |
| instruction_current_by_address | project, space, exact address, entity identity, event ID and sequence | Direct `ListingStateChanged` lookup and range pages; chunk-backed listing rows remain owned by the object manifest |
| current_type_file_members | project, file identity, ordinal, member type identity | Indexed current type-file membership, including type/file removal effects |
| data_type_search_documents | project, parent type, result identity, current event, category, and bounded searchable text | Current type/field search counts, SQL substring filtering, result grouping, and page hydration |
| data_type_search_fts | FTS row identity and bounded type/field searchable text | Trigram-accelerated substring filtering for Global Search type and field results |
| data_type_search_page_documents | project, parent type, result identity, category, and current event-time sort key | Empty-query category-specific keyset pages; maintained incrementally by type reducers |
| data_type_search_category_counts | project, exact search category, and current row count | Bounded exact empty-query totals; updated by sidecar triggers outside bulk import |
| data_type_search_page_state | project and derived-page schema version | Makes additive backfill idempotent when opening older projections |

Non-empty type/field searches of at least three supported ASCII characters materialize FTS5 trigram candidate row IDs before counting or paging. The SQL keeps candidate IDs outermost, uses the parent-type and field-type indexes to expand related fields, and joins current events by the complete identity key. Type-file-path matches walk the small current file catalog and use the reverse `(project_id,file_id,type_id)` membership index; they do not scan all type memberships. This query path retains no project-wide RAM cache. The reverse membership index is built with the deferred secondary indexes after bulk migration.

Qualified entity searches split the final `::` into a direct namespace plus name fragment, and also resolve the complete input as a namespace prefix. Both namespace matches use `project_namespaces_by_search_path` with SQLite `NOCASE`, which makes ASCII path comparisons case-insensitive while retaining indexed lookup after namespace renames. The symbols, functions, and type documents are reached through namespace-first indexes using the resulting stable namespace IDs; their name predicates use SQLite LIKE or FTS, which also ignore ASCII case. For leaf fragments of at least three supported ASCII characters, the direct-name branch uses the existing trigram index; shorter fragments examine only rows in the selected namespace. Global Search also returns child namespaces as a separate result kind. The same `project_namespaces_by_search_path` index supports qualified path prefixes, while `project_namespaces_by_leaf_name` supports unqualified final-component prefixes. Namespace results keep stable namespace IDs, resolve their current paths at query time, and page by the indexed path order; renames therefore update the visible name and continuation cursor without a transient project-wide RAM catalog. These two B-trees add one persistent key per namespace, with no retained RAM index, and are deferred during bulk migration so GZF import does not maintain them per namespace row. The namespace search count and page each use an indexed path range; work is O(log N + M) for M matching namespace rows, independent of unrelated entities. The qualified symbol/function indexes add one persistent B-tree entry per namespaced symbol or function (O(S+F) additional SQLite index storage and write work, with no retained RAM index) and avoid an O(N) name/namespace scan on each request. At the planning baseline, the function index adds at most 200,000 entries; symbol-index cardinality depends on the project's symbol count because the 500,000-reference planning figure does not imply a symbol count. For hundreds of thousands of namespaced rows combined, disk use is expected to be in the tens of MiB, depending on actual namespace, entity, and project ID lengths. Query cost is O(log N) to locate namespace paths plus the matching namespace subtree and selected entity candidates; it is independent of unrelated project rows.
| references_projection | entity_id, producer/scope, typed source/target facts, provenance, event ordering | AnalyzerReferenceSetStateChanged scoped replacement; ListingStateChanged direct call/jump materialization |
| listing_scopes | Project/binary module, producer, address space, aligned bounds, scope version, visibility, provenance | Current chunk-backed scope resolution; object references and scope versions are validated by the active listing format |
| listing_chunks | Publication and candidate identity, object reference, entry count, publication sequence | Immutable chunk-object metadata referenced by active publications |
| listing_active_publications | Active publication per project/scope/candidate with address sort key | Replaced atomically by ListingChunkPublished or invalidation reducers; indexed by project, scope, address space, and start key |
| listing_instruction_overlays | Sparse user operations keyed by project and override ID, indexed by address and candidate scope | InstructionOverrideChanged insert; revert/restore update active flag and event order without rewriting the base chunk |
| listing_chunk_scopes | Producer/candidate scope-to-object ownership and publication identity | Publication reducers replace the indexed object reference with the active scope contents |
| listing_scope_row_counts | One count-only row per occupied 16 KiB scope, including expanded/compact row totals and candidate count | Exact Listing positions, local scope boundaries, and dirty-scope rank maintenance; stores no instruction/function/reference payload |
| listing_rank_blocks, listing_rank_superblocks, listing_rank_megablocks, listing_rank_gigablocks, listing_rank_totals | Count aggregates over bounded groups of 1,024 children, ending in one exact project total | Absolute Listing position selection and exact scrollbar size; every direct change updates only affected parent groups |
| listing_rank_backfill_state, `listing_rank_backfill_scopes`, `listing_rank_schema_state` | Rank compatibility version, readiness/progress, and an indexed bounded work queue | Existing SQLite projections rebuild missing rank metadata in cancellable background batches without blocking project open |
| data_objects | entity identity, address space/range and sort keys, type/value knowledge states, display/value, flags, selection, provenance | DataObjectStateChanged upsert and DataObjectRemoved tombstone; `(provenance,entity_id)` supports bounded producer reconciliation |
| data_object_string_search_fts | External-content trigram postings for the display and value columns of current string-valued data objects | DataObjectStateChanged maintains postings atomically with the row; DataObjectRemoved removes them |

When an interactive listing page needs function ownership for several instruction addresses, the query contract accepts
the bounded address batch and the SQLite provider resolves the earliest-entry containing function for each address in
one set-oriented statement. It uses `function_current_by_range_address` for exact body-range containment and
`function_current_by_entry` for the stable owner tie-break. The request is capped at 512 addresses and the SQL is split
into batches of at most 300 addresses to remain below SQLite builds with the 999-variable limit. This avoids issuing a
separate function lookup for every instruction in the visible page; the point-query API remains available for singular
interactive lookups.

Typed data objects are separate from instructions and functions. `DataObjectStateChanged` and `DataObjectRemoved` reducers maintain overlapping interpretations independently by entity identity, and revision-pinned `IProjectQuery` pages hydrate each candidate from its authoritative event. Listing root lookup ranks explicit non-analyzer selections ahead of analyzer facts, then uses event order and identity for deterministic ties. Analyzer data provenance is length-delimited by producer name; each run reconciles exact executed-producer scopes through keyset pages of at most 512 rows using `data_objects_by_provenance_entity`. Complete profiles also retire rows written with the older unscoped `legacy-analysis` token.

Chunk-backed Listing publications use the schema-versioned `listing_scopes`, `listing_chunks`, and `listing_active_publications` manifest. `listing_chunk_scopes` indexes each producer scope and its immutable object reference. The active Listing enforces one instruction start per address; duplicate rows are reported as corrupt state instead of being ranked or selected. `listing_instruction_overlays` stores replacements, visibility, mask, and processor-context edits for the sole instruction at an address. `sqlite_listing_query.cppm` pins a read-only transaction at the projection checkpoint, verifies objects on demand, and returns bounded forward/reverse pages, inclusive address-space ranges, or the instruction covering one point. Chunk records do not create per-instruction `instructions` rows; `ListingStateChanged` maintains the compact address-level instruction projection and direct-flow references. Chunk reduction and sparse overlay changes update direct-flow references in the same write transaction.

The project-model address cursor API continues direct instruction events, function entries, and symbols by their
indexed `(space, address_key, entity_id)` keys. Each request reads at most 513 index rows (512 results and one
continuation probe) and returns at most 512 typed rows; it does not count or offset through the remaining project.
Function and address-scoped instruction pages seek through their project/space/address primary indexes, while symbol
pages use `symbols_by_address` and join only the selected current event identities. A separate global instruction
cursor follows `(space, address_key)` across every address space. `SoftwareModelProjection::instructions()` uses that
cursor to stream direct events while merging chunk candidates, instead of first building a project-sized address map.
This is still a compatibility materializer: it retains the final complete instruction vector. The primary WebView
Listing reads indexed mixed rows from SQLite and does not build or retain that compatibility vector.

The WebView Listing's exact global row positions come from the count-only `listing_scope_row_counts` table. Each row
summarizes one occupied 16 KiB address scope; it stores row counts and boundaries, never instruction, function, or
reference payloads. Expanded and compact row counts are aggregated through 1,024-scope blocks, 1,024-block
superblocks, 1,024-superblock megablocks, and 1,024-megablock gigablocks. Since supported addresses use SQLite's
nonnegative signed 64-bit range, at most 512 top-level gigablock summaries exist per address space. An absolute
position lookup scans at most that top set and at most 1,024 child summaries at each lower level, then materializes
only the selected 16 KiB scope. Exact totals are stored once per project. Rank rows and their parent summaries are
updated in the same SQLite transaction as directly affected entities; existing projections backfill missing ranks
in cancellable bounded batches after they become interactive. Persistent growth is one count row per occupied
16 KiB scope plus progressively smaller parent summaries; RAM use for the index is independent of project size. At
the 200,000-function/10-million-instruction planning baseline, a layout with one occupied scope per function has
about 200,000 scope rows; the pathological one-scope-per-instruction case reaches 10 million rows. A rough SQLite
table-plus-index estimate is 200-300 bytes per scope row (about 40-60 MiB for 200,000 rows, or 2-3 GiB for 10
million), plus under 0.2% parent summaries. This is a schema-based estimate, not a measured GTA 5 result; the actual
occupied-scope count and database-size delta must be measured on representative projects before claiming a disk
budget.

Canonical migration finalization computes one page of at most 128 scope counts in bounded RAM and writes the resulting
rows with bind-limit-aware multi-row SQL. Empty rows are deleted in bounded groups, and affected 16 MiB rank blocks are
deduplicated before they enter the next level of the rank tree. Five unique indexes on the dirty scope/block queues
deduplicate repeated changes without an extra per-event existence query. Entity insert triggers use
`INSERT OR IGNORE`; update triggers use an explicit `ON CONFLICT ... DO NOTHING` action because SQLite can inherit
the enclosing entity UPSERT's conflict policy inside trigger statements. This keeps repeated function/symbol changes
idempotent and avoids one rank upsert plus one rank-block enqueue for every dirty scope. The dirty queues are drained
before the project becomes ready. Peak queue
storage scales with distinct affected scopes, not event count; the additional unique scope B-tree is estimated at
roughly 50-80 bytes per live scope (10-16 MiB for 200,000; 0.5-0.8 GiB for a pathological 10-million-scope queue),
while the C++ rank-row buffer remains below about 32 KiB per page. The SQLite migration cache remains capped at
256 MiB. The next full migration measures actual queue size, disk delta, and finalization time.

The exact PE section catalog reads only each loader-owned region's start and end scope (at most 512 regions per
request). These metadata reads use bounded-transient cache admission: they may use the shared interactive capacity for
one scope at a time, do not add newly loaded groups to the per-reader Listing LRU, and release the scope when its
segment positions and final row address have been computed. Broad rank backfills and sequential compatibility scans
continue to preserve the configured 64 MiB interactive reserve; viewport pages use the regular interactive cache.
This keeps `listing/info` from filling the page cache with every segment boundary before the first viewport request.

### 6.3. History, search, and payload inspection

event_history has one card per (project_id,event_id). Its columns are project_id, event_id, sequence_key, created_key, aggregate_kind, aggregate_id, event_type, schema_version, correlation_id, causation_id, source_service, idempotency_key, payload_length, checksum, search_text, title, summary, description, and operation_id. It does not contain payload bytes.

The event_history_recent, event_history_kind_recent, event_history_source_recent, event_history_target_recent, and event_history_operation_recent B-tree indexes support newest-first pages and exact filters. sequence_key and created_key are zero-padded decimal text, preserving exact unsigned 64-bit ordering without relying on signed SQLite INTEGER range.

event_history_fts_v2 is an FTS5 trigram index over search_text for substring matching. project_id and event_id are UNINDEXED there. event_history_fts_v2_keys is a normal key table that supports indexed idempotency checks. FTS is rebuildable from event_history.search_text. A projection_runtime_metadata marker makes the key-table backfill idempotent across crashes and prevents reopening an already indexed history from scanning the full FTS table again; ordinary event writes maintain the key table with each FTS row.

data_type_search_fts is a separate FTS5 trigram index because event-history search text intentionally omits nested type-field names and should not dictate current-catalog search semantics. Its rowids match data_type_search_documents rowids. Both the document rows and FTS entries are replaceable projections rebuilt from authoritative current type events.

List pages do not load payload. event_history_detail reads the selected card from event_history, resolves its event ID through the authoritative event store, verifies the recovered frame and checks its envelope metadata against the card, then returns the complete payload on demand. For registered active schemas, the presenter decodes a bounded field view; for large reference sets, it shows the header and up to four examples. Unknown event types and superseded versions fail projection replay, so they cannot appear as completed opaque history cards. The SQLite projection does not keep another payload copy.

Human-readable title/summary/description values are derived presentation fields, not new authoritative facts. The presenter uses facts established by the active payload schema. Type descriptions may compare a prior event for the same aggregate at a lower sequence. Replay can refresh these descriptions without changing event payloads.

~~~mermaid
flowchart TD
    Project[project_id]
    Project --> Metadata[project_metadata]
    Project --> Checkpoint[projection_checkpoint]
    Project --> History[event_history]
    History --> Applied[applied_events]
    History --> FTS[event_history_fts_v2]
    FTS --> FTSKeys[event_history_fts_v2_keys]
    Log --> Payload[complete event payload]
    Payload --> Memory[memory_regions]
    Payload --> Instructions[instructions]
    Payload --> Functions[functions]
    Payload --> Symbols[symbols]
    Payload --> Analysis[analysis_runs]
    Payload --> Types[data_types]
    Payload --> TypeFiles[data_type_files]
    Payload --> Namespaces[project_namespaces]
    Payload --> Refs[references_projection]
    Payload --> DataObjects[data_objects]
~~~

This diagram shows logical flow, not physical SQL foreign keys. Current CREATE TABLE statements do not declare foreign keys between event history and subject tables; the write code and replay maintain consistency.

### 6.4. Full reference row shape

The logical references_projection columns are set_id, entity_id, producer_id, resource_scope, producer_version, read_set_fingerprint, source_space_id, source_address, source_address_key, target_space_id, target_address, target_address_key, target_entity, operand_index, kind, origin, location_kind, offset_present, reference_offset, shift_present, reference_shift, location_name, primary_reference, source_reference, flow_override_present, flow_override_space, flow_override_address, flow_override_kind, flow_override_target_present, flow_override_target_space, flow_override_target_address, stack_offset, external, entry_point, access, provenance, order_sequence, and order_index. `reference_address_spaces` maps names to integer IDs. Eight-byte big-endian BLOB keys preserve unsigned address ordering independently of SQLite's signed integer affinity; an empty BLOB denotes a missing target. Optional target/operand/offset/shift/override facts use presence flags where defined and empty text for absent values where the schema has no separate presence column. Composite source and target indexes include event ordering, in addition to the `(set_id, entity_id)` key and producer/scope replacement index. The table does not declare a foreign key to event_history.

## 7. Limits that matter when reading the projection

1. SQLite keeps compact searchable history and current-state indexes; complete event payloads remain in the event log or retained-payload objects. functions lacks full body ranges/CFG/signature columns; symbols lacks several classification fields; instructions does not normalize operands.
2. ProjectCreated and ProjectInputsChanged appear in event history but have no subject reducer. Unknown kinds behave similarly until a reducer is added.
4. references_projection contains analyzer-owned complete sets and separately owned direct call/jump references derived from listing state/chunks. Staged analyzer rows are invisible until a valid manifest switches the owner/scope head. Ordinary fallthrough is implicit and omitted unless its origin is explicitly user-defined.
5. Type deletion removes current state but keeps applied_events and event_history; the authoritative event payload remains in the event log.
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

When opening a project, ProjectSession opens the authoritative event log and the active SQLite projection, then calls `ProjectionCoordinator::recover`. A checkpoint records the project, exact event-history prefix (revision, final event ID, and chained SHA-256 identity), derived branch identity, projection schema and reducer versions, and active immutable-object manifest identity. Recovery verifies those values against the current log and objects. A matching head reuses SQLite without event writes; a matching earlier prefix persists only its missing tail. A missing, ahead, divergent, unsupported, or corrupt projection is cleared and rebuilt from the active event history. This replaces disposable derived rows; it does not translate another storage model. Recovery still streams all project events into the in-memory model, so checkpoint reuse reduces SQLite writes rather than eliminating RAM restoration. Batches are bounded, cancellation is reported, and each committed batch can be resumed. Recovery does not run the PE loader, analyzers, or decompiler again: event payloads must contain the values needed for reconstruction.

For a regular commit, SQLite persists the whole batch in `BEGIN IMMEDIATE`, writes event/history/entity rows, advances `projection_checkpoint` once to the exact batch-end history position, and commits one transaction. The authoritative event log was flushed first. The coordinator then applies the batch to the in-memory model and publishes it to EventBus; it does not issue a redundant PASSIVE WAL checkpoint after each batch. SQLite's default 1000-page PASSIVE auto-checkpoint remains enabled, and recovery requests one final PASSIVE checkpoint after replay or rebuild.

Ordinary project projections keep `journal_mode=WAL` and `synchronous=FULL`, allowing readers to proceed while a writer applies an event batch. A bounded GZF migration requests `journal_mode=DELETE` so SQLite does not retain a migration-sized WAL beside the growing canonical projection. During the explicitly disposable bulk projection build only, it temporarily uses `synchronous=OFF`; the append-only event log and immutable objects remain authoritative, and an interrupted or incomplete SQLite projection must be rebuilt before the project can open. The migration rebuilds deferred secondary indexes and search postings, restores the prior synchronous and cache settings, shrinks SQLite's page cache, and returns to the configured runtime journal mode (normally WAL) before exposing the project. If an existing WAL database cannot switch modes because a reader is active, open retains WAL, records the effective mode in `storage.sqlite_projection.open`, and can retry the conversion on a later idle open. Ordinary bounded event commits continue through the shared coordinator and use FULL-or-stronger durability; a failure after event-log append but before projection commit still returns `committed_projection_pending`. Tuning runs may use `EXTRA`, but normal commits may not use NORMAL or OFF. Page-size changes apply only when creating a database, and benchmarks record the effective settings. See [SQLite's synchronous PRAGMA documentation](https://www.sqlite.org/pragma.html#pragma_synchronous) and [WAL auto-checkpoint documentation](https://www.sqlite.org/pragma.html#pragma_wal_autocheckpoint).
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

When adding or changing a durable event, update the builder/schema, in-memory reducer, SQLite mapping/DDL, history field decoder and presentation, recovery behavior, and focused tests. The local [runtime/storage/AGENTS.md](AGENTS.md) specifically requires updating the history presenter and focused tests when an event kind, payload, or state effect changes.

