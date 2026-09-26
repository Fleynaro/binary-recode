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
  protocol-safe stderr diagnostics, with sanitized structured OTel transport logs.
- [`server.cppm`](server.cppm) validates envelopes, dispatches requests in wire
  order, and writes responses without interleaving frames. This preserves
  project/analysis mutations before dependent queries.
- The dispatcher extracts W3C `traceparent`/`tracestate` and the independent
  logical operation ID from the reserved object-valued `params.__recode` member;
  it never adds this metadata to persisted project events.
- [`backend_service.cppm`](backend_service.cppm) materializes readonly function
   sources under `recode/functions/FUN_<ENTRY>/FUN_<ENTRY>.cpp` and the matching
   `.h`, where `<ENTRY>` is the uppercase hexadecimal entry offset without the
   `0x` prefix. Generated-to-generated includes are rooted at `recode`, for
   example `functions/FUN_<ENTRY>/FUN_<ENTRY>.h` and `types/primitives.h`, rather
   than depending on the including file's directory. Each source includes its
   own header first and then headers of directly called projected functions.
   The function header includes the canonical signature and local-variable type
   headers, plus `types/primitives.h` when the decompiled declaration uses
   primitive aliases such as `int4`. The source inherits those dependencies
   without duplicate direct type includes. Source-map matching uses
   address-derived paths rather than mutable entity IDs, and call-site entries
    retain the callee entity for F12 navigation.
 - [`API.md`](API.md) documents ordinary-function prototype requests; shared
   method and DTO types are declared in the frontend contracts package. Prototype
   template search is bounded and performed server-side.
 - Project and binary paths are normalized to absolute generic paths at the RPC
  boundary. Closing a project removes backend-owned generated sources and clears
  markers, source artifacts, rename overlays, and listing indexes while retaining
  extension-owned persisted settings.
- Global search covers projected functions, data-string symbols, types, fields,
  bookmarks, and breakpoints. Type and field source navigation is resolved from
  the generated source map rather than fixed line offsets.
- [`tests/backend_service_integration_tests.cppm`](tests/backend_service_integration_tests.cppm)
  runs the complete adapter contract against
  `services/analyzers/tests/data/test_analyzers_integration.exe`. The suite
  creates one temporary project and loads the real PE once, then covers lifecycle,
  analysis, listing, CFG/decompiler queries, source maps, markers, settings,
  search, framed transport, and data-type editor mutations. Type-file ownership
   and generated source locations are checked as integration invariants.
- `type/update` accepts `relativePath` without `fileId` to reuse a matching
  generated header or create a custom one. Rebinding preserves type ownership and
  removes the prior header when the moved type was its last member.
- `function/get` exposes the recovered canonical prototype when available, and
  `function/prototype/set` replaces an ordinary function's `FunctionSignature`
  through `AssignFunctionSignature`. The prototype remains function state rather
  than creating a visible datatype; its generated declaration/header are
  regenerated and reported as changed files.
- The `recode_backend` executable is composed in the parent runtime CMake file.

## Validation

Transport and real-backend integration tests are registered with the runtime test
target. Run `build.bat rpc` to build the target and execute the test group. The
suite includes an executable-level case that closes stdin after sending framed
requests. The full `build.bat all` workflow builds every registered test target
before CTest, and [`../../scripts/recode_app_smoke.cmake`](../../scripts/recode_app_smoke.cmake)
provides EOF to the smoke test so the production server exits gracefully.
The executable must keep stdout exclusively framed JSON-RPC and write diagnostics
to stderr. The real-backend suite requires the checked-in PE fixture and writes
the fixture to a stable build-local `runtime/rpc/tests/fixtures/` path during
post-build setup, then writes only to temporary project directories.
