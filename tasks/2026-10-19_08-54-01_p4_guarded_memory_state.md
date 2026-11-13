# P4 Typed STORE Context Checkpoint

## Task Statement

Continue implementation of the Program Semantic Model in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` after the P3 checkpoint. For the next P4 slice, preserve the typed guard context of each reaching STORE source separately from the context of the later memory access; persist this reference durably with snapshot compatibility and validation; expose the distinction in the relevant stress report; add focused assertions, aggregate OpenTelemetry coverage, and documentation; run focused validation and the affected Class Recovery test suite; commit this checkpoint and continue the still-open P4 work. Do not claim that G07 or P4 is complete: general interprocedural guard projection, memory epochs/lifetimes, strong and weak update semantics, opaque-call clobbering, and broader fixture coverage remain required.

## Execution Timeline

- 2026-10-19 08:54:01 UTC — Started this P4 slice and created the execution report before implementation.
- Inspected the existing memory-state contract and builder. Access facts had typed context handles, while reaching STORE alternatives retained only a rendered guard string.
- Added a source-context handle to each memory alternative, attached local STORE contexts during fact construction, persisted it as schema 33, and validated its bounds and function scope.
- Added stress assertions for historical STORE guard provenance, malformed snapshot rejection, report rendering, and a bounded aggregate telemetry counter.
- Initial builds exposed an MSVC IFC output error and then test code referencing private report helpers; corrected the test to use local report formatting helpers. A subsequent assertion also exposed that source and access contexts may have different dense IDs; changed the oracle to verify the STORE context's function and typed predicate instead of requiring ID equality.
- Focused memory-epoch/packed VERIFY passed. The first unfiltered Class Recovery VERIFY then found three stale report snapshots. Reviewed all generated differences: state-related reports changed only because the model fingerprint now includes source-context references; the returned-pointer report gained the exact second CALLIND node and its known candidate plus residual-unknown frontier.
- Rewrote the reviewed report baselines, then ran full Class Recovery REWRITE and VERIFY successfully.
- Updated the P4 design-plan continuation and completed this report before checkpointing.

## Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) adds `SemanticMemoryStateAlternative::context_id`, using the existing max-`uint32_t` sentinel when no local source context is available. The access fact's `context_id` remains independent.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) indexes local, non-projected STORE contexts once per build, associates those handles with reaching alternatives, includes present handles in canonical model identity, and reports their aggregate count in the build span and structured completion log.
- [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) writes schema 33, reads schemas 2–33, defaults pre-33 alternatives to the unavailable sentinel, and rejects invalid or cross-function source handles.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) verifies the stored STORE route retains the earlier `kind == 1` guard, round-trips typed references, rejects an out-of-range context, renders a source-context report section, and checks the aggregate span attribute.
- Existing schema expectations and migration-helper documentation were updated in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), the integration test modules, and the Class Recovery READMEs.
- Reviewed regenerated reports under [reports](../services/class-recovery/tests/reports): memory-state report fingerprints changed as expected, and the returned-pointer DFG report now shows the second CALLIND's `ped_virtual_update` candidate and residual unknown target on that call node.
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this as partial typed STORE provenance only and leaves P4/G07 open.

## Problems and Resolutions

- The first parallel build stopped when MSVC could not open a test-module IFC output. A serialized retry progressed to compilation and exposed the actual test issue: helpers in the shared report module are not exported. Replaced those calls with small, documented local label and table-cell formatters.
- The first semantic assertion assumed the source STORE context ID must equal the later access's field context ID. The generated model correctly gives independently interned contexts separate handles. The test now checks each source handle's scope against its STORE function and checks the exact historical guard predicate.
- A malformed-snapshot test initially searched for the JSON property following `context` in the wrong order. Adjusted the marker to the canonical encoded property order.
- The first full VERIFY reported three failing test cases, all from stale Markdown snapshots rather than failed semantic assertions. Direct comparisons showed four changed fingerprints in the state scenarios and a reviewed CALLIND frontier improvement in one DFG report. Regenerated these baselines, then reran VERIFY successfully.
- Switching the CMake snapshot mode between REWRITE and VERIFY caused CMake reconfiguration and repeated serial module compilation. The final results were clean; this mode-switch cost is documented below.

## Validation

- `git diff --check` — passed before final checkpoint.
- Focused command:

  ```powershell
  $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test "--gtest_filter=ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate:ClassRecoveryPackedIntegration.ProjectsBigEndianRangesAndKeepsUnknownEndianUnresolved:ClassRecoveryPackedIntegration.ProjectsBigEndianScatteredReadAndWriteRanges" --snapshot-mode=verify
  ```

  It passed the three selected GoogleTests and Mermaid validation; CTest took 21.77 seconds and Mermaid validation parsed 4,319 diagrams across 595 Markdown reports.
- Full Class Recovery REWRITE:

  ```powershell
  $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=rewrite
  ```

  Passed: 145 GoogleTests across 36 suites plus Mermaid validation (4,319 diagrams in 595 reports). CTest took 32.76 seconds; the GoogleTest executable took 14.53 seconds and Mermaid validation 17.99 seconds.
- Full Class Recovery VERIFY:

  ```powershell
  $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=verify
  ```

  Passed: 145 GoogleTests across 36 suites plus Mermaid validation (4,319 diagrams in 595 reports). CTest took 29.42 seconds; the GoogleTest executable took 11.18 seconds and Mermaid validation 17.94 seconds.
- Earlier full VERIFY before rewriting reviewed baselines ran all 145 GoogleTests, with 142 passing and three report-comparison failures; Mermaid validation passed. The subsequent REWRITE and VERIFY are the final authoritative results.
- No full-project build or unrelated test suite was run; the changes are limited to Class Recovery contracts, persistence, telemetry, and reports.

## Performance and Process Reflection

- Total wall-clock duration was approximately 36 minutes from 08:54 UTC to the final checkpoint, including implementation, review, several focused attempts, and three full service validations.
- Estimated active investigation/review time: 9 minutes. Estimated editing/documentation time: 11 minutes. Build, test, and waiting time: approximately 13 minutes; the remainder was command/result inspection and report maintenance.
- The focused three-test VERIFY completed once successfully (21.77 seconds of CTest time). Focused REWRITE attempts were repeated while resolving compile and oracle issues; failed iterations took approximately 7–61 seconds each. One VERIFY invocation was interrupted while the build was active and returned no final result; its handle later disappeared, so it was not counted as validation.
- Full Class Recovery VERIFY ran twice: the first took 32.88 seconds and exposed stale snapshots; the final passed in 29.42 seconds. Full REWRITE ran once and passed in 32.76 seconds. The mode changes each caused about 60–90 seconds of serial compilation/reconfiguration outside the CTest durations.
- Setting `CMAKE_BUILD_PARALLEL_LEVEL=1` avoided recurring module-interface output conflicts and made the MSVC C++ module build stable. There were no agent, branch, or worktree conflicts.
- For future golden-report work, inspect generated diffs before rewriting, then run one REWRITE and one VERIFY at the appropriate milestone. Avoid alternating snapshot modes during intermediate edits because reconfiguration recompiles many module translation units.

## Final Outcome

- Completed this typed STORE-source-context checkpoint, including schema persistence, validation, bounded telemetry, stress coverage, report output, documentation, and full Class Recovery REWRITE/VERIFY.
- P4/G07 remains incomplete: source contexts currently refer to local STORE paths; guard substitution through caller bindings, general memory epoch/lifetime modeling, byte/bit strong and weak updates, alias-driven clobbers, unknown-call invalidation, and the remaining P4 fixture matrix are still required.
- The overall Program Semantic Model objective remains active. This checkpoint is committed; implementation should continue with the remaining P4 memory-state requirements afterward.
