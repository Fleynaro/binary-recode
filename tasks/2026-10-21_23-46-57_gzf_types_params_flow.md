# GZF Migration: Types, Parameters, and Function Flow

## Task Statement

Investigate and fix Ghidra GZF migration so the resulting ReCode project exposes the complete saved datatype catalog and function prototypes retain their named, correctly typed parameters. Diagnose the `halt_missing` and "Function flows out of bounds" output for `update_entity_pointer`, including whether saved function/body ranges or control-flow targets are interpreted incorrectly when the function ends in a jump to another function. Compare migrated `qsort` with `tests/integration/reports/native-function-report-generation` and use that report as the reference for names, types, parameters, and control flow. Preserve streaming and disk-backed extraction so entity-heavy archives are not loaded wholesale into RAM. Add regression coverage, validate the real GZF RPC migration path, and run the full backend test suite.

The user attached a screenshot of generated `FUN_140001300.cpp`. It shows `int __cdecl update_entity_pointer(void)`, a local `int8 in_RCX`, a "Function flows out of bounds" warning, a note that `r0x00014000130b` flows to `r0x0001400012b0`, and a synthesized `halt_missing()` call before `return -1;`. The user says the function ends with a JMP to a continuation and asks whether the body range or flow interpretation is responsible. The user also requests comparing `qsort` with the native-function report.

## Execution Timeline

- **2026-10-21 23:46:57 UTC** - Began work in the paired migration worktree and created this report before source changes.
- **2026-10-22** - Compared migrated prototypes with Ghidra MCP output and native reports. Ghidra showed `update_entity_pointer(engine::Entity*, int)` and `qsort(void*, ulong64, ulong64, callback*)`; the saved direct jump at `0x14000130b` targets `0x1400012b0`. The body range was not the cause.
- **2026-10-22** - Added normalized function parameters from GZF symbol records, typed datatype relationships, ABI-derived built-in widths, imported type-file bindings, and direct RAM flow targets. Kept extraction streaming and disk-backed.
- **2026-10-22** - Added GZF-aware source rendering for width-explicit scalars, `void_t`, valid namespace/type names, and anonymous callback function pointers. The GZF `FunctionDefinition` and its `Pointer` wrapper remain distinct.
- **2026-10-22** - Focused GZF extraction, RPC type-rendering, and real archive migration checks passed. Compared `update_entity_pointer` and `qsort` with the native reports.
- **2026-10-22** - The first full backend CTest run completed, then the analyzer subset was rerun after recovering from disk-full PDB linker errors. All registered test IDs passed across the full run plus the analyzer rerun.
- **2026-10-22 02:08:24 UTC** - Restored the default `RelWithDebInfo` RPC build and completed final diff checks.

## Implementation Details

The extractor joins Ghidra `Function Parameters` records to function symbols and preserves names, order, type IDs, comments, calling convention, and function flags in normalized migration models. GZF type models preserve category namespaces, component and enum members, array extents, pointer and typedef targets, function signatures, and source archive metadata. Built-in integer and floating-point widths omitted from manager rows are reconstructed from the saved language/compiler ABI. The runtime projection exposes imported functions, data types, and type-file bindings through existing project-query and type RPC paths while retaining the compact one-event migration log.

Source rendering uses `int1`/`uint1` through `int8`/`uint8` and `float4`/`float8` for imported ABI types, maps canonical void to `void_t`, removes Ghidra's artificial PDB root and `!_anon_*` category from source namespaces, and renders callback pointers from the saved function signature. Type manager metadata remains distinct from C++ source spellings. The archive does not contain the native report's `PdbFunctionType_4219` alias; it stores the equivalent callback as an anonymous `FunctionDefinition`, so generated source renders that signature inline.

Direct RAM flow targets decoded from saved instruction bytes remain available to decompiler import logic. The jump at `0x14000130b` targets `0x1400012b0`, allowing tail-call modeling and removing the false out-of-bounds `halt_missing` path. Relevant changes are in [`gzf_entity_extractor.cppm`](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), [`software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), [`type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm), [`text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm), [`gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm), and [`backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm). Ghidra source behavior and remaining port limits are recorded in [`GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md).

## Problems and Resolutions

