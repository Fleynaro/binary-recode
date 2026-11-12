# Runtime RPC

This package is the process boundary between the C++ runtime and the VS Code extension. It owns JSON-RPC envelopes, UTF-8 JSON values, `Content-Length` framing, request dispatch, serialized response writes, and the authenticated HTTP adapter.

## Modules and navigation

- [`backend_service.cppm`](backend_service.cppm) composes project lifecycle, analysis, source generation, debugger, trace recording, listing, and type endpoints while delegating trace-test snapshot orchestration and P-Code snapshot execution/debug launch to focused services.
- [`protocol/`](protocol/README.md) owns stable JSON-RPC errors, shared parameter validation, and method metadata for write-completion and source invalidation notifications.
- [`http/`](http/README.md) contains the bounded HTTP request-head parser and bearer-token comparison; platform networking and discovery remain in `http_server.cppm`.
- [service/pcode_snapshot_rpc.cppm](service/pcode_snapshot_rpc.cppm) validates project snapshot/schema artifacts, builds the initial Windows x64 VM state and recorded child-call hooks, maps the selected function's original instruction bytes into VM memory, compares the snapshot oracle, and creates VM-backed sessions through the shared debugger registry.
- [`backend_service.cppm`](backend_service.cppm) retains analyzed PE instructions for debug-listing rows whose complete VM decode window is zero and reports the bounded fallback row count in listing telemetry.
- [`service/`](service/README.md) contains collaborators for analysis, backend state/source adaptation, event history, functions, listing, project lifecycle, search, snapshot target discovery and recording, trace recording, source, and types.
- [`functions.cppm`](service/functions.cppm) serves function metadata, prototypes, address resolution, CFG, instruction, decompiler, and High P-Code queries.
- [`search.cppm`](service/search.cppm) owns deterministic global search, direct function dependencies, and generated-source symbol references. Current internal function matches are selected and ranked as bounded SQLite pages; marker state and the remaining entity families retain their existing query paths.
- [`source/`](service/source/README.md) contains source rendering, artifact caching, source-map conversion, and source-tree support.
- [`API.md`](API.md) documents the native wire contract; shared DTO definitions live in [`../../../re-vscode/contracts/src/index.ts`](../../../re-vscode/contracts/src/index.ts).
- [`python/`](python/README.md) contains the public `recode-rpc-client` asynchronous HTTP package, generated method/DTO coverage, and isolated unit tests. Regenerate its schema with the paired contract exporter and check both layers before changing an RPC method.

`BackendService` borrows project state from the runtime facade and composes request-scoped service collaborators. The event-history APIs use bounded keyset pages and preserve opaque payload bytes for explicit event inspection. Function and decompiler reads operate on direct project snapshots. GZF import skips the PE loader and immediately normalizes archive symbols, functions, initialized memory, and instructions into the ordinary project projections. Imported bytes and PE-loaded bytes use the same `MemoryRegion` plus ObjectStore representation, and instruction chunks use one address-ordered instruction per imported address. After import, Listing and decompilation use the same indexed memory provider and query paths as other projects. The canonical listing stream includes one address-sorted `segment-header` row per mapped project-memory region; debugger TTD regions remain separate. Listing XREFs and visible call/jump arrows query the same revision-pinned project reference indexes; each range row includes at most eight preview XREFs, `listing/xrefs` pages the full incoming set in batches of at most 64, and edge reads are capped per viewport request. Ordinary sequential fallthrough stays implicit and does not create projected reference rows.

Type creation and update accept recovered names even when their original spelling contains punctuation. The backend stores the cleaned C++ identifier as the entity name and keeps the original only in event provenance; normal type, function, and global-symbol RPC responses expose the cleaned name.

## Transport and lifecycle

The stdio transport carries JSON-RPC requests and outbound progress/write notifications. Authenticated HTTP accepts JSON-RPC calls on `POST /rpc` and provides bounded asynchronous event polling through `notifications/next`; `GET /health` remains the unauthenticated health endpoint. Successful writes publish `rpc/writeCompleted`; generated-source and type mutations publish `source/changed` with bounded invalidation metadata. The HTTP replay window is bounded by event count and bytes, and reports cursor gaps explicitly. Method metadata and endpoint parameter validation are centralized so the real backend, mock extension host, Python client, and API reference share the same contract.

## Build and tests

Use `build.bat rpc` to compile the RPC production targets and test executable without running tests; add `--test` to run the focused RPC suite and patch SDK companion tests. The complete backend suite is available through `build.bat all --test`. RPC tests are grouped into [`tests/unit/`](tests/unit/README.md), [`tests/integration/`](tests/integration/README.md), and [`tests/fixtures/`](tests/fixtures/README.md); [`tests/README.md`](tests/README.md) maps the hierarchy and documents fixture dependencies and build details.
