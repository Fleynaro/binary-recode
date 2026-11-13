# Global DFG Priority 8 Findings

## Task Statement

Resolve the remaining findings rated priority 8/10 in the Global DFG review in the existing isolated worktree. Preserve earlier work; implement behavior fixes and focused regression tests for R08 (input-use summaries), R09 (raw stack memory), and R10 (call-effect barriers); address the recursive-summary component of R14 where a bounded change is possible; update the review only for findings that are fully resolved; and run the focused Global DFG validation suite.

## Execution Timeline

- 2026-10-12 17:48:48 UTC — Created this execution report before investigation.
- 2026-10-12 17:49 UTC — Inspected the review and confirmed four priority-8 findings: GDFG-R08, R09, R10, and broad acceptance-gate item R14. R14 includes multiple whole-plan phases beyond a single contained fix.
- 2026-10-12 17:52–17:58 UTC — Traced builder input-origin/dataflow transfer, service call barriers/stack mapping, existing unit fixtures, and the six-argument integration report.
- 2026-10-12 17:59 UTC — First focused regression run passed after two compile fixes and one misplaced-test assertion correction; it exercised 19 selected cases.
- 2026-10-12 18:00 UTC — Converted the six-argument integration fixture from normalized stack COPY varnodes to actual caller STORE and callee LOAD operations; inspected its generated Markdown against the old golden before refreshing it.
- 2026-10-12 18:01–18:07 UTC — Added byte-range and path-sensitive summary handling, raw stack-memory address resolution, and call-effect path barriers; iteratively inspected generated-report diffs before refreshing affected goldens. The focused suite exposed and corrected an opaque-call expectation and summary-report changes.
- 2026-10-12 18:08 UTC — Reworked the recursive positive regression so B has no direct RCX consumer: its recursive branch returns to A while its independent branch reaches consumer C. The targeted test passed.
- 2026-10-12 18:09 UTC — Ran the complete Global DFG test executable (74 tests), checked test registration, reviewed the R08–R10/R14 status, and passed `git diff --check`.

## Implementation Details

- [global_dfg_builder.cppm](../services/global_dfg/src/global_dfg_builder.cppm): trace each consumed operand to original local-entry storage; process read-before-write transfer correctly; ignore unreachable exits and account for unconsumed CFG back-edge cycles.
- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm): stop reaching-definition walks at CALL effects, preserve nested incomplete reasons and bounded visited-state cost, normalize affine SP-relative STORE addresses to entry-frame offsets, and treat closed recursive input-summary cycles as the least fixed-point value while retaining unknown states for incomplete facts.
- [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm): add derived-origin, RMW, overlapping-width, unreachable-read, infinite-path, known-call-write, raw fifth/sixth stack argument, frame-copy, negative-offset, partial-overlap, recursion, and call-budget regressions. The recursive positive test proves B has no local RCX read and that A's effective result remains May through B's recursion and alternate call to C.
- [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm): make the six-argument report fixture exercise raw SP-relative memory rather than synthetic stack-space COPYs.
- [global_dfg.cppm](../core/contracts/global_dfg.cppm), [src README](../services/global_dfg/src/README.md), and [tests README](../services/global_dfg/tests/README.md): document entry-origin and raw-memory behavior.

## Problems and Resolutions

- First filtered build (23.20 s) failed because the new stack query code lacked an address-space module/type import; resolved by importing `recode.core.address_space` and its `AddressSpaceId` name.
- Second filtered build (3.72 s) showed the type lives in the module `recode.core.address_space`, not in the initially assumed import set; corrected the module import.
- A later filtered build (6.44 s) caught a query-budget assertion inserted in the wrong test during patching; moved it to the dedicated unknown-call regression and rebuilt successfully.
- A documentation patch initially missed the exact README wording; reread the file and applied a narrower patch. No source changes were lost.
- An exploratory unfiltered `ctest --test-dir build -N` printed missing-executable diagnostics for unrelated tests because this preserved build directory was configured for the project but only the Global DFG target had been built. The targeted CTest entry is registered as `global_dfg_tests`; both the integration module and unit module are compiled into that executable. No unrelated project targets were built.

