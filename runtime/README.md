# Runtime

Runtime owns lifecycle and infrastructure while core owns values/contracts/events.

- [`workers`](workers/README.md) provides the shared bounded worker pool and operation state. It captures and restores context through the shared observability facade.
- [`event_store`](event_store/README.md) owns append-only framed history and replay.
- [`storage`](storage/README.md) owns the replaceable SQLite projection store.
- [`projections`](projections/README.md) owns current software/analysis/diagnostic views and the commit coordinator.
- [`hypotheses`](hypotheses/README.md) owns the event-backed registry and minimum local resolver for stable candidate identities, required references, sufficient derivations, support withdrawal, grounded eligibility, hard pins, and explicit resolution holes. Hypothesis events replay through the project projection, while legacy function/type authority and selected consumer APIs remain on their staged migration path.
- [`event_bus`](event_bus/README.md) publishes committed envelopes at least once after projection application and returns a typed retry outcome when subscriber delivery fails.

Backend-wide providers, spans, context snapshots, structured logs, and metrics
are owned by [`../observability/cpp/`](../observability/cpp/README.md), which is
shared with services, RPC, and debugger components. Runtime instrumentation
passes explicit context snapshots to [`workers`](workers/README.md) so queued
work can restore its parent operation context.

Services never write `events.log` or SQLite directly. [`project`](project/README.md) and [`dispatcher`](dispatcher/README.md) compose these components into one project commit lane. Runtime integration coverage, including worker trace-context propagation, is registered in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).

Runtime Markdown snapshot tests share the verification and rewrite policy documented in [`../tests/README.md`](../tests/README.md); their generated copies remain under the build tree.