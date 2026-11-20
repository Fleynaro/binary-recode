# Backend Full Tests and Failure Fixes

## Task Statement

Run the complete backend test suite. Fix any failing tests, then rerun the affected tests in focused form. Review recent commits and task reports if useful for understanding recent changes.

## Execution Timeline

- 2026-11-20 20:34:44 UTC — Confirmed a clean `main` working tree and started the task report. Recent commits covered source-reference naming, strict compileability checks, and migration receiver/dependency handling.
- 2026-11-20 20:35 UTC — `build.bat all --test` stopped before compilation because the existing backend executable was held open by VS Code. Stopped that exact backend process; the user also confirmed closing the process. Continued in the existing `build` directory only.
- 2026-11-20 20:35–20:53 UTC — Full build completed (about 1,100 Ninja steps); the full 71-test CTest run completed in 376.07 seconds with 4 failing CTest entries.
- 2026-11-20 20:53–21:03 UTC — Traced failures to incomplete instruction-start metadata in tail-thunk classification, a test helper that ignored supplied type descriptors, and stale Markdown/schema snapshots after recent source-generation changes.
- 2026-11-20 21:03–21:15 UTC — Fixed the decompiler classification and artifact test helper; rewrote only the affected baselines; reran all failed cases in focused verify-mode checks. Removed the untracked recording-schema artifact created by the tests.

## Implementation Details

- [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm): a function is treated as a complete one-instruction direct tail thunk only when its body range and exactly one persisted instruction start at the entry both prove that shape. Empty instruction-start metadata no longer suppresses a required `callreturn` override.
- [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm): the exact-thunk fixture now supplies its one persisted instruction start.
- [generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm): the test declaration context now resolves supplied project type descriptors and their display names, matching production rendering for the synthetic hidden-return parameter.
- Rewrote report baselines under `tests/integration/reports` and the qsort snapshots [example_qsort_function.json](../services/test_snapshots/tests/integration/snapshots/example_qsort_function.json) and [example_qsort_function.schema.json](../services/test_snapshots/tests/integration/snapshots/example_qsort_function.schema.json). The report changes include newly emitted type dependencies and qualified calls; the qsort schema output was stable across a repeated rewrite run.

## Problems and Resolutions

- The initial full build could not overwrite `build/recode-backend.exe` or `build/abseil_dll.dll` while VS Code held the backend process open. Stopping the exact process released the files; no alternate build directory was created.
- `decompiler_tests` failed two tail-flow cases. The classifier had inferred a complete thunk from byte-range length alone, even when the function had no persisted instruction-start facts. Requiring exactly one entry instruction fixed both while retaining coverage for proven exact thunks.
- `architecture_end_to_end_tests` failed both report comparisons because checked-in reports predated the recent type-dependency and source-qualification output. Updated only the affected Markdown baselines and verified them in normal mode.
- RPC shard 3 found stale qsort snapshot/schema baselines; the rewritten output remained unchanged on a second rewrite and passed in verify mode.
- RPC shard 2 found that the unit-test rendering context used a synthetic `type.test.return_pair` name despite receiving the real descriptor. The helper now uses the provided descriptor; the hidden-return ABI case passes.
- A CTest generated `services/test_snapshots/tests/integration/snapshots/schemas/recording-schema-3c1a20021a096f3b.schema.json` in the source tree because that initial recording snapshot was absent. It was confirmed untracked and removed after validation.

## Validation

- `cmd /c build.bat all --test` — the first attempt failed before compilation due to the locked backend executable. The retry built successfully and ran all 71 registered CTest entries: 67 passed and 4 failed (`decompiler_tests`, RPC shards 2 and 3, and `architecture_end_to_end_tests`). Full CTest duration was 376.07 seconds. See [full run log](../build/backend-full-test-20261121.log).
- `cmd /c build.bat decompiler --gtest_filter=DecompilerServiceProvider.PreservesExactChildCallAcrossTailStubs:DecompilerServiceFlowProvider.AppliesSmallIndirectTailOverrideToRecoveredChildFunction:DecompilerServiceFlowProvider.RecognizesExactSingleInstructionDirectTailThunk --test` — passed, 6/6 registered decompiler CTest entries; selected GoogleTests passed. Repeated after all snapshot/configuration changes in [final decompiler log](../build/final-decompiler-regressions-20261121.log).
- `cmd /c build.bat rpc --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.EmitsHiddenAggregateReturnStorageAsFirstParameterAndUsesOrdinaryCallAbi --test` — passed, 7/7 registered RPC/Patch CTest entries; selected hidden-return case passed. See [focused hidden-return log](../build/focused-hidden-return-test-20261121.log).
- `cmd /c build.bat integration --gtest_filter=ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport:NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles --snapshot-mode=rewrite --test` — passed, 1/1 CTest entry; updated the selected report baselines. Repeated with `--snapshot-mode=verify`; passed 1/1 in [verify integration log](../build/verify-integration-snapshots-20261121.log).
- `cmd /c build.bat rpc --gtest_filter=AdditionalAnalyzerSnapshotExamples/SnapshotExampleIntegrationTest.SnapshotCreationExample/example_qsort_function --snapshot-mode=rewrite --test` — passed, 7/7 registered entries. Repeated in rewrite mode without further baseline changes, then in verify mode; verify passed 7/7 in [verify qsort log](../build/verify-qsort-snapshot-20261121.log).
- Final combined RPC focused rerun of the hidden-return case and qsort snapshot in verify mode passed 7/7 entries; see [final RPC log](../build/final-rpc-regressions-20261121.log).
- `git diff --check` — reports whitespace-only lines in eight newly rewritten generated Markdown type reports. Those lines are emitted by the report generator and were retained so baselines remain byte-for-byte comparable; this style check is not clean.

The complete 71-entry suite was not rerun after the fixes; the user requested focused reruns of failures, and every previously failing test case was rerun in its owning target after correction.

## Performance and Process Reflection

Total wall-clock duration was about 41 minutes (20:34:44–21:15:57 UTC). Roughly 5 minutes went to initial inspection and failure analysis, 7 minutes to source/test fixes, 18 minutes to the initial full build and CTest run, and 11 minutes to focused builds, snapshot rewrites, and verify reruns. The full backend build ran once after the file lock was cleared; its CTest phase took 376 seconds. The decompiler focused check ran twice (about 46 seconds and 25 seconds wall time); the hidden-return RPC check ran once (about 2 minutes including incremental compilation); integration rewrite and verify each took about 90 seconds wall time with about 52 seconds in CTest; qsort rewrite took about 2 minutes, its repeat took about 20 seconds, and verify took about 90 seconds with 10 seconds in CTest. Final combined decompiler and RPC focused commands took about 25 seconds each. Snapshot-mode changes required rebuilding roughly 200–220 Ninja steps each time the existing CMake cache switched between rewrite and verify. No tests were run in parallel by separate agents, no worktrees were created, and there were no merge conflicts. A similar run would be faster if snapshot mode could be selected at test execution without rebuilding targets; the repository currently compiles the mode into the test binaries.

## Final Outcome

All four failing CTest entries from the initial full run were addressed. Their failing GoogleTests and snapshot checks passed in focused reruns, including a final verify-mode run for both snapshot groups. The full suite result before fixes remains 67/71; no claim is made that the post-fix full suite was rerun. Generated Markdown snapshots retain eight whitespace-only lines emitted by the current report generator.