## Validation

- `.\build.bat global_dfg --test "--gtest_filter=..."` — 10 filtered invocations across the task: three compile/test failures (23.20 s, 3.72 s, and 6.44 s); five focused passes (16.34 s, 14.84 s across 19 cases, 19.36 s, 37.6 s including one 7.63 s continuation after the runner's 30 s yield, and 11.05 s for the recursive positive regression); and the six-argument report test's expected golden mismatch (15.48 s) followed by a pass (2.10 s) after reviewing and updating its baseline.
- `.\build.bat global_dfg --test` — five unfiltered focused-suite invocations. Three intermediate runs exposed expected golden deltas (six reports, then seven after byte-slice rows were added) or the opaque-call expectation that was corrected; exact durations for those intermediate failures were not retained in the prior execution transcript. The focused suite then passed in 22.34 s, and the final incremental run passed in 1.92 s.
- `.\build\services\global_dfg\tests\global_dfg_tests.exe --gtest_brief=1` — passed all 74 tests from 9 suites in 57 ms (command wall time about 0.16 s). This includes the Markdown integration tests and full golden comparisons. One OpenTelemetry SDK internal Error diagnostic was printed during direct execution; it did not fail a test, and its cause was not isolated in this task.
- `ctest --test-dir build -N` — confirmed `global_dfg_tests` registration. The global listing also emitted missing-executable notices for unrelated unbuilt targets in the preserved project build directory; this was not a test failure.
- `git diff --check` — passed in about 0.1 s on the final diff; only Git's expected LF-to-CRLF working-copy warnings were printed.

## Performance and Process Reflection

- Task start timestamp: 2026-10-12 17:48:48 UTC; final checkpoint 2026-10-12 18:10:20 UTC; total wall time 21m32s. Approximate phase allocation: investigation/review 5m, source/test/report editing 8m, build/test execution and diagnosis 3m, report and final-diff review 5m32s. Recorded build/test command durations sum to about 3m; a few intermediate full-suite golden/expectation failures had no retained exact duration and are called out above rather than estimated as precise values.
- The narrow filtered builds were useful for compile and semantic iteration. Full focused runs were repeated only at report/behavior milestones because they exposed golden and summary-contract differences. The final direct executable invocation established the exact suite count and exercised both unit and integration modules.
- There were 15 `build.bat global_dfg --test` invocations in total (10 filtered and 5 unfiltered), one direct full GoogleTest executable run, three `git diff --check` runs over the source diff, and two test-registration listings. No agents, parallel worktrees, rebases, blocked files, or duplicated edits occurred. The only tooling overhead was the runner's 30-second yield on one filtered compile/test and the unfiltered CTest listing's unrelated missing-executable notices.
- A similar task would be faster if the build wrapper reported the filtered GoogleTest count prominently and if the preserved build's CTest listing could be narrowed without scanning unrelated targets. Golden diffs were still reviewed before every baseline refresh, avoiding blind report replacement.

## Final Outcome

- R08, R09, and R10 are implemented with regression coverage, and their review checkboxes are resolved. The bounded recursive-summary improvement now has both a closed no-consumer cycle (`ProvenNo`) and a recursive component with an independent base consumer (`May`) regression.
- R14 remains unresolved as a whole-plan acceptance-gate finding: there is no general SCC worklist/domain, summary dependency cache, complete matched-return/context engine, persistence/reload path, or large-scale acceptance validation. The review deliberately retains R14 as open.
- The final focused Global DFG executable passed all 74 tests, including regenerated Markdown report comparisons; the final source diff passed whitespace checking. Full-project builds/tests, runtime integration, and R14's remaining plan gates were intentionally outside this priority-8 task.
