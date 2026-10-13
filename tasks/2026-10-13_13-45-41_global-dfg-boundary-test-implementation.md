# Global DFG Boundary Test Implementation

## Task Statement

Implement all ten boundary integration tests proposed in [`BOUNDARY_INTEGRATION_TEST_PLAN.md`](../services/global_dfg/tests/BOUNDARY_INTEGRATION_TEST_PLAN.md): eight Global DFG service scenarios and two class-recovery scenarios. Build every fixture only from Low P-code and decoded flow, assert semantic and traversal behavior, and automatically generate reviewed Markdown reports in the existing report style. Inspect generated reports for parsing, data-flow, control-flow, traversal, and field-layout errors; fix code defects revealed by the tests. Finish with the complete focused Global DFG suite passing and deterministic report snapshots verified.

## Execution Timeline

- 2026-10-13 13:45:41 UTC — Began in the dedicated `global-isolated-dfg` worktree. Reviewed the ten-case plan, current integration-test patterns, report writers, CMake wiring, and worktree status.
- 2026-10-13 13:56 UTC — Added eight ordinary Global DFG boundary fixtures and two class-recovery fixtures in separate C++ module files. Added semantic assertions, traversal origins, telemetry checks where relevant, and report calls. Wired the shared snapshot policy into CMake, report generation, and `build.bat`; documented the test workflow.
- 2026-10-13 14:00–14:35 UTC (approx.) — Iterated on compile and resolver failures across the boundary cases. Fixed reachability filtering for callee exits, caller memory substitution for pointer STOREs, partial-register and preserved-register compositions, stack frame aliases, traversal provenance across repeated callsites, and bounded loop effects. Refreshed generated reports only after comparing changed graphs with fixture Low P-code.
- 2026-10-13 14:35–14:45 UTC (approx.) — Validated report Mermaid syntax. The first parser setup lacked the browser DOM expected by Mermaid; installed the validation-only `jsdom` package under ignored `build/` and successfully parsed all generated diagrams.
- 2026-10-13 14:47 UTC — Reviewed BT08's report and found the call-input row referenced the arithmetic result instead of the actual fifth-argument `LOAD`. Corrected the observation to name callee `O2 LOAD`, and added explicit traversal-edge assertions for caller STORE → normal CALL → tail boundary → callee LOAD.
- 2026-10-13 14:50 UTC — Report review found class recovery flattened `p->link->field_0x50` into `p` after an earlier `p->link = p` had been overwritten by `p->link = q`. Updated recovery to retain a nested layout when a pointer-width field also has a non-self stored value. Added assertions that `+0x50` belongs to the nested layout and `+0x28` links to it. Reformatted source-oracle declarations for readable reports.
- 2026-10-13 14:51–14:55 UTC — Ran the complete suite in VERIFY to identify all stale snapshots, reviewed the changed portions, and rewrote the reviewed baselines. Changes to existing reports were limited to traversal state/reason updates and the removal/addition of memory edges supported by the new resolver behavior.
- 2026-10-13 14:57 UTC — Re-ran the full focused suite in VERIFY, validated all generated Mermaid diagrams, and confirmed snapshot mode was VERIFY.
- 2026-10-13 14:59 UTC — Removed a trailing whitespace-only typo in the new recovery test, reran all 114 focused tests in VERIFY, and repeated final diff/whitespace checks.

## Implementation Details

