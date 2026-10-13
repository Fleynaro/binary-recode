# Class Recovery Report Review

## Task Statement

Review both generated class recovery integration reports for critical correctness errors. Compare the displayed DFG/CFG, interprocedural traversal, field evidence, and reported offsets against the Low P-code fixtures, independent source-model oracle, and implementation. Create a detailed English Markdown review report with severity scores for confirmed findings. Do not modify the implementation or golden reports as part of this review.

## Execution Timeline

- 2026-10-13 10:07:10 UTC: Started the review in the isolated `global-isolated-dfg` worktree and confirmed the current branch and review directory.
- 2026-10-13 10:08–10:12 UTC (approx.): Compared the class oracle and recovered layout rows with the Entity/Actor fixture P-code, discriminator branches, nested pointer evidence, array equation, stack input, and traversal assertions. Found that four derived-field offsets are duplicated between P-code and oracle constants but do not follow from the printable source declarations.
- 2026-10-13 10:12–10:14 UTC (approx.): Inspected detailed traversal diagrams and the owning integration test assertions for parameter, RAX return, fifth-stack argument, and bounded recursive routes.
- 2026-10-13 10:13–10:14 UTC: Ran the focused class recovery test. It rebuilt the focused targets, regenerated reports, and passed the complete-text golden comparisons.
- 2026-10-13 10:17:47 UTC: Completed the dated review report, checked required sections and linked file targets, and recorded one high-severity finding with validation limits.

## Implementation Details

- This is a review and documentation task. The deliverable is a dated review file under [`services/global_dfg/review/`](../services/global_dfg/review/).
- Reviewed reports: [`InterproceduralClassRecovery.md`](../services/global_dfg/tests/reports/InterproceduralClassRecovery.md) and [`InterproceduralClassRecoveryGlobalDfg.md`](../services/global_dfg/tests/reports/InterproceduralClassRecoveryGlobalDfg.md).
- Review findings: [`2026-10-13_10-07-10_class-recovery-report-review.md`](../services/global_dfg/review/2026-10-13_10-07-10_class-recovery-report-review.md) records one high-severity (9/10) mismatch between four derived-field offsets in the source-model declarations and the manually duplicated oracle/P-code offsets. The emitted DFG matches Low P-code; the report's source-layout claim does not match its displayed declarations.

## Problems and Resolutions

- The report's 18/18 oracle score initially looked consistent with the recovered layout table. Cross-checking the raw declarations revealed that the four derived offsets are not represented in those declarations; the review records this as CR-01 and distinguishes source-oracle error from DFG construction error.
- A Unicode diagnostic command used PowerShell `Join-String`, which is unavailable in the installed shell. The command was rerun using basic PowerShell list operations; this tooling issue did not affect source or report files.

## Validation

- Initial repository check: `git status --short; git branch --show-current; git log -1 --oneline` — clean worktree on `re/global-isolated-dfg`, HEAD `26d8d722` (`test(global-dfg): add reports for boundary integration cases`).
- Focused validation command, run once: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode` — passed; `1/1` CTest entry and the owning GoogleTest passed; complete golden comparisons succeeded for both reports.
- Focused command duration: approximately 62 seconds end to end, including CMake reconfigure and target rebuild; CTest reported 0.47 seconds total and the test case 0.09 seconds. No full-project suite was run.
- A Unicode codepoint probe initially failed because `Join-String` was unavailable; the diagnostic was retried with supported shell operations. It produced no source change.

## Performance and Process Reflection

- Total wall-clock duration: approximately **10 minutes 37 seconds** (10:07:10–10:17:47 UTC).
- Estimated time split: about 6.5 minutes for report/source/traversal investigation, about 1 minute for the focused build/test wait, and about 3 minutes for writing and checking the two Markdown reports. These are estimates from the command and message timeline, not profiler measurements.
- The focused test command ran once. CMake spent approximately 6.5 seconds reconfiguring/generating; compile/link work accounted for most of the remaining command time. The suite was narrow because the task concerns one owning integration fixture and its two golden reports.
- Time lost to retries/tooling: approximately 1–2 seconds for the unsupported `Join-String` diagnostic attempt; no build or test retry was needed.
- No parallel-agent, worktree, rebase, blocked-file, or duplicated-work conflicts occurred.
- A future fixture could avoid this class of false match by compiling a source-model layout oracle or deriving `OracleField` offsets from one canonical structure description.
- No parallel agents or worktree operations were used.
- Potential efficiency improvement: inspect machine-readable fixture/oracle evidence before spending time on rendered report details.

## Final Outcome

- Completed the requested review and saved the detailed findings in [`services/global_dfg/review/2026-10-13_10-07-10_class-recovery-report-review.md`](../services/global_dfg/review/2026-10-13_10-07-10_class-recovery-report-review.md).
- Confirmed one high-severity issue: four derived-field offsets pass the oracle comparison even though the displayed C++ declarations place those fields at `0x18` under the fixture's natural x64 layout. No critical DFG/CFG/traversal logic defect was confirmed in the reviewed paths.
- The focused golden test passes. The review did not change implementation code or the checked-in reports; follow-up should resolve CR-01 by making the declarations, Low P-code, and oracle expectations consistent.
