# Execution Report: Review and Correct Hypothesis Removal

## Task Statement

Review the prior removal of HighControlFlowGraphHypothesis, FunctionDataFlowGraphHypothesis, ConditionExpressionHypothesis, ConditionEdgeGuardHypothesis, AbiCallEndpointBindingHypothesis, AbiCallReturnEndpointBindingHypothesis, SameTypeHypothesis, and ArrayFieldHypothesis in the paired backend and frontend worktrees. Identify important defects and fix them. Preserve all unlisted hypothesis kinds. Validate the complete backend build and test suite, and frontend tests without E2E.

## Execution Timeline

- 2026-10-13 09:45:13 UTC - Started review of the backend and paired frontend removal commits.
- Before 10:01 UTC - Confirmed two regressions: replay could expose retired rows, and CallTarget typed validation was removed as collateral. Added replay/write boundaries, query suppression, validation, and regression tests.
- About 10:00 UTC - The first focused runtime test exposed an expectation mismatch: a current CallTarget write correctly returned unsupported, not event_corrupt. Updated malformed cases to test the replay path.
- 2026-10-13 10:01:38 UTC - Started the first full backend build in an isolated output directory after the regular build directory was blocked by the user-owned backend process.
- About 10:06 UTC - Accidentally started a second build in the same output directory. This caused RC1109/C1083 output-file collisions. The first run's CTest also found missing Sleigh files under the scratch source root and reported 35 of 59 entries failing.
- 2026-10-13 10:13:07 UTC - Started the final full build/test run after the overlapping processes exited and the isolated source root was supplied with the required Sleigh fixtures.
- 2026-10-13 10:18:15 UTC - Final CTest run began.
- 2026-10-13 10:25 UTC - Full backend build/test completed successfully: 59/59 CTest entries passed.

## Implementation Details

- Added a compatibility classifier for the eight retired serialized kinds and a history-only write boundary for those kinds and CallTarget.
- Separated current hypothesis insertion from durable event replay. Old rows remain replayable for event compatibility, but public queries, pages, derivation reads, and eligibility suppress retired rows and dependent recipes.
- Restored typed validation for historical CallTarget payloads, canonical subject, exact owner IDs, caller/target body consistency, shared scope, callsite range, and historical graph-owner shape. New CallTarget writes are rejected because its producer depended on the removed DFG.
- Added backend regression coverage in core/tests/event_codec_tests.cppm and runtime/tests/runtime_tests.cppm. Updated core/domain/README.md and runtime/hypotheses/README.md.
- Reviewed frontend list and graph rendering plus their tests. No frontend source correction was needed; only the required frontend review report was added.
- Traced the eight serialized names through git history and checked earlier feature commits including ab6e3572, d8597d46, 1a46d35b, 53c8e0f1, and 46034c2a.

## Problems and Resolutions

- The regular build output could not be linked because the user-owned recode-backend.exe held build/abseil_dll.dll. The process was left running; validation was redirected to ignored review build/publish directories.
- Two full builds overlapped in the same isolated output directory. The overlapping command failed with RC1109/C1083. No source compile error was reported; both processes exited before the final run.
- The scratch RECODE_SOURCE_ROOT did not initially contain services/sleigh/specifications, causing tests that load x86-64.sla and ARM8_le.sla to fail. Copied those existing fixtures into the ignored scratch publish tree before the final CTest run.
- The final run completed without compiler or test failures.

## Validation

- Runtime regression command, run twice: the first run failed because its test expected the wrong diagnostic for a history-only write; after correcting the test to use replay, the second run passed 2 tests in 19.24 seconds.
- Core event-codec regression command, run once: 1 test passed in 14.25 seconds.
- Final full backend command: .\build.bat all --test with RECODE_BUILD_DIR and RECODE_SOURCE_ROOT redirected to ignored review directories and CTEST_PARALLEL_LEVEL=1. Build/test command duration was 721.03 seconds; CTest took 411.62 seconds and passed 59/59 entries. The output is in [review-full-tests-final.log](../build/review-full-tests-final.log), with CTest details in [LastTest.log](../build/review-build/Testing/Temporary/LastTest.log).
- The initial regular full-build attempt failed before compilation in 0.29 seconds due to the locked output file. The first isolated attempt took about 10 minutes 54 seconds and produced an invalid 24/59 pass result because the build overlapped and the scratch Sleigh directory was empty. The overlapping retry failed after 51.97 seconds. Its output is in [review-full-tests.log](../build/review-full-tests.log), and the earlier CTest log is preserved as [review-overlap-LastTest.log](../build/review-overlap-LastTest.log).
- Backend diff checks passed. A final frontend source/test search found no references to the eight retired kind names. Frontend sources were unchanged during this review; the preceding task's frontend build and non-E2E tests passed and were not repeated here.

## Performance and Process Reflection

- Total wall-clock time: 40 minutes 51 seconds from task start to final verification.
- Estimated source/history review: about 10 minutes; code, regression tests, and documentation edits: about 6 minutes; focused builds/tests: about 1 minute; final full build/test: 12 minutes 1 second. The remaining time covered failed-run diagnosis, report writing, and waiting while tests ran.
- Full backend command count: 4 attempts - one 0.29-second lock failure, one roughly 10-minute-54-second invalid run, one 51.97-second overlapping failure, and one 721.03-second successful run.
- Focused runtime test command count: 2 - one expectation failure, one pass. Focused core test command count: 1 - pass. Frontend build/test command count during this review: 0 because frontend sources did not change; prior task validation passed. E2E was excluded.
- No parallel agents, rebases, or worktree conflicts occurred. The output collision came from two full build commands started by this agent in one directory.
- A similar review would be faster by retaining the first build session ID, never starting a second command while its CMake process is active, and seeding the isolated RECODE_SOURCE_ROOT with runtime test fixtures before CTest.

## Final Outcome

- Both confirmed defects are fixed with regression coverage; no unresolved high- or medium-severity findings remain.
- All 59 backend CTest entries pass. Frontend code was unchanged and its earlier non-E2E validation remains applicable.
- Historical CallTarget validation cannot inspect removed DFG payload bytes; it checks the persisted owner shape and related body claims without restoring the deleted graph codec.
- Backend review report: runtime/hypotheses/review/2026-10-13_09-45-13_hypothesis-removal.md. Frontend review report: paired worktree webview/review/2026-10-13_09-45-13_hypothesis-removal.md.
