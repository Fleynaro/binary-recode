# Runtime Tests

This directory owns focused GoogleTest coverage for runtime worker, event, persistence, project-model, and analysis-scheduler contracts. The scenario modules split the former large `runtime_tests.cppm` while keeping the same `recode_runtime_tests` executable and CTest registration.

## Test modules

- [`worker_pool_runtime_tests.cppm`](worker_pool_runtime_tests.cppm) covers priority and cancellation, queue capacity, deferred submissions, shutdown draining, and restoration of telemetry context.
- [`cache_budget_tests.cppm`](cache_budget_tests.cppm) checks aggregate/per-category resident, compressed, and mapped limits, the interactive reserve for sequential scans, lease growth, and release after ownership ends.
- [`event_projection_runtime_tests.cppm`](event_projection_runtime_tests.cppm) covers event commit and replay, legacy listing and symbol identity, object-backed listing chunk replacement/idempotency/recovery, one-pass dense Listing materialization, revision-pinned project queries, and result parity for sequential low-priority listing reads.
- [`event_store_runtime_tests.cppm`](event_store_runtime_tests.cppm) covers SQLite statement behavior, streamed history bounds, chunked partial-operation retry, event-log framing/recovery, oversized frame rejection, and legacy frames.
- [`retained_blob_runtime_tests.cppm`](retained_blob_runtime_tests.cppm) covers retained-payload integrity, publication faults, and process-crash recovery.
- [`project_model_runtime_tests.cppm`](project_model_runtime_tests.cppm) covers partition fingerprints, scoped reads, bounded enumeration, stable paging, and unsupported partition handling.
- [`sqlite_ram_mode_tests.cppm`](sqlite_ram_mode_tests.cppm) covers independent mmap/RAM-mode defaults and precedence, file-backed mmap enable/disable behavior, shared in-memory projection reads, writer synchronization behind pinned readers, and ephemeral database lifetime.
- [`analysis_scheduler_runtime_tests.cppm`](analysis_scheduler_runtime_tests.cppm) covers analyzer read-set fingerprints, scheduler result publication and failure handling, registry validation, and trigger coalescing.
- [`runtime_tests.cppm`](runtime_tests.cppm) is the small exported support module for deterministic event envelopes, Markdown report writing, and temporary project paths shared by the scenario modules.
- [`fixed_result_analyzer.cppm`](fixed_result_analyzer.cppm) provides the deterministic analyzer test double used by scheduler scenarios.
- [`persistence_child_process.cppm`](persistence_child_process.cppm) owns the bounded Win32 child-process harness and crash-boundary inputs shared by event-log, retained-blob, and durable task-queue process-claim tests.
- [`task_queue_runtime_tests.cppm`](task_queue_runtime_tests.cppm) covers durable queue transitions, generation coalescing, gated mutation recovery, independent-connection contention, and cross-process task claiming.
- [`analysis_input_tests.cppm`](analysis_input_tests.cppm) covers bounded analyzer inputs, deterministic work keys, safe result reuse, concurrent coalescing, failure, and cancellation.
- [`external_input_currentness_tests.cppm`](external_input_currentness_tests.cppm) verifies artifact digest and decoder-identity checks.
- [`event_history_description_tests.cppm`](event_history_description_tests.cppm) verifies bounded event-history summaries and payload handling.
- [`instruction_chunk_tests.cppm`](instruction_chunk_tests.cppm) verifies compact scope round trips, candidate/context
  invariants, length and mask overrides, malformed-input rejection, replacement/repair, and legacy listing parity on
  a real PE executable.

## Build and dependencies

[`CMakeLists.txt`](CMakeLists.txt) registers all module interfaces in the `recode_runtime_tests` executable. The target depends on the runtime, PE loader, Sleigh runtime, observability, test-report snapshot, and GoogleTest targets; runtime implementation dependencies are declared by [`../CMakeLists.txt`](../CMakeLists.txt). Build configuration is inherited from the repository root [`../../CMakeLists.txt`](../../CMakeLists.txt) and the [`../../build.bat`](../../build.bat) wrapper.

From the repository root, compile and run this focused suite with:

```powershell
.\build.bat runtime --test
```

## Navigation

- Parent module: [`../README.md`](../README.md).
- Related runtime components: [`../event_bus`](../event_bus/README.md), [`../event_store`](../event_store/README.md), [`../projections`](../projections/README.md), [`../storage`](../storage/README.md), and [`../workers`](../workers/README.md).
- Snapshot policy: [`../../tests/README.md`](../../tests/README.md).
- Reviewed Markdown baselines: [`reports/README.md`](reports/README.md).
- Historical test reviews: [`review/`](review/).
