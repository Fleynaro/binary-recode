# S2.8 Shared Virtual Base Through Signed Vbtable Entries

## Task Statement

Complete S2.8 from the Program Semantic Model plan. Verify that two distinct vbptr/vbtable routes use observed signed displacement data to reach one shared virtual-base subobject. Check that the analyzer sign-extends the encoded displacement, preserves distinct left/right subobject views, and merges only the supported shared-base address. Cover changed table data and an unknown external table so the result can split or remain symbolic when evidence changes. Generate and manually review paired semantic-model and raw Global DFG reports, run focused and full Class Recovery validation, update the plan and test documentation, and commit this savepoint before continuing the larger plan.

Analyzer evidence must come from generic Low P-code, exact image bytes/relocations, and explicit ABI facts; source sketches are report-only. Do not hard-code a universal virtual-inheritance ABI or merge the left/right intermediate subobjects. Retain unknown provenance when vbtable contents are unavailable.

## Execution Timeline

- 2026-10-18 07:15 UTC: Began S2.8 after committing S2.7 as `f5adf144`.
- 2026-10-18 07:16–07:20 UTC: Audited the existing two-route test, raw machine manifest, semantic/raw report baselines, and the required S2.8 layouts in both plans. Confirmed the current test exercises `+0x38` and sign-extended `-0x18`, a data-only mutation to `+0x28`, an unknown external table, and a virtual call from the shared-base route. Found that its right vbptr is at complete-object `+0x58`; the separate canonical positive `+0x20` route from `+0x20` in the stress plan is not demonstrated by this test.
- 2026-10-18 07:17–ongoing: Started the focused VERIFY command for the two vbtable cases. CMake reconfiguration entered vcpkg manifest installation and is waiting on the shared `C:\dev\vcpkg\buildtrees\vcpkg-running.lock`. Process inspection confirmed a separate full `all --clean --test` build in the `analyzer-oracle-min` worktree is actively using vcpkg; this is an environment contention, not a test failure.

## Implementation Details

The existing implementation is in [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm). The test installs exact object and table image data, checks little-endian signed entry bytes and relocations, verifies the `LOAD -> INT_SEXT -> INT_ADD` routes, resolves the shared address and a virtual method call, then changes only the table bytes and requires a fresh model to split the views. The unmapped-table case preserves the local `+0x08` field access while leaving the pointer origin unresolved. Paired semantic-model and raw Global DFG report baselines already exist under `services/class-recovery/tests/reports/semantic_model/` and `services/class-recovery/tests/reports/global_dfg/control_flow/`.

This is a progress checkpoint, not S2.8 completion: the canonical right vbptr `+0x20` / signed delta `+0x20` arrangement and any other required order/offset variants still need to be reconciled with the existing negative-displacement fixture and validated before the S2.8 gate can be marked closed.

## Problems and Resolutions

The first focused wrapper invocation has not reached compilation or tests because another active worktree is using the shared vcpkg installation lock. Process inspection identified the owner; allow it to finish and retry. No code or test failure has been observed yet.

## Validation

Attempted once: `build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.ResolvesTwoVbtableRoutesToOneVirtualBaseView:ClassRecoveryDispatchIntegration.KeepsUnmappedVirtualBaseTableEntryUnresolved --snapshot-mode=verify`. The wrapper is still running in the vcpkg manifest reconfiguration step and has produced repeated lock-wait diagnostics; no test result is available yet. The CMake configure/rebuild and CTest/Mermaid validations remain pending.

## Performance and Process Reflection

At this checkpoint, about six minutes of wall time have elapsed. Roughly five minutes were spent auditing existing coverage and plan requirements; the focused wrapper has spent about three minutes waiting on shared vcpkg state. No edits or compilation have occurred yet. This is the first focused validation attempt; retrying only the two relevant tests is preferable to starting a full suite while the shared package lock is occupied.

## Final Outcome

Intermediate savepoint only. S2.8 is not complete: the focused test is blocked in CMake/vcpkg setup, the canonical positive route gap must be addressed or explicitly retained as follow-up, reports and Mermaid output still need verification, and the design/test documentation and final stage commit remain outstanding.
