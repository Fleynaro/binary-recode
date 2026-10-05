# Hypothesis Graph Viewer Implementation Report

## Architecture

The reusable React surface is [HypothesisGraphViewer](../../../re-vscode/webview/src/components/HypothesisGraphViewer.tsx). It accepts any stable `HypothesisId`; the function tree is the first entry point. Each root gets a keyed viewer session, so switching roots discards the prior graph, selection, and snapshot state.

The webview calls the typed `hypothesis/graph/neighborhood` RPC through its existing workspace client. The backend endpoint in [functions.cppm](../../runtime/rpc/service/functions.cppm) reads from one retained hypothesis snapshot and returns bounded, deduplicated nodes, directed edges, and relation-specific cursors. `relation: all` bundles the first page of direct supporters, dependents, and ownership. Further pages and premise inspection use explicit double-clicks. Hypothesis payload bytes use the existing bounded `hypothesis/get` endpoint and are fetched only for the selected hypothesis.

## Graph and interactions

- Hypothesis nodes show kind, stable ID, subject, scope, required references, eligibility status, and payload size. Selecting one exposes the bounded payload in a scrollable, copyable details panel.
- Derivation nodes show stable ID, conclusion, rule key, scope, premise count, and active/inactive activation state.
- Directed edge labels preserve backend meaning: hypothesis → derivation (`premise`), derivation → hypothesis (`conclusion`), and owner → child (`owner`). The graph never uses CFG blocks, DFG operations, p-code operations, or machine instructions as vertices.
- Double-click loads only one direct neighborhood page; derivation double-click loads its premises. Deduplication makes overlapping pages idempotent. Independent cursors support continuation, and expired snapshots offer an explicit reload.
- Search matches only loaded graph metadata and payload text. `Single` highlights one node; `Flow` traverses directed ancestors and descendants already in memory. Neither operation fetches graph data.
- Toolbar controls provide pan, zoom, and fit-to-loaded-graph. Adding nodes keeps existing positions. Node content wraps and remains scrollable/copyable.

## Function integration and API

The function context menu exposes **ReCode: Show Hypothesis Graph**. It honors a persisted exact candidate ID; otherwise it opens the only eligible `FunctionBodyHypothesis` or asks the user to choose among eligible alternatives. A missing selected identity is reported explicitly; the command does not replace it with a same-entry candidate. The viewer itself has no function-specific dependency.

The RPC contract is documented in [runtime/rpc/API.md](../../runtime/rpc/API.md) and registered with the read-only backend dispatcher and method inventory. Cursors bind focus, relation, revision, and retained snapshot; each page is limited to 24 relation records and each response to 1 MiB. The endpoint uses stable public hypothesis and derivation IDs.

## Tests added

- Backend RPC integration checks cover the bundled shallow root, support/conclusion direction, premise direction, a retained snapshot, invalid page bounds, continuation when the selected derivation has multiple premises, and cursor misuse.
- Webview helper tests cover node/edge deduplication, directed Flow including cycles, loaded-only search, and stable layout positions.
- Viewer tests cover root/details rendering, shallow initial loading, one-hop expansion and idempotency, loaded-only search, Single/Flow selection, stale-snapshot reload, and switching to a different root without retaining old nodes.
- RPC client tests validate the neighborhood response shape. Extension tests validate exact selected-candidate identity, unique eligible selection, ambiguity, and missing selection.

## Known limitations

- The current generic query does not expose eligibility/groundedness for arbitrary IDs, so hypothesis nodes display `unknown`; function-root choice can use the richer candidate listing.
- Detailed kind-specific payloads are shown as the canonical payload text rather than decoded into separate editors for each hypothesis kind. Large payloads are requested in bounded chunks.
- This endpoint exposes only relationships currently indexed by the hypothesis read model: support recipes, premise dependents, and ownership. It does not fabricate edges for unimplemented semantic relationships. Required-reference IDs are shown in node details, but are not separate graph edges in this contract.
- The VS Code Extension Host smoke test verifies the command/menu-to-Webview path. Its deterministic mock backend has no hypothesis model, so a full WDIO graph click-through against a real analyzed project was not run; graph rendering and live RPC behavior are covered separately by React and C++ integration tests. Use the native backend to inspect real hypothesis data.

## Validation result

The final `build.bat all --test` completed successfully with **59/59 CTest entries passing**. The focused webview suite passed 23 tests, the focused extension/client suite passed 31 tests, the Extension Host integration suite passed 10 tests, both frontend typechecks and ESLint passed, and `tidy.bat rpc --check` passed with 2 translation units analyzed and 86 MSVC module consumers skipped by clang-tidy's `.ifc` limitation.
