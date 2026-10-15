# RPC Protocol Metadata

This package owns JSON-RPC error and parameter contracts shared by endpoint
groups, plus static metadata for methods dispatched directly by
[`BackendService`](../backend_service.cppm). The metadata records which methods
commit state and which successful writes also invalidate generated source
documents. Debugger methods are prefix-routed by
[`DebugSessionRegistry`](../debugger_sessions.cppm) and remain owned by that
session facade.

## Navigation

- [`error.cppm`](error.cppm) defines the stable `RpcError` value and makes the
  code, message, and optional JSON data independent of the server implementation.
- [`methods.cppm`](methods.cppm) defines the `MethodMetadata` value, the stable
  inventory, and lookup/classification functions.
- [`parameters.cppm`](parameters.cppm) validates required and optional JSON
  strings, booleans, bounded integers, decimal uint64 strings, objects, and
  arrays while retaining JSON-RPC invalid-parameter code `-32602`.
- Parent package: [`runtime/rpc`](../README.md).
- Parent build configuration: [`runtime/rpc/CMakeLists.txt`](../CMakeLists.txt).
- Direct regression coverage: [`runtime/rpc/tests/rpc_tests.cppm`](../tests/unit/rpc_tests.cppm).

## Dependencies and invariants

`methods.cppm` depends only on the C++ standard library. `error.cppm` depends on
the stable JSON value type; `parameters.cppm` depends on that error and value
contract, never on `Server` or a domain handler. `Server` re-exports
`RpcError` for source compatibility and keeps its existing public
classification methods as wrappers over the metadata inventory. Read methods
are represented with both side-effect flags clear; unknown method names return
no metadata and classify as non-writes. Successful write completion remains
owned by `Server`, which invokes its hook only after the handler succeeds.
Bounded integer parsing rejects fractional numbers rather than truncating them;
the separate `JsonValue::integer()` accessor retains its characterized
truncation behavior for existing callers.

## Build and tests

The module is part of the RPC CMake module file set. Build and run its owning
test executable from the repository root with `build.bat rpc --test`.
