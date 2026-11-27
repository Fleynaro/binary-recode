# Shared C++ Observability

This module owns the backend-wide OpenTelemetry facade used by runtime,
services, RPC, storage, and debugger code. It centralizes provider lifecycle,
W3C trace context propagation, logical operation identity, structured logging,
bounded span attributes, and aggregate metrics. OpenTelemetry SDK and OTLP
exporter headers stay private to the implementation module.

## Modules and navigation

- Parent package and local collector/viewer assets: [`../README.md`](../README.md),
  [`../compose.yaml`](../compose.yaml), and [`../grafana/`](../grafana/).
- Public provider/context/span/log facade: [`telemetry.cppm`](telemetry.cppm).
- Re-exported `SpanKind`, `Severity`, and owning `Field` values:
  [`types.cppm`](types.cppm).
- Focused identity, context extraction, and span restoration coverage:
  [`tests/`](tests/README.md).
- Historical extraction review: [`review/2026-10-01_report.md`](review/2026-10-01_report.md).
- Parent target graph: [`CMakeLists.txt`](CMakeLists.txt), registered from
  [`../../CMakeLists.txt`](../../CMakeLists.txt) before runtime and services.
- Related runtime queue/context integration:
  [`../../runtime/workers/`](../../runtime/workers/README.md) and
  [`../../runtime/tests/`](../../runtime/tests/README.md).
- Backend telemetry policy and Collector workflow:
  [`../../docs/OBSERVABILITY.md`](../../docs/OBSERVABILITY.md).
- Package manifest and focused build entry point:
  [`../../vcpkg.json`](../../vcpkg.json) and
  [`../../build.bat`](../../build.bat).

## Dependencies and ownership

`recode_observability` exports the `ReCode::Observability` CMake target and the
`recode.observability.telemetry` and `recode.observability.telemetry.types`
C++ modules. It depends on `ReCode::Core`, `ReCode::Std`, and vcpkg's
`opentelemetry-cpp[otlp-http]` package. Runtime and service targets link this
shared target directly; it has no dependency on the runtime target.

Provider state, exporters, configuration loading, and shutdown are owned by
the process-wide facade. Callers own structured `Field` values. Context
snapshots retain opaque propagation state so asynchronous workers can restore a
parent trace without sharing SDK internals across module boundaries. Backend
tracer/logger/meter instrumentation scope is `recode.backend`; the existing
`recode.runtime.*` operation metric names remain stable for query compatibility.
The first `telemetry::initialize` call may disable all three providers for a
process-local benchmark that should preserve local progress while bypassing
collector backpressure; later calls cannot re-enable providers in that process.

`SpanCaptureScope` keeps a 4,096-record cap for tests and accepts either one
exact span-name filter or a set of exact names. High-volume integration tests
can retain selected operation boundaries and query spans without allowing
nested per-entity spans to evict the records under test.

`RECODE_DISABLE_TELEMETRY=1` (also `true`, `yes`, or `on`, case-insensitive)
disables backend spans, structured telemetry logs, and metrics before any SDK
provider or exporter thread is created. The hot span path checks one process-wide
atomic flag and returns before allocating span state; OTel context capture and
shutdown flushing are skipped while logical operation-ID propagation remains
available for task and RPC correlation. Ordinary log call arguments are still
evaluated at their C++ call sites before the facade can discard them. The switch
is read once at backend startup from the process environment, then the
executable-adjacent `.env`, then the working-directory `.env`; restart the
backend after changing it. It does not disable extension-host telemetry.

The OTLP span processor defaults to a 32,768-record queue, a one-second export
schedule, and batches of up to 1,024 spans so bursts of nested decompiler stages
do not immediately exhaust the SDK's 2,048-record default. The standard
`OTEL_BSP_MAX_QUEUE_SIZE`, `OTEL_BSP_SCHEDULE_DELAY`, and
`OTEL_BSP_MAX_EXPORT_BATCH_SIZE` environment variables override these defaults;
when only the queue size is overridden, the default batch is capped to fit it.

## Build and tests

Run `build.bat observability` for the focused library build and
`build.bat observability --test` for its tests. The focused CTest entries are
`recode_observability_tests` and `recode_observability_disabled_tests`; runtime worker restoration remains covered by
`build.bat runtime --test`. The OpenTelemetry dependency is resolved through
CMake and the vcpkg manifest. The module does not require formatting or static
analysis as part of normal validation.
