# Class Recovery Integration Report Review

## Scope

Review the correctness of the class recovery reports [`InterproceduralClassRecovery.md`](../tests/reports/class_recovery/InterproceduralClassRecovery.md) and [`InterproceduralClassRecoveryGlobalDfg.md`](../tests/reports/class_recovery/InterproceduralClassRecoveryGlobalDfg.md), focusing on DFG/CFG formation, interprocedural traversal, field evidence and offsets, and consistency with the Low P-code fixture and its independent source-model oracle.

## Review Metadata

- **Date:** 2026-10-13
- **Reviewer:** Codex
- **Reviewed worktree/branch:** `global-isolated-dfg` / `re/global-isolated-dfg`
- **Reviewed commit:** `26d8d722 test(global-dfg): add reports for boundary integration cases`
- **Worktree state:** Clean at review start; only this review report and its task execution report were added during this review.
- **Assumptions:** The C++ source-model declarations and oracle fields are intended to describe the same object layouts represented by the fixture. The declarations contain no packing directives or explicit base-to-derived padding, so the offsets are assessed using the natural x64 layout implied by the reports.

## Inspected Material

- [`class_recovery_integration_tests.cppm`](../tests/class_recovery_integration_tests.cppm): Low P-code fixture builders, source-model string, manually declared `OracleField` expectations, traversal assertions, and golden verification.
- [`class_recovery.cppm`](../src/class_recovery.cppm): candidate evidence collection, address normalization, discriminator splitting, nested pointer grouping, and output sorting.
- Both generated golden reports: all class recovery field evidence and oracle rows; Entity/Actor CFG and Low P-code; representative traversal diagrams for guarded field values, RAX returns, the fifth stack pointer, indexed Camera access, and bounded recursion.
- Focused owning integration test and its exact golden comparison.

## Findings

Importance is scored from 1/10 (minor) to 10/10 (critical). The finding is a serious validation-oracle error; the inspected DFG offsets themselves agree with the fixture's Low P-code.

### High

#### CR-01 — Four derived-field offsets in the independent source oracle contradict the displayed C++ layouts — 9/10

