# P3 Contextual Dependency Worklist Progress

## Task Statement

Continue implementing the Program Semantic Model described in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) toward the user's goal of a complete whole-program semantic index. For P3, replace passive unresolved-work diagnostics with an explicit pending-dependency worklist. Work identity must distinguish bit demand, semantic use role, context, memory epoch, and analysis session so changed support can schedule later delta processing without treating cycles as progress. Preserve conservative frontiers, deterministic results, telemetry, and existing query/snapshot contracts. Add focused tests and validate the affected Class Recovery targets. Keep P2 graph residency and all other unchecked design gates open; do not claim overall completion.

## Execution Timeline

- 2026-10-19 08:31:34 UTC — Started this follow-up after checkpoint `1b9d7970`; created this report before inspecting the P3 implementation.
- Inspected the P3 gate and existing relation/points-to propagation. Chose the points-to inclusion solver as the first concrete dependency family because it already has explicit relation direction, call context, bit ranges, role evidence, and a pinned Global DFG query environment.
- Replaced its one-pass points-to queue with a contextual relation-delta queue and added build-span telemetry plus a mega-integration assertion for session binding and fixed-point drain.
- The first focused run exposed a test-only attribute-name mismatch: custom telemetry keys are literal `class_recovery.*`, not prefixed with `recode.`. Corrected the assertion and reran.
- Final diff review found the initial seeding path could retain more dependencies than the work limit before processing began. Added a queue-capacity bound and preserved already queued work while reporting any omitted scheduling as partial.
- Final focused build and validation passed. The P3 progress note was appended to the design plan. This checkpoint is ready for commit; the P3 gate remains open.
- 2026-10-19 08:53 UTC — Committed the validated P3 progress slice as a checkpoint; continued implementation remains necessary.

## Implementation Details

- [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now schedules new points-to facts against directed relation rows in a deterministic delta queue. Each queued item retains its source fact, relation and destination, demanded source bits, semantic use role, merged context, memory-access provenance occurrence, and the pinned query-session identity.
- New facts enqueue their outgoing relations once. Existing state deduplication remains responsible for preventing duplicate derived memberships and cycle-only progress. The pending queue is bounded by `maximum_work_items`; if scheduling or processing stops at the bound, the model is marked partial and receives a stable frontier plus a structured warning.
- Added `class_recovery.abstract_memory_facts` span attributes for session presence, work limit, seed/scheduled/processed/pending counts, and complete/partial result.
- [`class_recovery_mega_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm) verifies that the composed pointer-transfer fixture has a pinned session, schedules dependencies, and drains the queue under its ordinary budget.
- Updated the P3 progress notes in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- No report snapshots or public query contracts changed.

## Problems and Resolutions

- **Telemetry assertion used the wrong key.** The initial test expected a `recode.` prefix that the telemetry capture API does not add to custom attributes. Updated the expected keys to the literal `class_recovery.dependency_worklist.*` names; later focused runs passed.
- **Queue seeding was not memory-bounded.** Reviewing the first implementation showed that the seed pass could enqueue all outgoing relations before the processing budget applied. Added a pre-enqueue queue-capacity check. Already queued items still run, while additional unscheduled relations are explicitly reported as a partial result.
- **P3 remains intentionally incomplete.** The queue exists only during one build and is not serialized or resumable after a budget stop. It currently covers pointer inclusion rather than every semantic dependency family. Its memory field is the access-event provenance occurrence, not a proven whole-program memory-state epoch. These limits are recorded in the plan and remain required follow-up work.
- **Minor tooling retries.** The Windows PowerShell timestamp command used an unsupported `Get-Date -AsUTC` parameter, and two patch attempts used a mismatched path/snippet. These did not affect source state; the repository clock tool and corrected patches were used.

## Validation

- Focused command, run four times while iterating:

  ```powershell
  .\build.bat class_recovery --test "--gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes:ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct" --snapshot-mode=verify
  ```

- Run 1 compiled, then failed the new telemetry assertion because of the incorrect `recode.` prefix. The separate Mermaid validation passed.
- Run 2 passed both selected GoogleTests and Mermaid validation after correcting the keys; CTest total was 20.19 seconds.
- Run 3 passed after removing redundant scheduled-key storage; CTest total was 21.64 seconds.
- Run 4 passed after bounding queue seeding: both CTest entries passed, selected GoogleTests passed, and the Mermaid validator parsed 4,319 diagrams across 595 Markdown reports. CTest total was 21.04 seconds.
- `git diff --check` passed after the final edits.
- No full Class Recovery suite, full-project suite, formatter, or static-analysis run was performed. The affected focused tests were selected to cover the newly added queue assertions and adjacent pointer-lifetime behavior while keeping feedback narrow.

## Performance and Process Reflection

- Total elapsed task time through final validation: 20 minutes 38 seconds, from 08:31:34 to 08:52:12 UTC. The separate investigation/editing phases were not timed; the remaining non-build time included code review, one test-assertion correction, queue-cap review/fix, plan/report writing, and minor tooling retries.
- Four focused build/test invocations were run: one failed on the test's attribute-name expectation, then three passed. Captured outer durations were approximately 142.7 seconds for run 1, unavailable for run 2 (its CTest duration was 20.19 seconds), 115.5 seconds for run 3, and 70.7 seconds for run 4. Run 4's CTest took 21.04 seconds, including 20.87 seconds for Mermaid validation. The duration figures come from the command runner outputs retained during this task; unavailable outer timing is called out rather than inferred.
- Focused validation was used instead of rerunning the full service suite after each change. One complete incremental module build was still required because the service module and mega test translation unit changed.
- No agent delegation, worktree conflict, rebase, or duplicated implementation occurred. The extra code review caught a real queue-memory-bound issue before commit; a future test with a deliberately tiny work budget would make that behavior more directly observable.

## Final Outcome

- This checkpoint adds bounded, session-associated delta scheduling for points-to relations, its telemetry, one integration assertion set, and an explicit P3 progress note. The selected tests and Mermaid validation pass.
- The design's P3 checkbox remains unchecked because this is not yet a durable resumable worklist and the dependency key does not yet carry a true memory-state epoch. P2 graph residency and the overall Program Semantic Model goal also remain open.
- The user requested a commit checkpoint and continued work. This validated slice has been committed; continue with the next required plan item and do not report the overall goal as complete.
