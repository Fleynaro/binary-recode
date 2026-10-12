# Full PDB Symbol Integration

## Task Statement

Implement full PDB symbol integration in the current backend worktree. Import PDB data types into the project type system and generated `recode/types` headers, including structures with fields, typedefs, prototypes, and related types. Preserve C++ namespaces so imported types compile and are used in generated function source. Generated function files must include the required type declarations and retain declaration navigation (F12). In particular, make `FUN_140001320` (`snapshot_damage`) use fields from `engine::Ped` such as `health` rather than raw offset dereferences when the PDB supplies the layout.

Use the live runtime RPC `edit function` operation to set or verify the `snapshot_damage` implementation and compile it with the SDK patch tooling into a DLL with the original hook. Do not execute the function or DLL. Add and run focused tests first, then run the full backend test suite, resolve relevant failures, and commit this integration as a standalone change.

After that commit, continue with the function-argument loss described in [`2026-10-11_12-47-44_analyzer-report-discrepancies.md`](2026-10-11_12-47-44_analyzer-report-discrepancies.md). For that follow-up, run focused tests before the full backend suite and commit the fix. Do not address `update_packet_control_flags` or other deferred discrepancies as part of either requested fix.

## Execution Timeline

- **2026-10-11 13:53:17 UTC** — Started the PDB integration task and recorded the ordered follow-up objective.
- **13:53 UTC** — A status check against the worktree container (rather than its nested repository) failed; located the actual Git root and confirmed the task branch was initially clean.
- **14:08 UTC** — Inspected the CodeView parser, analyzer context, project type model, generated header path, and original Ghidra PDB application order. Added structured TPI graph records and parser coverage; resolved compiler and fixture-assumption failures described below.
- **During implementation** — Promoted named and reachable PDB declarations into canonical project types, persisted namespaces, generated per-type include bindings, added source rendering and source-map support, and extended the type picker to preserve qualified C++ names.
- **During runtime validation** — Regenerated `snapshot_damage` through RPC and confirmed `engine::Ped::health` was rendered as field access. Materialized the SDK patch build configuration and compiled the generated function patch into a DLL without invoking it.
- **First full backend run** — Build completed; 58 of 59 CTest entries passed. Four project migration golden reports differed because namespace metadata changed canonical hypothesis identifiers and trace digests. Confirmed their normalized report bodies were otherwise equivalent, then refreshed the affected golden reports and ran the migration tests.
- **Second full backend run** — `build.bat all --test` completed successfully: all 59 CTest entries passed.
- **2026-10-11 15:48 UTC** — Reviewed generated report changes and whitespace checks before preparing the standalone PDB integration commit.

## Implementation Details

