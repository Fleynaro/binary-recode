# Project Runtime

The project runtime owns event-backed session state, project lifecycle, command commits, analysis scheduling, durable task-lane composition, and replay. [`project_session.cppm`](project_session.cppm) coordinates the append-only event store with the materialized software model and publishes pinned query views through [`../api/project_facade.cppm`](../api/project_facade.cppm). It composes [`../task_queue/README.md`](../task_queue/README.md) with the independent [`../decompilation_index/README.md`](../decompilation_index/README.md) for the current native decompilation lane. Typed application-command routing remains in [`../dispatcher/README.md`](../dispatcher/README.md); it uses the shared worker pool and is not the durable task queue. Session construction is owned by [`project_manager.cppm`](project_manager.cppm).

Project commands mutate direct function snapshots, references, symbols, and types through typed event batches. The analysis coordinator in [`analysis/analysis_coordinator.cppm`](analysis/analysis_coordinator.cppm) schedules native analyzers and validates results against current project inputs before commit. A bounded EventBus subscription coalesces relevant committed events into native refresh work after project recovery.

Runtime-wide SQLite settings are resolved in [`../storage/sqlite_runtime_configuration.cppm`](../storage/sqlite_runtime_configuration.cppm) and passed through [`runtime_core.cppm`](runtime_core.cppm) and [`project_manager.cppm`](project_manager.cppm) into each session. File-backed projections use mmap by default, configurable with `RECODE_SQLITE_MMAP_ENABLED`. `RECODE_SQLITE_RAM_MODE=1` gives each project a process-local named in-memory projection; the event log and immutable objects remain on disk, and the projection is replayed at startup. This mode has no WAL durability and holds writes while revision-pinned SQLite readers remain open.

Primary-binary listings publish one object-backed event per populated 16 KiB address scope. The smaller scope bounds the resident working set required to materialize dense listing regions. The immutable chunk is fully written and verified before its `ListingChunkPublished` event is appended; SQLite materializes producer ownership in the same projection transaction. Re-analysis uses deterministic publication identities, replaces the producer's prior contents for each scope, and invalidates scopes omitted by a completed rerun. Function snapshots and other project facts continue through bounded event batches. If publication fails after a prefix committed, retry with the same identities so completed chunks are recognized. On project reopen, the session verifies the checkpoint against the current event-log prefix and immutable objects, reuses SQLite or applies only a missing tail when valid, and otherwise rebuilds the disposable projection. It still restores the in-memory model from event history before analyzer subscriptions are installed.

## Primary input artifacts

The first successful project load captures the selected executable as a `binary-input` object under
`.recode/runtime/objects/`, using the streaming writer and the source SHA-256 as its content address. The versioned
[`input_manifest.cppm`](input_manifest.cppm) manifest at `.recode/runtime/input-manifest.v1` binds the logical artifact,
informational original path, digest, size, object reference, PE loader rules, preferred base, entry RVA, relocation
metadata, and section mappings. Section records separate file-backed bytes from PE zero-fill tails; the current offline
loader records relocations but does not apply them, and the manifest explicitly records zero applied project patches.
The event's locator remains provenance, while loader reads, compatibility analysis, and artifact currentness use an
8 MiB paged materialization restored from the verified object store. A portable project can therefore reopen, analyze,
and validate publication freshness after its original path disappears or after its folder is copied to another location.

If the original path still exists after capture, it is streamed and checked against the manifest. Changed bytes at the
same path fail with a digest conflict instead of silently changing project identity. Older projects without a manifest
remain openable while their known binary path exists; that first load captures the actual file bytes and publishes the
manifest. A missing old path with no manifest fails clearly because no source bytes can be inferred. There is currently
no external-reference mode: newly loaded projects always capture a portable copy.

Queue limits, worker-pool ownership, and retry behavior remain in project and analysis modules rather than in core domain values. Project integration coverage lives in [`tests/README.md`](tests/README.md), with target registration in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).

The parent runtime and build workflow are documented in [`../README.md`](../README.md) and [`../../build.bat`](../../build.bat). Markdown contract reports use the shared policy in [`../../tests/README.md`](../../tests/README.md).
