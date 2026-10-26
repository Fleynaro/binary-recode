# PSM P5 Type-Constraint Coverage Increment

## Task Statement

Continue implementing the complete Program Semantic Model objective in the active worktree. Reinspect the PSM design plan and current implementation, identify the next unmet P5 type-constraint acceptance requirement after the owner-related guard fix, implement the selected behavior with regression coverage and required observability, and validate the focused Class Recovery feature. Preserve the full objective; this increment does not declare P5 or the overall plan complete.

## Execution Timeline

- 2026-10-25 00:10:59 UTC: Started by revalidating the active plan and current source after the previous P5 regression passed.
- The P5 plan and `derive_field_slot_type_constraints` showed that unguarded slots were only emitted when contributors came from distinct functions. Repeated local reads of the same owner-relative slot were excluded even when no exact current-memory relation connected their values.
- Added same-function unguarded slot compatibility as a MAY type relation, with source-operation supports, aggregate span/log telemetry, a polarity and non-identity synthetic regression, rule-set v35 migration handling, and synchronized service/test documentation plus the plan progress log.
- The focused test passed; the full Class Recovery snapshot REWRITE passed both CTest targets, and the subsequent VERIFY passed both targets including Mermaid validation.
- 2026-10-25 00:27:45 UTC: `git diff --check` was clean for the touched implementation, test, contract/version, documentation, and plan files.
- 2026-10-25 00:29:13 UTC: Corrected stale current-schema statements in both Class Recovery READMEs, updated the current type-capability test description, and reran `git diff --check` successfully.

## Implementation Details

The field-slot type pass now accepts repeated unguarded observations from the same function. If they share one exact owner group, byte offset, width, and packed-coordinate shape, the pass emits its existing provenance-backed MAY `compatible_type` relation. The lower-bound and upper-requirement worklist then combines interpretations without claiming that separate LOAD results have equal bits or nominal type. Guarded slots retain the existing rule: they must share one complete function-local route, every DNF route must test a value read from the same owner view, and cross-function guarded alternatives remain separate.

The pass summary now counts same-function unguarded slots, exposed on the existing aggregate span and lifecycle log. Rule-set identity advanced from v34 to v35 because the derived-fact set changed; snapshot schema remains v52. v34 and older rule sets remain recognized by the compatibility path. The regression lives in [the type-capability tests](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm); implementation is in [the type-constraint pass](../services/class-recovery/src/semantic_type_constraints.cppm). The model contract, snapshot/service compatibility, READMEs, and [PSM plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) were updated.

## Problems and Resolutions

No code, test, or environment failures occurred. Full wrapper runs rebuilt dependent C++ module test objects after rule-set and test changes; this was expected dependency recompilation. Full golden REWRITE and VERIFY were both needed because the new inference rule changes semantic model identities and the stored report snapshots.

## Validation

Validation passed:

- Focused: `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.RelatesRepeatedUnguardedFieldReadsWithinOneFunction` — 1/1 CTest target passed; the selected GoogleTest case took 0.07 s (CTest total 0.11 s). Wrapper wall time was about 3 minutes, mostly MSVC module recompilation.
- Full golden rewrite: `services/class-recovery/build.bat --test --snapshot-mode=rewrite` — 2/2 CTest targets passed; `class_recovery_tests` took 67.31 s and `class_recovery_mermaid_validation` took 62.17 s (CTest total 130.11 s). The report generator updated snapshots for the v35 semantic model.
- Full golden verification: `services/class-recovery/build.bat --test --snapshot-mode=verify` — 2/2 CTest targets passed; `class_recovery_tests` took 37.10 s and Mermaid validation took 19.13 s (CTest total 56.58 s).
- `git diff --check` over all files touched in this increment — clean.

Each command ran once. Full-project build/test was intentionally skipped; the module-local Class Recovery target covers the changed contract, service, tests, and reports.

## Performance and Process Reflection

The task took about 18 minutes 14 seconds, from 00:10:59 to 00:29:13 UTC. Approximately 13 minutes 30 seconds were spent in the three builds/test wrappers, 2 minutes in plan/source inspection and implementation, and about 2 minutes 45 seconds in final report review and documentation synchronization. The focused wrapper took about 3 minutes; rewrite and verify wrappers each took about 5 minutes 20 seconds, while their CTest portions were 130.11 and 56.58 seconds respectively. The three validation commands were each run once. The relatively long wrapper time came from C++ module dependency recompilation; selecting the exact GoogleTest case kept its execution under a tenth of a second. No retries, tool/environment failures, worktree conflicts, agent parallelism, or duplicated edits occurred. A similar narrow inference change should keep using a focused test first, then one full rewrite/verify pair only when the rule-set changes; no broader project build is justified here.

## Final Outcome

This P5 increment is implemented and validated. Two unguarded LOADs of the same exact field slot in one function now exchange lower alternatives and upper use requirements through a MAY `compatible_type` relation, preserve access provenance, and remain separate runtime values. The change has aggregate telemetry, a dedicated regression, v35 rule identity with v34 compatibility, synchronized documentation, and passing full Class Recovery rewrite/verify runs. P5 remains open: pointer-target covariance/contravariance, recursive constructor constraints, interprocedural guarded polymorphic nested-field closure, and the complete P5 gate still require implementation and validation. The overall PSM objective remains active.
