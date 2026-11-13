# Add Integration DFG Traversal Diagrams

## Task Statement

Extend every Global DFG integration-test report with backward and forward traversals from one or more interesting data values (register, unique-space, or constant-space values). Origins may be in the middle of a data flow. Follow every branch and alternative returned by the service, including interprocedural entry bindings and return effects where modeled. Render each direction as a clear Mermaid graph in its own report section, without a node table in that traversal section. Give special attention to `TransitRegisterAcrossThreeFunctions.md`. Keep checks and generated Markdown in the existing integration-test golden workflow.

## Execution Timeline

- 2026-10-12 21:33:17 UTC - Started the task and created this report in the active worktree.
- Inspected the existing slice service, report generator, eight report-producing integration cases, and current Markdown baselines. The transit fixture exposed a gap: B had no persistent RCX entry node, so the returned path could omit the B call relay and could return edges whose endpoints were absent from the public node list.
- Extended the slice traversal for transit-only inputs in both directions, retained a concrete call-operation relay, closed result node lists over edge endpoints, and added assertions for A->B->C and C->B->A paths.
- Added the graph-only Mermaid report section and automatic origin selection, then selected explicit RCX origins for the transit case. Updated all eight checked-in report baselines after inspecting generated differences.
- Extended the Microsoft x64 fastcall fixture to observe the callee's XMM0 result in the caller. Added separate RSP and XMM1 origins so the report shows stack-address dependencies and a complete register-input-to-return traversal.
- 2026-10-12 22:27:00 UTC - Final focused tests, strict report/task-report structure checks, and `git diff --check` passed. Confirmed the execution report exists only in this active worktree.

## Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now retains a call operation as a visible relay for virtual/transit-only entry storage. Forward traversal checks effective callee input use before entering a virtual state; backward traversal follows matched call input bindings. Slice results include every returned edge endpoint, and the virtual relay participates in visited-state identity.
- [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) runs both service slice directions for every report origin. It labels function-local values and operations directly in Mermaid nodes, displays edge type, proof certainty, guard, and unresolved frontiers, highlights the origin, and emits no node table in `## DFG traversal`. It checks that the origin and all edge endpoints appear and verifies every incoming PHI/composition alternative for the selected merge values.
- [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm) supplies both ends of the three-function transit path and verifies call-argument edges in both traversal directions. The fastcall fixture now observes XMM0 after the call and supplies two origins: callee RSP and XMM1. XMM1 backward traversal reaches the caller's constant argument; forward traversal reaches the callee's XMM0 definition, the caller's call-effect value, and its continuation.
- Updated all eight golden reports in [tests/reports](../services/global_dfg/tests/reports/) and module test documentation in [tests/README.md](../services/global_dfg/tests/README.md) and [README.md](../services/global_dfg/README.md).

## Problems and Resolutions

