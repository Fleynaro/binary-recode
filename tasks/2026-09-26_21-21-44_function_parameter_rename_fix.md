# Function Parameter Rename and Telemetry Fix

## Task Statement

Investigate why a single function parameter could not be renamed through F2 or the context menu. Compare the user-provided operations op_7413ec51-ffa4-4db5-ad94-ad0e5ba9b689 and op_ce21509c-f56e-4b80-94aa-8c30556790b4, which represent a failed single-parameter rename and a successful Edit Prototype operation. Diagnose whether source mapping or batch decompilation is involved, fix the bug, and add RPC tests.

The user then requested a live check through the VS Code frontend: launch it with pnpm dev:extension:real:ready, rename the first parameter of FUN_140001A00 from param_1 to lol and then obj through RPC using the same parameter identity, retain both operation IDs, compare the traces, and resolve the reset to param_1.

The user attached a screenshot of FUN_140001A00.cpp in VS Code. It shows the generated function declaration and a context menu containing ReCode: Edit Prototype. The parameter rename action is unavailable through the normal editor/context-menu path, matching the reported inability to rename a parameter with F2 or right-click.

## Execution Timeline

All timestamps below are UTC. Approximate timestamps are marked as such.

- 2026-09-26 21:21:44: Began the task and created this report.
- 2026-09-26 21:21-22:08 (approx.): Inspected the original incident telemetry and source-map behavior. Reproduced the repeated rename reset on the ready project: the first rename displayed lol, but a second rename of the same parameter to obj regenerated the name as param_1. The resolver could choose the enclosing prototype range because the generated parameter declaration had no exact editable mapping.
- 2026-09-26 22:08 (approx.): Compared pre-fix traces and Loki logs. Both rename requests succeeded, but each invalidated source artifacts broadly and batch-decompiled all 56 functions.
- 2026-09-26 22:10-22:21 (approx.): Added stable parameter source-map identities, retained the original decompiler spelling across rename overlays, narrowed artifact invalidation to the owning function, scoped changedFiles, and added RPC regression tests. The first full RPC test run built successfully but 4 of 38 tests failed because the new mutation test left shared fixture state changed.
- 2026-09-26 22:22 (approx.): Cleared stale parameter overlays on full prototype replacement and restored the shared prototype in mutation tests. Five focused RPC tests passed in 86.24 seconds.
- 2026-09-26 22:24-22:38 (approx.): A later live check found another inconsistency: decompiler/get and source-map showed the renamed parameter, while function/get still reported param_1. Updated function metadata to apply process-local rename overlays and added assertions for both metadata and prototype views. Rebuilt the backend; the final build timestamp reported by workspace/load was 2026-09-26T22:38:07Z.
- 2026-09-26 22:38-22:41 (approx.): Ran the six-test focused RPC suite on the final implementation; all six passed in 85.96 seconds. Relaunched the ready VS Code frontend against the rebuilt backend and repeated the live RPC sequence.
- 2026-09-26 22:43 (approx.): Compared current and pre-fix Tempo traces plus Loki records. The final operations each completed a one-function batch, and their logs carried the matching operation IDs.
- 2026-09-26 22:45-22:49 (approx.): Reviewed the final diff, expanded comments for changed helpers and RPC tests, reran formatting and the read-only tidy check, appended the module-local self-review, and verified the reports, test log, and live RPC instance.

## Implementation Details

Changed ../runtime/rpc/backend_service.cppm:

- Generated parameter declarations now receive exact source-map ranges and stable IDs of the form function-id.parameter.ordinal. Source resolution selects the most specific containing range so an enclosing prototype range cannot hide the parameter identity.
- Decompiled parameter varnodes are associated with their signature ordinal, keeping declaration and body references mapped to the same parameter.
- Repeated rename overlays retain the original generated spelling while updating only the effective name. The sequence param_1 -> lol -> obj therefore applies against the same canonical parameter on every regeneration.
- A scoped parameter or local rename preserves source artifacts for other functions and evicts only the owning function's artifact. Cache keys use the canonical model revision; overlay mutations explicitly invalidate their owner. Parameter rename results report only that function's .cpp and .h files.
- function/get applies active rename overlays to recovered signature metadata, prototype parameters, and signature text, keeping editor metadata consistent with generated source and source maps.
- Replacing a complete function prototype clears stale process-local parameter overlays and parameter name entries.

