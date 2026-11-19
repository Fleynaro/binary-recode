# Expose Hidden Return Parameter in Prototypes

## Task Statement

Represent the automatic `__return_storage_ptr__` ABI parameter consistently in generated function declarations and in the function editor's parameter list. The parameter is compiler-managed and must appear before ordinary explicit parameters, following the recovered ABI/PDB signature. Implement this as a general behavior, add focused regression tests, and verify the generated header and editor model.

## Execution Timeline

- 2026-11-19 01:28 UTC - Started by tracing hidden-return signature storage, header generation, and function editor parameter data.
- 2026-11-19 01:35 UTC - Traced the missing declaration to a source-only durable-artifact restore path that dropped `hasHiddenReturnParameter`, plus one materialization header path that omitted the flag when calling the shared declaration renderer.
- 2026-11-19 01:38 UTC - Added metadata propagation to `function/get`, corrected header rendering, and added service and RPC integration regressions. Added a separate non-editable automatic row to the function editor.
- 2026-11-19 01:39-01:41 UTC - Ran the focused webview test (18 passed) and source-materialization test (passed). An RPC test launched concurrently against the same CMake/Ninja build directory failed during Ninja recompaction with a permission error; reran it alone.
- 2026-11-19 01:41 UTC - Started the isolated focused RPC integration run; build is rebuilding the RPC dependency graph before executing the selected case.
- 2026-11-19 01:43 UTC - Isolated RPC build exposed a compile error: `function_metadata` is a `BackendService` member and references `project_state_`, not `context_`. Corrected the guard to use `project_state_.facade`; rerunning the same focused test.
- 2026-11-19 01:45 UTC - RPC test compiled but the checked-in fixture PDB did not contain the active-project function `GetRangeOfTrysToCheck`. Replaced the fixture-specific test with a general durable artifact JSON round-trip assertion; the header regression remains covered by the source-materialization test.
- 2026-11-19 01:47 UTC - Focused durable RPC artifact test passed. `pnpm run dev:extension:migration` built the frontend and backend and launched the VS Code Extension Development Host successfully.
- 2026-11-19 01:55 UTC - Ran final whitespace checks in both repositories and recorded the completed implementation and validation.

## Implementation Details

- `function/get` now returns an additive `hasHiddenReturnParameter` flag by checking the durable source artifact in source-text mode, without queueing missing decompilation work. Durable source-only artifact reconstruction restores this flag from its presentation JSON: [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm), [runtime/rpc/backend_source_rpc_function_artifacts.cppm](../runtime/rpc/backend_source_rpc_function_artifacts.cppm).
- Header regeneration now passes the durable artifact's hidden-return flag through the affected declaration rendering branch: [services/source_materialization/src/materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm). A regression covers regeneration without decompilation input in [materialization_service_tests.cppm](../services/source_materialization/tests/materialization_service_tests.cppm).
- The function prototype editor keeps the canonical five explicit parameters intact and shows `__return_storage_ptr__` as a separate, read-only automatic first row when metadata indicates aggregate return. The field is optional in the shared contract. Changes are in the sibling frontend checkout [FunctionPrototypeEditor.tsx](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx), [DataTypeEditor.tsx](../../re-vscode/webview/src/components/DataTypeEditor.tsx), and [index.ts](../../re-vscode/contracts/src/index.ts).
- The general durable artifact JSON round-trip test now asserts the hidden-return flag survives persistence: [generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm).

## Problems and Resolutions

- The durable source-only fast path reconstructed the generated artifact from presentation JSON but omitted the hidden-return boolean. As a result, downstream metadata and regeneration could lose the ABI detail even though native decompilation had detected it. The restore now reads the persisted flag.
- One header generation route failed to forward that artifact flag into the declaration renderer. It now does, with a direct durable-artifact regression.
- The first RPC test attempt overlapped with a source-materialization build in the same build directory and failed with Ninja `failed recompaction: Permission denied`. This was a build-directory concurrency issue. The next run caught a compile error from referring to nonexistent `context_` inside `BackendService::function_metadata`; changed it to the existing `project_state_` member.
- The first integration regression referred to `GetRangeOfTrysToCheck`, which is in the user's active project but absent from the checked-in RPC PDB. Removed that fixture-dependent test and covered the durable flag through the generic artifact serialization test instead.

## Validation

- `pnpm --filter @recode/webview exec vitest run tests/functionPrototypeEditor.test.tsx` - passed, 1 file / 18 tests (16.79 s reported by Vitest).
- `build.bat source_materialization --test --gtest_filter=SourceMaterializationService.RegeneratesFunctionHeaderFromDurableArtifactWithoutDecompilationInput` - passed, selected test included in the source-materialization CTest executable (0.29 s CTest time; command completed successfully).
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.AggregateReturnPointerAppearsInFunctionMetadataAndHeader` - initial concurrent invocation hit Ninja recompaction permission failure. Isolated build compiled after correcting one identifier, but the selected test failed because `GetRangeOfTrysToCheck` is absent from the checked-in RPC fixture PDB. That fixture-dependent test was removed.
- `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.DurableJsonRoundTripRestoresEveryPresentationField` - passed; filtered CTest entries 7/7 (0.20 s test time).
- `pnpm run dev:extension:migration` - passed frontend and backend builds, packaged the development extension, and launched the VS Code Extension Development Host in migration mode.
- `git diff --check` - passed in both repositories after the final changes.

## Performance and Process Reflection

- Elapsed at completion (2026-11-19 01:55 UTC): about 27 minutes from the report's start timestamp. Exact edit versus investigation time was not separately instrumented; most elapsed time was backend C++ module rebuild and test setup.
- Focused webview test ran once and took 16.79 s. Focused source-materialization command ran once and completed in about 30 s including configuration/compilation; CTest itself took 0.29 s.
- RPC validation involved a one-time broad 600-step C++ module dependency rebuild, then a focused rerun. The invalid fixture case took 66.53 s before exposing the absent symbol; the corrected durable JSON test took 0.20 s. Migration profile build and launch completed after its backend rebuild. No full backend suite was run.
- No parallel agents or worktrees were used. The sole avoidable workflow inefficiency was starting two commands against the same CMake build directory concurrently; future tests using this build tree should be serialized.

## Final Outcome

- The automatic return-storage pointer now survives durable artifact restoration, is included in generated declarations before explicit parameters, and appears as a separate read-only automatic row in the function editor. The canonical explicit parameter list remains unchanged. Focused frontend, source-materialization, and RPC artifact checks passed, and the migration development profile launched successfully. The full backend suite was not run.
