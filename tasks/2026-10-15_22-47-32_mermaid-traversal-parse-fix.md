# Mermaid Traversal Parse Errors

## Task Statement

Fix the Mermaid parsing errors in the newly generated Global DFG traversal reports. The user attached a screenshot showing Mermaid errors (`got 'SQS'`) at edge labels with bit intervals such as `[0,32)` and `[32,64)`. Make the report generator produce valid graphs without losing the interval meaning, repair affected report snapshots, and validate the reports and tests.

## Execution Timeline

- 2026-10-15 22:47:32 UTC — Started by inspecting the Mermaid renderer, regression checks, and affected generated reports.
- 2026-10-15 22:49 UTC — Traced the parser error to raw square brackets inside unquoted Mermaid link labels and added generator-side escaping plus a regression check.
- 2026-10-15 22:51 UTC — The first broad escape also changed bracketed node text; full verification exposed 31 snapshot mismatches. Narrowed escaping to edge labels.
- 2026-10-15 22:54 UTC — The stronger check found bracketed guards in four additional reports. Applied edge escaping to all dynamic link renderers and rewrote affected snapshots.
- 2026-10-15 22:57 UTC — Full verification passed all 128 tests; scanned every checked-in report and found no raw shape delimiters in Mermaid edge labels.

## Implementation Details

- Updated [`global_dfg_report_generator.cppm`](../services/global_dfg/tests/global_dfg_report_generator.cppm) to encode `[` and `]` as numeric HTML entities only in unquoted Mermaid link labels. The rendered labels retain readable `[begin,end)` coordinates; quoted node labels remain unchanged.
- Extended the report generator's Mermaid edge-label check to reject raw `()[]` grammar delimiters. Applied link-label escaping to value-flow transitions, local traversal links, and call-graph links so guards and bit ranges share the same protection.
- Regenerated 12 report snapshots across bitfield, SIMD, interprocedural, class-recovery, and control-flow categories. Representative examples include [`SubpiecePieceAndZeroExtensionPreserveBitCoordinates.md`](../services/global_dfg/tests/reports/bitfields/SubpiecePieceAndZeroExtensionPreserveBitCoordinates.md), [`GuardedVehicleAndPedCallersRemainSeparate.md`](../services/global_dfg/tests/reports/class_recovery/GuardedVehicleAndPedCallersRemainSeparate.md), and [`IrreducibleThreeEntryStateMachine.md`](../services/global_dfg/tests/reports/control_flow/IrreducibleThreeEntryStateMachine.md).

## Problems and Resolutions

- The initial renderer change escaped square brackets in both node and edge labels. This altered otherwise safe node text and caused 31 expected snapshot mismatches. The change was narrowed to edge labels; the snapshots for those unrelated reports then matched again.
- After narrowing the rule, the report check exposed raw brackets in control-flow and call-guard edge labels in four reports. Extended edge escaping to every dynamic edge-label writer and updated the corresponding snapshots.
- `mmdc` was not installed, so no standalone Mermaid CLI render was available. Validation instead used the generator's edge-label regression check for every generated report, a scan of all checked-in Mermaid edge lines, and the full report snapshot test suite.
- An initial `services/global_dfg/build.bat --help` invocation was invalid for the module wrapper: it forwarded `--help` as an argument to the `global_dfg` build mode while tests were disabled, so Ninja could not find the test target. Subsequent validation used the wrapper's supported build/test options.

## Validation

- `services/global_dfg/build.bat --test --snapshot-mode=REWRITE --gtest_filter=GlobalDfgBitRangeIntegration.*` — passed the 9 focused bit-range tests; rewrote range reports during the first implementation pass.
- `services/global_dfg/build.bat --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgBitRangeIntegration.*` — passed the same 9 focused tests.
- `services/global_dfg/build.bat --test` — first full VERIFY run: 97/128 passed; 31 failed only because the broad first draft changed node-label snapshots. After narrowing the change, the next full run passed 124/128; four tests failed the new raw-bracket edge check and identified additional guard labels to fix.
- `services/global_dfg/build.bat --test --snapshot-mode=REWRITE --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode:GlobalDfgLowPcodeReports.IrreducibleThreeEntryStateMachine:GlobalDfgLowPcodeReports.GuardedVehicleAndPedCallersRemainSeparate:GlobalDfgLowPcodeReports.NestedTagContextsSelectDistinctFieldGroups` — passed the four affected report tests and rewrote their changed snapshots.
- Final `services/global_dfg/build.bat --test` in VERIFY mode — passed all 128 Global DFG tests (1/1 CTest target; 6.47 seconds test time).
- A repository-wide `rg --pcre2` scan for raw `()[]` inside Mermaid link labels in `services/global_dfg/tests/reports` returned no matches.
- `git diff --check` on the generator and affected reports passed; Git printed only line-ending normalization warnings. Confirmed `RECODE_TEST_SNAPSHOT_MODE=VERIFY` in `build/CMakeCache.txt`.

## Performance and Process Reflection

- Wall-clock duration was about 11 minutes from 22:47:32 UTC through final review at 22:58 UTC. Approximate breakdown: 2 minutes 20 seconds investigating, about 1 minute editing, about 6 minutes building/running checks and waiting for the toolchain, and about 1 minute 40 seconds for final review and reporting.
- Ran eight module build-wrapper commands: one invalid help attempt, three focused REWRITE runs, one focused VERIFY run, and three full VERIFY runs. The final full VERIFY took about 59 seconds end-to-end, including CMake reconfiguration and module compilation; its test phase took 6.47 seconds. Focused GoogleTest phases took 0.12–0.16 seconds, while toggling snapshot mode triggered roughly 50–60 seconds of module rebuild work per invocation.
- The first and second full VERIFY attempts intentionally surfaced snapshot-only drift and then newly uncovered invalid edge labels; the final full run passed. These runs were needed to keep the changed output scoped and make the guard-label check comprehensive.
- A faster process would inspect every Mermaid link-label writer before the first edit, then use one focused REWRITE after the escaping scope is stable, followed by the full VERIFY suite. Snapshot-mode switching is expensive because it rebuilds C++ module dependencies.
- No parallel agents, worktree conflicts, retries due to environment, or duplicated edits occurred. No formatter or static-analysis command was run.

## Final Outcome

All detected Mermaid edge-label parse issues are fixed in the shared report generator. Bit ranges and guard expressions remain readable, affected snapshots are updated, no checked-in Mermaid edge label contains raw shape delimiters, and all 128 Global DFG tests pass in VERIFY mode. A standalone Mermaid CLI render was unavailable; generator checks and full snapshot verification cover the emitted report sources.


