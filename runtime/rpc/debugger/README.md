# Debugger RPC Support

This package contains wire-format adapters shared by the debugger session
registry and its worker-facing RPC layer. Session records, live worker
forwarding, replay cursors, and debugger lifecycle remain owned by
[`debugger_sessions.cppm`](../debugger_sessions.cppm).

## Navigation

- [`dto.cppm`](dto.cppm) maps portable debugger model values and event variants
  into the established JSON-RPC object shapes and stable string spellings,
  including opaque TTD cursor, trace-info, and step-result DTOs.
- [`trace_sessions.cppm`](trace_sessions.cppm) owns replay-only trace RPC
  validation, cursor movement, breakpoint continuation, watchpoint search, and
  operation spans. The registry supplies the selected replay handle and narrow
  callbacks for synchronized breakpoint state and existing error mappings.
- Parent package: [`runtime/rpc`](../README.md).
- RPC CMake module set: [`runtime/rpc/CMakeLists.txt`](../CMakeLists.txt).
- Session lifecycle and operation handlers:
  [`runtime/rpc/debugger_sessions.cppm`](../debugger_sessions.cppm).
- Worker request/notification forwarding:
  [`runtime/rpc/debugger_worker.cppm`](../debugger_worker.cppm).
- Wire contract: [`runtime/rpc/API.md`](../API.md).
- Owning behavior tests:
  [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../tests/integration/backend_service_integration_tests.cppm).

## Ownership and dependencies

DTO conversion is stateless and receives immutable core debugger snapshots.
It owns no session, worker, trace, or transport lifetime. It may depend on the
core debugger/replay values and the stable `JsonValue` adapter, but it does not
depend on the registry or Windows debugger implementations. Session lifecycle
code calls these serializers while holding its established state synchronization.

## Build and tests

The DTO module is registered in the RPC CMake module file set. Run
`build.bat rpc --test` from the repository root to compile it and exercise the
debugger wire contract through focused and integration tests.
