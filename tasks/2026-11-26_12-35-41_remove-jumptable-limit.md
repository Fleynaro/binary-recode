# Execution Report: Remove Jumptable Recovery Limit

## Task Statement

In a separate worktree, remove or raise the decompiler's limit that prevents jumptable recovery when a jump has many branches. The example is `tests/integration/reports/native-function-report-generation/FUN_140005C80.md`, which currently reports `Could not recover jumptable at 0x000140005e14. Too many branches` and treats the indirect jump as a call. Increase the limit so this switch can be recovered, then regenerate that Markdown report through the end-to-end backend test.

## Execution Timeline

- 2026-11-26 12:35:41 UTC — Recorded task start time.
- 2026-11-26 — Created isolated backend/frontend worktree pair `jumptable-limit` using `scripts/create_agent_worktree.bat` (about 5 seconds).
- 2026-11-26 — Experimentally raised the native default jumptable entry bound from 1,024 to 65,536, documented the proposed upstream deviation, and added an E2E assertion for the requested `memset` dispatch.
- 2026-11-26 — The first filtered E2E build and report-generation run took 572.1 seconds total (test 182.474 seconds). The target compiled, but `0x140005e14` still emitted the warning. Snapshot rewrite also changed two unrelated generated include lists; both were restored.
- 2026-11-26 — A second filtered E2E run with temporary address-scoped diagnostics took 150.1 seconds total (test 145.128 seconds). It measured an inferred selector range of 2,147,483,648 values with a configured cap of 65,536.
- 2026-11-26 — Reverted the ineffective source, documentation, and regression-test experiment; no report golden was rewritten. Removed the 4.46 GB task-generated build directory after checking its resolved path was exactly this worktree's `build` directory.

## Implementation Details

- The requested selector is inferred to span 2,147,483,648 values (`jumptable-diagnostic.log`), while the native API stores its configurable entry limit as a 32-bit unsigned value. Naively increasing the cap enough would cause address emulation to enumerate billions of values and could allocate unboundedly large address tables.
- The generic `Too many branches` diagnostic therefore cannot be fixed safely by raising the default alone for this example. A bounded table/selector recovery method is needed to use the finite readable table extent or otherwise prove the selector range.
- All experimental source, documentation, and test edits were reverted. The requested golden report remains unchanged because both E2E runs failed the regression assertion. The two E2E logs are retained for diagnosis.

## Problems and Resolutions

- The first E2E run failed the new assertion: the warning at `0x140005e14` remained after increasing the default. Temporary diagnostics in the second run established that the inferred range is 2^31, far above a practical per-table iteration bound.
- Snapshot rewrite mode changed two unrelated generated include lists (`FUN_1400018B0.md`, `FUN_1400049F0.md`); inspected those narrow diffs and restored both files.
- The initial PowerShell wrapper command had a syntax error before launching the build (<1 second); corrected the timing interpolation and reran.

## Validation

- Worktree creation: `cmd /c scripts\create_agent_worktree.bat jumptable-limit` — passed in about 5 seconds.
- First focused validation (run once): `build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — fresh build succeeded; E2E failed after 182.474 seconds because the `0x140005e14` warning remained. Total command elapsed 572.1 seconds. Log: [`jumptable-e2e.log`](jumptable-e2e.log).
- Second focused diagnostic run (run once): the same command with address-scoped temporary range logging — incremental build succeeded; E2E failed after 145.128 seconds and reported `size=2147483648 max=65536 varnodes=8`. Total command elapsed 150.1 seconds. Log: [`jumptable-diagnostic.log`](jumptable-diagnostic.log).
- An initial PowerShell timing wrapper had a syntax error and did not launch the build (<1 second); the corrected command above was run.
- The checked-in report [`../tests/integration/reports/native-function-report-generation/FUN_140005C80.md`](../tests/integration/reports/native-function-report-generation/FUN_140005C80.md) was not regenerated. Build output and test reports were deleted after use; the build directory had 6,285 files totaling 4,460,584,113 bytes.

## Performance and Process Reflection

- Total wall-clock duration was about 23 minutes 10 seconds (from 12:35:41 to 12:58:51 UTC). The cold configure/build plus first test took 572.1 seconds; the first and second test bodies took 182.474 and 145.128 seconds, respectively. Most remaining time went to source investigation, reviewing logs and the fixture table, and reverting the failed experiment. Each E2E command ran once; the only repeated validation was the requested report test, rerun once with diagnostic logging. The first invocation was cold because the new worktree had no build cache; the second used an incremental build. The filter still runs the serial full-corpus report scenario. Two unrelated generated snapshot diffs were restored. No agent or worktree conflicts occurred. Future work should inspect the provider's mapped table extent and prove a bounded selector contract before changing the native enumeration cap.

## Final Outcome

- Not completed: the `0x140005e14` table warning remains, and the requested `.md` report was not regenerated. Raising the generic cap far enough would enumerate 2^31 candidate values, so the safe next step is a bounded selector/table-extent recovery design, followed by the same E2E generation and review. No source changes remain; only this execution report and the two diagnostic logs are untracked in the backend worktree.
