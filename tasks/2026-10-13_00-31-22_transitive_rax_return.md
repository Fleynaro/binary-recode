# Transitive RAX Return Integration Test

## Task Statement

Add a dedicated Global DFG integration test, modeled on the existing `TransitRegisterAcrossThreeFunctions` case, that demonstrates transitive interprocedural data flow through returned values rather than input parameters. Use `RAX` for the return value, exercise backward and forward DFG traversal across the functions, and generate a Markdown report with clear visualizations. Inspect the report and validate that its traversal graph and edge logic are correct.

## Execution Timeline

- 2026-10-13 00:31:22 UTC — Started the task and created this execution report.
- 2026-10-13 00:32–00:33 UTC — Inspected the existing parameter-transit case, return-effect traversal, report generator, and function contracts. Confirmed that an actual post-call RAX read creates a call-effect value and that caller/callee return resolution does not depend on a recovered signature.
- 2026-10-13 00:34 UTC — Added the three-function C → B → A fixture, exact return-edge assertions, a middle-value traversal origin, README coverage, and the generated Markdown golden.
- 2026-10-13 00:34–00:38 UTC — The first filtered run exposed an invalid terminal traversal origin and a real `unresolved_input_summary_fact` completeness marker. Changed the report origin to B's intermediate RAX result, retained assertions for both end-to-end directions, documented the partial summary, and corrected A's explanatory C sketch so it no longer claims an RAX return absent from Low P-code.
- 2026-10-13 00:38–00:40 UTC — Re-ran the focused golden comparison and inspected both Mermaid graphs, their endpoints, direction labels, and report placement.
- 2026-10-13 00:40–00:41 UTC — A cleanup attempt removed a final newline required by the generator's byte-for-byte golden contract. Restored the generator-required ending and reran the focused test successfully.

## Implementation Details

- Added `TransitiveRaxReturnAcrossThreeFunctions` to [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm), adapting the existing report-test fixture style to returned values. C computes `0x20 + 0x22` and writes RAX; B reads the C-call RAX effect and writes that result back to its own RAX; A consumes the value after its call to B.
- Assertions pin both call-effect identities, prove that B's RAX write and A's observation consume those call effects, check C→B→A edges in forward traversal, check A→B→C in backward traversal, and reject `call_argument_binding` edges on the return path.
- The generated [TransitiveRaxReturnAcrossThreeFunctions.md](../services/global_dfg/tests/reports/TransitiveRaxReturnAcrossThreeFunctions.md) starts both diagrams at the intermediate B:RAX value. The backward graph reaches C's producer; the forward graph reaches A's post-call consumer. The traversal section remains at the end of the report.
- Updated [tests/README.md](../services/global_dfg/tests/README.md) and corrected A's explanatory C sketch to describe a local observation, not an unmodeled return from A.

## Problems and Resolutions

- The first traversal design used C's producer and A's terminal observation as report seeds. The report contract requires nonempty forward and backward graphs for every seed, so A's terminal value correctly had no forward edges. Moving the report seed to B's intermediate RAX value gives the report meaningful edges in both directions; separate assertions retain end-to-end C→A and A→C coverage.
- The service returns all known return edges but marks the end-to-end forward query partial with `unresolved_input_summary_fact`. Its local entry-read certainty also reports RAX as unknown in A and B. The exact SSA operands are call-effect values and both return edges are present, so the report exposes this uncertainty rather than presenting it as proven parameter flow or complete traversal.
- Review found that A's first source sketch returned its observed local even though the Low P-code never copied that local into RAX. The sketch was changed to `void` and the golden comparison was rerun.
- An attempt to remove extra final blank lines made the report differ from generated output: the generator deliberately emits two terminal newline characters. The report ending was restored and a final golden comparison passed. The execution report itself retains only one terminal newline.
- PowerShell rejected the optional `Get-Date -AsUTC` probe because that parameter is unavailable in this shell; the UTC clock tool supplied timestamps. `mmdc` was not installed, so a standalone Mermaid renderer was unavailable. The report helper's unsafe-link-label check passed in the owner test, and the generated diagram syntax and balanced fences were manually inspected.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.TransitiveRaxReturnAcrossThreeFunctions` — run 7 times. Run 1 compiled successfully but the test failed after 55.24 s because the then-current assertions expected a complete forward result and selected a terminal value with no forward edges. Run 2 passed in 10.26 s in report-update mode and generated the corrected golden. Runs 3–5 passed strict golden comparison in 9.80 s, 8.46 s, and 8.32 s. Run 6 failed golden comparison after 1.85 s because the cleanup removed one generator-required terminal newline. Run 7 passed the strict comparison in 1.92 s after restoring the generated ending. Cumulative command time: approximately 95.85 s; each GoogleTest case itself took 0.03–0.06 s.
- `git diff --check` — passed with no whitespace errors in the checked working-tree diff; Git emitted only LF-to-CRLF notices for new Markdown files. `git diff --cached --check` identified a blank line at the end of the generated golden, which is required by the current report generator and by its exact-text comparison. The temporary extra ending in the execution report was removed.
- Manual report audit — confirmed the traversal footer is last, backward arrows follow B result → B copy → child call effect → C result, and forward arrows follow B result → A call effect → A consumer. The `call effect / return state / may` relations are dotted, consistent with the service proof state. The report has two balanced Mermaid fences in the traversal section, and the owner test's report-generation guard found no unsafe link-label syntax.
- Broader Global DFG and project suites were not run because this change is isolated to one integration fixture and its report; the filtered owner test rebuilt the relevant test executable and checked the golden contract.

## Performance and Process Reflection

- Total wall-clock duration: approximately 10 minutes 40 seconds, from 00:31:22 UTC to the final report update, measured using the session UTC clock.
- Approximate phase split, with edits and report review interleaved: 1 minute 54 seconds before the first build for initial investigation and implementation; 95.85 seconds in seven build/test commands; about 3 minutes for traversal/report inspection and corrections; the remaining time for implementation edits and final diff review.
- The first build/test took 55.24 seconds because it reconfigured CMake and compiled the affected module and test executable. The four later incremental builds took 10.26, 9.80, 8.46, and 8.32 seconds; the final two no-op test invocations took 1.85 and 1.92 seconds. One 25.24-second session wait was needed because the Windows command runner returned a session after its 30-second yield limit; no repeated polling was used.
- Two runs failed for test/report-contract reasons: the first had an unsuitable origin and overclaimed completeness; the sixth had a modified golden terminator. Five runs passed after correcting those issues. The unsupported `Get-Date -AsUTC` probe and missing `mmdc` discovery used less than a second of tool time. No dependency installation, parallel-agent work, worktree conflicts, rebases, or duplicated implementation occurred.
- A similar task would be faster by selecting a report origin with consumers in both directions before the first golden run and treating service completeness metadata and exact generated-file terminators as part of the report contract from the start.

## Final Outcome

- Completed the requested three-function transitive RAX return test, forward/backward traversal assertions, Markdown report generation and audit, README update, and strict golden comparison.
- The known residual limitation is explicit: the forward service query contains both modeled call-return hops and the caller-side consumer but is marked partial with `unresolved_input_summary_fact`; A/B entry-RAX certainty is unknown. The report identifies that uncertainty without confusing it with the verified call-effect operand edges. No traversal direction or Mermaid link-label error was found.
