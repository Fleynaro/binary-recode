# Remaining No-PDB Compiler Errors

## Task Statement

Use the current compiler inventory to address as many remaining error classes as possible in a single source editing pass. Apply general, focused fixes in the decompiler, source materializer, or the layer that owns the root cause. Keep unrelated generated code stable. Add regression tests for the changed behavior. Use the no-PDB Ghidra output as comparison evidence. Do not launch the profile or run a build during this pass.

## Execution Timeline

- 17:49 UTC: Identified the latest baseline of 328 MSVC diagnostics and checked the current worktree.
- 17:50-17:57 UTC: Inspected affected artifacts, the no-PDB oracle, and selected persisted SQLite rows and native envelopes using read-only access. Identified RAM/global SSA aliases, exact IAT slot evidence, synthesized function name case differences, and source declarations that lost type detail.
- 17:57-18:04 UTC: Updated the runtime artifact builder, native prototype provider and return recovery, and the source materializer. Added focused regressions and compared the callback alias chain with the migrated type events.
- 18:04-18:09 UTC: Reviewed indexed query constraints, kept external addresses in a separate prototype batch, updated generated-artifact reuse versions, and reviewed the code and report diff.

## Implementation Details

- A per-function index relates a named register copy to its RAM origin only when both carry the same native HighSymbol identity. This avoids excluding real globals as apparent local name collisions. The implementation file renderer lifts the existing implicit storage declarations out of grouped function namespaces and deduplicates them at file scope. [Artifact builder](../runtime/rpc/service/source/function_artifact_builder.cppm), [implementation renderer](../services/source_materialization/src/materialization_service.cppm), and [regressions](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).
- Source import lookup consumes the exact native call-target address and can follow one read reference from a decoded indirect instruction to its pointer cell. It then requires a typed external import link. The native prototype provider uses the migrated import's external key to supply the canonical parameter and return types. Separate address-space batches honor the 64-entry prototype query limit. The fallback for explicitly erased object pointers also recognizes the compiler's native `void*` type identity. [Source lookup](../runtime/rpc/backend_source_rpc_project_catalog.cppm), [native provider](../services/decompiler/decompiler_service.cppm), and [rewriter](../services/source_materialization/src/source_text_rewriter.cppm).
- Signature recovery accepts alternate hexadecimal case only for `FUN_<address>` labels and recognizes the compiler's `void*` identity even without a type row. The generated header and definition continue using the existing type renderer. [Recovery](../services/source_materialization/src/function_signature_recovery.cppm) and [regressions](../services/source_materialization/tests/function_signature_recovery_tests.cppm).
- C++ mode can preserve a typed call result whose SSA value controls a zero check and reaches the sole normal return in the same ABI storage. The other branch must end in a known nonreturning call. Ghidra's upstream restriction remains the default. [Action](../services/decompiler/src/interface_actions.cppm), [fixture](../services/decompiler/tests/decompiler_integration_tests.cppm), and [port notes](../services/decompiler/GHIDRA_PORT.md).
- The header planner and renderer follow the actual expanded callback signature types. This removes a spurious dependency on a header that owns an imported alias already flattened in the emitted declaration. The expression rewriter also changes a widening integral `reinterpret_cast` to `static_cast` when an explicit builtin integer cast proves the operand is integral. [Header rendering](../services/source_materialization/src/text_builder.cppm) and [expression rewrites](../services/source_materialization/src/source_text_rewriter.cppm).
- Advanced generated presentation and header renderer versions to invalidate old derived output. Project data and the wire API keep the same format. [Function presentation](../runtime/rpc/service/source/generated_function_artifact.cppm) and [header manifest](../runtime/rpc/service/source/generated_header_manifest.cppm).

## Problems and Resolutions

- `FUN_140009708` and `FUN_14000B28C` contain undeclared `DAT_*` identifiers used in assignments and comparisons. The native envelopes showed that the same variable has RAM and register varnodes with an identical symbol identity. Missing declarations can cause several later parser diagnostics in the same file.
- `FUN_1400013F0` calls `LoadStringW` through the native target at its IAT address. The selected reference rows point from the call to the IAT slot and from the slot to the external function key. `FUN_1400014D0` also showed the native compiler `void*` ID where the canonical import has a typed pointer parameter. [Resource call oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400013F0.md) and [typed argument oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400014D0.md).
- `FUN_1400070E8` had a used call result in the return register, with the zero case ending in `abort`, but its own emitted prototype was `void`. The upstream no-PDB oracle also prints a bare return. Other void diagnostics can have different causes, including unresolved return types and dispatcher ABI. [Oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb/FUN_1400070E8.md).
- The `winnt_h::EXCEPTION::ROUTINE` cycle used a callback parameter alias from the parent header even though the emitted callback signature expands the alias to `void_t*`. Rendering and dependency planning now share the alias traversal. Other real circular type relationships remain subject to the existing cycle planner.
- Some named RAM labels have a known address but no typed object or generated declaration owner. Existing implicit storage for anonymous identifiers does not establish those objects' real layout. Unresolved dispatcher argument lists and other call signatures need further ABI evidence. These cases remain open.

## Validation

- Read the prior [328-diagnostic inventory](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md) and compared representative generated functions, oracle reports, indexed reference rows, and native artifacts. SQLite connections used `mode=ro`.
- Ran `git diff --check` during review. It passed. MSVC, the development profile, artifact refresh, and test execution were deferred by request. The new tests cover negative cases such as local/global spelling collisions, unrelated reads, altered result guards, different function addresses, and valid pointer casts.

## Performance and Process Reflection

Approximately 20 minutes from 17:49 UTC through report review. About seven minutes went to reading generated C++, the oracle, and selected native records. The remaining time went to edits, regression fixtures, and static review. No build, profile start, test execution, or parallel agent work was used. The first attempt to inspect event-backed type edges through the projection returned unusable IDs. Reading the exact retained type events established the required alias chain. The prototype change adds at most one indexed external query per 64-address page. Source reference lookup follows one level of pointer cells, with the existing 32,768-source bound. Global provenance indexes live only while building the selected function.

## Final Outcome

Implemented fixes across global declaration handling, import identity and types, numeric address-label prototypes, guarded return recovery, callback header dependencies, and invalid integer casts. Added or extended focused regressions for each area. The baseline remains 328 diagnostics until a fresh profile run, native decompilation, and complete artifact compilation measure the effect. No claim of a successful full build is made.
