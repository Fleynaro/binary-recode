# Hypothesis-Related Test Repairs

## Task Statement

Repair tests from the completed full-suite run that fail because of hypothesis-system behavior or contracts. Focus on the currently active hypothesis integration task, run affected tests selectively to verify each repair, and ensure hypothesis-related tests pass. Do not start subsequent items from the integration plan.

## Execution Timeline

- 2026-10-09 13:14:07 UTC: Started focused failure triage and created this report before investigating.
- Classified the previous full-suite failures. Direct hypothesis failures were in core golden-report checks, runtime hypothesis store/report/durability/support/resolution/event-projection suites, and project integration/replay scenarios. Unrelated runtime infrastructure, decompiler, and architecture artifact failures were excluded.
- Changed report golden readers to text mode where Windows checkout CRLF was being compared byte-for-byte with LF renderer output. Added project-analysis quiescence barriers around load, profile, and hypothesis snapshot boundaries where automatic worker activity made reports or revisions nondeterministic.
- Re-ran the focused runtime/core groups successfully. Iterated on the project group: an intermediate 11-case run left the repeated real-executable profile and one report revision comparison failing; the relevant individual scenarios then passed after synchronization and a deliberate golden update.
- Reviewed the candidate High P-Code graph report diff. It differed from the current golden only in 15 explicit hash/identity values; applying those replacements produced an exact full-text match. Updated the baseline and changed its reader to text mode.
- 2026-10-09 13:39:35 UTC: The final focused project group completed with all 12 selected cases passing; `git diff --check` passed.

## Implementation Details

- Updated golden-report readers to compare canonical text across Windows checkout newline conversion in [runtime_tests.cppm](../runtime/tests/runtime_tests.cppm), [hypothesis_report_contract_tests.cppm](../runtime/tests/hypothesis_report_contract_tests.cppm), [hypothesis_durability_tests.cppm](../runtime/tests/hypothesis_durability_tests.cppm), [hypothesis_field_lift_tests.cppm](../runtime/tests/hypothesis_field_lift_tests.cppm), [project_migration_tests.cppm](../runtime/project/tests/project_migration_tests.cppm), [project_tests.cppm](../runtime/project/tests/project_tests.cppm), [type_relation_tests.cppm](../core/tests/type_relation_tests.cppm), and [condition_expression_tests.cppm](../core/tests/condition_expression_tests.cppm). Updated corresponding comments to document the report-text contract.
- Added waits using the existing project-analysis quiescence helper around automatic analysis boundaries in the native F06, F10, F05, real-executable, and user-selection project tests. This keeps the tests from taking snapshots while hypothesis producers still have queued work; production behavior was not changed.
- Updated the [function-selection-rename golden](../runtime/project/tests/reports/function-selection-rename.md) to the stable generated revisions 43, 49, 53, 68, and 69. Two focused runs produced the same values; all other report content matched.
- Updated the [candidate graph replay golden](../runtime/project/tests/reports/candidate-high-pcode-graph-replay.md) with the generated DFG, condition, edge-guard, derivation, and fingerprint values. The CFG payload/fingerprint, edge topology, support/replay outcomes, and all other report text remained identical. Before updating, a script verified that the 15 explicit identity/fingerprint substitutions transformed the complete old report into the generated report exactly.
- No production hypothesis implementation or subsequent integration-plan item was changed. The earlier integration task report already present in the worktree was preserved.
- 2026-10-09 13:40 UTC: Checked the completed task report for UTF-8 validity and trailing whitespace; reran `git diff --check` successfully.

## Problems and Resolutions

- **Golden comparisons failed only on Windows line endings.** Git's `core.autocrlf=true` checkout made fixed Markdown CRLF while renderers emitted LF, and binary stream comparison treated these equivalent text files as different. Reading the baselines in text mode fixed the platform-only mismatch without weakening full-content comparisons.
- **Project reports raced automatic hypothesis work.** Loading a project, creating a function, publishing preferences, or running a full profile could enqueue analysis after the synchronous call returned. Tests now wait for project readiness and stable worker idleness before pinned snapshots and repeatability assertions.
- **Two reviewed reports were stale.** The selection report's event revisions had moved forward, and graph proposition/derivation IDs plus DFG and producer fingerprints reflected the current deterministic export. For the graph report, the complete generated text was verified against a narrowly enumerated replacement map before the golden was updated.
- **Intermediate test failures were recorded and resolved.** The filtered project group initially exposed background-analysis races; a later 11-case run still failed the repeated real-executable profile and the selection report revision. The repeated-profile barriers and stable selection golden update resolved them. The candidate graph test initially failed only its final golden comparison; its ownership, payload, support, and replay assertions already passed.

