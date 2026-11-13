# Indirect Call Target Candidates

## Task Statement

Add support for indirect CALL/JMP transfers whose destinations cannot be computed statically but can be supplied by external analysis. The service contract must associate a caller transfer instruction address with one or more possible function entry addresses; a single transfer may have multiple candidates. Add an integration test where one indirect call passes a parameter to two candidate functions, one multiplying it by two and the other adding one. Include forward and backward DFG traversals and a generated Markdown report that makes the resolution visible.

## Execution Timeline

- **2026-10-13 18:20:21 UTC** — Started implementation in the existing isolated Global DFG worktree.
- Inspected the service contracts, call-boundary model, target registry, serialization, report generator, and current indirect-flow handling.
- Added address-based candidate publication and coherent target queries; made target addresses survive until corresponding function bodies are installed.
- Added terminal indirect tail-JMP boundary support while preserving recovered local switch edges.
- Added focused unit and integration coverage, OTEL assertions, and generated report visualization.
- Ran focused and full Global DFG checks; reviewed generated report changes and Mermaid diagrams.
- **2026-10-13 18:39:12 UTC** — Final report and diff review.

## Implementation Details

- Extended [the Global DFG contract](../core/contracts/global_dfg.cppm) with address-based candidate updates and a coherent target snapshot query.
- Implemented target publication, deduplication, deferred address resolution, reverse caller-link refresh, telemetry, and snapshot persistence in [the service](../services/global_dfg/src/global_dfg_service.cppm) and [snapshot codec](../services/global_dfg/src/global_dfg_snapshot_codec.cppm).
- Updated [local graph construction](../services/global_dfg/src/global_dfg_builder.cppm) to expose unresolved terminal indirect tail JMPs as target-resolvable boundaries when no local successor metadata exists.
- Added unit coverage for resolving an indirect tail JMP in [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm).
- Added an integration case for a CALLIND with two externally listed candidate functions, shared parameter input, separate RAX results, forward/backward traversals, target persistence, and telemetry in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm).
- Updated [the report generator](../services/global_dfg/tests/global_dfg_report_generator.cppm) to render each explicit candidate as a solid call-graph edge and retain residual unknown effects as a dotted edge.
- Added [the generated integration report](../services/global_dfg/tests/reports/IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth.md). Updated the existing [known-target/residual-target report](../services/global_dfg/tests/reports/ContextSearchRetainsKnownAccessBesideResidualTarget.md) because explicit overlays now appear in the call graph.
- Updated service and test documentation. Corrected the module wrapper path in [build.bat](../services/global_dfg/build.bat), which otherwise prevented module test commands from starting.

## Problems and Resolutions

- The first test command failed immediately because the Global DFG build wrapper referenced the root build script from the wrong relative path. Corrected the wrapper and reran the checks.
- The first compile attempt found an incorrect field name in the tail-JMP test fixture (source instead of source_instruction). Corrected the fixture.
- The first focused integration run exposed a report-generator invariant that assumed all indirect targets remain generic unknown edges. Updated report generation and assertions to reflect explicit candidates plus any residual unknown target.
- Full snapshot verification then reported one expected golden mismatch in the known-target/residual-target report. Reviewed the generated diff, confirmed it represented the newly visible explicit target edge, rewrote that single baseline, and reran full verification successfully.
- Git emitted LF-to-CRLF working-copy notices during diff checks. git diff --check reported no whitespace errors.

## Validation

All build/test checks were scoped to the Global DFG module; no full-project build was run.

- .\services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth --snapshot-mode=rewrite
  - First attempt: failed immediately due to the wrapper path; approximately 0.07 s.
  - Second attempt: compile failure due to the fixture member typo; approximately 25.4 s.
  - Third attempt: test/report invariant failure; approximately 47.2 s.
  - After report-generator correction: passed and generated the new report; approximately 30 s.
- .\services\global_dfg\build.bat --test --gtest_filter=GlobalDfgCallBoundary.ExternalAddressTargetsIndirectTailJump:GlobalDfgLowPcodeReports.IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth --snapshot-mode=rewrite
  - Passed; approximately 13.9 s.
- node build/.mermaid-validation/validate.mjs
  - Parsed 329 Mermaid diagrams across 34 reports successfully; approximately 27.3 s on the first run.
- .\services\global_dfg\build.bat --test --snapshot-mode=verify
  - First run: 115/116 tests passed; the only failure was the reviewed expected golden change described above; approximately 42.4 s.
- .\services\global_dfg\build.bat --test --gtest_filter=GlobalDfgBoundaryIntegration.ContextSearchRetainsKnownAccessBesideResidualTarget --snapshot-mode=rewrite
  - Passed and refreshed only the affected baseline; approximately 37.1 s.
- .\services\global_dfg\build.bat --test --snapshot-mode=verify
  - Passed 116/116 tests; approximately 39.9 s for build/configure and 6.21 s total including CTest.
- node build/.mermaid-validation/validate.mjs
  - Passed again: 329 diagrams across 34 reports; approximately 3.94 s.
- After final telemetry and assertion edits, the focused two-test VERIFY command passed:
  .\services\global_dfg\build.bat --test --gtest_filter=GlobalDfgCallBoundary.ExternalAddressTargetsIndirectTailJump:GlobalDfgLowPcodeReports.IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth --snapshot-mode=verify
  - Approximately 39.96 s for build and 0.08 s for the selected CTest run.
- Final git diff --check passed. Formatting and static analysis were not run because the repository instructions require an explicit user request for those tools.

## Performance and Process Reflection

- Total wall-clock duration was approximately 18 minutes 51 seconds, from 18:20:21 to 18:39:12 UTC.
- Approximate time allocation based on the tool wall times and work sequence: 8 minutes implementing and reviewing code, 3 minutes inspecting architecture and diagnosing failures, and 7 minutes running builds, tests, and report validation. These estimates include compiler and test wait time and are not precise per-activity profiling.
- The focused compile/test command was run repeatedly to get fast feedback; the module suite was run twice at the milestone where report behavior changed. The initial full-suite failure was limited to a reviewed snapshot difference, then the affected test was rewritten and the full suite passed.
- No agents, worktree conflicts, rebases, blocked files, or duplicated implementation were involved.
- The build-wrapper defect was found by the initial focused command and fixed once; subsequent commands used the same module wrapper.
- A similar change could be completed faster by checking module wrapper paths and report-generation invariants before the first build. Focused tests, one reviewed snapshot refresh, and one full module-suite VERIFY run provided sufficient coverage without running unrelated project targets.

## Final Outcome

- The contract accepts multiple candidate function entry addresses for one exact caller transfer instruction and provides a coherent query for the current candidates and residual uncertainty.
- Candidate addresses remain available before function bodies are installed and resolve as matching graphs are added. Portable snapshot serialization preserves these external targets.
- Indirect CALL and supported unresolved terminal indirect tail JMP transfers can use address-based candidates.
- The integration report visualizes both candidate call paths, argument propagation, results, and forward/backward DFG traversals.
- The final Global DFG suite passed 116/116 before the final small telemetry/assertion edits; the focused CALLIND and indirect-tail-JMP tests passed after those edits. Mermaid validation passed for all 329 diagrams in 34 reports.
- No commit was requested or created. No whole-project build was run.
