# Return B Without a Self-Copy

## Task Statement

Remove the `COPY RAX, RAX` Low P-code instruction from `return_B` in the three-function transitive-return integration scenario. The intended real binary will not contain this explicit self-copy, which leaves uncertainty about local RAX state; the resolver must still handle the return path through `return_B`. Preserve or improve the traversal checks, verify the generated Markdown report for logical correctness and rendering errors, and update relevant documentation and this execution report.

The user attached a screenshot of `return_B` in `TransitiveRaxReturnAcrossThreeFunctions.md`. It shows the explanatory C sketch `return return_C();`, followed by Low P-code rows for `CALL` at `ram:0x12100`, the highlighted `COPY RAX, RAX` at `ram:0x12101` (marked by a red arrow), and `RETURN` at `ram:0x12102`. The highlighted self-copy is the instruction to remove.

## Execution Timeline

- 2026-10-13 00:44:01 UTC — Started this follow-up in the existing isolated worktree and created the execution report.
- 2026-10-13 00:47 UTC — Confirmed B's RAX call-effect and SSA output existed only because the artificial self-copy read RAX. The existing non-memory call-output resolver treated every non-preserved slice as unknown even when a callee exit precisely defined or transitively returned it.
- 2026-10-13 00:51 UTC — Removed B's self-copy. Added bounded exit-state resolution and return-value composition, then added call-operation relays for transit-only returns in both slice directions.
- 2026-10-13 00:52–00:54 UTC — Reworked the integration assertions, report origin, observations, and README descriptions. Reviewed the generated report and corrected its target guards.
- 2026-10-13 00:55 UTC — Preserved the matched outer call context while forwarding a transit-only return. Rebuilt and reran the strict golden comparison successfully.

## Implementation Details

`return_B` now contains exactly `CALL return_C` and `RETURN`; the self-copy at `ram:0x12101` is gone. Its local graph has no RAX input, output, or call-effect value. A bounded exit resolver inspects each modeled callee exit when a requested non-preserved register may have a concrete definition. It retains Unknown for unresolved paths, missing exits, incomplete CFGs, and exhausted budgets. B's queried exit RAX now resolves to C's actual RAX definition without claiming that B locally read or wrote RAX.

Both slice directions retain the real call operation as a relay when a transit function has no persistent RAX SSA node. The integration test checks B's exit query, B-to-C and A-to-B call-output queries, the end-to-end C-to-A forward slice, the backward slice from A's consumer, and the absence of fabricated RAX nodes in B. The report starts at A's real call-effect value and shows B's CALL on its backward path. Existing public query spans cover the new internal resolution; no per-exit spans or per-item logs were added.

Documentation was updated in [the service README](../services/global_dfg/README.md) and [the integration-test README](../services/global_dfg/tests/README.md). The generated golden is [TransitiveRaxReturnAcrossThreeFunctions.md](../services/global_dfg/tests/reports/TransitiveRaxReturnAcrossThreeFunctions.md), and the fixture and assertions are in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm).

## Problems and Resolutions

- The first PowerShell attempt to update this report failed immediately (about 0.2 seconds) because apostrophes in the embedded English text broke single-quoted command arguments. I switched to a patch-based edit.
- Two patch attempts were rejected: one used an incorrect service-file path and one had stale README context. I reread the paths and surrounding lines, then applied the changes to the correct files.
- The first focused build/test completed compilation but failed the golden comparison in 28.06 seconds because the checked-in report still described B's self-copy. I reviewed the generated report, regenerated the golden deliberately, disabled update mode, and reran the strict comparison successfully.
- No standalone Mermaid CLI (`mmdc`) is installed. The report test's Mermaid link-label ambiguity guard passed, and I manually inspected the new traversal fences and escaped target labels. A separate full Mermaid rendering check is unavailable in this environment.

## Validation

- Focused command run five times: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.TransitiveRaxReturnAcrossThreeFunctions`.
  - Run 1 — 28.06 seconds, exit 1. Compilation succeeded; the test reached complete-text report comparison and failed because the golden still showed the old B graph.
  - Run 2 — 27.66 seconds, exit 0, with the explicit golden-update option temporarily enabled after reviewing the generated graph.
  - Run 3 — 8.83 seconds, exit 0, regenerated the golden after clarifying the entry-read explanation.
  - Run 4 — 8.43 seconds, exit 0, with golden updates disabled; the strict generated-versus-checked-in comparison passed.
  - Run 5 — 27.65 seconds, exit 0, rebuilt the service after the call-context review and passed strict golden comparison again.
- The GoogleTest case took 0.05–0.07 seconds in successful runs (CTest totals 0.07–0.08 seconds). The focused `global_dfg` build compiled the service and test modules in `RelWithDebInfo`; the complete feature suite and full repository suite were not run.
- The report test's Mermaid edge-label guard passed. Manual report inspection confirmed B has only CALL/RETURN and the backward graph crosses B's CALL before reaching C's RAX producer.
- `git diff --check` was run twice and reported no whitespace errors. Git printed only line-ending normalization warnings for modified files.
- Formatting and static-analysis tools were not run, following repository instructions to use them only when explicitly requested.

## Performance and Process Reflection

- Total wall-clock duration: 12 minutes 59 seconds, from 2026-10-13 00:44:01 to 00:57:00 UTC.
- Investigation took about 3 minutes 46 seconds through the 00:47:47 UTC inspection milestone. Coding, review, and report work took an estimated 7 minutes 24 seconds excluding the five build/test command waits, which totaled 1 minute 40.63 seconds. Estimates use recorded milestones and command wall times.
- The focused validation command ran five times: one stale-golden failure, two controlled golden refreshes, and two strict comparisons. Each build/test duration and result is listed above. No asynchronous polling or sleeps were used.
- One quoting failure and two rejected patch attempts cost under a few seconds. C++ module dependency scanning caused service/test module recompilation in runs 1, 2, and 5; the incremental report/test rebuilds in runs 3 and 4 each took under nine seconds.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work occurred. For similar report changes, a structured patch avoids quoted PowerShell apostrophe errors, and golden replacement should be enabled only after inspecting generated output.

## Final Outcome

The self-copy is removed; the resolver returns C's known RAX through B and A without inventing a local B definition. Query assertions and forward/backward traversals pass, and the checked-in report golden matches generated output. The only remaining validation limitation is the lack of a standalone Mermaid renderer; the repository's edge-label guard and manual diagram inspection passed.
