# Full Backend Test Run and Fixes

## Task Statement

Run the complete backend test suite again. If tests fail, investigate and fix the failures, then rerun the affected validation and report the final outcome.

## Execution Timeline

- 2026-10-20 20:05:40 UTC - Began the full backend test task and created this report.
- 2026-10-20 20:12–20:26 UTC (approx.) - Ran `build.bat all --test`; the full build completed, then CTest ran 62 entries in 810.46s. 61/62 entries passed; `recode_runtime_rpc_tests` ran 173 GTests and failed two.
- 2026-10-20 20:26–20:31 UTC - Read the CTest log and reran both failing GTests together (one passed, one failed, 53.26s total), then reran the source-mutation test alone (failed in 11.26s). Traced the source mismatch to assertions changed in commit `935e9c69`; verified the fixture and checked-in report describe the first parameter as `engine::Entity*`, which is eight bytes in this x64 decompiler output.
- 2026-10-20 20:31 UTC - Extended the pinned model/SQLite revision handoff retry to 64 attempts at 5 ms each (roughly 320 ms) and corrected the stale source-mutation expectations.
- 2026-10-20 20:32–20:34 UTC - Ran `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces:BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity`; the two targeted GTests passed in 45.82s and CTest completed in 47.50s.
- 2026-10-20 20:36–20:52 UTC (approx.) - Reran `build.bat all --test`; the incremental build succeeded and all 62 CTest entries passed in 994.54s. The RPC and architecture integration executables passed in 988.76s and 428.12s respectively.
- 2026-10-20 20:55 UTC - Reviewed both targeted GTest results, the final CTest/build log, the source diff, and whitespace checks.

## Implementation Details

The initial full run exposed a transient SQLite checkpoint/model revision mismatch during function report generation, plus stale assertions in the source-mutation test. The report-generation path uses a pinned `SoftwareModelProjection`; its retry budget was 16 one-millisecond attempts, which was insufficient under full-suite concurrency. The source-mutation test's expectations conflicted with the fixture's x64 pointer parameter and checked-in report, so they now assert the observed eight-byte pointer and int4 return cast. The prescribed full backend workflow is `build.bat all --test`, as documented in [AGENTS.md](../AGENTS.md).

- [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) now allows up to 64 revision-pinning attempts with 5 ms backoff for transient SQLite/model handoffs. The total wait remains bounded, and the existing snapshot span records retries.
- [runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) now checks the fixture's eight-byte pointer width and int4 return cast; no product decompiler output was changed for this assertion mismatch.

## Problems and Resolutions

- `FunctionReportGenerationPreservesPdbMethodNamespaces` threw `SQLite query projection and software-model snapshot have different revisions (checkpoint 1938, model 1937)` during the initial full run's `decompiler/get`. Its focused rerun passed, while the first full run showed the retry window could expire under concurrency. Increased the existing bounded retry window; the final full suite passed this test in 47.63s without a revision error.
- `GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity` failed reproducibly because the test expected `int4 entity` and a `CONCAT44` condition, while the fixture defines `engine::Entity*` and the actual decompilation renders an eight-byte `int8 entity` plus an int4 return cast. Those stale expectations came from commit `935e9c69`; restored assertions matching the fixture instead of changing correct output.
- The initial full build printed nonfatal CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during dependency regeneration, but Ninja continued and built all targets. The final full build log contained no CMake or compiler errors; no build configuration change was needed.
- The RPC suite emitted frequent OpenTelemetry SDK warning summaries during its integration work. They did not fail tests; the custom SDK handler intentionally omits the underlying SDK message, so their cause was not inferred or changed in this task.

## Validation

- `build.bat all --test` - one run; complete build passed. CTest: 61/62 entries passed, 810.46s total; RPC binary had 171/173 GTests pass. Full output: [`LastTest.log`](../build/Testing/Temporary/LastTest.log), overwritten by later CTest runs.
- Direct focused RPC executable with `--gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces:BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity` - one passed, one failed; 53.26s suite time. Output: [`focused_backend_failures.log`](../build/focused_backend_failures.log).
- Direct focused RPC executable with `--gtest_filter=BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity` - failed in 11.26s suite time, confirming the stale expectation independently. Output: [`focused_source_mutation_only.log`](../build/focused_source_mutation_only.log).
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationPreservesPdbMethodNamespaces:BackendServiceIntegrationTest.GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity` - passed, 47.50s total. The RPC binary ran both requested GTests (45.82s); two additional patch SDK entries were selected by the wrapper and passed with zero matching filtered cases. Log: [`focused_rpc_after_fixes.log`](../build/logs/focused_rpc_after_fixes.log).
- Final `build.bat all --test` - passed, 62/62 CTest entries, 100%; CTest time 994.54s. `recode_runtime_rpc_tests`: 173/173 GTests passed in 988.76s. `architecture_end_to_end_tests`: passed in 428.12s. Both formerly failing cases passed. Build/test output: [`backend_full_tests_after_fixes.log`](../build/logs/backend_full_tests_after_fixes.log); CTest details: [`LastTest.log`](../build/Testing/Temporary/LastTest.log).
- `git diff --check` - passed on the final source/report changes. No formatting or static analysis tools were run because they were not requested.

## Performance and Process Reflection

- Total wall time was about 50 minutes (20:05:40–20:55 UTC).
- Full run 1 took about 20m40s overall: approximately 7m10s for the initial complete build and 810.46s for CTest. The final run took about 17m30s overall: an estimated 50–60s incremental build plus 994.54s for CTest. The focused RPC build/test command took about 2m24s overall, including 47.50s of CTest time.
- Test execution consumed about 31m57s total CTest wall time across both full runs and focused RPC runs. Focused direct reproductions took 53.26s and 11.26s. The RPC executable dominates the suite; its 173 integration cases took 988.76s on the final run.
- Editing/report updates took about 2 minutes; log, fixture, history, and source investigation took about 5 minutes. Build and test waits accounted for most elapsed time. Build durations other than CTest's measured durations are estimates from command start and test start timestamps.
- Focused validation was used between edits. The full suite was run twice because the user explicitly requested a full backend rerun and the first full run exposed failures.
- No agents, worktrees, or parallel code changes were involved. One patch application attempt failed on a context mismatch and returned in under one second; it made no changes, and a smaller-hunk retry succeeded. The initial full build's CMake module diagnostics did not recur in the final build.

## Final Outcome

The requested full backend suite is green after resolving the transient revision handoff and correcting the stale source-mutation expectations: all 62 CTest entries and all 173 RPC GTests passed on the final run. The only remaining observation is the nonfatal SDK warning-summary noise emitted during RPC integration tests; its internal SDK messages are intentionally discarded by the configured handler.