- **Transit-only entries were not represented as concrete local values.** A backward or forward slice could lose the path through B, and edge endpoints could be missing from `nodes`. Added a function-qualified virtual state anchored to the relevant call operation and ensured every edge endpoint is included.
- **The first build failed on an incorrect `FunctionKey` member access.** Corrected the lookup to use the function entry field used by the contract; the focused target compiled afterward.
- **The early slice tests found the endpoint-closure bug as well as expected golden differences.** Fixed the node/edge contract before updating baselines; then inspected the A->B->C report graph and assertions.
- **The RSP traversal ends backward at the top-level caller entry.** The report marks it partial with `no_caller_for_implicit_entry` and shows the unresolved frontier rather than inventing a caller. Its forward diagram follows both stack-address paths and the resulting XMM0 return effect. The separate `resolve_call_input` table continues to show the proven stack STORE-to-LOAD values `0x55` and `0x66`.
- **A report-normalization inspection script initially flagged the transit report.** The comparator had stripped the newly expected forward-slice observation; correcting the comparator showed that the remaining report content was unchanged. This was a validation-script issue, not a product failure.
- **The task report was briefly misplaced in the main checkout during finalization.** A relative patch path targeted the main checkout. The file was moved to this active worktree and the misplaced copy was removed. The final check confirmed the required sections and that no duplicate remains.
- **Two early task-report validation attempts did not complete cleanly.** PowerShell continued after a missing-file error in the first attempt; the next attempt used a Windows path as a regular expression and rejected its backslashes. Re-ran the checks with terminating errors and literal path matching; the corrected validation passed.
- **Several intermediate golden comparisons failed after intentional graph, observation, or fixture changes.** Reviewed generated-versus-fixed output before copying baselines; the final report-specific and full service suites pass.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.*` - run eight times: initial compile failure (28.6 s); endpoint/golden failure while exercising new assertions (20.9 s); two expected golden mismatches (27.9 s, 20.7 s); pass after baseline update (3.65 s); expected mismatch after report wording change (25.2 s); pass after baseline refresh (8.1 s); final pass after the fastcall golden update (1.98 s). The eight report cases are checked against their complete generated Markdown.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.TransitRegisterAcrossThreeFunctions` - one run (27.7 s); the new traversal assertions passed, with only the then-stale golden comparison failing.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument` - two runs (11.215 s and 10.57 s); both reached the golden comparison after compiling and exercising assertions, and both mismatches were expected while the fixture/report origin set was being updated.
- `.\build.bat global_dfg --test` - three runs (21.6 s, 6.6 s, and 6.17 s); all passed. The final run log is [global-dfg-full-suite-final.log](../build/global-dfg-full-suite-final.log).
- A PowerShell structural check inspected all eight checked-in reports: each has one or more backward/forward pairs, exactly two Mermaid diagrams per origin, and no Markdown table separator in `## DFG traversal`. Results: 8/8 pass. A separate strict check confirmed all required task-report sections, no trailing whitespace, report/test count 8/8, no machine-specific paths in goldens, and the task report's active-worktree-only location.
- `git diff --check` - passed after final source and golden edits. Mermaid source was reviewed in the Transit and fastcall reports; a separate Mermaid renderer/parser was not run.
- No whole-project build/test, formatter, or static-analysis run was performed; validation stayed focused on the changed service and its reports.

## Performance and Process Reflection

- Total elapsed wall time: 53 min 43 s, from 2026-10-12 21:33:17 UTC through the final validation at 22:27:00 UTC.
- Estimated effort: about 18 min investigating/reviewing, 21 min editing source, tests, documentation, and goldens, 3 min 42 s in recorded build/test waits, and 11 min 1 s in final report review, location recovery, and process reporting. The effort split is estimated from the session timeline; the build/test duration is the sum of recorded command wall times.
- Validation commands: the report filter ran 8 times, the Transit-specific test once, the fastcall-specific test twice, and the focused full `global_dfg` test target 3 times. There was one compile retry, several expected golden mismatches during staged edits, one corrected inspection-script false positive, and two failed task-report validation attempts before the corrected checks passed. No environment/setup delay occurred.
- No parallel agents or worktrees were used, so there were no merge, rebase, or file ownership conflicts. The existing focused build configuration was reused.
- A similar change would be faster if the report generator had a small checked helper to validate graph-section structure and if generated-versus-golden review could compare the traversal subsection separately before the final complete-text golden check. The complete golden comparison remains necessary for acceptance.

## Final Outcome

- Completed backward and forward traversal checks and graph-only Mermaid sections for all eight Global DFG integration reports.
- Verified the three-function RCX transit path in both directions and the fastcall XMM1-to-XMM0 return path. The fastcall report also retains the stack `resolve_call_input` evidence and visualizes RSP-derived stack-address paths.
- Focused `global_dfg` tests and report structure checks pass. Remaining limitation: backward RSP provenance stops at the top-level caller entry and is explicitly shown as incomplete; Mermaid syntax was visually reviewed but not parsed by a separate renderer.
