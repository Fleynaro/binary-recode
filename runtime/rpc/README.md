# Runtime JSON-RPC Adapter

This module is the process boundary between the real C++ runtime and the VS
Code extension. It owns JSON-RPC 2.0 envelopes, UTF-8 JSON values,
`Content-Length` framing, request dispatch, and serialized response writes.

The adapter deliberately does not own PE analysis or project state. Those
responsibilities remain in [`../project/`](../project/),
[`../api/`](../api/), [`../../services/`](../../services/), and the core event
and projection modules. The wire contract is defined by
[`../../../binary-recode-vscode/contracts/src/index.ts`](../../../binary-recode-vscode/contracts/src/index.ts)
and [`../../../binary-recode-vscode/BACKEND_INTEGRATION.md`](../../../binary-recode-vscode/BACKEND_INTEGRATION.md).

## Files

- [`json.cppm`](json.cppm) provides the small UTF-8-aware JSON value/parser used
  by the process adapter.
- [`transport.cppm`](transport.cppm) implements binary stdin/stdout framing and
  protocol-safe diagnostics.
- [`server.cppm`](server.cppm) validates envelopes, serializes dispatch, and
  writes responses without interleaving frames.
- [`backend_service.cppm`](backend_service.cppm) materializes readonly function
  sources under `ghidra/functions/FUN_<ENTRY>/FUN_<ENTRY>.cpp` and the matching
  `.h`, where `<ENTRY>` is the uppercase hexadecimal entry offset without the
  `0x` prefix. Each source includes its own header first and then headers of
  directly called projected functions using stable relative paths. Source-map
  matching uses these address-derived paths rather than mutable entity IDs, and
  call-site entries retain the callee entity for F12 navigation.
- The `recode_backend` executable is composed in the parent runtime CMake file.

## Validation

Transport tests are registered with the runtime test target. The executable
must keep stdout exclusively framed JSON-RPC and write diagnostics to stderr.
