# Observability Contract Tests

This test package verifies the public backend observability facade independently
from runtime and service targets.

- [`telemetry_tests.cppm`](telemetry_tests.cppm) covers strongly typed
  operation identity, valid and malformed W3C trace context, and nested span
  and explicit context-scope restoration.
- [`telemetry_disabled_tests.cppm`](telemetry_disabled_tests.cppm) verifies the
  isolated startup opt-out suppresses span creation, structured log capture,
  and required-error capture while retaining logical operation-ID propagation.
- Parent module and implementation:
  [`../README.md`](../README.md), [`../telemetry.cppm`](../telemetry.cppm),
  and [`../types.cppm`](../types.cppm).
- Test target registration is owned by [`CMakeLists.txt`](CMakeLists.txt);
  enabled-provider and disabled-provider checks run in separate processes so
  process-wide startup configuration remains deterministic.
- The tests link `ReCode::Observability`, `ReCode::Core`, and GoogleTest.
  Provider/exporter dependencies come from the parent target and vcpkg package.
- Run them with [`../../../build.bat`](../../../build.bat) using
  `observability --test`; runtime queue propagation is checked by
  [`../../../runtime/tests/runtime_tests.cppm`](../../../runtime/tests/runtime_tests.cppm).
- Parent and local-stack navigation:
  [`../../README.md`](../../README.md) and
  [`../../compose.yaml`](../../compose.yaml).
