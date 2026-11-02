# Full Class Recovery Verification After Store Summary Refactor

## Task Statement

Continue implementing the complete Program Semantic Model / class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including its Global DFG extensions, Core contracts, automatic whole-program analysis, compact durable index, observability, and required test matrix. For this continuation, run the full Class Recovery test and report-validation suite against the current `global-isolated-dfg` worktree after the local STORE-summary refactor. Verify checked-in report snapshots, inspect any failures, fix real regressions, and record exact command outcomes. This validation step does not by itself complete the larger Program Semantic Model objective.

## Execution Timeline

- 2026-11-02 05:43:54 UTC: Began this continuation in `C:\RE\wt\global-isolated-dfg\re` on branch `re/global-isolated-dfg`; created this report before the validation run.
- 2026-11-02 05:44 UTC: Checked available disk (54.88 GiB) and physical memory (~7.27 GiB). The host was below the dedicated 24 GiB free-commit floor for the separate 200k density test, but that L11 workload was not part of this Class Recovery suite.
- 2026-11-02 05:44-06:03 UTC: Ran the full Class Recovery VERIFY. All three CTest targets passed; the main executable completed 304 GoogleTests across 55 suites in 1,022.78 seconds, and Mermaid validation parsed 5,894 diagrams across 825 Markdown reports.
- 2026-11-02 06:03 UTC: Confirmed the current `LastTest.log` reports all three targets passed. `LastTestsFailed.log` still contains test 19 from an earlier run, but its timestamp predates this full-suite run; it is stale and was not used to judge this result.

## Implementation Details

- This is a validation-focused continuation; no production source edits were needed because the full suite passed.
- `.\build.bat`'s `class_recovery` mode includes the Class Recovery test executable, loader-identity tests, and Mermaid validation target.

## Problems and Resolutions

- No failures occurred in the current full-suite run. The stale `LastTestsFailed.log` initially appeared to contradict the result; its 10:35 local timestamp predates this 11:03 local completion, while the current `LastTest.log` ends with the three passing targets. Used the latter as the authoritative current run record.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=VERIFY` (invoked from PowerShell as `.\build.bat class_recovery --test --snapshot-mode=VERIFY`) completed successfully. CTest: 3/3 targets passed; the build reported `ninja: no work to do`.
- `class_recovery_loader_identity_tests`: passed in 13.60 seconds.
- `class_recovery_tests`: 304 tests from 55 suites, 303 passed, and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped by its guard; three GoogleTests remain disabled. Test time was 1,022.78 seconds.
- `class_recovery_mermaid_validation`: passed in 91.33 seconds, parsing 5,894 Mermaid diagrams across 825 Markdown reports.
- CTest total time: 1,114.22 seconds. The current `build/Testing/Temporary/LastTest.log` ends with all three tests passed. `LastTestsFailed.log` contains `19:class_recovery_tests` from an earlier run and has a pre-run timestamp; it is stale.
- `git diff --check` passed after validation. C: free space was 54.88 GiB before and 53.45 GiB after the suite. The largest observed spot sample for the test executable was approximately 3.32 GiB working set / 3.23 GiB private bytes; this was not a peak sampler.

## Performance and Process Reflection

- Wall time from the 05:43:54 UTC task start to the 06:03:35 UTC final log/resource review was about 19 minutes 41 seconds. CTest itself took 1,114.22 seconds: the main class test took 1,022.78 seconds, loader identity 13.60 seconds, and Mermaid validation 91.33 seconds. The wrapper rebuilt nothing; most elapsed time was the requested full suite.
- The full verification ran once and passed. The primary suite was selected because the modified candidate-filtering logic is shared by all semantic memory accesses; a small focused filter would not cover the plan's report snapshots or other field/memory interactions. No directly dependent Global DFG source changed, so a standalone Global DFG executable was not rerun in this validation step.
- A stale `LastTestsFailed.log` was checked rather than trusted; the current `LastTest.log` and file timestamps showed it belonged to a prior failed filtered run. No build/test retries, agent coordination, duplicated work, or worktree conflicts occurred.
- This broad pass verifies the current Class Recovery suite and report parser, but does not establish the still-open L11 200k density, broader P2/P10 residency, or every plan requirement.

## Final Outcome

- The full current Class Recovery VERIFY passed all 3 CTest targets and matched all checked report snapshots; all 5,894 Mermaid diagrams in the 825-report input set parsed.
- No production changes were necessary during this verification continuation. The worktree remains on `re/global-isolated-dfg` with the previous STORE-summary implementation changes and reports uncommitted.
- The overall Program Semantic Model objective remains active and incomplete: the full mandatory matrix, broader P2/P10 gates, L11 representative-density run, and P12 audit still need evidence and implementation.