## Validation

- Passed: `cmd /c build.bat core --test --gtest_filter=SameType.ReportsSymmetricTransitiveRoutesAgainstReviewedGolden:ConditionExpression.CanonicalizesBooleanStructureWithoutCollapsingAlternativeRoutes` (2 selected tests; command completed in 12.1 s).
- Passed: `cmd /c build.bat runtime --test --gtest_filter=HypothesisStore.*:HypothesisReportContract.*:HypothesisDurability.*:HypothesisSupport.*:HypothesisResolution.*:HypothesisEventProjection.*` (all previously failing cases in the selected hypothesis groups passed; CTest 1.68 s, command 23.3 s).
- Passed individually: `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline` (CTest 97.67 s), and `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.UserSelectionAndRenameAreOwnedAndReplayed` (CTest 2.83 s; command 18.5 s).
- Candidate graph golden repair: the first focused run failed the final complete-report comparison (CTest 0.68 s; command 9.94 s). After the verified golden update and text-mode reader change, the focused test passed (CTest 0.97 s; command 33.8 s including reconfiguration/build).
- Final project verification passed all 12 selected cases: `cmd /c build.bat project --test --gtest_filter=ProjectRuntimeTest.NativeIndependentEntryFieldsLiftToOneNominatedSubject:ProjectRuntimeTest.NativeF10CallEndpointsUseNoPrototypeGraphsAndExposeTheFieldObservation:ProjectRuntimeTest.NativeF05ComposesCallContextsAcrossThreeFunctions:ProjectRuntimeTest.RealExecutableCompletesNativePipeline:ProjectRuntimeTest.UserSelectionAndRenameAreOwnedAndReplayed:ProjectRuntimeTest.CandidateHighPcodeGraphsAreOwnedAndReplayedWithExactPhiRoutes:ProjectRuntimeMigrationTest.*`. GoogleTest reported 12/12 passed (134.392 s); CTest reported 135.55 s; total command time was about 136.3 s. This covers all six project integration scenarios and all six migration report cases that were in scope.
- Intermediate project verification: an 11-case run passed the three native field/call-context scenarios and all six migrations but failed the repeated real-executable profile and the selection report comparison (CTest 74.85 s). The earlier pre-barrier project attempt also failed on background-analysis races; its exact duration was not retained in the available log.
- `git diff --check` passed with exit code 0. Git emitted only its `core.autocrlf` advisory messages for files whose working-copy LF will be normalized to CRLF.
- The previous full-suite run also passed the RPC test target (126/126); no RPC source was changed. The full suite was not repeated during this repair task so verification stayed focused. Unrelated failures from the earlier full run were not changed or represented as passing.
- The final test log is [LastTest.log](../build/Testing/Temporary/LastTest.log).

## Performance and Process Reflection

- Total wall-clock duration was approximately 26.5 minutes, from 13:14:07 UTC through final report validation at about 13:40 UTC.
- Investigation and implementation were not separately timed; based on the task timestamps and command history, triage/report review took about 7 minutes and source/golden edits about 5 minutes. These are estimates.
- Recorded focused CTest waits included 1.68 s (runtime hypothesis groups), 74.85 s (intermediate project group), 97.67 s (real-executable retry), 2.83 s (selection retry), 0.68 s (candidate golden failure), 0.97 s (candidate pass), and 135.55 s (final project group). The core filter took 12.1 s at the command level. Build and reconfiguration time is included in the command timings where recorded.
- One test command exceeded the runner's 30-second synchronous wait limit and returned a session handle; it completed with one follow-up wait, for a 136.3 s total command duration. CTest itself took 135.55 s. The intermediate project run's earlier pre-barrier attempt duration could not be recovered after the test log was replaced by later runs.
- No full suite, formatter, or static-analysis run was repeated. The focused filters covered the affected failures and avoided spending time on unrelated known failures. No parallel agents or worktree conflicts were involved.
- A similar task would be faster if report golden helpers normalized text newlines from the start and project integration tests used the existing quiescence helper consistently at analysis boundaries.

## Final Outcome

- Fixed the hypothesis-related test failures identified in the previous full-suite result and verified the affected core, runtime, and project groups with focused runs. The final project group passed all 12 selected cases.
- No production implementation was changed, and no subsequent integration-plan item was started.
- The full suite was not rerun as part of this focused repair. Unrelated full-suite failures remain outside this task's scope and need their own triage.
