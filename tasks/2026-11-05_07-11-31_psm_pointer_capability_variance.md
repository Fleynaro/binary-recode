# PSM Pointer Capability Variance

## Task Statement

Continue the active Program Semantic Model implementation in the `global-isolated-dfg` worktree by addressing the next important open P5 type-solving requirement. Review the current pointer read/write capability constraints and polymorphic field-slot propagation against `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Implement the highest-value missing behavior without weakening conservative type/equality guarantees. Add focused positive and negative tests, update generated semantic and Global DFG reports when behavior changes, preserve stable report headers, and validate observability and snapshot compatibility. Keep the broader PSM objective active.

## Execution Timeline

- 2026-11-05 07:11:31 UTC: Started this P5 continuation after completing sparse interprocedural type-view propagation. The isolated 200,000-function acceptance test passes; the full class-recovery test target previously exceeded its configured 1,500-second timeout.
- 2026-11-05 07:11–07:17 UTC: Reviewed P5 variance requirements, the directed field-slot constraint solver, regular type-shape closure, existing capability tests, and telemetry. Confirmed read covariance/write contravariance already exist, but the tests covered only a covariant parent with a contravariant nested member. Added the opposite-parent composition cases and separate read/write variance counters for spans and structured logs.
- 2026-11-05 07:19–07:22 UTC: Ran the focused `ComposesNestedPointerVarianceThroughContravariantParent` VERIFY build. Compilation succeeded; the first CTest run caught an incorrect expected counter for the double-write case. Corrected the assertion after confirming the graph had the intended reversed field endpoints.
- 2026-11-05 07:22–07:24 UTC: Re-ran focused VERIFY successfully, then ran the six-case variance and recursive-constraint filter. Updated the plan and module/test READMEs, ran scoped `git diff --check`, and removed temporary build logs.

## Implementation Details

- [semantic_regular_type_graph.cppm](../services/class-recovery/src/semantic_regular_type_graph.cppm) now reports separate counts for read-covariant and write-contravariant regular type constraints in the query span and structured summary log. The total remains the existing public graph count; no durable facts or snapshot schema changed.
- [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) adds `ComposesNestedPointerVarianceThroughContravariantParent`. It checks nested read preserves an already-reversed parent direction, nested write reverses that direction again, exact source/destination object views and field observations remain paired, and both query results stay complete.
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this P5 increment and explicitly leaves nominal mutability, arbitrary subtype conflict solving, and full polymorphic/recursive gates open.

## Problems and Resolutions

- The plan's open pointer-capability variance checkbox overstated the implementation gap: the query layer already emitted directional constraints, recursive shape closure, context filtering, and mixed read/write constraints. The notable missing validation was composing nested variance under a contravariant parent, and the query telemetry did not distinguish the two directions. Added the regression and counters; broader type solving remains a limitation rather than being marked complete.

## Validation

- `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryRegularTypeGraph.ComposesNestedPointerVarianceThroughContravariantParent`: first build/test attempt rebuilt 38 objects and failed one test assertion after 181 seconds. The implementation and graph-direction checks passed; the test had an incorrect telemetry expectation (`read=2, write=0`) for a case that correctly emitted `read=0, write=2`. The second registered loader-identity test passed.
- Repeated the same focused VERIFY after correcting that expected count: build/test passed both registered CTest targets in 22.3 seconds.
- Ran the related filter containing `ProjectsPointerSlotCovarianceAndContravarianceSeparately`, `KeepsPointerVarianceContextualAndBudgeted`, `PreservesContravarianceInNestedPointerFieldConstraint`, `ComposesNestedPointerVarianceThroughContravariantParent`, `RecursivelyDecomposesPointerFieldsWithCompleteProvenance`, and `ClosesMutuallyRecursivePointerConstraintComponent`: both registered CTest targets passed; incremental build reported no work; elapsed 2.2 seconds.
- `git diff --check` passed with no whitespace errors. Git printed its usual LF-to-CRLF working-copy notices for the already-modified worktree.
- No generated reports or snapshots changed: the new direction-composition fixture is a synthetic regular-type-graph constraint test, not a Low-P-code report scenario, and this telemetry addition changes no persisted fact or report contract.

## Performance and Process Reflection

- Total wall-clock duration was approximately 12 minutes 44 seconds (07:11:31–07:24:15 UTC). Investigation, edits, and documentation took about 9 minutes; the first clean rebuild took about 3 minutes, the incremental retry 22.3 seconds, and the related regression filter 2.2 seconds. The initial failing CTest itself took 0.08 seconds; it was a test expectation error, not a compiler or service failure. No agents, parallel-worktree conflicts, or duplicated edits occurred. A focused test set was used because only regular type-shape variance telemetry and its closure boundary changed; the previously recorded full-suite attempt exceeded the 1,500-second per-test timeout and was not repeated. Temporary command-output logs were removed after recording the exact commands and results here.

## Final Outcome

- Added and validated nested pointer variance composition coverage and directional telemetry. No snapshot migration or report rewrite was needed. The complete PSM plan remains the active objective; P5's broader polymorphic/recursive solver gate and P2/P10/P12/L11 remain incomplete.
