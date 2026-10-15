# Provider-Independent Test Snapshots

The recorder core captures caller-prepared function state at debugger execution boundaries. It has no dependency on TTD,
Sleigh, Low P-code, DFG, proof construction, or a particular debugger provider. The caller supplies complete ENTER and
LEAVE schemas, imported or local callee identities, and the exact CALL/RET selectors. The service binds object routes at
entry, checks exact reads, records BASE and ordered caller/effect deltas, and serializes the versioned portable JSON
record. The adjacent High-Pcode adapter optionally derives those schemas from completed decompiler SSA provenance; it
does not replace or specialize the recorder core's provider boundary.

## Module Map

- [schema_binder.cppm](schema_binder.cppm) validates schema references and resolves module/symbol/RVA selectors.
- [state_capture.cppm](state_capture.cppm) binds register, global, and saved-object roots; it enforces extents,
  pointer normalization, exact reads, array bounds, and invocation-local absolute-address lifetime.
- [state_delta.cppm](state_delta.cppm) compares successive cells and rejects changes outside declared write access.
- [snapshot_json.cppm](snapshot_json.cppm) validates cross-field record invariants, writes canonical snapshot JSON,
  and parses the editable address-free recording-schema document back into a validated recorder request.
- [snapshot_recorder.cppm](snapshot_recorder.cppm) implements ITestSnapshotRecorder and the entry/CALL/RET state
  machine over the optional portable debugger execution facet.
- [high_pcode_schema.cppm](high_pcode_schema.cppm) consumes decompiler SSA provenance, including direct mapped RAM
  varnodes used for optimized globals, derives bounded target and known-callee ENTER/LEAVE schemas, and delegates the
  prepared request to the provider-independent recorder.
- [schemas/README.md](schemas/README.md) describes the capture, prepared recording, and recorded-record JSON Schemas.
- [tests/README.md](tests/README.md) maps unit and RPC integration coverage; [tests/unit/README.md](tests/unit/README.md)
  documents the fake provider, fixture executable, full-text goldens, and focused unit target, while
  [tests/integration/README.md](tests/integration/README.md) documents the real-backend RPC snapshot scenario.
- [../../core/contracts/test_snapshot_recorder.cppm](../../core/contracts/test_snapshot_recorder.cppm) defines the
  public recorder contract; [../../core/domain/test_snapshot_schema.cppm](../../core/domain/test_snapshot_schema.cppm)
  and [../../core/domain/schema_function_snapshot.cppm](../../core/domain/schema_function_snapshot.cppm) define
  prepared recipes and portable records.
- [../../core/contracts/debugger.cppm](../../core/contracts/debugger.cppm) exposes an optional execution facet;
  [../../core/contracts/debugger_execution.cppm](../../core/contracts/debugger_execution.cppm) defines its lease and
  activation-aware boundary operations.
- [CMakeLists.txt](CMakeLists.txt) registers the module library and tests; [build.bat](build.bat) delegates to the root
  build wrapper. The project uses C++23 modules, MSVC, CMake, Ninja, and vcpkg-managed dependencies.

The recorder returns an immutable in-memory record. The RPC persistence layer writes snapshots under each generated
function's `build/tests/snapshots` directory and generated schemas under its `schemas` child. Snapshots store relative
`schemas/<filename>` links. Automatic schema names are content-addressed, so identical High-Pcode preparation reuses one
file; custom schema files are parsed and validated before the same provider-independent recorder is called.
SDK/runtime replay remain responsibilities of their own layers.

For High-Pcode paths whose address is returned by a CALL, the prepared recording schema attaches an `after_call`
capture schema to that site. The recorder resolves and pins the result register at the exact continuation, records the
first visible values in `postCalls`, and includes the activated cells in later caller deltas and the final state. Array
extents for such result-rooted paths use the configured bounded window because the allocation size is not known from
the pointer value alone.

## Build and Tests

Run build.bat --test from this directory, or build.bat test_snapshots --test from the repository root. The focused mode
builds the service, compiled fixture executable, and its registered test suite.
