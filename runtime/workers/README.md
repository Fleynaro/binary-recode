# Runtime Workers

The worker modules implement the single runtime-owned bounded pool required by [`../../docs/ARCHITECTURE.md`](../../docs/ARCHITECTURE.md).

- [`worker_pool.cppm`](worker_pool.cppm) owns worker threads, deterministic priority/sequence scheduling, queue backpressure, a second bounded deferred-submission lane for non-blocking lifecycle callbacks, shutdown, and explicit OpenTelemetry/operation-context snapshots retained by each work item. Deferred work promotes by priority and enqueue sequence as queue slots open; accepted pending work stays bounded by twice the configured capacity.
- [`task.cppm`](task.cppm) and [`cancellation.cppm`](cancellation.cppm) expose the core-owned task/cancellation contracts.
- [`progress.cppm`](progress.cppm) provides a bounded operation-owned progress channel.

Workers execute callables and do not know PE, Sleigh, FID, decompiler, analyzer, event, or projection business semantics. Queue delay, priority, worker index, completion, cancellation and failure are measured without per-item algorithm logs. Project mutation remains in the runtime commit lane.