- **Status (2026-10-13): Resolved.** The printable model now includes explicit reserved-byte arrays after each base subobject. A compiled typed layout oracle checks the four derived member offsets against the shared constants used by the Low P-code fixture and `OracleField`; test assertions also verify that the report text contains the corresponding padding declarations. The class recovery golden has been regenerated with only those declarations added. See [`class_recovery_integration_tests.cppm`](../tests/class_recovery_integration_tests.cppm#L32), [`InterproceduralClassRecovery.md`](../tests/reports/class_recovery/InterproceduralClassRecovery.md#L36), and the [CR-01 execution report](../../../tasks/2026-10-13_10-22-17_fix-class-recovery-layout-oracle.md).

- **Evidence:** The report's source-model declares `Entity` with an 8-byte ID, two 4-byte fields, and an 8-byte pointer at offset `0x10`; that base occupies `0x18` bytes. It declares `Vehicle : Entity`, `Ped : Entity`, `Player : Actor`, and `NPC : Actor` without any padding before their first new field ([source-model declarations](../tests/reports/class_recovery/InterproceduralClassRecovery.md#L29), [derived declarations](../tests/reports/class_recovery/InterproceduralClassRecovery.md#L36)). Under the un-packed x64 layout represented by this fixture, `Entity` and `Actor` end at `0x18`, so each first derived member begins at `0x18`.
- The manually populated oracle instead expects `Vehicle.vehicle_value` at `0x20`, `Ped.ped_value` at `0x24`, `Player.player_value` at `0x30`, and `NPC.npc_value` at `0x34` ([oracle rows](../tests/class_recovery_integration_tests.cppm#L1396)). The fixture emits those same displacements directly in Low P-code, and both reports correctly show those emitted addresses ([Entity accesses](../tests/reports/class_recovery/InterproceduralClassRecoveryGlobalDfg.md#L158), [Actor accesses](../tests/reports/class_recovery/InterproceduralClassRecoveryGlobalDfg.md#L644)). Thus the DFG accurately reflects its input, but the report's claimed source-layout comparison is inconsistent.
- The class report presents **18 / 18** oracle fields matched and **0** extra ranges ([summary](../tests/reports/class_recovery/InterproceduralClassRecovery.md#L14), [oracle comparison](../tests/reports/class_recovery/InterproceduralClassRecovery.md#L296)). The comparison uses manually duplicated `OracleField` constants, while the displayed declarations are only a separate raw string; it does not compile or derive offsets from those declarations ([source-model and oracle setup](../tests/class_recovery_integration_tests.cppm#L1333), [comparison loop](../tests/class_recovery_integration_tests.cppm#L1392)). The four values therefore match the fixture by construction, not the displayed class layouts.
- **Expected behavior:** Every `MATCH` in the class report should compare recovered byte offsets against the source model the report displays. With these declarations and natural x64 layout, the four first derived fields are at `0x18`; alternatively, if the Low P-code offsets are intentional, the source model must explicitly represent padding before those fields.
- **Actual behavior:** The report labels all four rows `MATCH` at offsets that the corresponding displayed declarations do not produce. `Vehicle`/`Ped` are shown as if they start after a `0x18`-byte base but their expected fields are placed later by `8`/`12` bytes. `Player`/`NPC` are displaced by `24`/`28` bytes. No reserved members or ABI annotations account for those gaps.
- **Impact:** The recovered machine facts are internally consistent, but the advertised source-model accuracy is overstated. Four of the 18 source-field checks can pass while disagreeing with the source declarations, weakening the main acceptance evidence for class recovery and potentially hiding a real field-layout regression.
- **Reproduction:** Add the declared base fields' sizes: `8 + 4 + 4 + 8 = 24 (0x18)`. With natural x64 alignment, each declared first derived member starts at byte `24`. Compare that with the four oracle constants `0x20`, `0x24`, `0x30`, and `0x34`; then run the focused test below. It passes because it compares the recovered offsets to those same manually entered constants.
- **Root cause:** The Low P-code builder, the `OracleField` array, and the printable source-model string encode the intended layout independently. The P-code and expected-offset constants were updated together, while the source declarations were not given matching padding and are never compiled or layout-checked.
- **Recommended fix:** Decide which layout is intended. If the displayed derived classes are intended to use ordinary inheritance, change their P-code accesses and oracle expectations to `0x18` and update any field-specific report assertions. If the current offsets are intentional, add explicit padding to the source model (`Vehicle`: 8 bytes, `Ped`: 12 bytes, `Player`: 24 bytes, `NPC`: 28 bytes after the base) and make the source sketch state these are layout-preserving reserved members. Add a check that ties the source layout to oracle offsets instead of relying on two independent hand-maintained representations.
- **Regression risks:** Correcting the oracle alone could make the existing test fail without changing DFG behavior; changing fixture offsets may alter variant field grouping or report goldens. Re-run the owning class recovery test and inspect the four variant rows and both golden reports after either resolution.
- **Relevant validation:** `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode` passed and confirmed the current generated reports exactly match their checked-in goldens. This verifies report determinism, not the source declarations' C++ layout; it does not invalidate this finding.

### Medium

- **No confirmed medium-severity findings.**

### Low

- **No confirmed low-severity correctness findings.**

### Critical

- **No confirmed critical-severity DFG, CFG, or traversal defect.**

## Verified Strengths

- The `entity_access_X` and `actor_access_X` Low P-code and their CFG diagrams agree on the two-stage discriminator branches; field evidence keeps the Vehicle/Ped and Player/NPC accesses under the corresponding guards.
- The reported root and nested accesses retain their distinct object paths. The `XXX.field_0x20` evidence is at nested path `root -> 0x10`, offset `0x20`, width 4; the analyzer links the matching shape observed under both parent families.
- The array report and its backward DFG traversal agree on `0x40 + index * 4`, with a 4-byte load/store element width. The other inspected explicit layouts (`XXX`, Camera, Configuration, Payload, and Node) agree with their displayed reserved ranges.
- The selected traversal direction and edges are supported by test assertions: the parameter slice crosses A→B→X, the RAX result crosses C→B→A without an artificial middle-function RAX copy, and the fifth pointer crosses caller STORE→CALL→callee LOAD. The ABI offsets shown (`RSP+0x20` before call and callee `RSP+0x28`) agree.
- Recursive return resolution is marked partial with `call_depth_or_cycle`; the test verifies that the explicit zero-counter alternative reaches a constant-zero definition. This is a correctly reported bound, not evidence that the recursive query completed exhaustively.

## Areas With No Findings

- DFG formation for the inspected discriminator, nested-pointer, array, stack-argument, and return-chain paths: no confirmed defect.
- CFG branches and local guard values for the Entity and Actor type cases: no confirmed defect.
- Interprocedural parameter, return, stack-input, and bounded-recursion paths: no confirmed direction or edge-logic defect in the paths checked.
- Critical severity: none confirmed.
- Medium severity: none confirmed.
- Low severity: none confirmed.

## Validation Performed

- Ran once: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode` — **passed**, CTest `1/1`, owning GoogleTest passed, and both class recovery golden comparisons passed.
- The command rebuilt the focused Global DFG targets and reconfigured the existing CMake build. End-to-end wall time was approximately **62 seconds**; CTest reported **0.47 seconds** total and the test case **0.09 seconds**.
- Manually calculated base and derived field positions from the displayed source declarations and compared those to the Low P-code rows, class oracle table, and recovered layout rows.
- Inspected the selected Mermaid traversal diagrams alongside corresponding assertions in the integration test. No independent full Mermaid renderer/parser was run in this review.
- Did not run the full Global DFG suite or project-wide tests; they were not necessary to review these two goldens.

## Unresolved Questions

- None for CR-01. The fixture intentionally represents padded layouts, and the displayed declarations now state those reserved ranges explicitly.

## Areas Not Inspected

- Runtime consumers outside `services/global_dfg` were not inspected.
- The review checked all class recovery memory-evidence/oracle rows and the selected interprocedural routes, but did not manually re-derive every SSA edge in every unrelated function section of the 3,600-line Global DFG report.
- The raw source-model snippet is still report text rather than a separately compiled translation unit. A compiled typed layout counterpart verifies the target ABI's member offsets, and assertions bind the snippet's four padding sizes and declaration names to that same fixture, but the report text is not itself compiled.

## Residual Risks

- Because source declarations and expected offsets are maintained separately, other source-model/oracle rows could drift in the same way. The checked non-derived layouts matched their explicitly declared reserved-byte offsets, but they are also not mechanically tied to compiled type layouts.
- The detailed Global DFG report is deterministic under the focused test. This does not establish ABI correctness for field expectations that the test models only as raw strings and constants.

## Follow-up Validation After CR-01 Fix

- Ran once after the fix: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode` — **passed**, CTest `1/1`; both class recovery golden comparisons passed.
- The first post-change run failed only on the expected class-report golden mismatch. The generated-versus-checked-in diff contained exactly the four reserved-byte declarations and their explanatory comments; the Low P-code and recovered evidence were unchanged. The class recovery golden was then updated and the same focused test passed.
- The follow-up added ABI-backed member-offset assertions for Vehicle (`0x20`), Ped (`0x24`), Player (`0x30`), and NPC (`0x34`), while sharing their padding/offset constants with fixture emission and oracle expectations.
