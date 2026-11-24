# Runtime Projections

Projections own current query views and the ordered event-reduction boundary. `SoftwareModelProjection` keeps ordinary reducer-owned project entities behind one shared lock and creates immutable query snapshots at a single revision. References are queried from the SQLite materialized view instead of being copied into a process-wide index.

Canonical migration frames first commit their rows to SQLite. When `SoftwareModelProjection` is empty or already using a durable-only read head, the coordinator advances that head from the exact checkpoint instead of decoding and retaining another copy of imported functions, symbols, types, data objects, and instructions. A populated in-memory model and ordinary event batches still use the regular reducer. Listing-scope replacement reads prior owner scopes from the revision-pinned SQLite manifest. This adds no project-sized cache or disk data and keeps migration-time model RAM independent of imported entity count.

- [`software_model_projection.cppm`](software_model_projection.cppm) reduces memory, instruction, function, symbol, data-type, and generic generated-source file/member events. It also exposes the bounded current-function text-search contract backed by the pinned SQLite entity query. Replaying the same event history rebuilds the same current model.
- [`../storage/reference_projection.cppm`](../storage/reference_projection.cppm) stores analyzer references and instruction-derived direct call/jump rows in one table, with indexed source and target address keys.
- [`../storage/sqlite_reference_query.cppm`](../storage/sqlite_reference_query.cppm) performs bounded source/target reads, one-query target batches, and keyset-paged source-address-range scans using the persistent composite index; range scans avoid repeated counts and offset work, while pinned readers keep their SQLite transaction for the snapshot lifetime.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the Ghidra source comparison, transferred reference behavior, intentional event/projection differences, known gaps, and follow-up work.
- [`software_model/README.md`](software_model/README.md) describes query copies, bounded content fingerprints, and reference materialization.
- Project event application stages all row changes before publication; a rejected event batch leaves the previous visible model intact.
- Direct listing call/jump references are rebuilt from listing events; ordinary sequential flow stays implicit and is not stored unless an explicit user-defined fallthrough row exists. Complete analyzer reference sets replace only their matching producer/resource scope. XREFs and flow arrows query the same indexed SQLite rows in both directions.

The project commit coordinator lives in [`../project`](../project/README.md); storage interfaces are defined under [`../storage`](../storage/README.md). Module and dependency registration is in [`CMakeLists.txt`](CMakeLists.txt).