- The earlier focused migration test exposed prototype-rendering mismatches: `update_entity_pointer` had recovered parameters but did not match the native ABI aliases, and `qsort`'s callback was rendered through its raw anonymous Ghidra name with an extra pointer level. Preserving parameter/type relationships and distinguishing a function signature from its pointer fixed both.
- `type.void` is the canonical model identity. The user-visible defect was exposing that identity as source text. The RPC catalog retains the stable ID and displays `void_t`; generated code no longer prints `type.void`.
- The native report's `PdbFunctionType_4219` alias is absent from this GZF type manager. The migration emits the equivalent anonymous callback inline with `__cdecl`, a signed 4-byte result, and both saved pointer arguments. It does not fabricate an alias absent from the archive.
- The first full build measured about 197 MiB free on C: and MSVC failed to write analyzer PDBs (`LNK1201`). CTest then reported 17 analyzer tests as not run or bad command; the remaining tests passed. After the disk had more free space, three PDBs left by the failed links were still corrupt (`LNK1285`) in a second `RelWithDebInfo` analyzer attempt.
- Automatic command review blocked direct `Remove-Item` of the three generated PDB files. The wrapper's `--clean` option is parsed but is not used by its build path. Instead, the analyzer suite was rebuilt and passed in the wrapper's supported `Release` configuration, then the default `RelWithDebInfo` RPC target was rebuilt and published. No source or user data was removed.
- CMake also printed non-fatal module artifact location disagreements for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during two RPC builds. Those builds completed successfully.

## Validation

- `cmd /c build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.RendersGzfCallbackPointersAndWidthExplicitAbiTypes` - passed. Initial incremental rebuild took about 69 seconds; CTest took 0.18 seconds.
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - passed against the real archive. It checks the full 4,837-type catalog and `types/ghidra.h`, the exact `update_entity_pointer` prototype and tail-call result, `qsort`'s typed callback, references, globals, compact storage, and progress. CTest took 67.80 seconds; command took about 90 seconds.
- `cmd /c build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` - passed datatype-family counts, scalar widths, aggregate layout, saved parameters, callback signature, and direct flow target. CTest took 7.53 seconds; command took 20.15 seconds.
- `cmd /c build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.RendersGzfCallbackPointersAndWidthExplicitAbiTypes` - rerun after identifier sanitization and passed. CTest took 0.07 seconds; command took 11.90 seconds.
- `cmd /c build.bat all --test` - ran all 63 CTest IDs in 1,512.54 seconds. The RPC test executable passed in 1,505.05 seconds and architecture end-to-end/report generation passed in 648.32 seconds. The command returned nonzero because analyzer link failures caused 17 tests not to start; no assertion failure was reported by the tests that did run.
- `cmd /c build.bat analyzer --test` - retried the missing analyzer tests in `RelWithDebInfo`; 28/31 passed, with three still unable to link against corrupt PDBs.
- `cmd /c build.bat analyzer --config=Release --test` - passed all 31/31 analyzer tests. CTest took 9.67 seconds; the full reconfigure/build/test command took about 82 seconds.
- `cmd /c build.bat rpc` - restored and published the default `RelWithDebInfo` backend build successfully. The configuration restore rebuilt shared targets after the Release retry; command took about 138 seconds.
- Across the 63-test full run and the 31-test analyzer rerun, every registered CTest ID passed at least once. The analyzer retry used Release because the prior incremental PDBs were corrupt.
- `git diff --check` - passed with no whitespace errors. Git printed only line-ending and missing commit-graph notices.

## Performance and Process Reflection

Elapsed wall time from the recorded start through 2026-10-22 02:08:24 UTC was 2 hours, 21 minutes, and 27 seconds. Focused build/test commands consumed about 3 minutes total. The full CTest run took 25 minutes and 12.54 seconds; its longest tests were the RPC executable at 25 minutes and 5.05 seconds and architecture end-to-end/report generation at 10 minutes and 48.32 seconds. Analyzer recovery and the final RelWithDebInfo restore added about 4 minutes of measured build/test command time, excluding some command-runner wait overhead. Source investigation and edits were not separately time-instrumented; estimated together at about 35 minutes based on the command timeline, with the remainder spent waiting on builds and long test processes.

The first full build lost time to low disk space and partial PDB output. The rejected file removal led to a Release analyzer build, which recompiled 611 build steps, followed by restoring RelWithDebInfo across 870 steps. A concurrent CTest process in another worktree was observed during the run, but there were no shared-file edits, merge conflicts, or duplicated implementation work. For a similar task, checking free disk before the full build and comparing the GZF callback model with the report before writing the exact assertion would avoid the two main retries.

## Final Outcome

The migration now exposes all 4,837 GZF datatype descriptors through the normal project type RPCs and generated type-file binding, imports function parameters with their saved types and names, renders callback and scalar ABI types, and imports the saved direct JMP target. The `update_entity_pointer` output matches the native signature and tail-call behavior without `halt_missing`; `qsort` retains its typed callback signature. All 63 registered CTest IDs passed at least once across the full backend run and the Release analyzer recovery. The default RPC backend was rebuilt in `RelWithDebInfo`.

The GZF callback is equivalent to the native report but remains inline because the PDB alias is absent from the archive. Other GZF schema versions and unsupported type-specific semantics remain bounded follow-up work documented in `GHIDRA_PORT.md`.
