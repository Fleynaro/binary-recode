# S3.11 External Alternatives in Virtual Dispatch

## Task Statement

Continue the Program Semantic Model roadmap after the S3.10 savepoint. Implement S3.11 from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: exercise a virtual-dispatch site with a known table target plus an external or corrupt alternative. Ensure the analyzer retains the known target without claiming an exhaustive Vehicle target set after an unknown overwrite. Add or strengthen canonical Low P-code and machine-data fixtures, semantic assertions, paired reports, and focused telemetry coverage as needed; fix any demonstrated defect; update documentation and the roadmap; and validate the affected targets without running the unrelated full-project suite.

## Execution Timeline

- 2026-10-18 14:26:00 UTC: Created this report after committing the S3.10 audit/savepoint as `8c58765b`; beginning S3.11 fixture and dispatch-resolution review.
- 2026-10-18: Reviewed existing writable-table, image-backed dispatch, and late MAY-target tests. They separately covered unknown-only tables and known candidates with a generic residual, but did not join a known vtable STORE and an unmapped external/corrupt vtable STORE before one CALLIND.
- 2026-10-18: Added `KnownTableAndExternalVptrAlternativeRemainOpen` to the existing target-overlay integration module. The test asserts one exact candidate, an unresolved external slot read, an explicit residual call frontier, receiver-field evidence, and a bounded build-span candidate count.
- 2026-10-18: The first focused build compiled, but the new test had no indirect-target fact because the initial symbolic receiver-relative memory fixture did not supply a resolver-supported address identity for the branch stores. Reworked the setup to use one exact active-vptr slot address while keeping the CALLIND receiver as RCX; both alternative reads then resolved into the expected partial target fact.
- 2026-10-18: Reviewed the generated Mermaid report and found a real renderer error: it connected image-read alternatives in list order and connected the last read to the candidate. Removed those unsupported edges so each image read links to its LOAD, candidates link independently to CALLIND, and the unknown remainder stays explicit.
- 2026-10-18: Full Class Recovery snapshot REWRITE passed, then full VERIFY passed. Inspected the new semantic/raw reports and the regenerated existing dispatch reports; the only changes to existing snapshots remove the misleading alternative-read/candidate edges. `git diff --check` passed. Committed S3.11; the next roadmap slice is now active.

## Implementation Details

The new integration fixture uses two branch-local stores to one exact active-vptr slot, then joins at a single vptr/table-slot LOAD chain. The known table is backed by a read-only image region and exact absolute relocation; the alternate table is deliberately unmapped. It asserts that the known method remains the sole installed candidate, both image reads remain in provenance, the external slot stays unresolved, `residual_unknown` remains open, the method retains its own +0x20/8 read, and the build span reports one known candidate. The paired reports are [the semantic model](../services/class-recovery/tests/reports/semantic_model/S3_11KnownTableAndExternalVptrAlternativeRemainOpen.md) and [the raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/S3_11KnownTableAndExternalVptrAlternativeRemainOpen.md).

The report generator change removes artificial ordering edges among alternative image reads and removes the unsupported edge from the last read to a candidate. It now links each image read only to its corresponding LOAD, candidate nodes directly to the CALLIND, and the residual node to the call. Twenty-three older semantic snapshots were regenerated to remove only those misleading edges; their machine facts and other report sections remain unchanged.

## Problems and Resolutions

The first fixture version used a symbolic `RCX + 0` vptr address; static dispatch produced no retained target row because the resolver could not use the branch stores as exact machine-address evidence. Changing the fixture to a fixed active-vptr slot allowed the intended two-path resolution and preserved the scope of this test. An early patch also used the wrong frontier type name and expected only one image read; contract inspection corrected it to `SemanticFrontier` and asserted both the known relocation and unresolved external slot.

## Validation

Validation completed:

- `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryStaticDispatchIntegration.KnownTableAndExternalVptrAlternativeRemainOpen` first compiled successfully but failed the GTest assertion because the symbolic fixture emitted no semantic target row. CTest reported the filtered test failed (0.07 s) and Mermaid validation passed (16.98 s); command wall time was 136.24 s.
- The same focused REWRITE command passed after switching the fixture to the exact active-vptr slot. CTest passed 2/2 entries: the filtered class-recovery executable (0.07 s) and Mermaid validator (14.33 s); command wall time was 23.34 s.
- `.\build.bat class_recovery --test --snapshot-mode=rewrite` passed all Class Recovery tests and Mermaid validation (CTest 2/2; executable 9.83 s, validator 16.12 s; command wall time approximately 110 s). This refreshed the new reports and all existing snapshots affected by the renderer correction.
- `.\build.bat class_recovery --test --snapshot-mode=verify` passed all Class Recovery tests and Mermaid validation (CTest 2/2; executable 9.10 s, validator 15.13 s; command wall time approximately 118 s).
- `git diff --check` passed. Manual report review confirmed the single known candidate, exact `ram:0x930008` relocation, unresolved `ram:0xfedc0008` read, two branch-local stores, open residual frontier, and absence of read-to-read or read-to-candidate edges.
- No Global DFG production code changed, so its standalone test suite was not rerun. Formatting and static-analysis wrappers were not run because repository instructions prohibit them unless requested.

## Performance and Process Reflection

Total elapsed wall time was approximately 14 minutes from report creation to final review. Investigation and manual report inspection took about 4 minutes; code, test, documentation, and snapshot edits took about 3 minutes; build/test execution and waits consumed about 6.5 minutes; remaining time was used for report review and diff checks. Four test/build commands ran: one failed fixture attempt (136.24 s), one focused pass (23.34 s), one full REWRITE (about 110 s), and one full VERIFY (about 118 s). The one failed GTest was a fixture-address modeling issue, not an environment or compiler failure. Changing the test's vptr slot to an exact active memory address made resolver behavior observable. The broad Class Recovery suite was appropriate after the shared Markdown report generator changed; the first focused run provided fast feedback before the snapshot rewrite. No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. A future similar task could save time by first checking which address forms the target evaluator supports before constructing a branch-joined memory fixture, and by reviewing the first generated Mermaid graph before expanding snapshot verification.

## Final Outcome

S3.11 is implemented, fully validated, and committed. A branch-joined known-table/external-table fixture proves that static resolution retains known evidence while preserving uncertainty. Paired reports are present, valid, and reviewed. The renderer no longer invents sequential dependencies between alternative image reads or an unsupported read-to-candidate relation; affected prior reports have been regenerated and verified. This closes S3.11. No Class Recovery production resolver change was required. Work has continued to the next roadmap slice.