Changed ../runtime/rpc/tests/backend_service_integration_tests.cppm:

- GeneratedFunctionParameterRenameUsesStableSourceMapIdentity checks the exact declaration token and stable ID used by an F2 rename, including mapping after prototype replacement.
- RepeatedImplicitParameterRenamePreservesCanonicalName performs param_1 -> lol -> obj with the same ID. It verifies decompiler output, function/get metadata and prototype, source-map identity, and the two-file changedFiles result after both mutations. It restores the shared fixture prototype.
- FunctionGetRecoversUndefinedDecompilerParametersForEditing remains in the focused set to ensure recovered metadata behavior still works.

The latest live fixture identified FUN_140001A00 as function-5368715776. Latest operation sequence:

- source/tree warmed the generated source cache (operation op_1eb670e778954083b69544fad345db2c).
- Rename parameter.0 to lol: operation op_b6ba56f2b50f4771a4a22ae946efcc0b; trace ac04aa7e172f488cb460ca1ceea7c470.
- Rename the same parameter.0 to obj: operation op_ddd5b55cc8d34c669517065f157796eb; trace d0cca6bdcdbe4bd48f897585753ab2a1.
- After the first rename, function/get returned lol in parameters, prototype, and signature. decompiler/get and source maps also contained lol.
- After the second rename, function/get returned obj in all three metadata locations, decompiler/get contained obj with no lol or param_1, and source/resolveSymbol returned the parameter entity function-5368715776.parameter.0 with name obj at line 3, character 32. The resolve operation was op_6e947586b2764214be025c5d6e1649de with trace 5e98d4f08bec4e65bcd325711ddd3ac5.

## Problems and Resolutions

- Parameter cursor resolution selected the broad prototype range instead of an exact parameter token. Added exact declaration mappings and chose the smallest matching range, with non-fallback entries preferred when ranges tie.
- The rename overlay used the currently effective name as its next regeneration key. After param_1 -> lol, the next decompilation still emitted param_1, so the overlay no longer matched and the name reset. The overlay now keeps the canonical first name and updates only the replacement name.
- Any rename previously cleared generated artifacts globally and used a global source revision in every cache key. The system decompiled all 56 functions and reported broad file changes for one parameter edit. Scoped invalidation now regenerates only the owner.
- After source and maps were fixed, function/get still returned stale parameter metadata. Applying the active overlay to the recovered signature now makes all RPC views agree.
- The RPC test fixture is shared across tests. A prototype mutation leaked into subsequent tests during the first full run. Full prototype replacement now removes stale parameter overlays, and the tests restore the original prototype.
- Grafana's diff_tempo_traces endpoint rejected valid hexadecimal trace IDs with HTTP 400 ("invalid character 'i' at position 2"). Individual Tempo trace retrieval and Loki queries succeeded, so spans were compared from those records.
- clang-tidy cannot parse these MSVC C++ module consumers backed by .ifc files. The wrapper completed but skipped all 15 RPC module consumers.
- The running backend locks its executable during relinking. The frontend was closed between iterations and relaunched with the ready command against the final binary; the latest ready instance remains running.

## Validation

