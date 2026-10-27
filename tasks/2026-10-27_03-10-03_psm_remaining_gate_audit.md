# Program Semantic Model Remaining-Gates Audit

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including required Global DFG changes, Core contracts, service behavior, observability, automatic whole-program analysis, durable compact indexing, and the unit, integration, and stress tests in `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full scope, inspect the current worktree and authoritative plan state, then make concrete progress on the highest-impact remaining requirement. Validate the focused change, document what remains, and keep the overall objective active until every required gate is complete.

## Execution Timeline

- 2026-10-27 03:10:03 UTC: Created this report before auditing remaining checklist gates and selecting the next implementation increment.
- Audited the unchecked plan gates. P2, P4, P5, P8, P10, P11, and P12 still have open requirements; selected P8 because the previous implementation recognized only exactly two recursive memory members.
- Generalized the solver to follow a bounded direct-call cycle of 2–16 functions, keeping the existing exact-store/base-return proof constraints and dynamic component telemetry.
- Added an A -> B -> C -> A fixture and report. The first VERIFY after replacing prose sketches with C code correctly rejected the stale golden; reviewed the generated diff, used the documented REWRITE mode for the one report, then reran VERIFY.
- Confirmed SQLite is pre-existing: `vcpkg.json` declares `sqlite3`, and `services/class-recovery/CMakeLists.txt` links it for `semantic_snapshot_quota_ledger.cppm`; this increment adds no SQLite dependency or source change.
- 2026-10-27 03:27 UTC: Re-audited the current resolver and found the initial byte-preflight edit had left the former two-member acquisition loop in place. Replaced it with cycle ordering over the already acquired component members, added the recursive-memory peer-body budget regression, and documented the 128 MiB option.
- The first build of that correction failed in 22 seconds because the telemetry severity enum uses `warning`, not `warn`. Fixed the enum spelling; the subsequent focused build and report verification passed.
- 2026-10-27 03:29 UTC: The complete Global DFG CTest target passed after the focused recursion checks.
- 2026-10-27 03:38 UTC: The full Class Recovery CTest suite passed 3/3: the main test executable (553.01 s), loader-identity test (0.33 s), and Mermaid validation (18.77 s), for 571.80 s total. The first PowerShell invocation omitted `./` and failed command lookup immediately; rerunning as `./build.bat` succeeded.
- 2026-10-27 03:48 UTC: Reviewed the generated 200,000-function resource report and the symbolic-entry stage. The 199,999-call high-fan-in sample completes, but `index_symbolic_entry_ports` alone takes 264,357 ms. Its loop performs one call-site snapshot and at least one call-input resolution for each static site; `resolve_call_input` acquires the caller body before locking. This is a high-value optimization candidate, but the existing aggregate telemetry does not isolate body-reload time, so it is not yet proven that reloads explain the full stage duration.
- 2026-10-27 04:04 UTC (approx.): Tried a narrowly guarded fast path that resolves an untouched register input from the caller's detached CFG projection when the call is the first operation reached by the sole normal synthetic-entry edge. The focused 200,000-function test rebuilt successfully but failed after 512.59 seconds: the path hit 0 of 199,999 expected sites, while the full resolver still handled all 199,999 inputs. The measured symbolic-entry stage in that run was 311,696 ms; no speedup is attributable to this change. Do not rerun the long fixture until the rejected predicate or bypassed call path is identified.
- 2026-10-27 04:12 UTC: Checked both checkouts after a question about SQLite and “rename.” The isolated `re/global-isolated-dfg` worktree has only three modified Class Recovery files and no rename records. The main `C:\RE\re` checkout separately has runtime/project, SQLite projection-store, and runtime-test modifications plus `tasks/2026-10-27_01-23-57_gta5_migration_latency_and_e2e.md`; those are outside this Class Recovery worktree and were not edited during this increment. In that separate report, “parameter renaming” is an RPC workload name, not a Git file rename. SQLite is likewise part of that separate migration task; this PSM increment makes no SQLite changes.

## Implementation Details

The recursive-memory solver now preflights aggregate peer-body estimates from the body-free function catalog against `maximum_recursive_memory_component_peer_body_bytes` (128 MiB by default). It rechecks decoded estimates as members are acquired and falls back before peer handles are retained when over budget. The solver recovers cycle order by following exact singleton call edges through those acquired bodies, with no second acquisition pass. The three-member regression creates a second service with a one-byte budget and checks the `body_budget` span, an over-budget estimate, zero SCC-proof peer acquisitions, and conservative fallback.

`solve_grounded_recursive_memory_cycle_overwrite_locked` in `services/global_dfg/src/global_dfg_service.cppm` now discovers the singleton-target cycle from the selected root without host recursion, retains peer `GraphHandle`s, rejects repeated non-root nodes/open target sets, and caps the component at 16 members. Every member still needs a complete acyclic local CFG, exactly one direct call to the next member, an independently reachable guarded base return, and an exact constant STORE followed immediately by RETURN on the recursive path. The root query returns the caller-entry alternative and the root function's final overwrite; the Unknown frontier carries the recursive CALL provenance and context for every member. The resolver falls back to existing solvers for unsupported shapes.

`GlobalDfgLowPcodeReports.ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation` checks A -> B -> C -> A under a shallow call-depth budget. It requires the caller seed and A's value, rejects B/C intermediate values, checks all three call sites on the Unknown frontier, and asserts the component count span. The generated report is [ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation.md](../services/global_dfg/tests/reports/memory/ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation.md). Its four source sketches now show readable C fixture explanations rather than prose inside C code fences. The two-member and one-member regressions remain in the same focused test group. The plan/README record the new supported shape and explicit remaining limits.

The previous build's `sqlite3` line came from the existing root dependency manifest and Class Recovery snapshot quota ledger, not from the recursive-memory change. No file rename occurred in the previous or current implementation increment.

The full Class Recovery suite now provides a broader regression check for the Global DFG recursion changes. The 200,000-function high-fan-in performance artifact also exposes an unfinished P12 concern: repeated per-call snapshot/resolution work takes several minutes. The likely improvement surface is the per-site query path in `index_symbolic_entry_ports`; any change must retain the current target-snapshot and caller-graph revision checks, exact alternatives, and bounded-memory behavior. The source audit identifies repeated body acquisition as a candidate cost, not a measured root cause.

The first fast-path attempt is intentionally still uncommitted and failed its performance assertion. The displayed report confirms the caller's CALL is the first operation in a one-predecessor entry block, but that does not yet establish which exact fact differs inside the model's projection or whether an earlier query path consumes the site before this helper runs. Add bounded rejection/bypass diagnostics or a small exact-shape regression before making another scale run. Preserve the pre-existing main-checkout GTA5 migration edits; they are unrelated to this worktree.

## Problems and Resolutions

- The first generalized build passed, but the later VERIFY build detected that the checked-in three-member report still contained prose in four `c` fences. Inspection of the generated diff showed only those four source-sketch changes. Replaced the prose with corresponding C snippets, ran the repository-supported snapshot REWRITE for only the new case, then reran the filtered VERIFY suite successfully.
- A 16-member cap is a deliberate work bound for this exact-cycle recognizer, not a claim that arbitrary call SCCs or recursive MemorySSA are solved. Branched/multiple-call SCCs, symbolic and variable writes, partial overwrites, local loops, widening, and certification invalidation remain unsupported.
- The entry-only register fast path currently has no successful hits on the 200,000-function fixture. Its intended structural shape is visible in the generated caller report, so the mismatch is not diagnosed yet. Keep the ordinary resolver as fallback; do not claim this optimization is effective until a bounded diagnostic identifies and fixes the mismatch.
- The first attempt to append this audit update failed because a large exact-context patch did not match the report text. The tool rejected it without applying changes; the update was split into smaller patches and then verified. This was a documentation-edit mismatch, not a source or test failure.

## Validation

- After the body-preflight correction, `services\\global_dfg\\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` first failed at compile time after 21.95 seconds due to the invalid `Severity::warn` enumerator; changing it to `Severity::warning` resolved the error.
- The same focused build/test command then passed after about 90 seconds of incremental compilation and CTest. The direct GoogleTest command was rerun and reported 4/4 passing (24 ms); matching report snapshots verified in CTest.
- Mermaid validation was rerun and parsed 103 diagrams across 11 Markdown reports. `git diff --check` passed; no stale `first_peer`/`first_peer_key` references remain in the recursive-memory solver.
- `services\\global_dfg\\build.bat --test` then ran the complete Global DFG test executable without a GoogleTest filter; CTest passed 1/1 executable target in 9.03 seconds.

- `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` rebuilt the service/test module after generalization and passed the CTest target; the direct executable confirmed all 4 matching GoogleTests passed. Build and report regeneration took about 107 seconds on this worktree.
- The same filtered VERIFY command after changing the C sketches failed in 28.5 seconds only because the report snapshot was stale at line 68. `git diff --no-index` confirmed four C-fence-only changes; no DFG/CFG content differed.
- `services\global_dfg\build.bat --test --snapshot-mode=REWRITE --gtest_filter=GlobalDfgLowPcodeReports.ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation` passed and refreshed that report in about 65 seconds.
- `services\global_dfg\build.bat --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` passed after rewriting in about 63 seconds.
- Direct run `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` ran 4 cases and passed 4/4 (22 ms).
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs build/test-reports/global_dfg/memory` parsed 103 diagrams across 11 generated memory reports in 21.35 seconds.
- `git diff --check` passed with no whitespace errors. Git printed its configured LF-to-CRLF advisory for the edited Markdown plan.
- `./build.bat class_recovery --test` completed the full Class Recovery CTest suite: 3/3 passed (main stress executable 553.01 seconds; loader-identity 0.33 seconds; Mermaid validation 18.77 seconds; total 571.80 seconds). This includes the 200,000-function high-fan-in test.
- `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md` records the high-fan-in run: the model-build sampled private-memory delta was 2,315,550,720 bytes, with a 4,750,098,432-byte sampled process private high-water and 4,407,730,176-byte sampled working-set high-water. The detached projection estimate was 955,466,253 bytes; the encoded graph-body store held 712,866,681 bytes. `class_recovery.index_symbolic_entry_ports` measured 264,357 ms. These are test-artifact measurements for this machine and workload, not universal limits.
- The 200,000-function test is sparse (two operations per function), not the planned representative-density 10-million-instruction gate. The dense tier remains disabled when its preflight commit budget is unavailable; P12 therefore remains open.
- `./build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` compiled, then the GoogleTest failed after 512.59 seconds because the new counters were `fast_path=0` and `global_dfg_resolver=199999` instead of `fast_path=199999` and `global_dfg_resolver=0`. The model and other scale assertions completed. This is a code/test assertion failure, not an environment failure. The generated performance report is `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`; it records 311,696 ms for `class_recovery.index_symbolic_entry_ports` in this run.
- Read-only status checks found no SQLite or rename changes in the Class Recovery worktree. The main checkout has a separate GTA5 migration task and separate runtime/SQLite changes; no files there were modified in this PSM increment.
- `git diff --check` passed after updating this report. The first documentation patch failed to match context and returned in under one second (estimated); two narrower patches applied successfully.

