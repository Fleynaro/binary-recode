# Runtime Storage

Storage is an implementation detail behind [`../../core/contracts/projection.cppm`](../../core/contracts/projection.cppm).

- [`sqlite_connection.cppm`](sqlite_connection.cppm) owns RAII SQLite connections and error conversion.
- [`sqlite/`](sqlite/README.md) contains the move-only prepared-statement owner with checked bind, step, and finalize operations.
- [`sqlite_projection_store.cppm`](sqlite_projection_store.cppm) persists applied-event identities, event payloads, checkpoints, and materialized `memory_regions`, `symbols`, `functions`, `instructions`, `analysis_runs`, `data_types`, and `data_type_files` rows in `projection.sqlite`. Type children remain in deterministic snapshot payloads until normalized child indexes are added.

The event log remains authoritative. SQLite is a replaceable materialized view and may be rebuilt by [`../event_store/replay.cppm`](../event_store/replay.cppm).
