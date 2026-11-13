# P10 Build Staging Survey and Next Residency Improvement

## Task Statement

Continue implementing the active Program Semantic Model/Class Recovery objective described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and the supplied stress fixture plan. Inspect the current active worktree and the P10 requirements, identify the next concrete gap affecting whole-build peak memory, and make a verified implementation improvement without treating the prior graph-projection cap as completion. Preserve existing work, add focused tests and telemetry as needed, update documentation, run the narrowest useful build/test checks, and keep the overall goal active while any required plan gates remain open.

## Execution Timeline

- 2026-10-24 17:19:20 UTC: Created this report before inspecting the current worktree and P10 implementation state.
- 2026-10-24 17:19-17:26 UTC (approx.): Audited the P10 checklist, handoff estimator, graph projection copy, and current spill lifecycle. Confirmed the previous 4 GiB guard counted fixed rows and vector elements but omitted dynamically allocated string contents that are copied with function identity, P-code storage coordinates, call boundaries, guards, and ABI/source provenance.
- 2026-10-24 17:26-17:28 UTC (approx.): Extended the saturating preflight estimate to count copied string contents and report the string subtotal separately. Added a regression fixture using a 4 KiB address-space name so that string payload is observable before projection.
- 2026-10-24 17:28-17:30 UTC (approx.): The first build failed to compile because an unqualified `AddressSpaceId` in the service namespace resolved incorrectly. Changed the local helper to a type-deducing generic lambda; production compilation then succeeded.
- 2026-10-24 17:30-17:32 UTC (approx.): Focused build/test passed; reran the projection-budget, schema/policy, relation-migration, and use-role cases together against the up-to-date executable. Updated the design plan and service/contract documentation to describe the corrected estimate scope.
- 2026-10-24 17:32 UTC: Ran `git diff --check` on all touched tracked source and documentation paths; it passed with only Git's existing line-ending conversion notices.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now adds a saturating subtotal for copied string contents alongside fixed-row and nested-vector payload. It counts the string-bearing fields actually copied into detached graphs: function identity and entry space, source-body digests/ranges, retained block/external target address spaces, Low P-code storage and memory-space names, value storage/call IDs, memory storage names, call boundary IDs, input-read storage, machine-effect and ABI profile IDs/storage, and operation-guard expression text.
- Handoff spans and lifecycle/warning logs expose accepted and rejected string subtotals. The estimate-scope attribute now states that fixed rows, nested-vector elements, and string contents are counted, while allocator slack and shared immutable typed guard alternatives are excluded.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) extends `ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` with a custom 4 KiB storage-space name and asserts the rejected string subtotal includes it. The test retains the existing partial-frontier, no-copy, strict-failure, and span checks.
- Updated the build policy comment in [class_recovery.cppm](../core/contracts/class_recovery.cppm), [core contract README](../core/contracts/README.md), [service README](../services/class-recovery/README.md), and the P10 implementation record in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Revalidated the prior snapshot/schema-v52 work by running its policy, relation migration, and use-observation regression cases with the new residency case.

## Problems and Resolutions

- The first compile failed at the estimator's explicit `AddressSpaceId` parameter because that name was not available as the intended class in the service's imported namespace set. The compiler treated the expression as an integer-like type and rejected `.name()`. A generic lambda now deduces the actual address-space type from graph fields and calls its `name()` API; the subsequent build succeeded.
- The estimator counts logical string contents (`size()`), not each string's allocator capacity or terminator, and does not count allocator metadata. This is intentionally a tracked-payload estimate, not exact heap/RSS accounting. Shared typed guard alternatives are not deep-copied by the graph projection and remain excluded.
- Inspection confirmed the `spill_semantic_model_tables` call remains after model facts and query postings are built. Therefore this increment improves pre-copy projection enforcement only; it does not close the larger P10 peak-staging/page-working-set gap.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` - run once after the estimator/test edit; failed during production compilation due to the `AddressSpaceId` helper type issue. The build command ran about 85 s across the runner's 30 s initial wait and two follow-up waits. No test executable ran.
- The same focused command - run again after the generic-lambda fix; compile/link and the focused Class Recovery CTest target passed. Build took about 138 s; CTest reported 0.12 s and total target time 0.15 s.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively:ClassRecoveryUseObservationIntegration.IndexesMemoryAndControlRolesWithProvenance` - passed with no rebuild in about 2.4 s; CTest reported 0.08 s, total target time 0.11 s.
- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm core/contracts/class_recovery.cppm core/contracts/README.md services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` - passed (exit 0, under 1 s).
- No full Class Recovery or repository suite was run: this change is scoped to graph projection estimates and snapshot compatibility; the focused target exercises strict/partial budget behavior plus nearby snapshot migrations. P10's full residency gates still require separate broader validation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 13 minutes from 17:19:20 to 17:32:18 UTC.
- Estimated time split: about 7 minutes of source/plan investigation, 3 minutes of editing and documentation, and 3 minutes 46 seconds spent waiting on the two actual build invocations; the corrected no-op validation took about 2.4 seconds. The elapsed categories are approximate because investigation/editing overlapped between tool calls.
- The focused Class Recovery target was chosen because the changed contract is the pre-copy estimate and its telemetry. The first compile failed and was recorded; the second build and follow-up selected regression set passed. No expensive full-service validation was repeated.
- One type-resolution mistake caused the failed build. It was resolved locally without broad refactoring. No agent/worktree conflicts, rebases, or duplicated parallel work occurred. Several earlier `rg`/PowerShell inspection attempts had command/path mistakes; they were read-only and caused no changes.
- Similar edits can be faster by using fully qualified or deduced imported domain types immediately and by combining implementation, focused fixture, and doc-scope updates before the first module build. The Class Recovery module target still recompiles many test units when its shared test module changes.

## Final Outcome

The graph handoff estimate now includes copied string contents and exposes that portion in telemetry; a long-address-space-name regression confirms it is counted before projection. The focused residency and adjacent snapshot/migration tests pass. This only improves one staging boundary. The estimate still excludes allocator overhead and shared typed guards; model facts/query postings are still built before spill, not all authoritative/nested payloads use bounded page working sets, and the P10 graph-eviction, cancellation/disk rollback, whole-build peak residency, and 200,000-function resource/throughput gates remain unverified. The overall Program Semantic Model/Class Recovery objective remains active; no commit was made.
