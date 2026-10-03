# Runtime RPC Tests

These GoogleTest cases validate the real process adapter independently from
the VS Code extension. They cover standards-compliant JSON values,
`Content-Length` framing, response correlation, malformed input errors,
stdout/stderr separation, and an executable-level request exchange that
exercises PE loading and analyzer state through `recode-backend`. The process
input is redirected from a finite file so the server receives EOF and exits
deterministically. The real PE query tests also verify that `FUN_1400013A0`
splits its conditional `JZ` into target and fallthrough blocks, reports both
edges, and maps each returned instruction to its owning block.

Recorded-trace integration coverage is enabled by `TTD_TEST_TRACE`; it exercises the trace JSON-RPC path against the same real `.run` used by the native TTD contract suite. TTD-specific Step Over/Step Out behavior is validated directly in [`../../../services/debugger/win_ttd/tests/replay_contract_tests.cppm`](../../../services/debugger/win_ttd/tests/replay_contract_tests.cppm).

The tests are built by the `rpc` mode of [`../../../build.bat`](../../../build.bat).
The checked-in analyzer PE is a link dependency of the RPC test executable, so
rebuilding the PE reruns the post-build copy and keeps the runtime fixture fresh.

[`debugger_pcode_tests.cppm`](debugger_pcode_tests.cppm) owns standalone debugger
wire-contract and High P-Code simplifier graph tests. It keeps those unit cases
separate from the real-project setup and generated-source integration fixture;
the existing GoogleTest executable and test names are preserved.

[`project_endpoint_tests.cppm`](project_endpoint_tests.cppm) checks project status
and workspace response mapping plus lifecycle callback validation independently
of PE loading. End-to-end open/close behavior remains covered by the integration
fixture.

The real-backend fixture also covers the extracted function, listing, type, and
search endpoint groups, including CFG and instruction DTOs, High P-Code and
decompiler responses, bookmarks and breakpoints, settings normalization, type/file
mutations, stable global-search paging, function dependencies, and generated-source
symbol references. It also inspects the generated `.cpp` and `.h` for the real
`FUN_140001B00` fixture to ensure an unspecified calling convention is not emitted
and its direct call to `FUN_140001AF0` remains present. Their existing contract assertions remain in
[`backend_service_integration_tests.cppm`](backend_service_integration_tests.cppm)
so the refactor does not change the GoogleTest target or test invocation.

The Windows runtime-patch fixtures also include
[`runtime_patch_analyzer_test_dll.cppm`](runtime_patch_analyzer_test_dll.cppm),
which registers a hook at the analyzer PE's `filler_engine_a` RVA and writes a
marker into the launched target's working directory.
`RuntimePatchLaunchInjectsAnalyzerHookAndWritesMarker` exercises
`debug/launch` with `runtimePatchPath`, checks initializer status `1`, continues
the analyzer fixture, and verifies the marker contents.

The runtime-patch debuggee and injected test DLL are built with PDBs only for
their fixture targets. `RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary`
resolves a DLL source breakpoint, verifies the DLL and executable coexist in
the native stack, reads arguments and locals, steps into the original EXE
function, expands a nested PDB value, and evaluates a frame expression.
