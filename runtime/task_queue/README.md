# Runtime Task Queue

This module directory owns durable runtime task persistence for expensive, restartable project work. The first
implementation is a SQLite task-state store designed to be shared with durable decompilation artifacts and dependency
indexes in the project-local runtime.sqlite sidecar. It remains independent from projection.sqlite, which is a
rebuildable view of events.log.

## Structure and navigation

- [sqlite_task_queue.cppm](sqlite_task_queue.cppm) defines serializable task requests and records, pending-only
  coalescing, queue configuration, pre-append dispatch gates, atomic claims, retry/failure transitions, leases, and
  bounded queue status/list queries.
- [dependency_index.cppm](dependency_index.cppm) stores portable source/CFG/DFG artifact JSON, inferred prototypes,
  indexed dependency edges in both directions, coverage state, and arbitrarily nested pointer/field/array access paths.
  Address-backed `globalSymbol` reverse queries also include unresolved instruction references stored under the matching
  `memory_region` key, so symbols remain findable before analysis can resolve a stable reference target identity.
  Its leased keyset backfill persists the current revision/cursor, function fingerprints, last-seen revision, and
  initialization state. Each page stages unresolved identities, durably queues them, then advances the cursor so a
  crash can replay a page without losing work. Artifact replacement and the matching dependency-index replacement
  share one SQLite transaction and SHA-256 digest.
- [dispatcher.cppm](dispatcher.cppm) runs a heartbeat thread and the queue's persisted number of worker slots. Idle
  slots receive claim turns in round-robin order; SQLite still enforces the cross-session concurrency ceiling. Each
  task handler is submitted to the shared runtime WorkerPool, which remains the process-wide execution cap. Handlers
  run outside SQLite write transactions, and the dispatcher records lease-checked completion or capped exponential
  retries. Local producers wake idle slots, which also poll to notice work inserted by another session.
- [decompilation_snapshot.cppm](decompilation_snapshot.cppm) serializes portable source, prototype, High CFG, and
  High-P-Code/DFG data and extracts ordered pointer/field/array dependencies from generated source. Field paths retain
  every nesting step, while current coverage stays partial until all memory and alias classes are proven.
- [runtime.cppm](../runtime.cppm) exports the public runtime aggregate that exposes this queue module to runtime
  clients.
- [CMakeLists.txt](../CMakeLists.txt) registers the module with the runtime C++23 module target.
- [task_queue_runtime_tests.cppm](../tests/task_queue_runtime_tests.cppm) contains focused SQLite queue persistence
  tests. The owning CTest executable and its build registration are configured in
  [tests CMakeLists](../tests/CMakeLists.txt).
- [sqlite_connection.cppm](../storage/sqlite_connection.cppm) supplies the shared SQLite wrapper, WAL/FULL durability
  settings, prepared statements, and bounded query telemetry.
- [project_session.cppm](../project/project_session.cppm) owns the lifecycle: open the sidecar, recover events.log and
  the projection, release queue gates left by a previous process, and start the resumable function inventory worker.
  After the first complete inventory, mutation fan-out combines reverse-index hits with only pending/partial/unknown
  function rows; it keeps unchanged fingerprints reusable while rescanning later project revisions.
- [projection_coordinator.cppm](../projections/projection_coordinator.cppm) owns the serialized event
  append/projection boundary where pre-append enqueue hooks must run.
- [build.bat](../../build.bat) is the repository build entry point. Use the focused rpc or analyzer mode because those
  targets depend on the runtime module; add --test for registered coverage.

## Dependencies and invariants

The module imports the C++23 standard library, core diagnostics, shared observability, and the runtime SQLite wrapper.
SQLite is obtained through the root vcpkg.json and runtime CMake package integration; do not introduce a separate
SQLite dependency. Queue rows use stable serialized payloads and never store callbacks, pointers, or native objects.

Pending deduplication is unique per queue, task kind, and resource key. A repeated request updates a still-pending row
to the newest requested generation without allowing a stale lower revision to downgrade its fingerprint or gate.
Running rows are deliberately excluded from that uniqueness constraint, so a new request can create a pending
successor while older work finishes. Pre-append mutation batches remain unclaimable until the project
event/projection boundary or recovery releases their gate.

