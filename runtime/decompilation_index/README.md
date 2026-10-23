# Decompilation Index

`runtime/decompilation_index` owns durable artifacts produced by native decompilation and the reverse dependency index derived from those artifacts. It is a domain package separate from the generic task persistence and dispatch implementation in [`../task_queue/README.md`](../task_queue/README.md).

## Structure and navigation

- [`dependency_index.cppm`](dependency_index.cppm) exports `recode.runtime.decompilation_index.index`. It stores portable per-function artifact envelopes, dependency edges in both directions, index coverage, resumable function-inventory state, and artifact-generation fencing in the project-local `runtime.sqlite` sidecar. Global address aliases also match unresolved memory-reference edges; ordered access paths preserve any number of pointer, structure-field, and array-index segments.
- [`decompilation_snapshot.cppm`](decompilation_snapshot.cppm) exports `recode.runtime.decompilation_index.snapshot`. It converts decompiler output and the pinned project model into portable source/CFG/DFG artifact data, resolves global and type identities, and extracts nested source field paths. Unresolved accesses remain partial instead of appearing as a complete empty result.
- [`../project/project_session.cppm`](../project/project_session.cppm) composes the index with the durable task queue. A claimed task publishes its artifact and dependency rows atomically; the project session also runs resumable inventory and mutation-impact fan-out.
- [`../api/project_facade.cppm`](../api/project_facade.cppm) exposes artifact retrieval and bounded dependent-function pages to RPC services without transferring SQLite ownership.
- [`../rpc/service/decompilation_index.cppm`](../rpc/service/decompilation_index.cppm) owns the `function/dependents` RPC contract and coverage result. Generic queue status/history RPC lives in [`../rpc/service/task_queue.cppm`](../rpc/service/task_queue.cppm).
- [`../tests/decompilation_index_runtime_tests.cppm`](../tests/decompilation_index_runtime_tests.cppm) covers SQLite index persistence, atomic artifact publication, reverse lookup, generation fencing, resumable inventory, and bounded large-index queries.
- [`../tests/decompilation_snapshot_runtime_tests.cppm`](../tests/decompilation_snapshot_runtime_tests.cppm) separately covers source extraction, nested pointer/field/array paths, ambiguous roots, and partial coverage.
- [`../tests/CMakeLists.txt`](../tests/CMakeLists.txt) registers both test modules in `recode_runtime_tests`. [`../../build.bat`](../../build.bat) is the supported build script; use `build.bat runtime --test` for focused SQLite queue/index tests and `build.bat rpc --test` for RPC integration.
- [`../CMakeLists.txt`](../CMakeLists.txt) and [`../rpc/CMakeLists.txt`](../rpc/CMakeLists.txt) register these runtime and RPC modules. SQLite is obtained through the root vcpkg manifest and shared runtime storage layer.

## Storage and consistency

The index shares the project-local `runtime.sqlite` file with the task queue, while owning its own schema and table lifecycle. It is separate from `projection.sqlite`, which can be rebuilt from `events.log`. Artifact JSON contains portable generated-source and analysis evidence; it does not hold native process pointers or replace the event log.

Artifact replacement, reverse-edge replacement, and ordinary decompilation-task completion can share one SQLite transaction. Tasks that also promise generated source output first commit the native artifact and dependency edges to `runtime.sqlite`, then remain `running` while the RPC source layer publishes the `.cpp` and `.h` files. Their queue row becomes `completed` only after both files are ready; an output error therefore leaves retryable work instead of making the queue look finished while files are still being written. If another queue request already owns a current native artifact, its leased task can reuse that artifact for the output stage without repeating native decompilation; a later request that only repairs missing files is handled synchronously and adds no queue row. A task-generation fence prevents an older running decompilation from replacing a newer pending/running request. Index backfill continues to store artifacts without generating source files, so ordinary dependency coverage does not bypass the project-wide source-generation limit. Index backfill persists its revision, lease, cursor, and observed-function registry so restart resumes work instead of losing coverage progress. Global Search keeps its project symbol ID for navigation and supplies the address-backed `dependencyEntityId` that matches memory-reference edges before symbol resolution is available.

When an imported function body contains no complete instruction, the running task records a fingerprint-scoped `no_code` disposition and queue completion in the same transaction. This terminal state is reusable only while the imported function inputs remain unchanged; a changed fingerprint returns the row to normal backfill. Such functions contribute no code-derived dependency edges, so coverage treats their explicit no-code disposition as resolved, while direct source requests return a clear unsupported diagnostic instead of repeatedly scheduling the same impossible work. A one-byte body is checked by decoding only to determine whether the first instruction fits: a saved or decodable one-byte `RET` remains eligible for native decompilation, while a truncated multi-byte opcode is not allowed to borrow bytes beyond its authoritative range.

Coverage is reported as `complete`, `partial`, or `unknown`. An empty page with incomplete coverage is not evidence that the entity has no users. Source extraction retains complete ordered member paths such as `p->field1->field2[23]`; unsupported or unresolved access classes keep coverage partial.

## Related modules

- [`../task_queue/README.md`](../task_queue/README.md) documents generic queue state and durable handler dispatch.
- [`../rpc/service/README.md`](../rpc/service/README.md) documents RPC service ownership and bounded response policy.
- [`../README.md`](../README.md) maps the runtime package boundaries.
