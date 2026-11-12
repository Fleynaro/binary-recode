# HTTP Adapter Internals

This package separates pure HTTP request validation from the network listener.
It lives under the parent RPC adapter and is compiled into the existing
`ReCode::RuntimeRpc` target; it does not add a standalone executable or external
dependency.

## Modules

- [`request_parser.cppm`](request_parser.cppm) parses a bounded HTTP/1.0 or
  HTTP/1.1 request line and headers. It normalizes header names, strips field
  optional whitespace, rejects duplicate fields and transfer encoding, and
  validates `Content-Length` and the 64 MiB request-body limit. Socket reads and
  body acquisition remain in [`../http_server.cppm`](../http_server.cppm).
- [`authentication.cppm`](authentication.cppm) compares supplied and expected
  bearer values without returning early on the first differing byte. Token
  creation, storage, and HTTP response policy remain with the listener.
- [`../http_server.cppm`](../http_server.cppm) owns the authenticated loopback listener, discovery manifest, and bounded notification replay buffer. `notifications/next` waits at most 500 ms and reports cursor gaps; concurrent HTTP requests keep pollers from blocking ordinary RPC calls.
- [`../tests/rpc_tests.cppm`](../tests/unit/rpc_tests.cppm) covers parser framing,
  size boundaries, normalization, and token-match outcomes.
- [`../CMakeLists.txt`](../CMakeLists.txt) registers both modules in the RPC
  C++ module file set. The parent package overview is in
  [`../README.md`](../README.md); the public wire contract is in
  [`../API.md`](../API.md).

## Dependencies and ownership

Both modules use only the C++ standard library and export narrow value/utility
types in `recode.runtime.rpc.http`. The HTTP listener imports them while keeping
platform socket headers and platform libraries private to its own module.
Tests link through `ReCode::RuntimeRpc` and GoogleTest, as configured in
[`../tests/CMakeLists.txt`](../tests/CMakeLists.txt).
