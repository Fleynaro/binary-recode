# P5 Code-Pointer Type-Use Transfer

## Task Statement

Continue the active implementation goal for the Program Semantic Model described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The overall goal remains a complete, self-contained whole-program semantic index over Global DFG, with durable compact facts, contextual value and memory relationships, type constraints, observability, and the plan's required stress and regression tests.

This implementation increment fixes the P5 code-pointer type-use path: an indirect-call target is currently recorded as a code-pointer requirement with semantic width `0` (unspecified), and the generic transfer solver drops all zero-width evidence even when the value's machine storage width is known. Preserve the semantic width as unspecified while using the independently known storage width only to validate exact transfer ranges. Keep context, polarity, certainty, and provenance intact; add focused tests and telemetry; update the plan and module documentation; run focused Class Recovery validation. This increment does not itself close P5 or the overall plan.

The user also asked what “authoritative compact storage of facts” means. That term was clarified in the conversation: facts are normalized observations and derived relations with source/rule provenance, confidence, and compact references rather than copied graph payloads.

## Execution Timeline

- 2026-10-24 04:51 UTC — Confirmed the active isolated worktree is `C:\RE\wt\global-isolated-dfg\re` on `re/global-isolated-dfg`; inspected the P5 plan status and current pointer-capability/type-transfer contracts.
- 2026-10-24 04:52 UTC — Traced the P5 type-transfer solver and found that all seeds with `bit_width == 0` are rejected. Indirect-call targets are deliberately recorded as `code_pointer` with unspecified semantic width, so their code-pointer constraint cannot currently cross even an exact full-width transfer whose machine width is known.
- 2026-10-24 04:54 UTC — Changed the bounded solver state to keep semantic evidence width separate from machine transfer width, added polarity/negative-control/telemetry coverage, and advanced the rule vocabulary to v31 without changing snapshot schema v50.
- 2026-10-24 04:58 UTC — The focused Class Recovery build and filtered test passed; the selected GoogleTest was also run directly and passed 1/1.
- 2026-10-24 05:02 UTC — Full Class Recovery report rewrite passed both CTest targets; refreshed the reports to the current semantic-model rule identity.
- 2026-10-24 05:06 UTC — Full Class Recovery VERIFY passed both CTest targets, including Mermaid parsing of the generated and checked-in report trees. Final `git diff --check` returned exit 0.

## Implementation Details

The change keeps two widths separate in the solver state: the evidence's semantic width (still zero for an unsized code-pointer requirement) and the known machine transfer width used only to match exact complete-range relations. Data-pointer and scalar evidence with missing widths remain ineligible, and computed dependencies remain excluded. The solver emits one bounded `class_recovery.type_transfer_code_pointer_count` span attribute and matching structured-log field. The analyzer's default rule identity is now v31; v31 is accepted by existing relation/identity validation, and the historical schema migration test downgrades v31 through v30. The snapshot schema stays at v50 because no persisted row changed. Related files include:

- [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md)
- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm)
- [`services/class-recovery/src/semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm)
- [`services/class-recovery/tests/class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm)
- [`services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm)

The new solver test constructs compact model facts directly. It verifies an upper code-pointer requirement flows backward, a lower code-pointer alternative flows forward, evidence width stays zero, zero-width data-pointer evidence does not borrow the transfer width, computed dependencies are excluded, and no `same_type` relation is created. The existing indirect-call integration corpus continues to verify CALLIND target classification and report generation.

## Problems and Resolutions

- Full pointer target covariance/contravariance cannot be soundly implemented in this helper alone: occurrence-level use evidence has no explicit pointer-constructor target-constraint edge. The implementation was narrowed to the concrete unsized code-pointer transfer defect rather than claiming that read/write effect propagation solves variance. Pointer-target variance remains open in the overall plan.
- Three initial multi-file patch attempts were rejected because their expected context did not match the current files. The edits were split into smaller, exact-context patches; no partial source changes resulted from the rejected attempts.
- The worktree already contained changes from the broader active task. Those changes were preserved; no cleanup or revert was attempted.

## Validation

Validation performed:

- `cmd /c build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.PropagatesUnsizedCodePointerEvidenceAcrossExactTransfers --snapshot-mode=VERIFY` — PASS; filtered CTest target 1/1. The wrapper took about 144 seconds, mostly rebuilding MSVC C++ module BMI/object files after the shared contract changed.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryTypeCapabilityConstraints.PropagatesUnsizedCodePointerEvidenceAcrossExactTransfers` — PASS, 1 test in 3 ms.
- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE` — PASS, 2/2 CTest targets in 71.04 seconds total: GoogleTest 48.97 seconds and Mermaid validation 21.95 seconds. Wrapper wall time was about 123 seconds, including configuration and compilation.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY` — PASS, 2/2 CTest targets in 68.66 seconds total: GoogleTest 46.97 seconds and Mermaid validation 21.58 seconds. Wrapper wall time was about 153 seconds, including configuration and compilation.
- After rewrite, 152 of 153 semantic-model reports carry `program-semantic-model.rules.v31`; one historical v13 report remains intentionally versioned as v13. Mermaid validation parsed the report trees on both full runs. The final full `git diff --check` returned exit 0; Git emitted only its LF/CRLF normalization advisories.

## Performance and Process Reflection

Measured wall time from report creation at 04:51:09 UTC to final validation at approximately 05:07 UTC was 15 minutes 56 seconds. Estimated effort split: investigation 4 minutes, editing and documentation 3 minutes, builds/tests and their tool waits 7 minutes, and final report/diff inspection 2 minutes. Three Class Recovery build invocations were used: one filtered test, one full REWRITE, and one full VERIFY. The two full suite runs each performed approximately 70 seconds of CTest work; their remaining time was configuration/module compilation. The command runner yields after 30 seconds, so the three long commands required about 16 session continuations in total; this was imposed by the available runner rather than test instability. There were no parallel-agent or worktree conflicts. The focused test was run both through CTest and directly so its exact GoogleTest result was visible. A future increment can avoid rebuilding the aggregate test modules during unrelated edits by keeping contract changes batched and using the filtered target during iteration, then reserving one REWRITE and one VERIFY for the reporting boundary.

## Final Outcome

Completed this increment: unsized code-pointer evidence now propagates through exact known-width value transfers with polarity, certainty, context, and semantic width preserved; telemetry, tests, rule-version handling, docs, and report baselines are updated. Snapshot schema remains v50. The full Class Recovery suite and Mermaid report validation pass in both REWRITE and VERIFY modes.

Remaining risk and follow-up: this is not a complete P5 solver. Read/write pointer-target variance, full recursive constraint solving, interprocedural guarded polymorphic nested-field constraints, and the broader scalar/float/code/data pointer and same-shape/nested-closure P5 gate remain open. The new negative/positive solver test is fact-level; adding a dedicated low-P-code integration report for a copied CALLIND target would provide a stronger end-to-end fixture. The overall active implementation goal is still incomplete.