- [`services/analyzers/pdb_universal/src/pdb_universal.cppm`](../services/analyzers/pdb_universal/src/pdb_universal.cppm) now retains a structured CodeView TPI graph, including aggregate and union layouts, field lists, enum values, aliases, pointer/array wrappers, bit fields, procedure records, and namespace-qualified names. [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) and [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) carry these records to project promotion.
- [`legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm) promotes named declarations and reachable wrappers into canonical descriptors, maps CodeView primitives to the project's established integer aliases, imports member offsets and bit ranges, and derives source bindings for C++-declarable types. Each declaration gets a deterministic header under `types/pdb/`; function headers include the relevant type closure rather than an all-types umbrella. Existing `int4` and `uint8` aliases remain unchanged.
- Namespace identity is persisted in [`data_type.cppm`](../core/domain/data_type.cppm), type events, projection, and fingerprints. [`text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm) and [`type_rendering.cppm`](../runtime/rpc/service/source/type_rendering.cppm) emit namespace-scoped declarations and qualified type spellings. Their generated source maps preserve declaration navigation. The runtime patch transformer also retains a qualified type identifier when an unqualified binary function has the same name.
- [`decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) resolves namespaced type spellings. The paired frontend repo now carries namespace metadata through the type contracts and editor, resolves qualified type expressions, and displays qualified names in the picker.
- Tests cover CodeView parsing, graph-to-project promotion, architecture-width primitive mapping, generated namespace/header bindings, source navigation, and runtime report output. The RPC integration-generated report set was refreshed: 192 function reports reflect the imported layouts; `SUMMARY.md` did not need a content change. Four project migration golden reports were refreshed for namespace-aware canonical identities.
- [`GHIDRA_PORT.md`](../services/analyzers/pdb_universal/GHIDRA_PORT.md) documents behavior and remaining boundaries. The implementation supports the fixture's relevant declarations and common CodeView records, but it does not claim universal parity for every CodeView leaf or ABI-specific layout; unsupported or unsafe-to-emit declarations are retained where possible and excluded from standalone generated headers rather than guessed.

## Problems and Resolutions

- The first analyzer build passed an optional calling-convention value without handling absence. The parser now represents the absent case explicitly.
- Initial parser assertions selected forward declarations instead of complete definitions. Forward records remain in the graph for edge resolution, while duplicate incomplete records are excluded from legacy summaries. The fixture's source has a `using EngineCallback`, but its PDB contains no `LF_ALIAS`; the test was changed to assert actual prototype and structure evidence rather than invent absent alias data.
- The initial per-project PDB umbrella header included unrelated declarations and caused the standalone `snapshot_damage` patch compilation to fail on unrelated or conflicting declarations. Generated headers are now per type, and function headers include only the needed dependency closure; the requested SDK compile then succeeded.
- The first SDK workflow invocation had no materialized CMake presets. The repository's runtime-patch project helper generated the build configuration. An initial SDK compile then failed because of the broad umbrella include; the per-type header change resolved it.
- The first full suite exposed four stale migration golden reports after namespace metadata entered canonical serialization. Normalized comparisons showed the differences were identifier and trace-digest changes, not altered report meaning. The four fixtures were refreshed deliberately, the focused migration tests passed, and the subsequent full run passed.
- A backend rebuild encountered the running backend executable. Its executable path and PID were checked before stopping that process; the rebuild then proceeded. The exact duration of this brief lock-resolution step was not captured.

## Validation

- `build.bat pdb_universal --test --gtest_filter=PdbUniversal.*` — passed all 14 focused parser tests after correcting the failures below; successful runs were recorded at approximately 8.2 seconds and 10.8 seconds.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.ImportedPdbTypeGraphMapsWindowsLongAndQuadWidthsCorrectly` — passed; build plus focused test took approximately 107 seconds, with the test itself taking 0.53 seconds.
- `build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.RendersNamespacedPdbTypesAndIncludesTheirHeader:BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` — passed all 3 selected CTest entries in approximately 27.29 seconds; the integration test took 27.24 seconds.
- `pnpm --filter @recode/contracts build` — passed.
- `pnpm --filter @recode/webview exec vitest run tests/typePicker.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1` — passed 8 of 8 focused frontend tests. Separate frontend commands were not duration-instrumented.
- Live RPC `function/reports/generate` — regenerated the selected `snapshot_damage` report; it uses `engine::Ped*`, includes the generated `Ped` header, and renders `param_1->health`. RPC `runtimePatch/editFunction` materialized the editable replacement source using that body.
- `cmake --workflow --preset recode-runtime-patch` in the prepared runtime patch build directory — succeeded in 23.61 seconds and produced `ReCodePatch.dll`. The DLL and function were not executed.
- `build.bat project --test --gtest_filter=ProjectRuntimeMigrationTest.*` — passed all 6 matching migration cases after refreshing the four golden reports; CTest took approximately 1.49 seconds.
- First `build.bat all --test` — failed after a successful build with 58/59 CTest entries passing; only the four migration report comparisons failed. Total command duration was approximately 399.46 seconds. The report fixtures were corrected based on normalized generated-versus-expected comparisons.
- Second `build.bat all --test` — passed, 59/59 CTest entries, 0 failures. CTest reported 378.41 seconds; the RPC integration binary took 372.17 seconds. This full suite was run only after focused tests passed, as requested.
- `git diff --check` — passed in both backend and frontend repositories. Git emitted line-ending conversion notices for generated Markdown, but no whitespace errors were reported.
- Earlier failed validation attempts were recorded: analyzer build compile failure (26.9 seconds), parser test run with two incorrect assumptions (15.0 seconds), and isolated parser test run with the fixture alias assumption (11.7 seconds). Each was corrected before the successful focused runs.

## Performance and Process Reflection

- Elapsed wall time from task start to final pre-commit review was approximately **1 hour 55 minutes**. Direct investigation and editing time were not separately timer-tracked; measured build, test, and SDK waits total approximately **17 minutes**, leaving roughly **98 minutes** for investigation, implementation, diff review, runtime setup, and unmeasured tool interaction (estimated by subtracting recorded waits from elapsed time).
- The two full backend runs consumed approximately **13 minutes** of command/test time in total. The repeated full run was necessary because the first run found stale golden reports and the user required a complete passing backend suite before commit.
- Focused test attempts before final success consumed about **one minute** for the three parser failures and about **two minutes** for the successful analyzer, project, RPC, and migration focused validations, excluding the longer incremental build noted above. The standalone patch compile took 23.61 seconds.
- Runtime setup required one preset-materialization step and resolving an executable lock from the task's own backend process. The exact time lost to that lock was not recorded. The first SDK invocation failed quickly (0.06 seconds) due to missing generated presets; the first configured compile failed in 14.7 seconds from unrelated umbrella-header declarations.
- No parallel agents or worktree conflicts occurred. One paired frontend checkout was necessary for namespace-aware editor expressions and received its own focused build/test validation and separate commit.
- For a similar integration, validating generated per-type headers with the requested SDK patch as soon as the first type closure is implemented would expose include-scope problems before broader report regeneration and full-suite validation.

## Final Outcome

PDB type graph import, project promotion, namespace-aware source generation, frontend type expression support, F12 source navigation, and the requested compile-only SDK patch validation are complete for the supported CodeView records exercised by the fixture. Focused and full backend tests pass. The 192 regenerated function reports and four migration report updates are expected consequences of using imported PDB layouts and namespaced canonical type identities. The integration still documents unsupported CodeView and ABI-specific cases rather than claiming total coverage. The PDB change is being prepared as its own commit before starting the separately requested function-argument-loss fix. `update_packet_control_flags` remains deferred.
