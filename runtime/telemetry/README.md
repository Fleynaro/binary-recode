# Runtime Telemetry

This package owns the runtime's structured OpenTelemetry provider, span,
context-propagation, and logging facade. The stable public import remains
[`../telemetry.cppm`](../telemetry.cppm), which re-exports the public telemetry
value types while keeping OpenTelemetry SDK headers and provider handles private.

## Modules and navigation

- [`types.cppm`](types.cppm) defines `SpanKind`, `Severity`, and the owning
  `Field` key/value record consumed by logging calls.
- Parent runtime target and C++ module registration:
  [`../CMakeLists.txt`](../CMakeLists.txt).
- Existing provider and context implementation:
  [`../telemetry.cppm`](../telemetry.cppm).
- Runtime context propagation and operation identity coverage:
  [`../tests/runtime_tests.cppm`](../tests/runtime_tests.cppm).
- Package owner and neighboring components:
  [`../README.md`](../README.md), including
  [`../workers/`](../workers/README.md) for queued context restoration.
- Telemetry environment and deployment behavior:
  [`../../docs/OBSERVABILITY.md`](../../docs/OBSERVABILITY.md) and the environment table
  in [`../../AGENTS.md`](../../AGENTS.md).
- Supported build and validation entry point:
  [`../../build.bat`](../../build.bat), with the `runtime` mode and runtime
  GoogleTest target.

## Dependencies and ownership

`types.cppm` depends only on the C++ standard library. The provider facade is
compiled into `ReCode::RuntimeTelemetry` and uses the vcpkg
`opentelemetry-cpp[otlp-http]` package declared through the parent runtime
build. SDK provider state and exporter lifetimes remain owned by the facade;
log callers own their `Field` values and captured context snapshots own only
the opaque propagation state needed to restore asynchronous work. `telemetry::Span`
also accepts an `enabled` flag so work already covered by a bounded aggregate
span can avoid allocating one child span per item; disabled spans do not attach
contexts, export records, or appear in span-capture scopes.

## Build and tests

Use `build.bat runtime --test` from the repository root to compile the runtime
module graph and run operation identity, context extraction, nested span, and
worker context-restoration tests. Formatting and static analysis use
`format.bat runtime` and `tidy.bat runtime --check` from the repository root.
