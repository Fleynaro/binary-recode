# Sequential Callee RAX Flow Integration Test

## Task Statement

Add a standalone Global DFG integration test for two consecutive callee calls with no explicit operation between them. The first callee returns a constant in RAX; the second callee consumes its implicitly received RAX, adds one, and returns the result. The caller then reads RAX. Verify that the value flows across both call boundaries and include forward and backward DFG traversal in the generated Markdown report.

## Execution Timeline

- 2026-10-13 01:23:01 UTC: Started the task in the isolated global-isolated-dfg worktree and created this report before implementation.
- 2026-10-13 01:25 UTC: Inspected the existing call-return fixtures, report generator, sparse call-effect creation, and query behavior. Confirmed that resolving the state before a call queries an earlier call boundary for its output.
- 2026-10-13 01:25 UTC: An exploratory PowerShell command failed because it used the Unix head utility. Repeated the lookup with Select-Object.
- 2026-10-13 01:27 UTC: Added the three-function fixture, call input/output assertions, bidirectional traversal checks, and test README coverage. The first focused run generated the new golden report.
- 2026-10-13 01:28 UTC: The first focused build took 45.3 seconds including CMake reconfiguration and one test run. Four assertions exposed two incorrect assumptions about symbolic values and traversal edges; the resolver itself returned X's exact RAX output. Updated the assertions to match the service contract.
- 2026-10-13 01:28 UTC: The corrected focused build passed in 9.1 seconds and compared the report with its checked-in golden byte-for-byte.
- 2026-10-13 01:29 UTC: Completed final report review and reran the whitespace diff check successfully.

## Implementation Details

Added SequentialCalleeCallsImplicitlyForwardRax in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). X writes constant 0x41 to RAX and returns. Y reads its local RAX entry, adds one, and writes the result to RAX. The caller emits adjacent CALL X and CALL Y operations, then copies RAX into an observation value.

The test verifies that the caller contains no synthetic CALL X effect value, that resolve_call_input for Y's RAX entry returns X's exact operation output, that resolve_call_output returns the expected producers from X and Y, and that the caller's post-Y read consumes Y's call effect. Traversal begins at Y's RAX local entry; the backward diagram reaches X's constant-producing COPY and the forward diagram reaches Y's INT_ADD, its caller-side return effect, and the final caller read.

Added the checked-in [Markdown report](../services/global_dfg/tests/reports/SequentialCalleeCallsImplicitlyForwardRax.md) and documented the scenario in the test directory [README](../services/global_dfg/tests/README.md). No production service changes were needed.

## Problems and Resolutions

The first test run incorrectly expected a resolved operation-output symbol to copy the defining COPY's constant into its own constant_value field. The symbolic value correctly identified X's SSA output instead. The test now verifies the constant on X's Low P-code COPY operand.

The first run also expected caller CALL-operation nodes in the backward traversal. The resolver represents this query-time input relation directly as a call-argument-binding edge from X's RAX output to Y's local RAX entry. The corrected assertion checks that edge and the generated diagram shows it.

One investigation command used head, which is unavailable in this PowerShell environment; Select-Object resolved the query. A separate Mermaid CLI parser check could not be run because mmdc is not installed. The report generator's Mermaid safety assertions passed and both diagrams were manually inspected.

## Validation

- Ran .\build.bat --help once; it succeeded in 0.34 seconds and confirmed the global_dfg test mode and filter.
- Ran .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.SequentialCalleeCallsImplicitlyForwardRax twice. The first run took 45.3 seconds and failed on the test assumptions described above. The corrected run took 9.1 seconds and passed the single filtered GoogleTest case and exact golden-report comparison.
- Ran git diff --check four times; all checks passed, and the final check took 0.13 seconds.
- Reviewed the generated report's call-input row and both traversal diagrams. Both directions report complete traversal. The generator's Mermaid label-safety checks passed; no standalone Mermaid parser was available.
- The full Global DFG suite was not run because the focused integration test covers this change.

## Performance and Process Reflection

Approximate wall-clock duration from task start to final review was about 6 minutes. Estimated time was 1 minute 45 seconds for investigation and design, 2 minutes 10 seconds for editing and report generation, 54.4 seconds for the two focused build/test commands, and about 1 minute 10 seconds for final report and diff review. Build/test time includes synchronous compile and CTest waiting. The failed head lookup cost approximately 0.2 seconds. The first 45.3-second test iteration was needed to correct test assertions, not service code. No parallel agents, worktree conflicts, rebases, or blocked files occurred. Similar work would be faster by checking the symbolic-value and traversal-edge contracts before writing assertions and checking Mermaid CLI availability before visual report review.

## Final Outcome

Completed the standalone sequential callee RAX handoff test, checked-in Markdown report with backward and forward traversal, and test-directory documentation. The focused test passes with strict golden comparison. No production resolver changes were needed. A standalone Mermaid parser run remains unavailable because mmdc is not installed; the built-in safety checks passed and the generated diagrams were inspected.
