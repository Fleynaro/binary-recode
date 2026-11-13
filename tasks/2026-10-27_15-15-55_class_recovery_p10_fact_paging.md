# P10 Indirect-Call Provenance Text Paging Milestone

## Task Statement

Continue the active objective to implement the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including Global DFG contracts and extensions, automatic whole-program analysis, durable compact indexing, observability, and required tests. This milestone advances P10 by moving interned address-space text owned by indirect-call target facts into the existing bounded page store, preserving owning query and snapshot behavior, and adding focused eviction, family opt-out, telemetry, and cleanup coverage. This milestone does not complete the full objective.

## Execution Timeline

- 2026-10-27 15:15:55 UTC: Began this P10 storage milestone after the v44 full REWRITE/VERIFY checkpoint.
- 2026-10-27: Audited page-backed fact families. Indirect-call address-space text remained in the primary spill mapping.
- 2026-10-27: Extended indirect-call family spill to include interned UTF-8 text and made fact views own only names referenced by the selected target row.
- 2026-10-27: Fixed test compile issues (missing address module imports and unsupported whole-value equality), then updated a stale assertion that expected indirect-call text to remain mapped.
- 2026-10-27: Added sparse dictionary projection coverage so each view copies only address-space names referenced by its target row.
- 2026-10-27: Aggregate RelWithDebInfo and Debug builds hit MSVC 14.51 C1001 internal compiler errors in large test translation units. A Debug standalone run built but failed with exit `0xc0000409`; the direct rerun stalled and was terminated. Switched back to RelWithDebInfo and validated the dedicated focused target successfully.
- 2026-10-27 18:00 UTC: Moved the existing five-provider/64 MiB page-reclamation regression out of the aggregate test module so the process-wide cache budget could be verified in the isolated target.
- 2026-10-27 18:05 UTC: The isolated two-case CTest and direct GoogleTest execution passed. Updated this report, the tests README, and the P10 plan log; the final targeted `git diff --check` passed. Wall-clock elapsed from report start: approximately 2 hours 49 minutes, including inactive intervals.

## Implementation Details

- Extended `page_back_indirect_call_targets` to page the interned address-space UTF-8 arena with its fixed facts and proof/candidate segments in [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm).
- In [class_recovery.cppm](../core/contracts/class_recovery.cppm), page-backed fact views copy only the names referenced by the selected target row, rebase descriptors into view-owned text, and preserve owning snapshot behavior.
- Added [class_recovery_query_index_spill_indirect_tests.cppm](../services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm) as a separate small test executable to avoid enlarging the aggregate test translation unit. It covers sparse per-fact dictionary projection, long names, one-page eviction, held-view validity, mapped opt-out parity, telemetry, spill-file cleanup, and process-wide eviction/reload under the 64 MiB cache limit.
- Moved the existing `ReclaimsPageFramesAcrossLiveProviders` regression out of [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) without changing its assertions. The test keeps five 16 MiB providers live, checks the four-frame process cap, forces eviction, reloads the exact earlier row, and checks cleanup.
- Added a `class_recovery_spill` mode to root `build.bat` for isolated validation. Updated [the Core contracts README](../core/contracts/README.md), [the source README](../services/class-recovery/src/README.md), [the tests README](../services/class-recovery/tests/README.md), and the P10 plan log.
- Snapshot encoding and model identity formats are unchanged. No SQLite source/configuration change or dependency addition was made; SQLite appeared in preexisting CMake/vcpkg package output only.

## Problems and Resolutions

- The initial focused test needed explicit `recode.core.address` and `recode.core.address_space` imports. A later compile showed `SemanticIndirectCallTargetFact` has no whole-value equality operator; assertions now compare externally meaningful fields.
- The aggregate spill suite contained a stale expectation that indirect-call text remained primary-mapped. It was updated, and an intermediate 19-case run passed before the final sparse dictionary projection refinement.
- After the sparse projection refinement, aggregate builds repeatedly triggered MSVC 14.51 C1001 errors in large test modules at `class_recovery_abi_integration_tests.cppm:313` and `class_recovery_tests.cppm:7156`. A Debug standalone build succeeded, but the test process exited with stack-cookie code `0xc0000409`; a direct retry stalled and was terminated. The isolated RelWithDebInfo target passed.
- The final isolated Ninja build printed CMake module-location disagreement diagnostics during dependency scanning, then compiled, linked, and returned success. Direct execution confirmed both tests passed. This build diagnostic remains to be investigated if it recurs.
- One earlier spill-suite run emitted an OpenTelemetry SDK OTLP client warning during page reclamation but passed.

## Validation

- Final command: `build.bat class_recovery_spill --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — passed in RelWithDebInfo; CTest reported 1/1 executable passed. The incremental build returned success despite the dependency-scanning diagnostics above.
- Direct final command: `build/services/class-recovery/tests/class_recovery_query_index_spill_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — passed 2/2: indirect-call text paging in about 16 ms and cross-provider 64 MiB reclamation in about 274 ms.
- `git diff --check` on the report, plan log, tests README, and both touched test modules — passed after the final moves and documentation updates; Git emitted only LF-to-CRLF notices.
- Before the final sparse projection refinement, the aggregate executable passed all 19 spill tests in 3.81 seconds. That run does not validate the final sparse projection code.
- Final aggregate rebuilds were attempted in RelWithDebInfo and Debug but did not complete because of MSVC C1001 errors. The Debug standalone run also failed/stalled as described above. These runs did not report assertion failures. The final full Class Recovery suite was not completed after the sparse projection refinement. Mermaid validation was not run because no report diagrams changed.

## Performance and Process Reflection

- Total wall-clock duration: approximately 2 hours 47 minutes (15:15:55–18:03 UTC), including long inactive intervals. Estimated active work was about 36 minutes: roughly 9 minutes investigation, 12 minutes editing, 14 minutes waiting on builds, and 1 minute focused checks; estimates are reconstructed from command runtimes and work intervals, not directly instrumented.
- Validation involved approximately 12 build-wrapper invocations across RelWithDebInfo and Debug, about 7 direct or CTest invocations, and two diff checks. Several builds failed from compiler ICEs; the Debug process also failed/stalled. The exact duration of each late retry was not recorded; the largest rebuild took about four minutes and earlier long builds ranged from roughly one to four minutes.
- Focused validation was selected because the change is confined to page-backed semantic fact storage. The aggregate executable could not be reliably rebuilt after the final refinement because compiler errors occurred in large modules; moving the existing cache-budget regression into the dedicated target allowed its final-state behavior to run independently.
- Repeated aggregate builds cost several minutes and provided no new code-level diagnostic after repeated C1001 failures. Creating the isolated build mode before the first aggregate attempt would have shortened feedback. There were no parallel-agent, worktree, or merge conflicts.

## Final Outcome

- Completed this P10 subtask: indirect-call address-space strings use bounded pages by default; owning query views survive page eviction; the mapped opt-out, telemetry, sparse dictionary projection, cleanup, and 64 MiB cross-provider reclamation are covered. The final dedicated two-case executable passes.
- Not established: the aggregate 19-case spill suite has not passed against the final sparse projection revision, and the final full Class Recovery suite did not complete because of MSVC ICE/runtime failures.
- Still open: P10 whole-build residency and failure-preservation gates, the remaining PSM plan, the supplied whole-program stress-fixture acceptance gate, and broader final validation. The active Program Semantic Model goal continues.
