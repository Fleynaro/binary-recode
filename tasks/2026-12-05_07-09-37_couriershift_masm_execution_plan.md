# CourierShift MASM Reliability — Execution Plan

This is the live checklist for the ongoing task. Update each checkbox only after the corresponding work has been verified. The detailed task statement, implementation notes, command timings, and validation evidence are in [the execution report](2026-12-05_03-36-45_couriershift_masm_reliability.md).

## Scope and guardrails

- [x] Work in the main checkout `C:\RE\re`.
- [x] Use the existing `C:\RE\projects\courier-shift` project for focused regeneration; do not create extra projects for iteration.
- [x] Keep fixes in ReCode/MASM materialization and source-regeneration code; do not patch generated CourierShift `.asm`/`.inc` artifacts as the implementation.
- [x] Preserve unrelated user changes and existing project data.
- [x] Use only one fresh destination for the explicitly requested final `dev:extension:courier_shift` validation (`C:\RE\projects\courier-shift-masm-final`); reopen it in ready mode after the initial migration.

## 1. Inventory, evidence, and regression map

- [x] Read the repository rules and required performance workflow.
- [x] Review the runtime-fix catalog and `CourierShift_Runtime_Fixes.md`; group reported problems by cause.
- [x] Compare the requested source-regen worktree changes with main and identify which behaviors/tests needed porting.
- [x] Inspect relevant materializer, coordinator, queue, and RPC paths; use Ghidra/Tempo to investigate concrete failures.
- [ ] Reconcile every runtime-fix category against regenerated output and focused unit coverage.

## 2. General MASM materialization fixes

- [x] Correct nearest-global ownership when the candidate global does not contain the referenced address; cover with a regression.
- [x] Handle stack-relative unaligned vector moves without changing non-stack alignment semantics; cover with a regression.
- [x] Capture bounded indexed byte lookups from executable PE regions and preserve original bytes; compare representative output against Ghidra.
- [x] Reuse staged instruction ranges for shared switch-case targets; cover with tests and targeted regeneration.
- [x] Make guard-proven table extents take precedence over interior symbols while retaining mapped-region and next-table caps; cover and validate on targeted artifacts.
- [x] Resolve the two remaining unresolved table operands found by the full regeneration using a general rule and regression tests:
  - [x] `FUN_1400946B0.asm`, source address `0x140094813`, table `0x140094AD4`.
  - [x] `FUN_14009BE00.asm`, source address `0x14009BF63`, table `0x14009C25C`.
- [ ] Review all remaining runtime-fix groups (including shared-tail, TLS, and other catalogued causes); implement only evidenced general gaps and test them.
- [ ] Confirm regenerated companions have no unresolved address/reference markers or active error directives.

## 3. Regeneration API and queue reliability

- [x] Preserve explicit function seeds and `.h`/`.cpp` selections when publication advances the revision; run `ExplicitFunctionAndFileRefreshDoNotRestartSeedsWhenPublicationAdvancesRevision`.
- [x] Avoid duplicate MASM companion enqueueing and normalize execution-only scheduling values for deduplication; run `SourceFileOwnerRecoveryCoalescesExecutionPolicyChanges`.
- [x] Classify permanent MASM-chain failures as `generation_failed` and exclude them from transient retry loops.
- [x] Merge generated definition/layout publication across concurrent writes; run `GeneratedDefinitionAppendMergesCurrentLayoutAcrossIndependentWrites`.
- [x] Add bounded targeted `.asm`/`.inc` refresh and MASM-only selection to `taskQueue/regenerateAllSources`; validate its indexed/bounded owner lookup and RPC contract.
- [x] Run focused project/RPC/queue tests and fix the regressions encountered during integration.
- [x] Run full MASM regeneration in the existing CourierShift project: 5,846 functions; task queue settled with zero failed, pending, or running tasks.
- [ ] Confirm stable full-regeneration completion has no repeated owner selection, duplicate companions, source-generation failures, or revision churn; document Tempo evidence.

## 4. Existing-project artifact review and build

- [x] Confirm full regeneration completed and artifact inventory remains 6,319 `.asm` and 136 `.inc` files.
- [x] Scan generated files: no `Unresolved copied address field`, no active `.ERR`, and no old manual `COURIERSHIFT_FIX` markers.
- [x] Diagnose and fix the two unresolved MASM references listed in section 2; regenerate only affected files first.
- [x] Re-run the complete source-materialization test suite after the final fixes.
- [x] Re-run full `.asm`/`.inc` regeneration on the existing project after focused fixes and inspect for regressions.
- [x] Compile all `.asm` files and link the complete executable, recording every failure and resolution.

