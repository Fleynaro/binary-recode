# Program Semantic Model Continuation Execution Report

## Task Statement

Continue the complete Program Semantic Model and class-recovery objective in the `global-isolated-dfg` worktree. Use the current design plan and repository state as the authority, identify the highest-impact incomplete required capability, and make concrete implementation progress with focused tests and validation. Preserve the full objective: required Global DFG extensions, public contracts and service behavior, observability, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, and stress coverage must ultimately be complete. Do not claim that this continuation slice completes the overall goal.

## Execution Timeline

- 2026-11-02 08:25:14 UTC: Confirmed the requested worktree and branch `re/global-isolated-dfg` at commit `48b271b4`; created this report before investigation.
- After auditing the remaining plan and implementation, selected a focused P5 gap: safely rebasing a narrow subset of unsigned ordered scalar guards through constant affine expressions across call-only relays.
- Implemented rule-set v47, its compatibility gates, observability, tests, and documentation. Several focused build/test iterations exposed and fixed helper scope, test storage lookup, lambda capture, and normalized constant-key mismatches.
- 2026-11-02 08:57:28 UTC: Started the full class-recovery snapshot rewrite and CTest validation. The 200,000-function inventory stage was resource intensive; it completed successfully.
- 2026-11-02 09:18:48 UTC (approximately): Full CTest command completed successfully (3/3 targets; 1,280.46 seconds total).
- 2026-11-02 09:19:21 UTC: `git diff --check` passed. This report records the final validation and remaining scope; the overall Program Semantic Model goal remains active.

## Implementation Details

- Added a conservative no-wrap subset for unsigned ordered guard rebasing in [semantic_type_constraints.cppm](../services/class-recovery/src/semantic_type_constraints.cppm). For example, a callee guard `x + d < c` can be compared against a caller guard on `x < c - d` when the adjusted bound is representable. The implementation deliberately leaves potentially wrapped alternatives unresolved and does not merge computed values as exact aliases.
- Ordinary constants participating in this unsigned ordered subset now use width-qualified numeric keys so an adjusted callee bound can match the equivalent caller literal.
- Added the rebasing counter to the analysis summary, OpenTelemetry span attributes, and structured logs. Advanced the default rule vocabulary to `program-semantic-model.rules.v47` in [class_recovery.cppm](../core/contracts/class_recovery.cppm), and updated snapshot/service compatibility handling in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) and [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm).
- Added positive, weaker-guard, no-wrap-boundary, and underflow-boundary coverage in [class_recovery_type_capability_tests.cppm](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm). The fixtures exercise two call hops, backward/forward DFG origins, relation strength/provenance, and telemetry/log assertions. Updated the default-rule snapshot checks and migration fixtures in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) and [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm).
- Updated [the class-recovery module README](../services/class-recovery/src/README.md) and [the Program Semantic Model design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Full snapshot rewrite regenerated the existing golden reports for rule set v47 and added focused paired reports:
  - [Unsigned range guard / Global DFG](../services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay.md)
  - [Unsigned range guard / semantic model](../services/class-recovery/tests/reports/semantic_model/ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay.md)
  - [Subtractive lower-bound guard / Global DFG](../services/class-recovery/tests/reports/global_dfg/interprocedural/SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay.md)
  - [Subtractive lower-bound guard / semantic model](../services/class-recovery/tests/reports/semantic_model/SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay.md)

## Problems and Resolutions

- Initial compilation found the numeric-constant helper was scoped inside the equality-only path. The ordered-guard path now constructs its width-qualified key in its own scope.
- A test compared a graph operation identity with a storage location. The fixture now looks up the operation's output value and asserts against the proper identity type.
- A local matcher needed to capture fixture state; its lambda now captures by reference.
- The first runtime assertion showed that the rebased callee literal used a numeric key while an ordinary caller literal retained an identity key. Canonicalizing eligible unsigned scalar literals by width and bit pattern fixed the mismatch.
- Full validation temporarily reduced free disk and system memory during the 200,000-function inventory test. The test completed, its process released the high-water working set, and free disk returned to approximately 12 GB. No temporary spill or project data was deleted while the test was running.
- `git diff --check` emitted Git line-ending conversion warnings for files under the repository's current `autocrlf` configuration, but exited successfully with no whitespace errors.

## Validation

- Focused command, run through multiple development iterations; the final focused run passed both new integration cases:
  ```powershell
  .\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.Rebases*Unsigned*AcrossCallOnlyRelay --snapshot-mode=REWRITE
  ```
- Full report rewrite and required validation:
  ```powershell
  .\build.bat class_recovery --test --snapshot-mode=REWRITE
  ```
  Result: build succeeded; all three CTest targets passed. `class_recovery_tests` passed in 1,206.55 seconds, loader identity tests passed, and `class_recovery_mermaid_validation` passed in 73.88 seconds. CTest reported 1,280.46 seconds total. This includes the 200,000-function inventory test.
- `git diff --check`: passed.
- The full rewrite changed 371 tracked files (source, plan, and regenerated golden reports) and produced four new checked-in test reports. The report parser target validated the generated Mermaid diagrams.

## Performance and Process Reflection

- Total wall-clock duration from report creation through final validation: approximately 54 minutes (08:25:14–09:19:21 UTC).
- Measured validation wait: 1,280.46 seconds for the full CTest run; the heaviest executable took 1,206.55 seconds, and Mermaid validation took 73.88 seconds. The final focused run took about 37 seconds. Development also used six focused build/test attempts: three compile-time corrections, one runtime key mismatch, one passing single-case check, and the final two-case pass. Earlier incremental build waits were roughly 10–275 seconds each; those values are estimates from command-session timing.
- Investigation, code edits, and report review were interleaved with builds; they were not separately timed. Most elapsed time was spent waiting for the full stress-enabled validation. Running the focused tests first gave fast feedback and prevented debugging through another full rewrite.
- The full test command was run once for the final snapshot rewrite because the golden report set needed consistent v47 regeneration and the Mermaid validator checks all generated reports. It was resource intensive, so it was not repeated after passing. At peak, the 200,000-function stage used about 4 GB of process memory; free disk temporarily fell from roughly 19.6 GB to 11.8 GB and recovered to roughly 12.1 GB after completion.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. For a similar change, first verify and stabilize the narrow rule semantics with focused tests, then schedule the full snapshot rewrite once; avoid unrelated broad report rewrites in the same iteration.

## Final Outcome

- This continuation slice adds and validates v47's sufficient no-wrap unsigned ordered-guard rebasing across call-only relays, including regression tests, observability, documentation, compatibility handling, and regenerated reports.
- The focused tests, full class-recovery CTest set, Mermaid validation, and whitespace check pass.
- The complete Program Semantic Model design plan is not complete. Remaining design-plan milestones and any required Global DFG, service, contract, indexing, and stress work outside this slice remain open; this report does not mark the overall goal complete.
