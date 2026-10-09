# Decompiler Low-Pcode Boundary Tests — Execution Report

## Task Statement

In a new worktree, add important missing and exotic edge-case tests to services/decompiler/tests/decompiler_integration_tests.cppm. Use Low P-Code as the test input rather than x86 instruction bytes. First write a Markdown plan naming the tests, critically assess that plan, and only then implement the tests.

## Execution Timeline

- 2026-10-09 01:26:52 UTC — Started the task. Created a paired backend/frontend worktree with scripts/create_agent_worktree.bat decompiler-low-pcode-tests and created this report before investigation.
- 2026-10-09 01:27–01:30 UTC — Inspected the target's existing two direct Low-P-Code cases, the Low-P-Code builder DSL, existing x86-backed datatests, and native relative branch semantics.
- 2026-10-09 01:30:18 UTC — Wrote and critically reviewed the plan in [low-pcode-decompiler-test-plan.md](low-pcode-decompiler-test-plan.md), before changing test code.
- Approximately 01:31–01:33 UTC — Added three direct Low-P-Code scenarios and their end-to-end assertions.
- Approximately 01:34 UTC — The first clean build completed compilation, while its filtered test run correctly reported that the three new golden reports did not exist yet. Inspected the generated C and Low-P-Code artifacts, then added the three reviewed baselines.
- Approximately 01:34–01:37 UTC — Re-ran the focused suite, strengthened byte-width assertions, and ran the complete decompiler test mode twice. All final validation passed.

## Implementation Details

- Added three tests to [decompiler_integration_tests.cppm](../services/decompiler/tests/decompiler_integration_tests.cppm):
  - DirectRelativeBranchDiamond: a CBRANCH in a single provider-supplied p-code sequence selects between distinct returns; the relative target is operation index 1 + offset 3.
  - SubpieceCrossesPieceBoundary: PIECE combines two 8-byte inputs into 16 bytes and SUBPIECE extracts an 8-byte window at offset 7, crossing the join boundary.
  - NarrowUnsignedAdditionKeepsByteWidth: a one-byte unsigned INT_ADD writes to a one-byte temporary and return register.
- Every new case uses recode::core::low_pcode operations with ScriptedPcodeProvider. No x86 bytes or Sleigh decoder supplies the test semantics.
- Added full golden reports for the three cases: [branch diamond](../services/decompiler/tests/reports/decompiler_examples/DirectLowPcodeBranchDiamond.md), [PIECE/SUBPIECE boundary](../services/decompiler/tests/reports/decompiler_examples/DirectLowPcodeSubpieceBoundary.md), and [byte increment](../services/decompiler/tests/reports/decompiler_examples/DirectLowPcodeByteIncrement.md).
- The plan records existing coverage, proposed cases, source-checked branch-offset arithmetic, tradeoffs, rejected candidates, and its readiness decision.

## Problems and Resolutions

- Two early source-edit tool invocations failed before changing files: one JavaScript template parse error caused by embedded backticks; the next invocation wrapped the PowerShell program as a here-string and only printed it. Both were corrected immediately; total delay was under two seconds.
- The first filtered test run exited 1 because the three new report goldens were not present. The test scenarios themselves reached report comparison. I reviewed each generated Low-P-Code listing and C result, copied those exact outputs to the golden directory, and verified each copied file matched its generated report before rerunning the tests.
- The clean build emitted C4834 warnings at unchanged legacy EXPECT_THROW calls in DecompilerFrontend tests, plus a CMake warning that CMAKE_TOOLCHAIN_FILE was unused after configuration. Neither came from the new tests or prevented a successful build.

## Validation

- git diff --check: the first check identified an extra blank line at EOF from the initial file write. I removed it and the UTF-8 BOM; subsequent checks passed. Git continued to print its normal LF-to-CRLF working-copy notice.
- Focused command, run three times: .\build.bat decompiler --test "--gtest_filter=DecompilerLowPcode.*".
  - First run: approximately 70.9 seconds on the clean worktree; compilation completed, then tests failed only because the three new golden files had not yet been created.
  - Second run after adding goldens: 13.1 seconds; all 6 CTest targets passed, with the 5 Low-P-Code integration cases selected in decompiler_tests.
  - Final run after strengthening raw-width assertions: 12.5 seconds; all 6 CTest targets passed.
- Full focused-module command, run twice: .\build.bat decompiler --test.
  - First run: 22.0 seconds; 7/7 CTest targets passed, including the full decompiler_tests executable in 14.41 seconds.
  - Final run on the final source: 20.1 seconds; 7/7 CTest targets passed, including decompiler_tests in 12.94 seconds.
- The generated report contents were reviewed for the two branch outcomes, the offset-7 byte window, and the uint8_t result before accepting the goldens.
- No full-project build, formatter, or static-analysis run was performed: this task changes integration tests and their goldens only; the complete decompiler build/test mode covered the affected module.

## Performance and Process Reflection

- Total wall-clock duration: approximately 11 minutes 50 seconds, measured from the task start at 01:26:52 UTC to final verification at 2026-10-09 01:38:42 UTC.
- Investigation and plan drafting took approximately 3 minutes 26 seconds. Test implementation, report review, and final diff review took approximately 3 minutes (estimate based on milestone timestamps).
- Build/test commands occupied approximately 2 minutes 19 seconds in total: 70.9, 13.1, 22.0, 12.5, and 20.1 seconds. The first clean build dominated because the worktree had no preserved build directory and needed vcpkg/CMake setup plus 403 build tasks.
- The focused filtered command ran three times (one expected missing-golden failure and two passes); the unfiltered decompiler mode ran twice, both passing. The second unfiltered run repeated 20.1 seconds of work after only assertion strengthening; running the focused test first and full mode once after the final edit would save that repeat in a similar task.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation occurred. The brief source-edit tool retry cost under two seconds.
- For a similar task, keep the initial plan and test design narrow, generate and inspect full report outputs once before accepting baselines, then perform one final filtered run and one final complete module run after the last source edit.

## Final Outcome

- Completed the plan-first and critical-review requirement, then added three exotic, direct Low-P-Code integration tests and their full Markdown golden reports.
- The final focused Low-P-Code run and the complete decompiler test mode both pass.
- Intentionally omitted production changes and the separately documented irreducible-loop, malformed-width, and unreachable-after-terminator candidates described in the plan.
- No known test failures remain. A full repository-wide build was not run because no production or cross-module behavior changed.
