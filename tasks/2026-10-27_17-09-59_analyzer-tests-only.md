# Analyzer Test Suite Run

## Task Statement

Stop the ongoing Native/Ghidra differential investigation and run the analyzer-focused test suites in the current `analyzer-oracle-min` worktree. Report whether the analyzer tests pass, including exact commands and failures. Do not continue differential investigation during this task. Commit the current result only if the required analyzer tests pass.

## Execution Timeline

- 2026-10-27 17:09:59 UTC — Paused differential investigation and created this report before validation.
- 17:10 UTC — Confirmed the root `build.bat analyzer --test` mode selects all analyzer test targets, including analyzer global integration tests. A probe for `services/analyzers/build.bat` failed because that module-local script does not exist; the repository-root build script is the supported entry point.
- 17:10–17:11 UTC — First `build.bat analyzer --test` attempt built most targets but failed linking `analyzer_shared_function_body_tests.exe` because Windows reported the file was in use. The process inspection immediately afterward showed no matching test/build process. No source edits were made to address the transient lock.
- 17:11–17:12 UTC — Repeated the same build/test command. The build completed and CTest ran 33 analyzer suites: 25 passed and 8 failed.
- 17:12 UTC — Reran only the eight failed CTest entries serially with `ctest --rerun-failed --output-on-failure -j1`. All eight failed again, confirming the failures are not caused by parallel CTest execution.
- 17:13:58 UTC — Stopped. No Native/Ghidra comparison was resumed, and no commit was created because validation is red.

## Implementation Details

- No source or test code was changed in this task. The only file created/updated is this execution report.
- Validation was run in the dedicated worktree `C:\RE\wt\analyzer-oracle-min\re`, branch `re/analyzer-oracle-min`.

## Problems and Resolutions

- The initial analyzer build was interrupted by a transient Windows file lock while linking `analyzer_shared_function_body_tests.exe`. A process query found no active matching process, and the next build linked the target successfully.
- The complete analyzer test run has 8 failing suites. The failed test entries were rerun serially and all 8 remained failing. These are test/code failures, not a test-runner concurrency issue.
- The failures reported by CTest include:
  - `analyzer_shared_function_body_tests`: `AnalyzerPhaseCacheTest.StoresSelectedPhaseAndRestoresEquivalentContext` — deferred/preferred callback order mismatch, followed by an unsupported context-schema exception.
  - `analyzer_execution_trace_tests`: `AnalyzerExecutionTraceTest.CountsUniquePointAndRangeAddressesWithoutExpandingRanges` — expected 2 trace rows, received 0.
  - `analyzer_global_integration_tests`: `AnalyzerGlobalIntegrationTest.RunsCompleteBuiltinPipelineAndRemainsStable` — expected Function Start Search After Code/Data and PDB Universal/MSDIA callbacks were not observed; expected an external reference and Windows resource bookmark/references were also absent.
  - `analyzer_call_fixup_installer_tests`: `CallFixupInstallerAnalyzerTest.AppliesCompilerSpecRule` and `ReadsCompilerSpecMappingFromAnalysisOptions` — expected no-return/symbol/fixup state was missing.
  - `analyzer_constant_propagation_tests`: `ConstantPropagationAnalyzer.PreservesValidComputedCallIntoExistingFunctionBody` — computed target function was not created.
  - `analyzer_non_returning_functions_known_tests`: `AnalyzerPipelineTest.KeepsKnownExternalIatCallFallthroughInTheBody` and `CallFixupLeavesKnownExternalIatCallFallthroughInTheBody` — expected call reference was absent.
  - `analyzer_reference_tests`: `ResolvesImportedCallsThroughThePreindexedIatAddressSet`, `PreservesEarlierStringBeforeLaterAllCodeTableReferences`, `HonorsCodeAddedEventScope`, and `KeepsStringCreatedBeforeLaterInteriorReadCallback` failed.
  - `analyzer_windows_resource_reference_tests`: `WindowsResourceReferenceAnalyzerTest.ResolvesStringTableReferences` — expected two resource references, received zero.
- Since the required test gate did not pass, no commit was made. Existing worktree changes were left untouched.

## Validation

- `build.bat analyzer --test` — first attempt exited 1 during linking due to the transient file lock; it did not reach CTest.
- `build.bat analyzer --test` — second attempt built the selected analyzer test targets and ran CTest. Result: **25/33 suites passed; 8/33 failed**. CTest reported 16.44 seconds total test time.
- `ctest --rerun-failed --output-on-failure -j1` from `build/` — result: **0/8 previously failed suites passed**; all eight failures reproduced serially. CTest reported 22.54 seconds total.
- Failure logs: [`LastTest.log`](../build/Testing/Temporary/LastTest.log), [`LastTestsFailed.log`](../build/Testing/Temporary/LastTestsFailed.log).
- No full backend test suite was run. No source changes were made, so no build beyond the analyzer target was needed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 3 minutes 59 seconds, from 17:09:59 to 17:13:58 UTC.
- Build time: approximately 98 seconds across the two `build.bat analyzer --test` attempts; the first attempt spent about 64 seconds before the link lock, and the retry took about 33 seconds including its CTest run.
- CTest time: 16.44 seconds for the complete 33-suite run and 22.54 seconds to rerun the eight failures serially. The longer serial rerun includes verbose test output and did not repeat the entire suite.
- Investigation and report work took about 35 seconds; the remaining elapsed time was command setup and waiting for builds/tests.
- One transient link-lock retry was necessary. A nonexistent module-local build script probe was also made before confirming the correct root entry point. No repeated full backend validation, unrelated test runs, worktree operations, or agent work occurred.
- For a similar check, start directly with the root `build.bat analyzer --test` command and capture its output to a bounded log so transient linker errors and complete CTest summaries can be reviewed without a separate discovery probe.

## Final Outcome

- The user-requested analyzer test suites are **not all passing**: 25 of 33 passed, and 8 failed; all 8 failures reproduced in a serial rerun.
- No commit was created because the stated test condition was not met.
- Differential analysis and source fixes remain stopped. The worktree's pre-existing changes and staged state were not altered by this validation task.
