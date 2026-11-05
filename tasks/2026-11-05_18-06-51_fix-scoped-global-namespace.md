# Align Scoped Global References with Generated Namespaces

## Task Statement

Fix the materialized source namespace mismatch identified in `FUN_140001E90`: collision-aware generated declarations use the disambiguated namespace `engine::Asset_1`, while a scoped MSVC vtable reference in the decompiled function body remains `engine::Asset::vftable`. Regenerate the affected Markdown reports after the fix and validate the changed behavior with focused backend checks. Preserve the user's prior scope constraint by limiting body handling to this namespace-reference defect; do not begin the separate broad stage of making all decompiled function bodies compile.

The user attached a screenshot in the preceding investigation showing the generated `FUN_140001E90.md` source with `engine::Asset_1::Asset(...)` and `engine::Asset::vftable`. The previous investigation attributed the mismatch to the scoped-MSVC-name sanitizer not applying the namespace collision renderer. The user now explicitly requests a fix and regeneration of `.md` reports.

## Execution Timeline

- 2026-11-05 18:06:51 UTC: Started implementation and created this report.
- 2026-11-05 18:07 UTC: Added an optional namespace-render callback to the bounded text-rewrite request and threaded the runtime callback through both complete function-source rewriting and markup-token normalization.
- 2026-11-05 18:08 UTC: The source-materialization focused suite passed. The first RPC build found an MSVC designated-initializer ordering error in the new regression-test helper; moved the callback initializer to the declared field position.
- 2026-11-05 18:10–18:20 UTC: Rebuilt the RPC target and ran its focused CTest filter. A transient CMake module/BMI location disagreement appeared during dyndep generation, but Ninja completed and all selected CTest records passed.
- After the RPC checks: Ran the end-to-end native report generator in snapshot rewrite mode; it regenerated the Markdown baselines, including the `Asset` vtable references.
- Next: Ran the same report generator in verify mode. It found two body-only report differences in `FUN_140008A64.md` and `FUN_14000AB08.md`; a second rewrite run completed successfully and left snapshots matching its output.
- 2026-11-05 18:43 UTC: Restored the build cache to snapshot `VERIFY` mode with CMake and completed a final `git diff --check` over the changed source, tests, documentation, and report snapshots.
- 2026-11-05 18:47 UTC: Confirmed the active CMake cache is still in `VERIFY` mode, the checked-in `FUN_140001E90.md` has the corrected vtable spelling, and the generated test output contains 841 files (4.4 MB).

## Implementation Details

Added `render_source_namespace` to [`SourceMaterializationFunctionTextRewriteRequest`](../core/domain/source_materialization_input.cppm) and extended the service contract's scoped-name sanitizer to accept the same optional namespace renderer. Both direct markup normalization and bounded full-source normalization now call `TypeRendering::source_qualified_name` with that renderer. [`function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm) supplies its existing indexed collision-aware callback in both paths, keeping body references consistent with global declarations.

Added focused coverage in [`source_text_rewriter_tests.cppm`](../services/source_materialization/tests/source_text_rewriter_tests.cppm), [`materialization_service_tests.cppm`](../services/source_materialization/tests/materialization_service_tests.cppm), and [`generated_function_artifact_tests.cppm`](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm). Updated [`backend_service_report_tests.cppm`](../runtime/rpc/tests/integration/backend_service_report_tests.cppm) to require the collision-safe spelling. Updated the source-materialization module documentation to describe the shared renderer behavior.

