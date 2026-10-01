# Runtime

Runtime owns lifecycle and infrastructure while core owns values/contracts/events.

- [`workers`](workers/README.md) provides the shared bounded worker pool and operation state.
- [`telemetry/`](telemetry/README.md) documents the telemetry package; [`telemetry.cppm`](telemetry.cppm) remains the public facade for OpenTelemetry providers, W3C context extraction, operation identity, structured logs, and async context snapshots. [`telemetry/types.cppm`](telemetry/types.cppm) owns the re-exported span/log value types. The target in [`CMakeLists.txt`](CMakeLists.txt) uses vcpkg `opentelemetry-cpp[otlp-http]` and exports OTLP/HTTP without making backend startup depend on Collector availability.
- [`event_store`](event_store/README.md) owns append-only framed history and replay.
- [`storage`](storage/README.md) owns the replaceable SQLite projection store.
- [`projections`](projections/README.md) owns current software/analysis/diagnostic views and the commit coordinator.
- [`event_bus`](event_bus/README.md) publishes committed envelopes after projection application.

Services never write `events.log` or SQLite directly. [`project`](project/README.md) and [`dispatcher`](dispatcher/README.md) compose these components into one project commit lane. Runtime coverage, including operation identity and queued trace-context propagation, is registered in [`tests/CMakeLists.txt`](tests/CMakeLists.txt).
