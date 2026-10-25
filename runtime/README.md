# Runtime

Runtime owns lifecycle and infrastructure while core owns values, contracts, and events.

- [`workers`](workers/README.md) provides the shared bounded worker pool and operation state, including context capture and restoration.
- [`event_store`](event_store/README.md) owns append-only framed history and replay.
- [`storage`](storage/README.md) owns the replaceable SQLite projection store.
- [`projections`](projections/README.md) owns current software/analysis/diagnostic views and the commit coordinator.
- [`event_bus`](event_bus/README.md) publishes committed envelopes at least once after projection application and returns a typed retry outcome when subscriber delivery fails.
- [`task_queue`](task_queue/README.md) owns generic durable task persistence, claims, leases, retries, and handler dispatch.
- [`decompilation_index`](decompilation_index/README.md) owns native decompilation artifacts, dependency edges, coverage, and source-derived access paths.
- [`project`](project/README.md) composes queue and index services with event replay and project mutation boundaries.
- [`dispatcher`](dispatcher/README.md) routes typed application commands through the shared worker pool; it is not the durable task queue.

Backend-wide providers, spans, context snapshots, structured logs, and metrics are owned by [`../observability/cpp/`](../observability/cpp/README.md), shared with services, RPC, and debugger components. Runtime integration coverage is registered in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).

Runtime integration test ownership and focused build instructions are documented in [`tests/README.md`](tests/README.md).
Runtime Markdown snapshot tests share the policy documented in [`../tests/README.md`](../tests/README.md); generated copies remain under the build tree.