Regenerated the native function report snapshots through [`end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm). The current snapshot for [`FUN_140001E90.md`](../tests/integration/reports/native-function-report-generation/FUN_140001E90.md) now references `engine::Asset_1::vftable`, matching its generated global namespace. The rewrite changed 20 Markdown files in the native-function report snapshot directory relative to the current index.

## Problems and Resolutions

The first RPC compilation failed with MSVC C7560 because the test helper's designated initializer put `source_namespace_name` before fields that precede it in `GeneratedFunctionArtifactBuildContext`. Moving the initializer after `type_name` resolved the compile error.

One CMake dyndep update printed a module-location disagreement for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; the target still linked and all six selected CTest records passed. It did not recur in the end-to-end build.

The verify-mode report run found two differences unrelated to the namespace correction: `FUN_140008A64.md` alternated the inferred local from `void_t* pvVar2` to `int8 iVar2`, and `FUN_14000AB08.md` alternated an `undefined8*` cast around a call result. These are decompiled-body output differences, outside this fix's scope. The report generator passed in rewrite mode twice; the latest rewritten snapshots are retained. The final verification limitation is recorded below rather than changing function-body generation as part of this task.

An attempt to combine the build-cache reset with cleanup of generated build-tree reports was rejected by the command runner's automatic review before execution. No files were deleted. The cache reset was then run separately and succeeded; generated test output remains under the ignored `build/test-reports/native-function-report-generation` directory.

## Validation

- Passed: `build.bat source_materialization --test --gtest_filter=SourceMaterializationTextRewrite.AppliesOrderedFunctionTextEditsAndReportsScopedGlobals:SourceMaterializationService.ExposesSourceNameAndMarkupTextPoliciesThroughTheContract`. CTest reported 1/1 executable passed and both selected GoogleTest cases passed; CTest took 0.35 seconds, with roughly 30 seconds spent building the target.
- First `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.SanitizesScopedMsvcGlobalNames:BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces` attempt failed during compilation with C7560. The helper initializer was corrected.
- Passed on retry: the same `build.bat rpc` command. CTest reported 6/6 registered records passed, including RPC test shards and patch SDK test executables; aggregate CTest time was 225.45 seconds. The backend report case and generated-artifact regression were included by `GTEST_FILTER`.
- Passed twice in rewrite mode: `build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`. The two end-to-end report-generation cases took 49.59 and 50.18 seconds, respectively.
- Failed once in verify mode: `build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`. The test took 49.16 seconds and failed only on the two body differences documented above; all other report and type snapshot checks passed.
- Passed: `cmake -S . -B build -DRECODE_TEST_SNAPSHOT_MODE=VERIFY` (5.2 seconds), restoring the documented default cache mode without running another report test.
- Passed: `git diff --check` over the touched implementation, test, documentation, and report-snapshot paths. Git printed only its expected LF-to-CRLF working-copy notices.
- Final source inspection confirms `FUN_140001E90.md` contains `engine::Asset_1::vftable`; no `engine::Asset::vftable` references remain in the regenerated native function Markdown directory.
- Function-body `.exe` compilation and the full backend suite were not run for this focused fix. The prior broad task explicitly deferred body compilation; this task ran the focused RPC coverage and the native-report E2E generator requested for the Markdown refresh.

## Performance and Process Reflection

Wall-clock duration was about 40 minutes 38 seconds (18:06:51–18:47:29 UTC). Source investigation and editing took an estimated 8–10 minutes. Build and test processes accounted for about 12–14 minutes: source-materialization CTest took 0.35 seconds, RPC CTest took 225.45 seconds, and the three E2E report runs took 49.59, 49.16, and 50.18 seconds. Remaining time was spent on compilation/configuration waits, inspecting the two report diffs, updating this report, and communicating progress. The RPC build recompiled a large dependency graph after the core request contract changed. Snapshot mode was changed three times across rewrite/verify/rewrite, causing repeated integration-target rebuild work; the second rewrite kept snapshots aligned with the successful rewrite run after verify exposed unrelated body differences. One MSVC compile retry was needed for the initializer-order error. The transient CMake module diagnostic did not stop the successful build. No agents or parallel worktrees were used. For a similar task, carrying a project-aware namespace resolver on the rewrite request from the start and using a dedicated snapshot-mode build directory would avoid the compile retry and repeated mode-toggle rebuilds.

## Final Outcome

The scoped MSVC global reference path now applies the same namespace collision mapping as its generated declaration. The `Asset` constructor and destructor report bodies now use `engine::Asset_1::vftable`; 20 native-function Markdown baselines were refreshed through the requested E2E report generator. Focused source-materialization and RPC validation passed, and the report generator passed twice in rewrite mode. One verify-mode run still detects two unrelated, varying decompiled-body spellings, so the complete report snapshot set is not yet reproducibly verifiable across runs. Resolving those body-output variations is follow-up work in the separate function-body stage. No function-body compilation was attempted.
