# Runtime Task Queue

`runtime/task_queue` owns generic durable task storage and dispatch. Its SQLite rows represent named task lanes, serializable requests, lifecycle state, retry timing, leases, and bounded searchable history. The implementation does not own decompilation artifacts, source-derived dependency edges, or index coverage; those live in [`../decompilation_index/README.md`](../decompilation_index/README.md).

## Structure and ownership

- [`sqlite_task_queue.cppm`](sqlite_task_queue.cppm) exports the `recode.runtime.task_queue.sqlite_store` module. It defines generic task requests and records, named-lane configuration, pending coalescing, successor rows for requests that arrive after claim, pre-append dispatch gates, atomic claims, retries, leases, status/history queries, and a durable SQLite FTS5 index for literal history search.
- [`dispatcher.cppm`](dispatcher.cppm) exports `recode.runtime.task_queue.dispatcher`. It runs registered handlers for claimed durable tasks, maintains leases, records bounded completion/retry outcomes, and submits work through the shared runtime worker pool. While dispatch is enabled, its heartbeat renews the current project session each second and rechecks for abandoned leases every 10 seconds; the indexed recovery only considers running task rows whose owning session heartbeat has been stale for two minutes, so a process that exits just before a project opens cannot strand a page until the one-hour task lease expires.
- [`../runtime.cppm`](../runtime.cppm) includes the public queue modules in the runtime aggregate without importing the decompilation-index package.
- [`../project/project_session.cppm`](../project/project_session.cppm) is the current composition root. It configures the project's decompilation lane and wires its handler to the separate decompilation-index package; that integration does not make the queue implementation decompiler-owned.
- [`../rpc/service/task_queue.cppm`](../rpc/service/task_queue.cppm) exposes bounded lane status and task history. Reverse dependency lookup and dependency-index coverage are handled by [`../rpc/service/decompilation_index.cppm`](../rpc/service/decompilation_index.cppm).
- [`../storage/sqlite_connection.cppm`](../storage/sqlite_connection.cppm) provides the shared connection, prepared statements, SQLite pragmas, and bounded SQL telemetry.
- [`../tests/task_queue_runtime_tests.cppm`](../tests/task_queue_runtime_tests.cppm) tests queue persistence, pending coalescing, same-input and changed-input running successors, mutation gates, recovery, claims, retries, SQLite history search, and durable dispatch. Registration is in [`../tests/CMakeLists.txt`](../tests/CMakeLists.txt); the current focused executable is `recode_runtime_tests`.
- [`../../build.bat`](../../build.bat) is the supported build entry point. Use `build.bat rpc --test` for the narrowest registered integration covering runtime and RPC modules.

## Queue status cost

`taskQueue/status` reads one materialized counter row by the `runtime_task_queue_counts.queue_name` primary key. Eight lifecycle counters are maintained in the same SQLite transaction by triggers on task insert, state/paused changes, queue moves, and task deletion. Opening a schema-v6 sidecar performs one bounded queue-row aggregation to seed the counters and advances it to schema v7; later opens do not scan task history to build status counts. The retained summary storage is one small row per queue, while every state transition updates only that row. This keeps repeated status reads independent of retained task history.

## Contracts and invariants

The queue is keyed by a named lane so callers can persist different classes of runtime work without changing the storage engine. Task requests contain bounded serializable metadata rather than callbacks, native pointers, decompiler objects, or source payloads. Handler-specific result artifacts remain owned by their domain subsystem.

Stable identity is scoped by lane, task kind, and canonical parameters. An identical request that arrives while a task is pending, running, or waiting for retry coalesces with that same run. A changed project revision or handler input advances the row to one successor run; the old worker keeps its lease until it exits, and lease-checked publication prevents it from overwriting the newer result. Task requests can opt into retrying failed terminal work without repeating an already completed result, which makes coordinator page replay idempotent.

`decompile_function` rows represent global function work. New requests persist no parent, and the queue ignores legacy parent links when claiming or applying coordinator controls to these rows. A project or dependency coordinator can pause or stop its own discovery loop without pausing or cancelling shared function work. Other task kinds retain generic parent gating and cancellation behavior. Function-page progress is read with one bounded set query per 400 requested identities, using the queue/function-identity history index and the newest row for each stable function identity.

The project session keeps one stable persistent `decompile_all_functions` row and one stable persistent `source_impact_fanout` row per dependency key. The fan-out first reads bounded function pages from the decompilation reverse index, admits shared parentless `decompile_function` rows, and waits for them; it then reads bounded file pages from the Source Impact Index and admits one-file `regenerate_source_file` rows. Include changes are coalesced into bounded batches of up to 128 typed file seeds per include-only coordinator; one set-oriented reverse-index query deduplicates their direct includers before paging one-file regeneration tasks. This lets a 64-function layout-preparation batch create one include coordinator instead of as many as 128. A single changed typed file identity/path still uses the same coordinator. After the reverse walk, it also recovers interrupted file publications from indexed pending rows, in pages of at most 500. The old `dependency_fanout` kind and payload versions remain dispatchable for durable queue rows created by an earlier build. The coordinator does not create a successor row per page; cursors and current pages are execution state in its persistent run. Totals remain unknown until the indexed keyset walk reaches its end. Each `decompile_function` child also publishes its own generated `.h/.cpp` output before completing; `regenerate_source_file` remains a separate task for other physical files that must be refreshed.

Pre-append mutation tasks stay unclaimable behind their durable dispatch gate until the project event/projection boundary commits or recovery releases the gate. This preserves event-log consistency even when task creation and event append fail at different points. Queue workers execute handlers outside SQLite write transactions; SQLite serializes only short claim and state-transition operations.

Project opening performs one abandoned-session lease recovery after event/projection recovery. The dispatcher repeats that recovery at a 10-second cadence because an old process can stop heartbeating shortly after the opener's first check. Recovery uses the existing `(status, lease_expires_at_ms)` task index plus `queue_sessions.session_id` primary-key lookups; its work is bounded by currently running task rows rather than the project's function count. Current-session leases and leases owned by sessions with a heartbeat in the last two minutes remain untouched.

History pages are keyset-paged by durable task ID. State, identity-prefix, and literal substring filters run in SQLite before page limits are applied. The durable FTS5 index covers bounded task metadata and excludes opaque handler payloads. Queue schema/application identity checks preserve the sidecar containing pending or retryable work rather than treating it as a disposable projection.

## Storage and operation

The queue is stored in the project-local `runtime.sqlite` sidecar, separate from the rebuildable `projection.sqlite`. The sidecar is shared with the independently owned decompilation index; each subsystem maintains its own tables and schema. A consistent project backup must preserve `runtime.sqlite` alongside `events.log` and retained event objects. Use SQLite online backup or stop the backend and checkpoint WAL before a filesystem copy.

Terminal queue history is retained without an automatic age/count limit so the queue viewer can inspect old work. Long-lived, high-volume projects can grow the sidecar; any future retention policy must preserve active work and domain-owned artifacts.

## Related runtime modules

- [`../decompilation_index/README.md`](../decompilation_index/README.md) documents the separately owned decompilation artifacts and reverse dependency index.
- [`../dispatcher/README.md`](../dispatcher/README.md) documents typed application-command dispatch through the shared worker pool. That command router is distinct from durable task dispatch.
- [`../README.md`](../README.md) maps runtime packages and lifecycle ownership.
