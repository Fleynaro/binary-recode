# PSM Explicit Same-Type Constraint Flow

## Task Statement

Continue implementing the Program Semantic Model in the `global-isolated-dfg` worktree by allowing an explicit, supported type-equality constraint to transport compatible type alternatives and use requirements between occurrences. Preserve the distinction between type equality and runtime value identity: propagation must not create `ExactBits`, `SameObject`, or additional nominal equality. Keep hypothesis certainty, context, known machine width, and provenance conservative. Add positive and negative tests, update rule and snapshot compatibility when derived model facts change, keep generated report headers stable, and document the result in this execution report and the PSM plan.

## Execution Timeline

- 2026-11-05 09:07 UTC: Started this P5 continuation after reviewing the open constraint/type-flow requirements. The solver excluded `same_type` from its lower/upper type-use worklist, and user hypotheses could be applied after whole-program type-width scratch data had been released.
- 2026-11-05 23:39 UTC: Implemented durable occurrence-width persistence in existing node-index row padding, the replaceable type-evidence watermark, SameType solver eligibility, schema/ruleset identity changes, and positive/negative solver coverage. Expanded the service test to cover pointer-use/floating-use propagation and snapshot-reloaded overlay removal.
- 2026-11-05 23:40 UTC: An initial PowerShell invocation failed to resolve `build.bat` without a relative path. The retry found a missing `<cstddef>` include for compile-time `offsetof` checks; added the include in the global module fragment.
- 2026-11-06 00:01 UTC: A broader 17-test filter exposed a stale telemetry assertion in the pre-existing bit-range test: four legitimate range-qualified facts were produced (two reverse-projected lane requirements and two anchored logical lane views), while the test expected two. Updated the test to assert both the aggregate and logical-view counts.
- 2026-11-06 00:04 UTC: Re-ran the expanded filter successfully; Mermaid validation parsed 6,636 diagrams in 909 reports. Checked the four regenerated overlay reports for volatile identity/ruleset headers and ran `git diff --check`.

## Implementation Details

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm): `SemanticNodeIndexRow` stores `value_width_bits` in former tail padding, guarded by offset and size assertions so the row remains 64 bytes. `ProgramSemanticModel` stores a durable watermark for replaceable hypothesis-derived type evidence.
- [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm): build-time graph values and implicit ABI entry ports persist known machine widths. Applying hypotheses retracts prior overlay-derived type evidence using the watermark, applies the replacement hypotheses, reruns bounded propagation, and records the new watermark.
- [`services/class-recovery/src/semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm): explicit `same_type` rows are symmetric whole-value constraints only when both endpoint widths are equal and known. Lower alternatives and upper requirements propagate with the weakest certainty; incompatible contexts and unknown widths are rejected. No value-identity relation is synthesized.
- [`services/class-recovery/src/semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm): snapshot schema 57 persists widths and the evidence watermark; legacy schemas default missing data conservatively. Rule set 51 and model identity account for the new durable semantics.
- [`services/class-recovery/tests/class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm): tests cover width/context rejection, symmetric lower/upper propagation, telemetry, and range/logical-view distinctions.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm): the hypothesis test verifies bidirectional type-use flow, snapshot reload, overlay replacement/removal, and restoration of machine-only evidence.
- [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): the plan records this as a P5 increment; broader polymorphic field closure and the complete P5 gate remain open.

## Problems and Resolutions

- MSVC did not expose `offsetof` through `import std`; adding `<cstddef>` in the global module fragment resolved compilation without exporting the macro from the named module.
- PowerShell does not resolve a batch file in the current directory by bare name. The valid invocation is `./build.bat`.
- The expanded type-capability filter found a stale test expectation, not a solver defect. The existing attribute includes both partial machine-range facts and logical-view-anchored facts. The test now expects four aggregate facts and independently checks that two retain logical-view anchors.
- The complete Class Recovery suite was not run for this increment. The focused filter and full report Mermaid parser were used to validate the changed solver and report integrity without repeating the suite's long-running scale cases.

## Validation

- `./build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryTypeCapabilityConstraints.PropagatesTypeBoundsAcrossExplicitSameTypeOnlyWhenSound:ClassRecoveryHypothesisTest.ReplacesAndRemovesSameTypeAndFieldLayoutHypotheses` — focused SameType/hypothesis run passed after the snapshot-adapter correction (4 GoogleTests, plus the loader-identity CTest entry; the `class_recovery_tests` CTest executable passed).
- `./build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryTypeCapabilityConstraints.*:ClassRecoveryHypothesisTest.*:ClassRecoverySnapshotTest.DefaultsSchema54TypeEvidenceToWholeValue:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively` — final run passed 17 GoogleTests across type capability, hypothesis, and snapshot migration suites; both registered CTest entries passed.
- The preceding invocation of that expanded filter failed once on the stale range telemetry expectation (16/17 GoogleTests passed); the corrected rerun passed.
- `ctest --test-dir build --output-on-failure -R "^class_recovery_mermaid_validation$"` — passed in 85.18 seconds; parsed 6,636 Mermaid diagrams across 909 Markdown reports.
- A targeted search of the four regenerated hypothesis reports found no model-identity or ruleset-version headers.
- `git diff --check -- services/class-recovery/tests/class_recovery_type_capability_tests.cppm tasks/2026-11-05_09-07-00_psm_same_type_constraint_flow.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed; only Git line-ending normalization warnings were reported.

## Performance and Process Reflection

- Calendar elapsed time from the original task start to final validation was approximately 14 hours 57 minutes, across resumed work sessions. Active time was not instrumented; this continuation used roughly 20–25 minutes for investigation, correction, and report review.
- Measured command durations: initial shell-resolution failure 8.8 seconds; initial `offsetof` compile failure 25.1 seconds; the first broader test run 2.33 seconds; corrected build/test rerun approximately 31.6 seconds including module compilation; Mermaid validation 85.18 seconds. The GoogleTest work in the successful CTest run itself took 0.27 seconds; both CTest entries took 0.32 seconds total.
- One shell invocation retry and one compile retry were required. The broad filter was run twice because its first run found a stale telemetry expectation. The Mermaid validation was run once; its report-wide parse is intentionally retained as a final check after touching generated-report-adjacent functionality.
- No agents, parallel worktrees, rebases, or file conflicts were used. The overall suite was intentionally not repeated because the focused solver/migration checks and report parser directly cover this increment; scale-suite validation remains a separate plan gate.

## Final Outcome

- Explicit supported SameType constraints now transport compatible whole-value type-use bounds conservatively, including after snapshot reload and reversible client hypothesis updates. Width/context checks, confidence preservation, identity separation, persistence, and report stability have focused coverage.
- The prior range telemetry assertion was corrected to reflect the solver's existing logical-view accounting; the expanded focused suite and Mermaid validator pass.
- This completes only this P5 increment. SameType-based field-slot projection, broader polymorphic field closure, arbitrary recursive constraint solving, and the full P5/PSM acceptance gates remain open.