## 5. Final fresh-project end-to-end validation

- [x] Launch `dev:extension:courier_shift` once in the designated fresh destination and wait for migration to finish.
- [x] Fully decompile the migrated project through rpc-agent and verify completion/counts (initial run 5,557/5,557 plus follow-up run 288/288).
- [x] Run `services/analyzers/undefined_function` (`undefined-function-coverage`) and confirm it creates exactly 288 functions.
- [x] Wait for all corresponding MASM artifacts to materialize; verify the complete `.asm`/`.inc` inventory and unresolved markers.
- [x] Compile every `.asm` file and link required `.def`-derived libraries/imports into the executable.
- [ ] Run the resulting executable without a debugger and confirm it starts and remains running without a crash.
- [ ] Capture test/build/runtime evidence and update both the execution report and this checklist.

## Current checkpoint (2026-12-05 12:11 UTC)

- [x] Fresh-project full MASM-only regeneration completed (coordinator 28199/run 55775); all 6,302 selected `.asm` inputs and 136 recursive `.inc` files were inventoried, with no unresolved-address/error markers.
- [x] `materialized_sources.json` selects `.asm` from `asm/`, `functions/`, and `globals/`; `.h` and `.cpp` are excluded from this build.
- [x] `build_materialized_sources.bat` compiled and linked the complete EXE; all eight `.def`-derived import libraries were present.
- [ ] Runtime acceptance remains open: after the original game data was copied next to the executable, a no-debugger launch reached world-data initialization and then faulted.
- [ ] Diagnose and fix the remaining image-base-relative indexed data access; add a general regression test, regenerate affected sources, then repeat full regeneration/build/runtime validation.

The no-debugger attempt initially exited because `data/world/westbridge.world.json` was not deployed beside the EXE. After copying the original distribution's runtime assets, the next launch loaded navigation/world data and then hit an access violation in materialized `FUN_14015d8c0`. Ghidra confirms original `.data` xrefs for `0x14029e8e0` and `0x1402a0d00`; current generated assembly relocates the first observed access to each table but leaves repeated indexed accesses with raw RVA displacements. The output PE places `.data` at a different RVA, so these operands can address read-only `.rdata`. The general fix and regression test are pending; no runtime success is claimed.

## Earlier checkpoint (2026-12-05 07:38 UTC)

Full MASM regeneration of the existing project is complete. The two clipped switch tables now resolve after a general zero-extension proof was added for guarded 32-bit register values later used as 64-bit indices. Both targeted companions were regenerated; Tempo reports 5/5 tables and 50/50 slots resolved in each function, and Ghidra's 40-byte RVA tables match all 20 emitted targets. At this checkpoint, post-fix project-wide build and fresh-project validation remained outstanding.

## Current checkpoint (2026-12-05 09:06 UTC)

- [x] Existing project: post-fix full MASM regeneration completed, artifact inventory scanned, all 6,318 selected `.asm` files compiled, eight `.def` files produced eight import `.lib` files, and the complete EXE linked and passed PE-header validation.
- [x] Fresh project: migration completed in the single designated destination; project header regeneration is settled after restarting three pre-fix failed children with the corrected backend.
- [x] Revision-conflict fix: default global-definition layouts now append through the session's atomic current-layout merge. Concurrent append regression passes; RPC module builds and all seven registered RPC test entries pass.
- [x] Fresh project: first full decompilation run completed for all 5,557 missing functions; all source-owner children settled (17,672 completed, 0 pending/running/failed).
- [x] Run `services/analyzers/undefined_function` (`undefined-function-coverage`); `search/global` confirms exactly 288 undefined functions among 6,041 total function records.
- [x] Follow-up decompilation run 4399 completed for all 288 analyzer-created functions; the project queue is idle at revision 96382 with 18,536 completed and no failed, pending, or running tasks.
- [x] Rebuild the backend and regenerate `asm/rdata.asm` and `asm/rdata_part_15.inc` with the corrected directive-aware check; both current-revision tasks completed.
- [x] Run all-source MASM-only regeneration after the 288 new functions were decompiled; coordinator task 28199 completed with `all_masm_artifacts_complete` for 5,846 functions.
- [x] Verify current MASM generation and companion queues have zero pending, running, or failed tasks at revision 96382; remaining historical failures are from prior revisions and their current-revision reruns succeeded.
- [x] Scan every fresh `.asm`/`.inc`: 6,301 MASM inputs plus 136 includes; no unresolved copied-address or `ASSERT_ERROR` markers, no commented `.ERR` markers, and no active assembler errors beyond section `.ERRNZ` layout assertions.
- [ ] Compile all `.asm` files, link required import libraries and executable, and validate the output.
- [ ] Run the resulting executable without a debugger and confirm it starts and does not crash.

