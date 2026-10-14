# Snapshot Recorder Tests

The focused suite validates `ITestSnapshotRecorder` through a scripted implementation of the optional debugger execution
facet. It compiles native fixture functions into `test_snapshot_fixture.exe`, locates each target by its exported name,
supplies complete schemas and call-site identities, and captures the recorder's full canonical JSON output.

## Coverage

- Seventeen fixture scenarios cover register-only results, XMM values, module globals, write-only cells, nested pointer
  routes, bounded strings, count-bound arrays, strided class fields, interior/null aliases, passthrough and repeated
  mocks, caller/callee effects, vtable pointers, retargeting, recursive stack arguments, qsort arrays, and a real
  `kernel32.dll!GetTickCount` import identity.
- `qsort_arrays.json` preserves the unsorted five-element BASE, records ten comparator mock boundaries and caller
  deltas, and captures the sorted five-element output in target LEAVE.
- Complete JSON strings are compared byte-for-byte against the checked-in files in [snapshots](snapshots/). Generated
  output is also written under the build directory for easy inspection.
- Validation cases reject missing RET metadata, incomplete memory reads, and providers without the optional execution
  facet. The tests parse all three published Draft 2020-12 schema documents.
- The fake session does not decode instructions or depend on a particular debugger; each test explicitly provides
  target boundaries, registers, memory, module symbols, and Step Over effects.
- `high_pcode_schema_tests.cppm` sends hand-authored Low P-Code through the production native decompiler, adapts its
  High-Pcode SSA provenance, and compares the complete derived target/callee schema request with reviewed JSON files.
  The pipeline covers nested objects, dynamic arrays, class fields, explicit LOAD/STORE globals and globals promoted to
  direct mapped RAM varnodes, local and imported callees, passthrough indirect calls, stack arguments, callee effects,
  and explicit rejection of unrooted memory.

## Build

From the repository root, run `build.bat test_snapshots --test`. To intentionally refresh and then review every complete
JSON baseline, run `build.bat test_snapshots --test --snapshot-mode=rewrite`, inspect the files in this directory, then
run `build.bat test_snapshots --test --snapshot-mode=verify`.

`fixture_functions.cppm` contains the compiled test bodies; `fixture_main.cpp` links and smoke-runs each one.
`snapshot_test_support.cppm` implements the scripted debugger/provider, `snapshot_recorder_tests.cppm` defines manual
schema recorder cases, and `high_pcode_schema_tests.cppm` owns the Low-to-High-Pcode schema pipeline goldens. Test registration and
build definitions are in this directory's [CMakeLists.txt](CMakeLists.txt); the parent service and schemas are described
in [../README.md](../README.md) and [../schemas/README.md](../schemas/README.md).
