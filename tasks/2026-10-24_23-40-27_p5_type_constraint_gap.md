# P5 Type-Constraint Gap Implementation

## Task Statement

Continue the active Program Semantic Model implementation by examining the still-open P5 type-constraint requirements, selecting a concrete missing behavior that advances the planned scalar, pointer, and recursive type model, implementing it with focused unit or integration coverage, and validating the affected feature. Preserve the full PSM objective; do not treat one passing increment as completion of P5 or of the overall plan.

## Execution Timeline

- 2026-10-24 23:40:27 UTC: Started after revalidating the active plan and worktree following a status-only turn.
- Confirmed the current Class Recovery test suite had passed in the latest recorded full verification; P5 remains unchecked in the plan despite several completed incremental behaviors.
- Began reading the P5 acceptance text and current type-constraint implementation to identify a bounded, genuinely missing rule.
- 2026-10-24 23:45 UTC: Found that guarded shared-field-slot constraints validated complete typed DNF contexts but did not check whether their predicates were sourced from the candidate owner. This allowed an unrelated local condition to qualify a field-type relation.
- Added a bounded owner-field-value membership index, required every guard disjunct to reference a same-function field content owned by the same view, and extended the synthetic regression with an unrelated-guard read/write pair.
- Updated the service and test README descriptions and added aggregate telemetry for owner-unrelated guard rejections.
- 2026-10-24 23:51 UTC: The focused production/test build completed and the exact guard-context regression passed.
- 2026-10-24 23:52 UTC: Audited snapshot versioning and found that the changed derivation semantics require rule-set v34. Bumped the current rule-set marker, retained backward compatibility for v33 and earlier, and updated current-version migration expectations; compact snapshot schema remains v52.
- 2026-10-25 00:02 UTC: Full Class Recovery rewrite run passed both CTest targets and refreshed the golden report outputs for the current model.
- 2026-10-25 00:10 UTC: Full Class Recovery verify run passed both CTest targets, confirming generated snapshots and reports are stable.

## Implementation Details

`derive_field_slot_type_constraints` now admits a typed guard only when every complete DNF route compares a value observed as field content in the same candidate owner view and function. This prevents unrelated conditions from being treated as object-type context and keeps sibling/disjunctive routes isolated. The check builds one temporary `(owner_group, content_occurrence)` index during the existing bounded field scan, sorts/deduplicates it, and releases it immediately after candidate filtering. At the two-million-row scan ceiling, the key payload is capped at 16 MiB before vector overhead. A new aggregate counter distinguishes these owner-unrelated guard rejections from malformed/incomplete guard rejections.

The synthetic guard-context test now includes an owned discriminator LOAD, a valid `type == 1` read/write pair, a separate `type == 2` sibling, and an unrelated local predicate guarding a second read/write pair. It checks only the valid route creates a type-assignability edge and that both unrelated rows are counted and rejected. The service and test module READMEs document the strengthened rule. Primary sources are [the PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), [type-constraint module](../services/class-recovery/src/semantic_type_constraints.cppm), and [type-capability integration tests](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm).

Because the new filter changes which derived semantic facts are admitted, the active rules identity is now `program-semantic-model.rules.v34`. v33 remains readable and is migrated through the existing compatibility path. The snapshot data schema did not change and remains v52. The current default rule-set marker lives in [the Class Recovery contract](../core/contracts/class_recovery.cppm); compatibility handling is in [the service](../services/class-recovery/src/class_recovery_service.cppm) and [snapshot codec](../services/class-recovery/src/semantic_snapshot_codec.cppm).

## Problems and Resolutions

The owner-subject check needs access to all field-content membership discovered in the same bounded pass. A temporary compact pair index was chosen instead of rescanning all fields for each guard predicate, avoiding quadratic work. Its worst-case payload is explicit and bounded by the existing two-million-row scan cap; the vector is released before later constraint generation.

## Validation

The following checks passed:

- Focused: `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.KeepsGuardedFieldSlotTypeUseWithinTheExactContext`; selected test passed (0.11 s). The incremental wrapper took 285.45 s, primarily due to C++ module recompilation.
- Golden regeneration: `services/class-recovery/build.bat --test --snapshot-mode=rewrite`; CTest 2/2 passed (`class_recovery_tests` 77.91 s, Mermaid report validation 104.52 s; total CTest 183.35 s). The first PowerShell invocation without `./` failed immediately because PowerShell did not resolve the current-directory batch file; rerunning as `./build.bat` succeeded.
- Golden verification: `services/class-recovery/build.bat --test --snapshot-mode=verify`; CTest 2/2 passed (`class_recovery_tests` 54.75 s, Mermaid report validation 26.63 s; total CTest 82.11 s).

The v34 migration assertions were compiled and exercised by the full test suite. The rewrite run regenerated reports before the verify run checked determinism. Full-project build/test was not run; the service-local target is the narrowest relevant validation.

## Performance and Process Reflection

The task began at 2026-10-24 23:40:27 UTC and this report was finalized at 2026-10-25 00:10 UTC (about 29 minutes 35 seconds total). Approximate activity split: 8 minutes locating and implementing the owner-guard gap, 4 minutes auditing snapshot compatibility and updating tests/docs, 12 minutes building and running rewrite/verify validation, and 5 minutes for result inspection and reporting. The focused build took 285.45 seconds; rewrite took about 7 minutes 39 seconds wall-clock with 183.35 seconds in CTest; verify took about 4 minutes 4 seconds wall-clock with 82.11 seconds in CTest. The full feature suite was deliberately run twice at the golden milestone—rewrite then verify—because model rule identity and reports change together. One initial wrapper call failed in 1.2 seconds due to PowerShell current-directory command resolution and was immediately retried with `./`; no code or environment failure occurred. The wrapper's repeated 30-second session yields were necessary because the command runner exposes a maximum 30-second wait, not because the command was polled to diagnose status. A future wrapper invocation via `cmd /c build.bat ...` or explicit `./build.bat` would avoid that trivial retry. No parallel agents or worktree conflicts occurred.

## Final Outcome

This P5 increment is implemented and validated: typed field-slot constraints now require owner-related predicates on every guard route, the semantic rules identity is v34 with v33 compatibility, and both full Class Recovery CTest targets pass in rewrite and verify modes. P5 as a whole remains open: pointer-target variance, general regular recursive type constraints, and interprocedural guarded polymorphic nested-field closure still need implementation and acceptance coverage. The overall PSM objective is not complete.