## Performance and Process Reflection

Elapsed wall-clock time from report creation to this update is about 62 minutes. The recursive-memory implementation and integration report work took about 4 minutes; focused/full Global DFG builds, snapshot checks, and report verification took about 7 minutes in total. The complete Class Recovery suite took 571.80 seconds (9.53 minutes) and was run once; it includes the 200,000-function sparse case (553.01 seconds). The failed fast-path experiment added one more 512.59-second scale-test run plus roughly 4 minutes of source/status inspection and reporting. The filtered recursive-memory build/test command ran six times across the initial build, stale-snapshot VERIFY, deliberate REWRITE, final VERIFY, one compile failure, and the successful preflight build. The direct four-case GoogleTest filter ran twice; Mermaid validation ran twice; the full Global DFG suite ran once (9.03 seconds). The fast-path-focused 200k command ran once and failed only the new hit-count expectations after successful compilation; no retry has been made. The invalid telemetry enum cost about 22 seconds; the first PowerShell test invocation cost 0.17 seconds and was corrected by adding `./`. No parallel-agent/worktree conflict, rebase, or duplicated implementation occurred. Do not spend another ten minutes on this regression until a small exact-shape diagnostic explains the zero hits; then run the narrow regression before deciding whether a second scale check is justified.

The initial report-update patch failure took under one second (estimated); two narrower patches corrected the context. No build or test was rerun during this status clarification.

