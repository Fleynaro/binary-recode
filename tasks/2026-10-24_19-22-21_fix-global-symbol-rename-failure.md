# Fix Global Symbol Rename Failure

## Task Statement

Investigate the failed symbol-rename operation `op_85470d0c-607a-465d-8139-808cf751cc09`, identify and fix the cause, then run the complete backend test suite once. After that full run, report only the tests that failed; do not fix test failures found by the full suite. Work in the existing `C:\RE\wt\refresh-model-rpc\re` worktree. The user clarified that “full tests” means the backend suite.

## Execution Timeline

- 2026-10-24 19:22:21 UTC — Started investigation in the existing `re/refresh-model-rpc` worktree at commit `bb24329d`; confirmed the only pre-existing untracked file is the earlier latency report.
- 2026-10-24 — Queried Tempo by operation ID. The failed RPC was `source/renameSymbol`; the global-header publication child span failed after dependency fanout was durably queued.
- 2026-10-24 — Inspected `publish_global_type_header`, source mutation ordering, the global-symbol snapshot, reverse-dependency APIs, and source artifact LRU. Found that a nonempty snapshot was trusted as complete even when it lacked a symbol recently discovered by source mapping. The mutation queued fanout first; that invalidated local artifacts before the header publisher could recover declaration metadata.
- 2026-10-25 — Implemented bounded inventory recovery from exact project symbol lookup and the source repository's 128-entry / 64 MiB artifact LRU. Replaced function-list scanning in global-inventory collection with repository-local collection and moved global-header publication before dependent-task admission.
- 2026-10-25 — Focused validation passed in 25.7 s: the new repository-LRU regression and existing cross-function global-rename RPC integration test. A proposed fixture-specific integration regression was removed after confirming that fixture did not contain a global absent from its header inventory.
- 2026-10-25 — The full backend CTest run completed once. All 64 CTest targets ran in 535.77 s: 62 passed and 2 failed. `recode_runtime_rpc_tests` ran 197 GoogleTest cases (141 passed, 1 skipped, 55 failed); `architecture_end_to_end_tests` had 1 failed case. No failures from this full run were fixed.

## Implementation Details

The failure occurred when `BackendSourceRpc::publish_global_type_header` received a nonempty but incomplete cached global-symbol map. It only rebuilt from project metadata when the map was empty, then raised “The selected global is not present in the generated symbol inventory.” `SourceMutationCoordinator` had already queued reverse-dependency fanout, whose callback invalidated dependent cached artifacts before header publication. The trace showed a 1.7 ms header-publication error after queue admission; this was not a synchronous decompilation delay.

Changes:

- [`runtime/rpc/service/source/generated_source_repository.cppm`](../runtime/rpc/service/source/generated_source_repository.cppm) can now find one global in the bounded artifact LRU and collect global declarations without enumerating project functions.
- [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) repairs a stale inventory from an indexed canonical symbol or cached artifact. Inventory collection now visits only the retained snapshot and bounded artifact LRU rather than walking every function snapshot.
- [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm) publishes a global header before queue admission invalidates the cached artifact that may contain its declaration details.
- [`runtime/rpc/tests/unit/generated_source_repository_tests.cppm`](../runtime/rpc/tests/unit/generated_source_repository_tests.cppm) covers recovery and merging from the bounded LRU.
- The existing `BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions` RPC integration test provides end-to-end coverage for global rename propagation. No new integration test remains in the final diff because the attempted fixture-specific precondition could not be established in its fixture.

## Problems and Resolutions

The operation response text was not retained in Loki for the trace time window, so the exact RPC error string could not be correlated from logs. Tempo identified the failing child operation and its stage. Source inspection then found the deterministic throw site and its stale-cache precondition. The repair is targeted; it does not trigger decompilation or scan all project functions. The artifact fallback is limited to the existing in-memory LRU (128 artifacts, 64 MiB maximum), and project metadata lookup uses exact symbol identity.

Four full-build attempts stopped before CTest started: two failed because the long temporary build-root path produced a 264-character MSVC dependency-output path; one used an invalid drive-root build path; and one highly parallel test-executable link hit a vcpkg `z-applocal` shared-DLL file-sharing violation. A short temporary drive mapping plus one build job resolved these environment/process issues. They were not backend test failures.

## Validation

The original in-tree focused build attempt stopped before compilation in 0.6 s because `build\abseil_dll.dll` was loaded by the active backend (`Access is denied`). The temporary build workaround kept the running backend intact.

Focused command passed in 25.7 s: `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedSourceRepository.RecoversGlobalsFromBoundedArtifactCache:BackendServiceIntegrationTest.GeneratedGlobalRenamePropagatesAcrossFunctions`. CTest ran 3 registered executables (the RPC executable plus two SDK executables); all passed. The RPC executable passed the selected new unit test and existing global-rename integration test.

The backend CTest manifest contains 64 tests (`ctest --test-dir <temp-build> -N`). Full command: `build.bat all --test`, using a dedicated temporary build root, copied SLEIGH specification files, a short `SUBST` path, and `CMAKE_BUILD_PARALLEL_LEVEL=1`. After four full-build attempts stopped before testing, the successful complete CTest run finished in 535.77 s: 62/64 CTest targets passed. `recode_runtime_rpc_tests` failed with 55 GoogleTest cases; 141 passed and 1 was skipped. `architecture_end_to_end_tests` failed `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`; its other 2 cases passed. The RPC failures repeatedly reported that source or function snapshots were queued for asynchronous decompilation. No failures from the full run were repaired.

