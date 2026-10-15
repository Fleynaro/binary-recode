# Global DFG Integration Report Audit

## Task Statement

Audit every integration-test Markdown report in the current Global DFG worktree. Check that reports moved into categorized subdirectories were not unintentionally changed or damaged, and inspect newly generated reports, with special attention to Transparent Bit-Range Value Flow sections. Validate report structure, Mermaid diagrams, route direction and bit-range semantics against the corresponding fixtures/tests and report generator. Record actionable findings with severity.

## Execution Timeline

- 2026-10-15 23:16:18 UTC — Started the audit and created this record before investigation.
- 2026-10-15 23:17 UTC — Inventoried 44 report artifacts and confirmed eight new bit-range reports. Git detected 36 earlier reports as categorized moves.
- 2026-10-15 23:18 UTC — Compared move diffs: 32 were exact-content moves; four had Mermaid label escaping changes only.
- 2026-10-15 23:19 UTC — Reviewed the eight new value-flow reports against their Low P-code fixtures and route assertions; ran a static fence and edge-label scan.
- 2026-10-15 23:20 UTC — Ran 40 focused Global DFG report/integration tests under snapshot `VERIFY`; all passed in 639 ms of GoogleTest runtime.
- 2026-10-15 23:22 UTC — Parsed all 426 Mermaid blocks using the installed Mermaid.js/JSDOM package; no parse failures.
- 2026-10-15 23:23 UTC — Completed the findings report and final worktree checks.

## Implementation Details

No source code or report baselines were changed by this audit. Added the detailed review at [`services/global_dfg/review/2026-10-15_23-16-18_global-dfg-integration-reports-review.md`](../services/global_dfg/review/2026-10-15_23-16-18_global-dfg-integration-reports-review.md). Existing staged report categorization and report content were left untouched.

## Problems and Resolutions

- An initial inventory expression tried to sum an `rg -c` result using a nonexistent PowerShell `Line` property. File inventory still succeeded; a direct regex scan later produced the report and diagram counts.
- Requiring the Markdown Preview Enhanced Mermaid bundle directly from Node failed because the bundle expects its esbuild global. Reused the already-installed Mermaid package with JSDOM from the temporary audit directory instead.
- The first Mermaid parser invocation resolved the report path relative to the temporary directory and encountered duplicate package documentation files. Re-ran it with the repository's absolute report path, copied the 45 Markdown files to a flat temporary directory, and parsed all diagrams successfully.
- A headless Edge attempt returned an empty DOM dump, so it was discarded in favor of the Node/JSDOM parser. No repository files were created by those attempts.
- `ctest -N` showed missing executables for unrelated configured targets. This was an inventory command only; the existing Global DFG executable ran the focused tests directly.

## Validation

- `build/CMakeCache.txt` reports `RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY`.
- Ran `build/services/global_dfg/tests/global_dfg_tests.exe --gtest_filter=GlobalDfgBoundaryIntegration.*:GlobalDfgLowPcodeReports.*:GlobalDfgBitRangeIntegration.*:GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*`: **40 tests passed**, 0 failed; wall time about 0.86 s (GoogleTest reports 639 ms).
- Parsed **426 Mermaid diagrams across 45 Markdown files** with the installed Mermaid.js/JSDOM parser: all succeeded. The one-off script and flat input copy were under the system temporary directory, not the worktree.
- Static scan: 44 report artifacts, 426 Mermaid code fences, no unclosed code fences, no raw `[]()` in Mermaid edge labels, and no embedded parse-error output.
- Git staged diff analysis: 36 old reports are recognized as moves; 32 are content-identical and four contain only Mermaid delimiter escaping changes. Eight new reports contain Transparent Bit-Range Value Flow sections.
- No build was needed. No full project test suite, format, or static analysis was run.

## Performance and Process Reflection

- Total wall-clock duration: about 6 minutes 43 seconds (23:16:18–23:23:01 UTC).
- Investigation and comparison: about 5 minutes. Report writing: about 1 minute. C++ build time: 0; focused test execution: about 0.86 s. Mermaid parsing and wait time: about 49 s total.
- The first parser setup used the wrong working directory and took about 1.2 s before failing; the corrected parse completed after about 49 s. The direct Mermaid bundle require took about 5.1 s and failed on an unavailable bundler global. The headless Edge attempt took under 1 s and produced no DOM. These tooling attempts were resolved with the existing JSDOM parser and did not change the repository.
- The initial global npm inventory did not return a completed result within its 10-second wait; it was unnecessary once the existing parser setup was found.
- No agent parallelism, worktree conflicts, rebases, or duplicated code edits occurred. For a similar audit, discovering the existing temporary Mermaid parser at the start would avoid the failed Node bundle and Edge attempts.

## Final Outcome

The report move preserved all earlier report content except four Mermaid-safe escaping edits. All focused report snapshots and integration assertions passed, and every Mermaid block parsed. No critical or high-severity graph or traversal problem was found. One low-severity naming ambiguity remains: the big-endian report says “fourth memory lane” although its fixture loads at offset `+4`, the second 4-byte slot in address order; its expected `[64,96)` mapping is correct. No code or report baseline was modified during this review.