## Final Outcome

The recursive-memory SCC proof now has a configurable 128 MiB peer-body cap, reports a measured preflight outcome, and orders members without reacquiring graph bodies. The latest entry-only call-input fast path retains an exact projection-time proof, and its 200,000-function fixture passes with zero full resolver invocations for eligible inputs. Snapshot collision validation no longer retains dangling page-backed string views. The filtered fast-path test, targeted snapshot regression, and final full Class Recovery CTest suite all pass. The full Program Semantic Model goal remains active; P2/P4/P5/P8/P10/P11/P12 and general recursive MemorySSA remain incomplete. The high-fan-in sparse 200,000-function test still takes several minutes overall, and representative-density scale acceptance remains unverified.

## Latest Increment Update — 2026-10-27 04:48 UTC

### Execution Timeline

- 04:20–04:48 UTC (approx.): Fixed the entry-input fast path by retaining an exact one-byte proof per call during CFG projection, before temporary block rows are released. Added a focused test for the eligible entry-call shape and a nearby non-entry fallback shape.
- 04:28–04:48 UTC (approx.): The full Class Recovery suite exposed a snapshot-validation failure. Replaced the dangling page-backed `string_view` collision map with compact hash/row handles plus exact comparisons over reacquired owning views. Added a lifetime regression and reran the full suite successfully.
- Clarified the SQLite/rename note: this Class Recovery service already uses SQLite for its snapshot quota ledger; separate SQLite projection-store changes exist in the main checkout. No Git path rename occurred. “Parameter renaming” is an RPC workload in the GTA5 migration plan, while “directory rename” in the quota ledger means atomic snapshot publication.

