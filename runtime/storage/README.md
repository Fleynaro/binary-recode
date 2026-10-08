# Runtime Storage

Storage is an implementation detail behind [`../../core/contracts/projection.cppm`](../../core/contracts/projection.cppm).

- [`sqlite_connection.cppm`](sqlite_connection.cppm) owns RAII SQLite connections and error conversion.
- [`sqlite/`](sqlite/README.md) contains the move-only prepared-statement owner with checked bind, step, and finalize operations.
- [`sqlite_projection_store.cppm`](sqlite_projection_store.cppm) persists applied-event identities, event payloads, checkpoints, materialized `memory_regions`, `symbols`, `functions`, `instructions`, `analysis_runs`, `data_types`, and `data_type_files` rows, plus the project-scoped `event_history` metadata and trigram FTS5 index in `projection.sqlite`. Event history is rebuilt with projection replay and queried with literal substring terms, exact filters, snapshot watermarks, and descending keyset cursors; existing event rows are reindexed from their persisted search projection when the replacement index is first opened. Payload bytes are fetched only for an inspector selection. The history presenter decodes known key/value and hypothesis event schemas while preserving unknown event kinds as opaque records. Type children remain in deterministic snapshot payloads until normalized child indexes are added.
- Metadata-only `FunctionMetadataStateChanged` events update the function name, no-return flag, and signature columns without replacing existing body bounds. If no compatibility row exists yet, SQLite keeps a zero-length entry anchor because the legacy schema does not represent an empty body.
- [`retained_blob_store.cppm`](retained_blob_store.cppm) stores immutable event payload bytes by SHA-256 in digest-sharded files. It stages and verifies bytes before atomic rename, checks size and digest on reads, and exposes deterministic write checkpoints for recovery tests. Stream flush and rename are not a device power-loss guarantee; unpublished post-rename blobs may remain orphaned until retention cleanup is implemented.

The event log remains authoritative together with every retained payload it references. SQLite is a replaceable materialized view and may be rebuilt by [`../event_store/replay.cppm`](../event_store/replay.cppm). Current replay hydrates a referenced payload into the event envelope before projection use, so event-frame size is bounded while a full graph payload can still occupy memory; paged cold-blob residency remains follow-up work.

SQLite FTS5 is a runtime requirement for project-wide event search. The vcpkg manifest enables the official `sqlite3[fts5]` feature so new native builds can create and query the history index.

An abrupt process termination can also leave a flushed temporary file before rename or an unreferenced digest file after rename. Both remain harmless to committed history and are retained until a reference-aware cleanup policy is implemented.