Queue schema version 3 adds a monotonic per-queue revision and a durable FTS5 trigram index over bounded task metadata.
The status RPC exposes the revision so visible clients can refresh task history only after durable state changes.
History pages use descending task IDs: cursor zero returns the newest rows, and each subsequent cursor returns older
rows. State, escaped function-identity-prefix, and literal substring filters are applied by SQLite before the page
limit; the search index excludes serialized task payloads. Schema migration rebuilds the postings and advances the
version marker in one transaction, preserving historical task rows.

The shared `runtime.sqlite` file is tagged with application ID `0x52454344` (`RECD`). Project open checks the file's
identity and runs SQLite integrity verification before queue recovery or schema migration. An incompatible or corrupt
sidecar blocks project open with a recovery diagnostic and is preserved; it is never discarded like the rebuildable
`projection.sqlite` database because it can contain unprocessed durable work.

When a project opens, the decompilation lane inherits the shared runtime worker count as its durable claim ceiling.
Multiple queue slots provide per-project admission and round-robin selection, while the shared WorkerPool bounds actual
native work across projects and unrelated runtime operations. The per-project dispatcher uses lightweight threads to
wait for shared-pool capacity; it does not create additional native decompiler workers.

Artifact input fingerprints cover the function snapshot itself and omit the project-wide revision counter, which would
otherwise invalidate every function after an unrelated event. The artifact read also compares its publishing task ID
with the newest durable decompilation request for that function; a newer gated, pending, running, retrying, or failed
request makes the prior artifact a cache miss until a current generation publishes successfully. The sidecar queue
schema is initialized before artifact reads, and the project revision remains stored as artifact provenance.

Each durable native artifact also retains a versioned `rpcBuildInput` provenance object containing the markup, High-Pcode
operations and varnodes, instruction/debug mappings, recovered locals, and complete High CFG metadata required to rebuild
RPC presentations and generated-test snapshots. Unsigned native addresses use decimal strings in this portable payload.
Clean source reads restore an attached `rpcArtifact` when available; otherwise they rebuild the presentation from
`rpcBuildInput` and transactionally attach it without another native decompilation. Missing or legacy native artifacts
are materialized through the durable queue. Both payloads participate in the artifact digest. User-selected source
overlays stay in their process-local presentation layer and are never written into the clean durable projection.

Dependency-index schema version 4 persists a registry-initialized watermark separately from the current enumeration
cursor. A later project revision restarts the keyset walk without marking unchanged functions dirty; changed
fingerprints, newly observed identities, and incomplete coverage states alone generate backfill jobs. Functions not
observed by the completed current scan are marked removed and have their stale reverse edges and artifacts pruned.
While a current scan is incomplete, mutation handlers can still use the initialized registry because every committed
mutation marks affected identities pending before it appends its event; the incomplete set is paged alongside any
useful reverse hits. Before the first complete registry exists, mutation handlers retain the bounded conservative
project-function enumeration.

The `taskQueue/status` RPC includes the backfill registry flag, current enumeration state/revision, cursor function,
observed function count, and active lease state. The queue viewer uses those fields to distinguish initial inventory
construction from a revision refresh.

## Backup, upgrades, and retained history

`runtime.sqlite` is durable project state, not a disposable projection. A consistent project backup must preserve it
alongside `events.log` and any retained event payload objects. Use SQLite's online backup API (or stop the backend and
checkpoint the WAL before taking a filesystem copy) so committed WAL pages are not omitted. Queue/schema application
IDs and versions are checked on open; schema upgrades must remain transactional and must preserve gated work, leases,
artifacts, and dependency coverage. An unknown application ID or failed integrity check blocks project open and keeps
the file in place for explicit recovery or restore.

This first version retains terminal queue rows without an automatic age or count limit so the task viewer can inspect
history across restarts. Long-lived high-volume projects can therefore grow `runtime.sqlite`; a future retention policy
must prune only terminal history and must preserve active/retry rows plus any aggregate counters needed to interpret
status. Durable artifact JSON and its RPC presentation payloads are stored uncompressed in this version. The 200,000-row
synthetic benchmark measures the dependency/task sidecar footprint and one representative artifact payload, but it does
not estimate real High-Pcode/CFG payload distributions, process RSS, native decompilation throughput, or UI polling cost.

## Validation

The focused test target is recode_runtime_tests; CTest registers it as recode_runtime_tests. Follow the root
[AGENTS.md](../../AGENTS.md) instructions and use build.bat rpc --test or the narrowest supported wrapper mode after
changing this module. Do not run formatting or static analysis unless explicitly requested.