### Implementation Details

- `class_recovery_service.cppm` computes and retains one exact call-entry proof during graph projection handoff. It permits the local fast path only when the call is the first operation reached through the sole normal synthetic function-entry edge. Other shapes continue through `resolve_call_input`. The proof vector is included in projection-memory estimation and release accounting.
- `semantic_snapshot_codec.cppm` now indexes CFG-edge anchor collision candidates using a temporary vector of process-local hashes and row ordinals. It reacquires page-backed owning views for exact anchor and canonical-material comparisons, so no borrowed `string_view` survives the row iteration.
- The current increment did not add or modify SQLite code. Existing Class Recovery SQLite use is in `semantic_snapshot_quota_ledger.cppm`; independent SQLite projection-store modifications are in the separate main checkout.

### Problems and Resolutions

- The first fast-path experiment had zero hits because it inspected CFG blocks after the temporary projection had been released. Moving proof computation into projection handoff fixed the lifetime mismatch without weakening the entry-only predicate.
- The first full suite after the fast-path change failed `StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct` during snapshot encoding. The collision index retained `string_view` keys after their page-backed text owner expired. Compact row handles and owning-view reacquisition fixed the dangling references; the targeted regression and full suite pass.

### Validation

- `ClassRecoveryScale.EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls`: passed directly, 1/1 in 9 ms. Its focused CTest invocation passed 2/2 targets in 0.41 s.
- First full Class Recovery run after the fast-path change: 267 GoogleTests, 265 passed, one intentionally skipped, one failed on the snapshot collision error. Exact CTest duration was not captured in the notes.
- `ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct`: passed directly, 1/1 in 277 ms; its focused CTest invocation passed 2/2 targets in 0.41 s.
- `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts`: passed in 298.031 s after the projection proof fix. It recorded 199,999 exact entry-only proofs and zero Global DFG resolver calls; semantic-model construction was 205.501 s in this run.
- Final `./build.bat class_recovery --test`: passed 3/3 CTest targets (main executable 469.98 s, loader-identity 0.33 s, Mermaid validation 17.90 s; 487.91 s total). The main executable reported 267 tests with one intentional skip and no failures.
- The regenerated 200,000-function performance report confirms 199,999 local proofs and zero resolver calls. `git diff --check` passed. Current worktree changes are limited to Class Recovery contract/service/codec/tests and this report; no SQLite implementation or Git path rename is in the diff.