- Frontend: pnpm dev:extension:real:ready completed successfully from the VS Code checkout. Runtime discovery confirmed the final live backend instance op_2f53de00dbfc153ed21431b7212150bf. The user-requested frontend remains running.
- Live RPC: workspace/load identified function-5368715776 at 0x140001A00. source/renameSymbol successfully changed the same parameter ID to lol and obj. function/get, decompiler/get, source/map, and source/resolveSymbol consistently returned obj after the second mutation.
- Grafana baseline: op_c81606fa080f40d8944c2d005e76b0a6 / trace b0eecce84bae46ad92fb61635114f984 and op_da6e4bf1a7964b50a103ffff91449a36 / trace e66486c061864a1ca0ad855da1c3b598 each had 67 spans. Their rpc.server spans lasted 3.537s and 3.534s; project.decompile.batch processed 56 functions in 3.079s and 3.086s. Loki contained one batch completion per operation plus two fallback warnings for other functions.
- Grafana final pair: traces ac04aa7e172f488cb460ca1ceea7c470 and d0cca6bdcdbe4bd48f897585753ab2a1 each had 15 spans and successful source/renameSymbol rpc.server spans. They processed one function, function-5368715776, in 23.7ms and 23.1ms; each contained one successful decompiler.request for that function. Loki returned one completion INFO record per operation, with matching recode_operation_id and trace_id and no unrelated fallback warnings.
- First full .\build.bat rpc: target compiled; 38 GoogleTests ran in 217.27 seconds, 34 passed and 4 failed due to shared fixture mutation state. This failure was retained and diagnosed.
- .\build.bat rpc --no-test: passed in 26.59 seconds.
- Initial focused .\build.bat rpc with five selected tests: passed in 86.24 seconds before the additional function/get metadata assertion was added.
- Final focused command, .\build.bat rpc with GTEST_FILTER selecting GeneratedFunctionParameterRenameUsesStableSourceMapIdentity, RepeatedImplicitParameterRenamePreservesCanonicalName, GeneratedFunctionHeadersImportUsedPrimitiveAliases, OrdinaryFunctionPrototypeCanBeReplacedAndRestored, DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource, and FunctionGetRecoversUndefinedDecompilerParametersForEditing: 6/6 passed in 85.96 seconds. See ../build/Testing/Temporary/LastTest.log.
- .\format.bat rpc: final run passed in 1.42 seconds and formatted 15 files.
- .\tidy.bat rpc --check: exited 0 in 0.62 seconds, processed 0 files and skipped 15 MSVC .ifc module consumers.
- git diff HEAD --check: passed after final formatting.
- The full 38-test suite was not rerun after fixture cleanup; the focused final set covers the added behavior and the affected fixture-dependent tests.

## Performance and Process Reflection

- Total elapsed time from report creation at 2026-09-26 21:21:44 UTC to this final update was approximately 87 minutes. This wall-clock span includes pauses between user follow-ups and is not equivalent to active working time.
- Build/test command waits were measured: the first full RPC run took 217.27 seconds; no-test build 26.59 seconds; focused runs 86.24 and 85.96 seconds. Total measured time for these four commands was 416.06 seconds (6 minutes 56 seconds). The final format and tidy checks took 1.42 and 0.62 seconds. Frontend launch durations were not separately recorded.
- Editing and investigation time were not instrumented separately; based on the task timeline and command durations, approximately 25-35 minutes were active investigation and implementation. The remainder includes user-turn gaps and other elapsed time; this is a low-confidence estimate.
- No parallel agents or worktree conflicts occurred. Relinking required stopping the frontend temporarily to release the backend executable lock.
- A faster follow-up would start with the narrow source-map and rename integration tests, then run the broader suite once fixture restoration is complete. The initial full run exposed a valuable fixture leak but cost over three minutes; the final focused tests provided the quickest feedback for the additional metadata change.

## Final Outcome

The first parameter of FUN_140001A00 now renames through RPC and editor source mapping using one stable ID: param_1 -> lol -> obj. Decompiled output, source maps, function metadata, and prototype metadata agree on the final name. Rename invalidation is limited to the owning function, and Grafana traces show one-function decompilation batches with correlated Loki operation IDs. The final six focused RPC tests pass. The complete RPC suite was not rerun after the fixture correction; clang-tidy remains unavailable for MSVC module consumers in this environment.
