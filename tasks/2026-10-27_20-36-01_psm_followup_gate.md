# Program Semantic Model Follow-up Execution Report

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service specified in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The complete objective includes required Global DFG extensions and public contracts, automatic whole-program analysis, context-sensitive data-flow aggregation, indirect-call discovery, compact durable fact storage, observability, and all planned unit, integration, and stress tests, including `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Inspect the current worktree and plan, select a concrete unmet requirement, implement it, and validate it with focused checks. Do not mark the overall objective complete while any required gate is missing or unverified.

## Execution Timeline

- 2026-10-27 20:36:01 UTC: Started a fresh continuation after the 10k representative-density query/reload regression passed REWRITE and VERIFY.
- 2026-10-27 20:38 UTC (approx.): Audited the regular-type-graph requirements and found that current recursive equation coverage only exercised a self-cycle, leaving the multi-member SCC case unasserted.
- 2026-10-27 20:40 UTC (approx.): Added a mutually recursive pointee-shape fixture and assertions for finite SCC closure, reciprocal dependency edges, field/source provenance, relation soundness, span attributes, and structured logs.
- 2026-10-27 20:43 UTC: Completed focused VERIFY builds, the regular-type-graph suite, and direct test execution; documented the regression and remaining overall gates.

## Implementation Details

- Added `mutually_recursive_pointer_shape_model()` and `ClassRecoveryRegularTypeGraph.ClosesMutuallyRecursivePointerConstraintComponent` in [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm). The model links two pointer-shaped constraint groups in a cycle and verifies that the query returns a finite graph with one two-member recursive equation SCC.
- Assertions check both dependency directions and their exact source/destination occurrence and field indexes; the test also verifies no unsound `SameType` or `ExactBits` relation is synthesized and checks the recursive-SCC count in OTel and structured lifecycle logs.
- This is a targeted P5 boundary regression. It does not claim that all regular-type graph requirements or the overall PSM plan are complete.

## Problems and Resolutions

- One command used a mistyped worktree path (`C:\RE\wt\wt\global-isolated-dfg\re`) and failed before touching files. Several early `rg` searches also defaulted to the main checkout and could not find the worktree-relative paths. Re-running with the correct explicit worktree path resolved both tooling issues; no code or test failure resulted.
- The current environment did not meet the 24 GiB available-commit preflight for the 200k-function density gate, so that stress tier was not run. This is an outstanding validation limitation, not a test pass.

## Validation

- `git diff --check -- services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm` — passed before the final assertion additions; a final whitespace check is recorded below.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ClosesMutuallyRecursivePointerConstraintComponent --snapshot-mode=VERIFY` — run twice; both CTest runs passed 2/2 entries. Build/test wall times were approximately 31.5 s and 41.8 s; selected GoogleTest duration was about 0.10 s each.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.* --snapshot-mode=VERIFY` — passed 2/2 CTest entries; Ninja reported no work, CTest took 1.53 s.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.*` — latest direct run passed 24/24 tests in 655 ms (the same direct command was run twice; the earlier run passed 24/24 in 1.123 s).
- The complete Class Recovery suite and the 200k/10M density tier were not run in this continuation. The former was unnecessary for this focused change; the latter remained gated by available commit memory.

## Performance and Process Reflection

Elapsed wall-clock time was about 7 minutes 40 seconds (start 20:36:01 UTC; final report update near 20:43:40 UTC). Investigation and implementation were performed in one short focused pass; the source edit itself was small compared with the two incremental build invocations (about 31.5 s and 41.8 s). The regular-graph CTest check took 1.53 s and the final direct 24-test run took 655 ms. The focused wrapper was repeated after strengthening assertions; no full suite was repeated. The 200k/10M tier was intentionally not launched because the host did not satisfy its explicit 24 GiB available-commit preflight. Time lost to tooling was under a minute: one invalid path and several searches from the default checkout were corrected by explicitly setting the worktree directory. No parallel agents, worktree conflicts, or duplicated implementation occurred. A similar follow-up could be faster by checking the active worktree path before the first command and selecting one narrow regression target before reading unrelated diff output.

## Final Outcome

The mutual-recursion SCC boundary is implemented and passes its focused validation. P5 still has broader acceptance gates, and the overall PSM objective remains in progress. The 200k-function/10M-operation density gate is still unverified because its memory preflight did not pass; no commit was requested or created in this continuation.