### Performance and Process Reflection

Elapsed wall time from report creation is about 98 minutes 20 seconds; the interval since the prior checkpoint is about 36 minutes. Recorded waits in the latest interval include the failed scale run (512.59 s), successful focused scale run (298.03 s), targeted snapshot regression (0.41 s), and final full CTest run (487.91 s), totaling about 21 minutes 39 seconds. The initial failing full-suite duration and build-only time were not captured separately. Source inspection, debugging, and edits took roughly 10–14 minutes by timestamp subtraction; remaining time was build/test waiting and report updates. No parallel-agent/worktree conflicts, rebase, or duplicated work occurred. For similar work, preserve needed CFG facts before releasing their projection and add a small exact-shape regression before running a several-minute scale case.

### Final Outcome

The fast path is now validated and keeps the canonical resolver as the fallback. The snapshot-encoding lifetime bug is fixed and covered. Remaining plan gates are still open: P2/P4/P5/P8/P10/P11/P12 and general recursive MemorySSA. The sparse high-fan-in case passes but takes several minutes; representative-density scale acceptance remains unverified.

## Latest Increment Update — 2026-10-27 05:37 UTC

### Execution Timeline

- 05:00–05:18 UTC (approx.): Investigated durable node identity sorting after a preliminary 200,000-function sample appeared to spend roughly three minutes in the sort span. Added an initial pre-hash attempt and a 60-second guard; the filtered stress test failed after 333.64 seconds.
- 05:18–05:28 UTC (approx.): Replaced the ineffective process hash with captured 64-bit lexical keys. The focused identity suite first failed because its near-collision fixture mixed two anchor formats and therefore correctly used the exact fallback; changed the fixture to one format and reran the filter successfully (CTest 2/2, 0.07 seconds).
- 05:28–05:37 UTC (approx.): A second 200,000-function run failed after 346.16 seconds on the same duration guard. Inspection showed the measured span's C++ lifetime extended through the rest of the model-builder function. Scoped it to the sort and duplicate scan, then reran the 200,000-function test successfully (CTest 2/2; main stress case 371.58 seconds).

### Implementation Details

- [`semantic_node_identity_collision_index.cppm`](../services/class-recovery/src/semantic_node_identity_collision_index.cppm) captures one 64-bit lexical key per node when its identity string is still resident. Current `psm-node-sha256-v1-` anchors use their first 64 digest bits; exact string comparisons resolve equal keys, and mixed anchor formats fall back to full lexical comparison. Sorted handle order remains compatible with the later graph/entry-port merge.
- [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) stages the key at identity creation and scopes the telemetry span around only sorting and exact duplicate checking.
- [`class_recovery_identity_collision_tests.cppm`](../services/class-recovery/tests/class_recovery_identity_collision_tests.cppm) covers exact duplicate anchors, forced prefix collisions, no page-backed reads for distinct captured keys, malformed handles, and release. [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) records the duration and scratch payload in the sparse 200k artifact.
- The 200k artifact measured 800,000 keys, 6,400,000 bytes of lexical-key capacity, zero exact prefix-tie comparisons, and 136.011 ms for sorting plus duplicate validation. Earlier 171–192 second measurements were span-lifetime measurements, not valid timings for this operation.

### Problems and Resolutions