- Added eight Low P-code Global DFG tests in [`global_dfg_boundary_integration_tests.cppm`](../services/global_dfg/tests/global_dfg_boundary_integration_tests.cppm): repeated callsite isolation, unreachable exits, output-parameter aliasing, conditional RAX preservation, partial AL writes, reused RBP-based fifth-argument slots, adjustor tail thunks, and loop-carried callee memory effects.
- Added two class-recovery tests in [`class_recovery_boundary_integration_tests.cppm`](../services/global_dfg/tests/class_recovery_boundary_integration_tests.cppm): an overwritten self-link and incompatible child layouts returned by a shared opaque allocator. Both create an ordinary Global DFG report and a separate source-oracle/layout report.
- Added [`tests/report_snapshots.cppm`](../tests/report_snapshots.cppm) and connected it through root and feature CMake configuration. Report generation writes under `build/test-reports/global_dfg`; VERIFY compares full Markdown to snapshots under `services/global_dfg/tests/reports`. `build.bat` and its cache check now support `--snapshot-mode=verify|rewrite`.
- Updated [`global_dfg_report_generator.cppm`](../services/global_dfg/tests/global_dfg_report_generator.cppm) and [`class_recovery_integration_tests.cppm`](../services/global_dfg/tests/class_recovery_integration_tests.cppm) to use the shared snapshot workflow. Updated the feature [`README.md`](../services/global_dfg/tests/README.md).
- Fixed Global DFG service behavior exposed during fixture development in [`global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) and graph facts in [`global_dfg_builder.cppm`](../services/global_dfg/src/global_dfg_builder.cppm). The fixes cover reachable callee exits, exact caller-memory provenance and kills, path-specific preserved register bits, signed stack-frame coordinates and RBP aliases, return and argument relay traversal, tail-call stack-frame rules, and explicit uncertainty at unknown memory frontiers.
- Fixed class-recovery self-pointer aggregation in [`class_recovery.cppm`](../services/global_dfg/src/class_recovery.cppm). An observed non-self value stored in a pointer-width field now prevents an earlier self assignment from retyping every later dereference as the root object. The recovered parent field can link to an independently aggregated nested layout.
- Added twelve report snapshots for the ten boundary cases (BT04 and BT09 each have an ordinary DFG report and a recovery report). Updated six existing snapshots where reviewed traversal summaries or edges changed. The reports keep call graphs at the beginning and traversal diagrams at the end.

## Problems and Resolutions

- Initial implementation exposed semantic assertion failures in the new fixtures. These were code issues, not environment failures; resolver, builder, and recovery fixes were applied and the complete suite now passes.
- BT08 initially rendered “Callee operation has no LOAD access record” because the report observation pointed at `INT_ADD` instead of the fifth-slot `LOAD`. It now selects the stack `LOAD` at entry offset `0x28`; a direct backward-slice assertion protects each edge in the caller-A / thunk-B / target-C route.
- BT04's raw field evidence retained pointer chain `+0x28`, but the aggregate layout still flattened `+0x50` into the root because it reused historical self-pointer assignments. A non-self store now blocks that unsupported rebasing; the generated report shows a separate nested target and the parent `+0x28` pointer link.
- Snapshot VERIFY runs before the reviewed baselines were refreshed reported six Markdown mismatches while all other semantic assertions passed. Diff inspection showed expected changes: corrected BT08 LOAD identity, nested BT04 layout, updated traversal counts/frontiers, and reviewed memory edges. Snapshots were rewritten once and then verified successfully.
- The first Mermaid validation attempt failed during setup because Mermaid's DOMPurify integration had no DOM. Added ignored build-local `jsdom` for the parser harness; no project dependency or tracked validation package was added. Subsequent parsing passed.

## Validation

- `build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgBoundaryIntegration.TailAdjustorThunkPreservesArgumentsAndReturnFrame` — run twice, 1 test each, about 35.6 s (first compile) and 7.5 s. Traversal assertions passed; the expected pre-refresh snapshot comparison was the only failure.
- `build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgBoundaryIntegration.*:GlobalDfgClassRecoveryBoundary.*` — 15 tests, 14 passed, 1 expected stale snapshot comparison, about 1.8 s. All semantic/traversal assertions passed.
- `build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgClassRecoveryBoundary.OverwrittenSelfLinkKeepsDistinctObjectProvenance` — 1 test, recovery and layout assertions passed, expected stale report snapshot only, about 18.8 s including compilation.
- `build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=*ClassRecovery*` — 3 tests, one passed and two reached only stale report snapshot comparisons, about 18.8 s. Recovery assertions passed; the complete final suite later verified these reports.
- Full `build.bat global_dfg --test --snapshot-mode=verify` before refreshing reviewed snapshots — 114 tests: 108 passed and 6 reported snapshot differences, about 6.3 s. No semantic assertion failed. The six diffs were reviewed before baseline updates.
- Full `build.bat global_dfg --test --snapshot-mode=rewrite` — 114 tests passed; generated reviewed reports and snapshots, about 38.2 s including CMake mode reconfiguration and compilation. The test target itself took about 4.25 s.
- Final full `build.bat global_dfg --test --snapshot-mode=verify` — 114 tests passed; CMake mode reconfiguration and compilation took about 36.7 s, with the test target taking about 4.49 s.
- Final post-review `build.bat global_dfg --test --snapshot-mode=verify` — rerun after a whitespace-only test-source cleanup; 114 tests passed, command took about 11.2 s and the test target took 4.07 s.
- `node build/.mermaid-validation/validate.mjs` — final pass: 318 Mermaid diagrams across 33 generated reports parsed; fences were balanced. The parser also passed before final regeneration (316 diagrams, 33 reports; about 3.8 s each run).
- `git diff --check` — passed. `build/CMakeCache.txt` confirms `RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY`. Reviewed snapshot and generated-report inventories; the single older `MicrosoftX64FastcallSixArgumentsMapRegistersAndStack.md` snapshot has no corresponding generated report in this test run and predates this work.
- No full-project build/test, formatter, or static analysis was run; validation was limited to the affected Global DFG target as required by the repository instructions.

## Performance and Process Reflection

- Total wall-clock duration was approximately 74 minutes, from 13:45:41 to 14:59:16 UTC. Exact editing/investigation time was not instrumented; estimated allocation is about 20 minutes editing, 46 minutes source/report investigation, 6 minutes builds/tests, and 2 minutes tool/setup overhead. These categories are approximate and sum to the wall-clock duration.
- The full suite ran three times at the final milestone: one VERIFY to expose diffs, one REWRITE after review, and one final VERIFY. This was justified by snapshot correctness; focused filtered runs were used while fixing BT08 and class recovery.
- The million-node scale test takes roughly 4.4 seconds inside the suite. The full feature test run was reserved for the final milestone instead of being repeated after each edit.
- Validation tooling spent about 20–25 seconds setting up the local Mermaid DOM harness after the initial parser setup failure. Build mode changes between VERIFY and REWRITE caused CMake/vcpkg reconfiguration and added about 30 seconds each; this was necessary to exercise the shared snapshot policy.
- No parallel agents or competing worktrees were used, and no file conflicts occurred. A faster similar task would start with the focused cases, enable the Mermaid DOM harness before the first visual review, and defer the two full-suite runs to the final snapshot review/rewrite/verification milestone.

## Final Outcome

- All ten planned boundary tests are implemented with Low P-code input, semantic assertions, and checked-in auto-generated reports. Both class-recovery cases also emit independent oracle and recovered-layout reports.
- The reports were reviewed for call/stack source identity, reachable exits, memory alias behavior, traversal routes and frontiers, nested pointer ownership, and Mermaid parsing. The report review exposed and fixed the BT08 observation mismatch and the BT04 self-link aggregation bug.
- All 114 tests in the focused Global DFG test target pass in final VERIFY mode; all 318 generated Mermaid diagrams parse successfully. The final source-only whitespace cleanup was followed by another complete VERIFY run.
- Remaining work: none for the ten-case plan. Broader ABI and control-flow combinations remain future coverage opportunities listed in the boundary plan.