Failed GoogleTest cases in `recode_runtime_rpc_tests`:

```text
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_abort_path_two
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_asset_size
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_callback_mask
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_entity_update
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_global_write_helper
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_kernel_api
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_kernel_api_tail
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_kernel_heap_graph_publish
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_kernel_heap_publish
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_mutual_alpha
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_nested_control_flow
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_nested_leaf
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_pointer_retarget
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_qsort_function
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_script_asset_size
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_update_entity
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/global_callee_effect
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/kernel_filetime
AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/qsort_static
BackendServiceIntegrationTest.AnalyzerFixtureStructuresAreSeededAndAssignable
BackendServiceIntegrationTest.BitFieldPointerTypeRendersFixtureReadsAndWrites
BackendServiceIntegrationTest.DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource
BackendServiceIntegrationTest.DependentLookupFindsEngineAggregateTypesAndFields
BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts
BackendServiceIntegrationTest.FunctionGetRecoversUndefinedDecompilerParametersForEditing
BackendServiceIntegrationTest.FunctionReportGenerationPreservesImportedTailWrapperCalls
BackendServiceIntegrationTest.FunctionReportGenerationPreservesNamedExportGlobalNames
BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces
BackendServiceIntegrationTest.GeneratedFunctionHeadersImportUsedPrimitiveAliases
BackendServiceIntegrationTest.GeneratedFunctionParameterRenameUsesStableSourceMapIdentity
BackendServiceIntegrationTest.GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType
BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes
BackendServiceIntegrationTest.GeneratedTypeDependenciesUseRootRelativePaths
BackendServiceIntegrationTest.HighPcodeQueryExposesStructuredSsaForKnownFunction
BackendServiceIntegrationTest.HighPcodeValuesExposeDebuggerSymbolStorage
BackendServiceIntegrationTest.OrdinaryFunctionPrototypeCanBeReplacedAndRestored
BackendServiceIntegrationTest.PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations
BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames
BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive
BackendServiceIntegrationTest.RepeatedImplicitParameterRenamePreservesCanonicalName
BackendServiceIntegrationTest.RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter
BackendServiceIntegrationTest.RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary
BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesAndStartsDebugSession
BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesMutualRecursion
BackendServiceIntegrationTest.SnapshotCreationAndPcodeVmExecutesScaleLea
BackendServiceIntegrationTest.SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions
BackendServiceIntegrationTest.SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal
BackendServiceIntegrationTest.SnapshotTargetMetadataRetainsUndefinedEightAbiWidth
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/AndGeneratedRunnerSupportEightPositionalArguments
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/CapturesComputedDirectTailJmpArguments
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/CapturesEntityDestructorVtableWrite
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/CapturesObjectAndCalleeResultWithRegisterSavePair
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/ResolvesIndirectCallbackDestinationPerInvocation
RestoredSnapshotScenarios/SnapshotRestoredIntegrationTest.SnapshotCreationRestoredCase/SupportsDirectTailJmpAfterAnEarlyReturn
SchemaSnapshotIntegrationTest.SnapshotCreationReusesAutomaticSchemaAndAcceptsCustomSchema
```

Failed GoogleTest case in `architecture_end_to_end_tests`:

```text
NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles
```

## Performance and Process Reflection

Investigation used one Tempo trace query and bounded repository/source reads. No project-wide source generation, decompilation, or live mutation was run. Total task wall time was about 49 min 32 s, from the report start timestamp to final validation. Estimated effort split: approximately 17 min investigation, 12 min code/test edits, 19 min build/test setup and waiting, and 1.5 min report/final checks; categories are approximate because investigation continued while commands ran. The focused test passed in 25.7 s. A preliminary temporary RPC configure/build took about 4 min; a fixture-specific integration attempt ran for 19 s but its expected stale-inventory precondition was absent, so that test was removed. The original in-tree focused attempt stopped after 0.6 s due to the loaded DLL. The full `build.bat all --test` command took approximately 9 min 17 s wall-clock for the successful run; CTest reported 535.77 s. Four earlier full-build attempts stopped before tests: the two long-path failures took 5.8 s and 4.6 s, the incorrect drive-root attempt took 0.8 s, and the parallel DLL-sharing failure took about 2 min (estimated from the build log/progress). The full suite itself ran exactly once; the earlier attempts stopped during build. A single-job build avoided DLL-copy contention, at the cost of serial compilation. The initial `ctest -N` manifest read produced noisy missing-executable notices because test targets had not yet been built; it confirmed 64 registered tests. The active backend prevented use of its normal in-tree DLL output, so the build stayed in a dedicated temporary directory.

## Final Outcome

The rename failure fix is implemented and focused validation passed. The complete backend suite ran once, with 62 of 64 CTest targets passing and 55 RPC GoogleTest cases plus 1 architecture test failing. The complete failure list is recorded above and none of those failures was repaired. The main remaining limitation is that a fixture-specific regression test for the exact stale-header state was not feasible with the available integration fixture; coverage consists of the bounded-repository unit test and the existing global-rename RPC integration test.