- The first process-hash implementation still read page-backed identity strings and did not meet the new 60-second guard. Replaced it with keys captured before table paging; the collision table remains authoritative for exact equality.
- A near-collision test initially mixed node-digest and generic anchor formats. The implementation correctly chose exact fallback, so the test's expected prefix-tie counter was inapplicable. The fixture now forces a prefix tie within one node-digest format.
- The telemetry span had function-scope lifetime, so its captured duration included later model-building phases. A tight lexical scope fixes the measurement. The two failed long stress runs were assertion failures caused by this instrumentation issue; both constructed the model successfully.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityCollisionIndex.*`: first attempt compiled but failed 1 of 4 identity cases due to the mixed-format fixture; corrected rerun passed CTest 2/2 (0.07 seconds; four identity cases and loader-identity target).
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts`: two exploratory runs failed only the 60-second span-duration assertion (333.64 and 346.16 seconds). After narrowing span lifetime, the final run passed CTest 2/2; the main stress case took 371.58 seconds and recorded 136.011 ms for the actual identity sort/duplicate scan.
- Generated artifact: [`TwoHundredThousandFunctionInventory.performance.md`](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md).
- Final `git diff --check` passed. Git emitted only the configured LF-to-CRLF advisories; `git status --short` shows edits in the active Class Recovery worktree and no rename entries. No SQLite implementation or main-checkout GTA5 migration files were changed in this increment.

### Performance and Process Reflection

This increment used approximately 37 minutes of elapsed wall time from the first optimization attempt to the final scale result. The focused C++ build took about 127 seconds on the first run because the service and test modules rebuilt; the corrected identity-only rerun took 6.6 seconds. Three filtered 200k CTest executions took 333.64, 346.16, and 371.58 seconds respectively; the first two were avoidable because the duration span had not been scoped. Source inspection revealed that the reported stage durations tracked nearly the entire remaining build, and the final scoped span provided the valid 136.011 ms measurement. No parallel worktree conflict, rebase, or duplicated implementation occurred. For similar performance work, verify span lexical lifetime before treating captured duration as a stage benchmark, then run the short collision suite before the expensive scale fixture.

### Final Outcome

The identity collision audit now has measured bounded scratch (12 bytes per graph node on 64-bit builds) and preserves exact anchor order and equality. The focused collision suite and sparse 200k stress case pass. The 10-million-operation representative-density gate and other P2/P4/P5/P8/P10/P11/P12 requirements remain open; this increment does not complete the overall Program Semantic Model objective.

## Latest Increment Update — 2026-10-27 05:45 UTC

### Execution Timeline

- 05:37–05:39 UTC (approx.): Audited the next performance artifact and found additional model-build spans whose RAII objects remained alive until the enclosing builder returned, so their captured durations included unrelated later work.
- 05:39–05:42 UTC (approx.): Scoped the pointer-call-input prepass, call-boundary binding, symbolic-entry-port indexing, and cross-table identity-merge spans to their actual completion points using explicit optional-span reset. Kept early-return failure paths covered by RAII destruction.
- 05:42–05:45 UTC (approx.): Rebuilt Class Recovery and ran the focused entry-only call-input integration test, then checked the worktree diff for whitespace errors.

### Implementation Details

