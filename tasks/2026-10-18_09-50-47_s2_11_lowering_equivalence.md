# S2.11 Lowering-Equivalent Field Observations

## Task Statement

Implement the S2.11 Program Semantic Model milestone for equivalent field observations produced by direct-call, indirect-call, and inlined lowering. Add focused positive and negative coverage proving that equivalent machine-level field evidence can be combined without inventing a virtual call for an inlined body or requiring dead fields to be observed. Keep the model's provenance and uncertainty explicit, add or update paired semantic-model and Global DFG Markdown reports where required by the design, update module/test/design documentation, run focused validation, and commit this milestone. The broader Program Semantic Model implementation remains active until all planned S2 and S3 gates pass.

## Execution Timeline

- 2026-10-18 09:50:47 UTC: Started S2.11 after committing the verified S2.10 savepoint `3995ff64`.
- Inspected the S2.11 acceptance row, existing Low-P-code field ownership, call-input context, and paired-report helpers. Kept this as an integration fixture in the existing virtual-family test module because the case needs one real vptr-backed indirect target.
- The first fixture version used an absolute pointer for the inline load. The focused test showed that this did not establish a symbolic field owner, and its unused load result had no forward traversal edge. Changed the inline path to use the function's saved RCX input and consume the value through RAX.
- Tightened the fixture so the outlined indirect call is reached through the object's exact vptr relocation and table slot, while the inline body still has no call operation. Added the declared-but-unread field as a negative oracle, and generated both paired reports.
- Added the S2.11 completion note to the design plan and the integration-test guide. Final Class Recovery REWRITE and VERIFY suites and their Mermaid report validation passed.
- Reviewed the generated source sketch against Low P-code and corrected it to show that both outlined call results are discarded while the inline field value is returned. Regenerated and reverified the paired reports after that correction.
- 2026-10-18 10:08:27 UTC: Completed final validation and review; the S2.11 savepoint passed the final gate.
- 2026-10-18 10:08:36 UTC: Committed the savepoint after final validation; total task duration through commit was approximately 17 minutes 49 seconds.

## Implementation Details

The fixture is implemented in [class_recovery_virtual_family_integration_tests.cppm](../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm). One caller performs an actual direct `CALL`, an image-backed vptr/slot `CALLIND`, then an inline `INT_ADD` plus `LOAD` based on its saved input pointer. The two outlined bodies and inline operation each yield a distinct must-strength field observation at byte offset `+0x10`, width 8. The report-only source sketch declares a field at `+0x18`, but no Low P-code reads it and the model contains no observation for it. Assertions require exactly the two real call boundaries, one candidate for the indirect target with residual unknown preserved, and no nominal-type or runtime-object equality from matching offsets.

Paired [semantic-model report](../services/class-recovery/tests/reports/semantic_model/S2_11DirectIndirectInlineFieldEquivalence.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/S2_11DirectIndirectInlineFieldEquivalence.md) show the field rows, exact vptr/table relocation route, source sketch, three backward/forward traversals, and explicit partial frontiers. The design milestone and test-guide entry are documented in [the plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) and [test README](../services/class-recovery/tests/README.md).

## Problems and Resolutions

The first focused test run failed on two fixture-level assumptions: an absolute constant base did not produce the intended inline field-owner evidence, and an unconsumed LOAD result left forward traversal with no consumer edge. Re-rooting the inline address at the saved ABI input and copying its result to RAX fixed both failures. The test was then refined from a generic static function-pointer table to an exact object-vptr-backed indirect call so that the one CALLIND is a legitimate virtual-dispatch-shaped machine route; its report still avoids claiming that this shape proves a C++ class. No service defect or environment failure remained.

## Validation

Validation history:

- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.EquivalentFieldEvidenceSurvivesDirectIndirectAndInlineLowering --snapshot-mode=rewrite`: first run failed the new case on the missing inline `+0x10` row and empty forward traversal; the Mermaid validator passed. Approximate total wall time was 90 seconds including the initial incremental compile.
- The focused command passed after routing inline access through the saved input and consuming the result; CTest ran the selected C++ case plus Mermaid validation in 14.21 seconds (command wall time 26.2 seconds).
- The focused REWRITE command passed again after changing the indirect route to a real object-vptr/table-slot dispatch; CTest completed in 11.93 seconds (command wall time 22.0 seconds).
- `services\class-recovery\build.bat --test --snapshot-mode=rewrite`: passed the complete Class Recovery suite (108 GoogleTests) and Mermaid validation. CTest took 20.85 seconds; C++ tests took 8.64 seconds and Mermaid validation 12.18 seconds.
- `services\class-recovery\build.bat --test --snapshot-mode=verify`: passed all 108 GoogleTests and Mermaid validation with unchanged snapshots. CTest took 48.01 seconds, including the C++ suite at 9.84 seconds and Mermaid validation at 37.40 seconds; switching snapshot cache mode triggered a full test-module rebuild.
- After correcting the source sketch to match the Low P-code's discarded call returns, `services\class-recovery\build.bat --test --snapshot-mode=rewrite` passed all 108 tests and Mermaid validation again; CTest took 24.39 seconds (C++ 10.62 seconds, Mermaid 13.64 seconds). Snapshot-mode reconfiguration and test-module rebuilding made command wall time approximately 105 seconds.
- Final `services\class-recovery\build.bat --test --snapshot-mode=verify` passed all 108 tests and Mermaid validation with no snapshot differences; CTest took 21.05 seconds (C++ 8.73 seconds, Mermaid 12.22 seconds). Snapshot-mode reconfiguration and test-module rebuilding made command wall time approximately 101 seconds.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_list_tests` counted 108 registered cases without rerunning them.
- `git diff --check`: the code/documentation diff had no whitespace errors. The staged check reports one extra blank line at EOF in the new generated raw Global DFG Markdown snapshot; this is generator output, and the paired snapshot plus Mermaid verification passes, so the golden report was kept byte-for-byte aligned with generation.

The full repository suite was intentionally not run; S2.11 changes only the Class Recovery integration fixture, report snapshots, and plan/test documentation.

## Performance and Process Reflection

The task took approximately 17 minutes 49 seconds wall-clock through commit (09:50:47–10:08:36 UTC). Estimated effort was 3 minutes inspecting the plan and report/test patterns, 5 minutes editing and refining the fixture, 2 minutes reviewing generated reports and updating documentation, and about 7 minutes 49 seconds in build, test, and Mermaid waits. The first full module rebuild exposed two fixture mistakes; focused build/test iterations took 22–26 seconds wall time. The final full REWRITE CTest run took 24.39 seconds and final VERIFY took 21.05 seconds. Both snapshot-mode switches caused CMake/Ninja to reconfigure and rebuild the test module, making the respective command wall times approximately 105 and 101 seconds; this cache behavior was the largest process cost. The 108-case executable and report-validator runs were focused to this service; unrelated project tests were skipped. There were no agents, parallel worktrees, rebases, blocked files, or duplicated edits. Starting with the inline pointer rooted in the ABI entry value and making the report sketch mirror the exact call-return usage would have avoided the failed iteration and one final report regeneration.

## Final Outcome

S2.11's direct/indirect/inlined field-evidence fixture, negative dead-field check, paired reports and documentation are complete. The full focused Class Recovery suite passes in both REWRITE and VERIFY modes, including Mermaid validation. The savepoint is committed. The overall Program Semantic Model objective remains active; S3 and subsequent mandatory stress/scale gates remain.