## Current checkpoint (2026-12-05 09:18 UTC)

- [x] The undefined-function analyzer created exactly 288 functions; the follow-up native decompilation completed 288/288.
- [x] Tempo diagnosed failed MASM tasks 6462 (`asm/rdata.asm`) and 6476 (`asm/rdata_part_15.inc`): both had `active_unresolved_error_count=0`, but their commented non-strict `.ERR` markers triggered a raw-substring validation.
- [x] Changed support-code validation to inspect active directive tokens, preserve the `END` and output-size guards, and report distinct errors. Added tests proving comments pass while active `.ERR`/`.ERRNZ` directives and embedded `END` fail.
- [x] Focused and complete `source_materialization` test targets pass after the change.
- [x] Rebuild/restart RPC backend and regenerate the affected section outputs.
- [x] Run all-source MASM-only regeneration: coordinator task 28199 completed with `all_masm_artifacts_complete` (5,846 functions); current MASM section and companion queues are idle with no current-revision failures.
- [ ] Scan fresh `.asm`/`.inc` artifacts for missing files, unresolved-address markers, and active errors.
- [ ] Compile/link the fresh project and run the executable without a debugger.

## Current checkpoint (2026-12-05 09:35 UTC)

- [x] Full MASM-only regeneration completed on fresh-project revision 96382: coordinator 28199/run 49762 reports `all_masm_artifacts_complete` for 5,846 functions.
- [x] Current MASM section and companion queues have zero pending/running work and no current-revision failures. The old failed section rows are from earlier revisions; latest regenerated outputs for both affected paths succeeded.
- [x] Inventory and marker scans passed: 5,846 function `.asm`, 446 global `.asm`, 9 PE-section `.asm`, and 136 `.inc`; no unresolved copied-address/`ASSERT_ERROR`/commented `.ERR` markers or active `.ERR` directives. The nine `.ERRNZ` offset assertions remain by design.
- [x] Set the fresh project's generated `materialized_sources.json` to select `.asm` only under `asm/`, `functions/`, and `globals/`, excluding `.h` and `.cpp` from the MASM-only build.
- [ ] Compile all selected assembly files and link the import libraries and executable.
- [ ] Run the executable without a debugger and confirm it launches the game and stays alive.
- [ ] Scan, compile, and link all fresh-project `.asm` artifacts and run the executable without a debugger.

## Runtime image-base fix checkpoint (2026-12-05 12:33 UTC)

- [x] Diagnose the first runtime access violation in `FUN_14015D8C0` with CDB and verify original global references in Ghidra.
- [x] Add conservative repeated image-base reference propagation to the MASM materializer, with unit tests for repeated indexed uses, register clobbers, and call barriers.
- [x] Pass the complete `source_materialization` test target and RPC test target after rebuilding the backend.
- [x] Targeted regeneration task 28202 completed; all repeated accesses in `FUN_14015D8C0.asm` now use the expected `IMAGEREL recode_data_virtual_start` displacements.
- [ ] Complete the new full MASM-only regeneration (coordinator 28199/run 61779; currently yielded/retry-wait with no active workers or failures).
- [ ] Compare regenerated ASM against the saved hand-fixed artifacts, group any remaining meaningful diff by root cause, and resolve it through the materializer.
- [ ] Rebuild and link all MASM inputs after the fix.
- [ ] Launch the rebuilt EXE without a debugger and verify that it stays running through the game startup path.

## Explicit regeneration queue fix checkpoint (2026-12-05 13:02 UTC)

- [x] Diagnose why a completed targeted MASM companion was reused after a new explicit refresh request: the `masm_only` coordinator omitted its run ID from the child task fingerprint.
- [x] Include the explicit MASM-only coordinator run ID in every companion generation fingerprint.
- [x] Add a regression to repeat the exact targeted function and PE-section paths and assert that both publishers execute again.
- [x] Pass the focused `ProjectRuntimeTest.DeferredBackfillRequiresExplicitFullSourceRegeneration` test.
- [ ] Rebuild and restart the RPC backend against the existing fresh project; verify the child companion now receives a new run.
- [ ] Recheck the nested switch output and Tempo candidate/rescan attributes after the actual MASM child reruns.
- [ ] Complete the full MASM-only regeneration, compare materialized outputs against saved hand fixes by root cause, compile/link all MASM artifacts, then run the rebuilt EXE without a debugger.