- [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now closes `resolve_pointer_call_inputs` immediately after its batch-completion log, closes `bind_call_boundaries` after its own summary, closes `index_symbolic_entry_ports` after its final counters/log, and closes `merge_graph_and_entry_port_identity_anchors` after releasing its temporary collision index. This makes captured stage durations reflect those stages rather than the remaining lifetime of the monolithic build function.
- No SQLite code, database schema, package dependency, or Git path rename was added. The repository already has a snapshot-quota SQLite ledger; atomic directory rename is its existing snapshot-publication step. The unrelated main-checkout migration task uses “parameter renaming” as a workload label.

### Problems and Resolutions

- The previous 200k artifact showed several adjacent stages with nearly identical ~169-second timings, which was evidence of overly broad span lifetimes rather than independent stage costs. Tightened span closure points. A post-fix 200k timing sample has not yet been collected, so stage-level scale timings remain unverified.

### Validation

- `./build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls`: passed. The first invocation rebuilt the modified C++ module and dependent test modules; the command took about 156 seconds and CTest passed 2/2 targets.
- `./build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryScale.EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls`: passed 1/1 GoogleTest case in 18 ms.
- `git diff --check`: passed; only the repository's configured LF-to-CRLF advisories were printed.
- The expensive 200k fixture was not rerun for this span-lifetime correction. The focused input-binding integration exercises successful span completion and existing resolver/entry-only telemetry assertions; a representative scale timing remains the follow-up check.

### Performance and Process Reflection

Elapsed time for this continuation was about 8 minutes by wall-clock timestamps. Source/report review and span-boundary inspection took roughly 3 minutes; the required C++ module rebuild and CTest took about 156 seconds, and the direct GoogleTest rerun took under a second. One focused build command and one direct test command were run; no full suite was repeated because this correction concerns span lifetime and the focused fixture covers its call-binding path. No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. For similar changes, inspect the exact RAII lifetime before launching a scale test and first use a small fixture to validate compilation and span completion.

### Final Outcome

The four audited telemetry spans now close at their intended stage boundaries, and the focused service build/test passes. Their corrected durations on a representative 200k model have not yet been measured. All previously documented P2/P4/P5/P8/P10/P11/P12 gates remain open; the overall Program Semantic Model objective is still incomplete.

## Latest Increment Update — 2026-10-27 06:22 UTC

### Execution Timeline

- 05:45–05:55 UTC (approx.): Compared the 200k stage table with the current source and found six additional broad span lifetimes in ABI-demand discovery, recursive-component classification, field indexing, memory call-site indexing, memory-source projection, and interprocedural field projection. Converted them to explicit stage-end closure.
- 05:55–06:02 UTC (approx.): Ran the 200k VERIFY stress case. The formerly broad stage spans now measured individually; `memory_state_projection` remained a real 82.6-second cost on this fixture.
- 06:02–06:07 UTC (approx.): Added scale-test assertions that all thirteen audited stage spans are captured and stay below their explicit time bounds. Re-ran the 200k VERIFY case successfully (327.30 seconds).
- 06:07–06:22 UTC (approx.): Traced the remaining memory-state cost to one target-set query per callsite even when the model contains no field LOADs. Added a conservative no-read-fields gate and a telemetry/test assertion. The first build failed after 10.7 seconds due to one extra closing brace; corrected it and reran the 200k VERIFY case successfully (231.15 seconds).
- 06:22–06:24 UTC: Added the same no-LOAD contract assertions to the small entry-only call-input fixture, then ran that case and all fourteen `ClassRecoveryMemoryStateIntegration.*` cases successfully.

### Implementation Details

- [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now closes the previously broad `discover_forwarded_abi_formals`, `classify_recursive_stack_activations`, `compact_field_index`, `index_memory_call_site_occurrences`, `project_field_memory_sources`, `field_projection`, `packed_value_projection`, `probe_virtual_table_metadata`, and `memory_state_projection` spans immediately after their completion summaries. The 200k report now shows `bind_call_boundaries` at about 2.6–2.8 seconds, `index_symbolic_entry_ports` at about 3.6–3.8 seconds, and `field_projection` around 0.24 seconds; values near 170 seconds in earlier artifacts were oversized RAII lifetimes.
- The memory-effect pass now resolves call targets only when the model contains at least one non-write field. Without any LOAD field, no projected memory fact can consume interprocedural call effects, so the service records a skip attribute and avoids the per-callsite target scan. Any model with read fields follows the original target-resolution and conservative-open-effect path unchanged.
- [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) now bounds thirteen 200k stage durations, confirms that the no-LOAD fixture skipped memory call-target queries, and still verifies all existing semantic model counts and snapshot contents.
- The final scale artifact retains 200,000 functions, 999,999 occurrences, 399,999 relations, and 199,999 contexts/implicit entry ports. `memory_state_projection` fell from 82,561.4 ms to 435.726 ms after the no-read-fields gate. The filtered test's CTest duration fell from 327.30 s to 231.15 s across adjacent runs (96.15 s, or 29.4%, faster); this is single-machine evidence, not a universal benchmark.

### Problems and Resolutions

- The first build of the memory-query gate failed at compile time after 10.7 seconds because the newly nested loop had one extra closing brace, causing a cascade of syntax errors. Removed the extra brace; the corrected service and stress test build passed.
- The first corrected source run did not silently claim that call effects were irrelevant in all cases: the skip is gated by the absence of every non-write field. The stress regression checks this condition and checks that the resolver query count is zero for the no-LOAD scale fixture.

### Validation

- `./build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts`: successive 200k VERIFY runs passed with CTest 2/2. Main stress-case durations were 335.10 s after the first six span fixes, 333.39 s after the next three span fixes, 327.30 s after adding stage-bound assertions, and 231.15 s after skipping call-effect target queries when no LOAD fields exist.
- The final 200k run passed all thirteen captured stage-duration bounds, the explicit no-read-fields/query-count assertions, unchanged semantic counts, and snapshot VERIFY.
- `./build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryScale.EntryOnlyCallInputProofSurvivesCfgReleaseAndRejectsNonEntryCalls`: passed CTest 2/2 in 0.15 seconds; direct GoogleTest execution passed 1/1 in 12 ms. The small fixture verifies that call-target effect queries are skipped when there are calls but no memory LOAD fields.
- `./build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryMemoryStateIntegration.*`: passed CTest 2/2 in 0.65 seconds; direct GoogleTest execution passed all 14 memory-state integration cases in 692 ms, including direct/transitive, packed, volatile/atomic, loop, and residual-target LOAD paths.
- `git diff --check`: passed. Only the repository's configured LF-to-CRLF advisories were printed.
- No full Class Recovery suite or representative-density 10-million-operation run was repeated. Those broad gates remain open.

### Performance and Process Reflection

Elapsed time from the 05:45 checkpoint was about 39 minutes by UTC timestamps. Source inspection and implementation took roughly 10–13 minutes; the four 200k tests consumed 335.10, 333.39, 327.30, and 231.15 seconds, respectively. The failed compile took 10.7 seconds; the corrected compile was followed by a passing test. Each long run validated a distinct instrumentation or performance change, rather than repeating an unchanged full suite. The small no-LOAD contract test now covers future iteration without the scale run, and the full memory-state integration filter checks the unchanged read-field path. No agents, worktree conflicts, rebases, or duplicated implementation occurred.

### Final Outcome

The audited model-build spans now report scoped durations, and the no-LOAD 200k path avoids unnecessary call-target queries while preserving the read-field resolver path. The focused VERIFY and stage guards pass. P2/P4/P5/P8/P10/P11/P12 and the overall Program Semantic Model objective remain incomplete; the 10-million-operation scale gate, hard whole-build residency bounds, and full mandatory fixture matrix still need completion.

## Latest Increment Update — 2026-10-27 06:25 UTC

### Execution Timeline

- 06:24–06:25 UTC: Reviewed the current PSM-only diff, synchronized the Class Recovery module documentation with the no-LOAD memory-state shortcut, and ran `git diff --check`.

### Implementation Details

- [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md) now documents that interprocedural memory-effect target resolution is skipped only when there are no read-field candidates; any model containing a LOAD candidate retains the existing conservative resolution path.
- The current checkpoint contains only PSM/Class Recovery contracts, implementation, tests, module documentation, plan changelog, and this execution report. No SQLite or path-rename changes are part of this diff.

### Problems and Resolutions

- The optimization had not yet been described in the module overview. Added the explicit gate condition and its correctness boundary so future maintainers can distinguish the no-LOAD fast path from the unchanged LOAD path.

### Validation

- `git diff --check`: passed after the documentation update. It printed only configured LF-to-CRLF advisories.
- The latest focused 200k VERIFY, small entry-only no-LOAD regression, and fourteen memory-state integration tests passed before this documentation-only edit; they were not rerun because no executable code or test changed afterward.

### Performance and Process Reflection

This documentation/review increment took about one minute by UTC timestamps. Diff inspection and the README edit took under a minute; `git diff --check` completed in about one second. No build or test rerun was needed after the documentation-only change. No agents, worktree conflicts, rebases, or duplicated work occurred. For this kind of follow-up, keeping the fast-path invariant beside its design description avoids future rediscovery without adding another expensive scale run.

### Final Outcome

The no-LOAD memory-state optimization is now documented alongside its implementation and regression evidence. The existing PSM checkpoint is ready for the previously requested commit; the overall Program Semantic Model objective and remaining plan gates are still incomplete.

