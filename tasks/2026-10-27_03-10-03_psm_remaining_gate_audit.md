# Program Semantic Model Remaining-Gates Audit

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including required Global DFG changes, Core contracts, service behavior, observability, automatic whole-program analysis, durable compact indexing, and the unit, integration, and stress tests in `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full scope, inspect the current worktree and authoritative plan state, then make concrete progress on the highest-impact remaining requirement. Validate the focused change, document what remains, and keep the overall objective active until every required gate is complete.

## Execution Timeline

- 2026-10-27 03:10:03 UTC: Created this report before auditing remaining checklist gates and selecting the next implementation increment.
- Audited the unchecked plan gates. P2, P4, P5, P8, P10, P11, and P12 still have open requirements; selected P8 because the previous implementation recognized only exactly two recursive memory members.
- Generalized the solver to follow a bounded direct-call cycle of 2–16 functions, keeping the existing exact-store/base-return proof constraints and dynamic component telemetry.
- Added an A -> B -> C -> A fixture and report. The first VERIFY after replacing prose sketches with C code correctly rejected the stale golden; reviewed the generated diff, used the documented REWRITE mode for the one report, then reran VERIFY.
- Recorded that SQLite is pre-existing: `vcpkg.json` declares `sqlite3`, and `services/class-recovery/CMakeLists.txt` links it for `semantic_snapshot_quota_ledger.cppm`. The P8 increment made no change to this existing snapshot-quota ledger.
- 2026-10-27 03:27 UTC: Re-audited the current resolver and found the initial byte-preflight edit had left the former two-member acquisition loop in place. Replaced it with cycle ordering over the already acquired component members, added the recursive-memory peer-body budget regression, and documented the 128 MiB option.
- The first build of that correction failed in 22 seconds because the telemetry severity enum uses `warning`, not `warn`. Fixed the enum spelling; the subsequent focused build and report verification passed.
- 2026-10-27 03:29 UTC: The complete Global DFG CTest target passed after the focused recursion checks.
- 2026-10-27 03:38 UTC: The full Class Recovery CTest suite passed 3/3: the main test executable (553.01 s), loader-identity test (0.33 s), and Mermaid validation (18.77 s), for 571.80 s total. The first PowerShell invocation omitted `./` and failed command lookup immediately; rerunning as `./build.bat` succeeded.
- 2026-10-27 03:48 UTC: Reviewed the generated 200,000-function resource report and the symbolic-entry stage. The 199,999-call high-fan-in sample completes, but `index_symbolic_entry_ports` alone takes 264,357 ms. Its loop performs one call-site snapshot and at least one call-input resolution for each static site; `resolve_call_input` acquires the caller body before locking. This is a high-value optimization candidate, but the existing aggregate telemetry does not isolate body-reload time, so it is not yet proven that reloads explain the full stage duration.
- 2026-10-27 04:04 UTC (approx.): Tried a narrowly guarded fast path that resolves an untouched register input from the caller's detached CFG projection when the call is the first operation reached by the sole normal synthetic-entry edge. The focused 200,000-function test rebuilt successfully but failed after 512.59 seconds: the path hit 0 of 199,999 expected sites, while the full resolver still handled all 199,999 inputs. The measured symbolic-entry stage in that run was 311,696 ms; no speedup is attributable to this change. Do not rerun the long fixture until the rejected predicate or bypassed call path is identified.
- 2026-10-27 04:12 UTC: Checked both checkouts after a question about SQLite and “rename.” At that time, the isolated `re/global-isolated-dfg` worktree had three modified Class Recovery files and no Git rename records. The separate `C:\RE\re` checkout had runtime/project, SQLite projection-store, and runtime-test modifications plus a GTA5 migration report; those were outside this Class Recovery worktree and were not edited here. In that report, “parameter renaming” was an RPC workload name, not a Git file rename. This is a historical status snapshot, not the current main-checkout status.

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

The no-LOAD memory-state optimization is documented alongside its implementation and regression evidence. That checkpoint was committed as `740f00dc`; the guarded-projection frontier below is a newer uncommitted increment. The overall Program Semantic Model objective and remaining plan gates are still incomplete.

## Latest Increment Update — 2026-10-27 06:50 UTC

### Execution Timeline

- 06:35–06:42 UTC (approx.): Continued the open P5 investigation for guarded field-slot constraints crossing an intermediate call projection. Added an explicit unsupported frontier for exact projection ancestry that includes a function-local guard.
- 06:42–06:48 UTC (approx.): Added the three-function reader/guarded-relay/writer regression and paired semantic-model and raw Global DFG reports. Reviewed the generated report diff after the first snapshot VERIFY identified stale model identity and frontier wording.
- 06:48–06:50 UTC: Rewrote only the reviewed report snapshots, confirmed the configured snapshot mode is VERIFY, ran all 17 `ClassRecoveryRegularTypeGraph` cases, and reran Mermaid validation.

### Implementation Details

- [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now detects a guarded ancestor only when every projection hop in the ancestry is exact. It emits `guarded_interprocedural_field_slot_type_constraint_unsupported`, marks the type-constraint result partial, and records span/log telemetry. The solver deliberately emits no cross-function type compatibility for this case.
- [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) adds `ReportsGuardedIntermediateFieldSlotProjectionFrontier`, covering reader → guarded relay → guarded writer, exact projection provenance, no fabricated `SameType`/`ExactBits`/compatibility relation, telemetry, and paired reports.
- Generated reports: [`semantic report`](../services/class-recovery/tests/reports/semantic_model/GuardedIntermediateFieldSlotProjectionReportsFrontier.md) and [`Global DFG report`](../services/class-recovery/tests/reports/global_dfg/control_flow/GuardedIntermediateFieldSlotProjectionReportsFrontier.md).

### Problems and Resolutions

- The first snapshot VERIFY correctly detected that tightening exact-chain validation changed model identity and frontier wording. Reviewed the output, rewrote the two affected snapshots, and verified them under the configured VERIFY build. This is a diagnostic frontier only; cross-function guard composition remains unimplemented, so this does not close P5.
- A read-only status check of the main checkout at 06:50 UTC showed only `runtime/project/project_session.cppm` and two new test-snapshot schema files; there were no current SQLite changes or Git rename entries. Earlier report references describe pre-existing code and the historical 04:12 status check, not this P5 increment.

### Validation

- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.*`: passed 17/17 in 3.961 seconds; CMake snapshot mode was `VERIFY`.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure`: passed 1/1 in 30.58 seconds.
- `git diff --check`: passed after updating the task report and plan changelog; only configured LF-to-CRLF advisories were printed.

### Performance and Process Reflection

This follow-up took about 15 minutes by UTC timestamps. Code/test review and the narrow regression were the main work; the direct 17-case run took 3.961 seconds and Mermaid validation took 30.58 seconds. Snapshot REWRITE caused a CMake reconfigure and broader rebuild, so the next snapshot-only correction should avoid toggling the global build mode when the existing generated reports can be validated directly. No agents, worktree conflicts, or Git path renames occurred in this increment.

### Final Outcome

The guarded intermediate projection now has an explicit, tested uncertainty frontier and paired reports. P5 remains open because composing guards across the full call chain is still required; other Program Semantic Model gates also remain incomplete.

## Latest Increment Update — 2026-10-27 07:12 UTC

### Execution Timeline

- 06:50–06:53 UTC: Added an integration regression for an unconditional writer calling a guarded relay. Its first VERIFY run failed as intended: the solver emitted a type relation with no frontier because it inspected only the outer caller context.
- 06:53–06:56 UTC: Moved the exact source-ancestry guard check ahead of current-context classification. The new test then passed in REWRITE, proving the spurious relation was withheld and the frontier/telemetry appeared.
- 06:56–07:01 UTC: Reviewed an existing guarded shared-helper report diff. It changed only model identity/completeness/frontier counts in the semantic report and model identity in the Global DFG report. Added an explicit frontier assertion to that regression and rewrote those two snapshots.
- 07:01–07:12 UTC: Ran the complete 18-case regular-type graph filter in VERIFY, parsed the updated Mermaid reports, checked whitespace, and updated this report and the plan changelog.

### Implementation Details

- [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now checks exact projection ancestry before treating a field candidate as unguarded. When any exact source ancestor carries a function-local or incomplete context, it rejects the candidate, emits one bounded `guarded_interprocedural_field_slot_type_constraint_unsupported` frontier, and reports partial span/log telemetry.
- [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) adds `RejectsUnconditionalTypeConstraintThroughGuardedIntermediateRelay`. The test first reproduced the unsound relation, then verified no unconditional type-assignability/compatibility/identity edge survives the fix. `ProjectsGuardedSharedHelperFieldsWithSeparateContexts` now asserts that caller-specific projections retain an explicit type-slot frontier.
- Reviewed and updated the existing paired reports [`RegularTypeGraphGuardedSharedHelperProjection.md`](../services/class-recovery/tests/reports/semantic_model/RegularTypeGraphGuardedSharedHelperProjection.md) and [`Global DFG counterpart`](../services/class-recovery/tests/reports/global_dfg/control_flow/RegularTypeGraphGuardedSharedHelperProjection.md). The semantic report now shows partial completeness and the frontier; both caller views and their helper-local type-use evidence remain present.
- Added the new paired reports [`UnguardedWriterThroughGuardedRelayKeepsFrontier.md`](../services/class-recovery/tests/reports/semantic_model/UnguardedWriterThroughGuardedRelayKeepsFrontier.md) and [`Global DFG counterpart`](../services/class-recovery/tests/reports/global_dfg/control_flow/UnguardedWriterThroughGuardedRelayKeepsFrontier.md).

### Problems and Resolutions

- The first regression run failed three assertions: no frontier was emitted, a type relation connected the unconditional STORE to the guarded projected read, and telemetry did not report the frontier. Root cause: guarded ancestry was only inspected inside the branch where the current projected row had its own typed guard. Checking the source chain unconditionally fixed all three symptoms.
- The first full regular-type VERIFY after the code fix found stale snapshots in the existing guarded shared-helper case. The reviewed semantic diff reflected the new explicit partial frontier; the Global DFG diff changed only the model digest. Updated those exact snapshots, added an assertion for the new frontier, and reran the full filtered suite.

### Validation

- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.ReportsGuardedIntermediateFieldSlotProjectionFrontier:ClassRecoveryRegularTypeGraph.RejectsUnconditionalTypeConstraintThroughGuardedIntermediateRelay`: passed CTest 2/2; the mode switch rebuilt the Class Recovery test modules in about 149 seconds.
- `build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsGuardedSharedHelperFieldsWithSeparateContexts`: passed CTest 2/2 and rewrote only the two reviewed report snapshots; rebuild took about 140 seconds.
- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.*`: passed CTest 2/2, including all 18 regular-type cases; rebuild took about 154 seconds.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure`: passed 1/1 in 18.94 seconds after the final snapshot update.
- `git diff --check`: passed; only configured LF-to-CRLF advisories were printed.
- One exploratory full-filter direct execution before snapshot refresh ran 18 cases: 17 passed and one failed only because the existing helper report snapshots were stale. This discrepancy was resolved and the final VERIFY filter passed. The complete Class Recovery suite and overall PSM gates were not rerun for this focused change.

### Performance and Process Reflection

This increment took about 22 minutes by UTC timestamps. Investigation and code/test edits took roughly 15 minutes; build/test and report-validation waits consumed about 7 minutes. The expected first regression failure took 28.5 seconds and established the bug. The two snapshot-mode switches caused the largest costs: REWRITE rebuilt the test target in about 140 seconds and VERIFY rebuilt it in about 154 seconds. Focused tests themselves completed in under one second; Mermaid validation took 18.94 seconds. Switching the global snapshot mode back and forth was expensive, but was necessary here to update only reviewed snapshots and then prove the complete regular-type filter in VERIFY. No agents, parallel-worktree conflicts, rebases, or duplicated work occurred.

### Final Outcome

Guarded projection ancestry can no longer silently become an unconditional field-slot type relation, including when the outer caller is unguarded. Raw field projections and regular-type views remain available with a visible partial frontier. Cross-function guard composition is still not implemented, so P5 and the full Program Semantic Model objective remain open.

### Follow-up Note — 2026-10-27 07:15 UTC

- Synchronized [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md) with the new conservative behavior: an exact projected ancestry containing a local/incomplete guard is excluded from slot typing and reports a partial frontier; source field evidence and provenance stay queryable. The README explicitly says that this does not implement cross-function guard composition.
- Rechecked the task worktree diff after a status question: it contains no SQLite file edits and no Git path renames. `git diff --check` passes; Git prints only its configured LF-to-CRLF advisories. The 18-case regular-type VERIFY and Mermaid validation recorded above remain the latest executable validation because this follow-up changed documentation only.
- The remaining P5 guard-composition work and the larger PSM plan remain active and incomplete.

## Latest Increment Update — 2026-10-27 07:50 UTC

### Execution Timeline

- 07:15–07:28 UTC (approx.): Reproduced the remaining frontier in the new three-function matching-guard case and instrumented a temporary test diagnostic. The evidence showed that both guard operands mapped to the same `+0x8` field coordinate through exact receiver projections, but canonical-constant comparison still rejected the route.
- 07:28–07:31 UTC: Found that the new normalization read `SemanticNodeIndexTable::view(occurrence)`, where `view` expects a sorted row position. Switched to `operator[]`, which follows the occurrence-to-row permutation. The focused matching-guard test then passed.
- 07:31–07:38 UTC (approx.): Added a second caller with `type == 2` through the `type == 1` relay, asserting a frontier and no field-slot relation. Reviewed the initial generated reports and the two existing report diffs caused by the more specific frontier explanation.
- 07:38–07:44 UTC (approx.): Rewrote the two paired reports for the matching/mismatched fixture, refreshed only the reviewed stale message/model-identity snapshots, removed obsolete frontier-only snapshots, and updated module/report documentation.
- 07:44–07:50 UTC: Ran all 18 regular-type graph tests in VERIFY, ran Mermaid validation, and checked the final diff for whitespace and scope.

### Implementation Details

- [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now builds bounded guard-formula keys for complete typed DNF contexts. It normalizes exact field operands by owner-relative byte/bit coordinates while rebasing them across every exact receiver projection hop; stable constant operands share canonical identities. A caller's every route must imply a guarded source route at every hop. Equal guards can produce contextual MAY assignability; an unguarded caller, mismatched discriminator, unsupported operand, or incomplete context retains the explicit partial frontier.
- [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) extends `ComposesGuardedFieldSlotContextAcrossIntermediateRelay` with two callers: `type == 1` matches the relay and receives MAY STORE-to-LOAD assignability with both call hops in provenance; `type == 2` does not match and receives no slot relation. The existing unconditional-writer test remains as a separate negative case.
- Generated and reviewed [`semantic-model report`](../services/class-recovery/tests/reports/semantic_model/GuardedIntermediateFieldSlotProjectionComposition.md) and [`Global DFG report`](../services/class-recovery/tests/reports/global_dfg/control_flow/GuardedIntermediateFieldSlotProjectionComposition.md) show both routes and the mismatch frontier. The stale frontier-only reports from the superseded version of the same test were removed. [`reports/README.md`](../services/class-recovery/tests/reports/README.md) indexes the new pair.
- Updated [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md) and appended the P5 limitation/scope note to [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

### Problems and Resolutions

- The first focused regression still emitted a frontier after the formula implementation compiled. Root cause was occurrence-handle misuse against a sorted identity table: `view()` selected a row ordinal, not the stable occurrence. `operator[]` uses the occurrence-to-row permutation; the positive regression then passed.
- A test compile failed once in 6.7 seconds because a fourth prose initializer was passed to `verify_semantic_reports` where the fourth parameter is a value-flow-origin vector. Moved the prose into the existing `must-not` vector and rebuilt successfully.
- The snapshot command `--snapshot-mode=update` failed in 0.36 seconds because the build script only supports `VERIFY` and `REWRITE`. Switched to `REWRITE`; it completed the focused run and passed. Two later regular-type reports were stale only in the model digest/frontier wording, and the new report changed only the reviewed C-sketch function name. Compared each diff and copied the exact generated reports into the golden directories before final VERIFY.
- The first full regular-type VERIFY after the implementation ran 18 cases: 16 passed and 2 failed only on the two stale snapshots. After those reviewed snapshot updates, all 18 passed. No SQLite manifest, ledger, or Git path was changed; the `sqlite3` package line in build output was `vcpkg` listing already installed dependencies.

### Validation

- The focused `ComposesGuardedFieldSlotContextAcrossIntermediateRelay` case passed after the occurrence-index fix and is included in the final 18-case VERIFY run. The isolated run after the final C-sketch name edit first detected only stale report text; after refreshing those two reviewed snapshots, the complete filter passed.
- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.*`: passed CTest 2/2; the main GoogleTest executable ran all 18 selected cases successfully, and the loader-identity target passed.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure`: passed 1/1 in 17.89 seconds with the final report text.
- `git diff --check`: passed; Git printed only configured LF-to-CRLF advisories.
- The complete Class Recovery suite and the remaining PSM plan gates were not run or claimed complete in this increment.

### Performance and Process Reflection

This increment took about 35 minutes from the 07:15 UTC report checkpoint to the 07:50 UTC final validation. Code review, diagnosis, and edits took about 24 minutes; builds and test/report waits took about 11 minutes. The first changed-module build after correcting occurrence access took about 151 seconds because it rebuilt dependent test modules. Switching snapshot mode to REWRITE and back to VERIFY caused roughly 101-second and 92-second reconfigurations. Focused test executions were under one second; the final 18-case filter took 0.45 seconds, and Mermaid validation took 17.89 seconds. The `UPDATE` spelling error, one test-argument compile failure, and stale snapshots were short recoverable detours; report diffs were limited to reviewed identity/frontier/source-sketch changes. For future report-only changes, one reviewed generation followed by direct snapshot replacement avoids a second mode-switch rebuild. No agents, worktree conflicts, rebases, or duplicated implementation occurred.

### Final Outcome

Exact multi-hop guard composition is implemented and tested for field-slot constraints, including the matching and mismatched discriminator cases. Unsupported or incomplete contexts remain explicit frontiers. Other predicate/operand shapes, broader P5 requirements, the remaining P2/P4/P8/P10/P11/P12 gates, and the overall Program Semantic Model objective remain open; no commit was made in this increment.

## Latest Increment Started — 2026-10-27 07:57 UTC

- Resumed the active full-objective audit from authoritative worktree `re/global-isolated-dfg`. The previous increment is verified: all 18 regular-type graph tests passed and Mermaid validation passed.
- P5 remains unchecked in the design plan. The documented gaps include capability-variance compatibility solving, polymorphic nested-field closure, and unsupported operand/context forms. This increment will implement the next concrete P5 gap from current contracts and tests; the overall objective remains active.

## Latest Increment Update — 2026-10-27 08:04 UTC

### Execution Timeline

- 07:57–08:00 UTC: Re-read the P5 variance contract, the regular type-graph implementation, and the existing recursive/pointer-variance tests. Identified that the tests covered nested recursion and contravariance separately but did not check contravariant nested-field provenance.
- 08:00–08:01 UTC: Added `PreservesContravarianceInNestedPointerFieldConstraint` and ran its focused VERIFY filter. The first run built in 18.07 seconds and failed because the fixture accidentally removed the root read-capability evidence along with the nested evidence.
- 08:01–08:02 UTC: Restored the root read requirement and reran the focused filter. The 16.75-second command built successfully but two assertions showed that dependency field handles remained in covariance order while the pointee facts and occurrences had been reversed.
- 08:02–08:04 UTC: Normalized dependency source/destination field handles with the pointee direction, updated the regression to check those aligned handles and occurrences, and rebuilt the dependent Class Recovery targets. The focused VERIFY passed, followed by the complete regular-type graph filter.

### Implementation Details

- [`semantic_regular_type_graph.cppm`](../services/class-recovery/src/semantic_regular_type_graph.cppm) now stores contravariant dependency field indexes in the same normalized direction as its points-to fact indexes and field-content occurrences. Dependency deduplication keys use that normalized pair too. This keeps the provenance attached to a nested write constraint internally consistent.
- [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) adds a focused case with a covariant root read constraint and a nested contravariant write constraint. It checks the reversed pointee nodes, reversed source/destination field rows, content occurrences, capability evidence, dependency parent/child linkage, telemetry, and the absence of `SameType`/`ExactBits` fabrication.
- [`src/README.md`](../services/class-recovery/src/README.md) documents the normalized variance direction for dependency provenance. The P5 history in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records the correction without marking the broader P5 gate complete.

### Problems and Resolutions

- The first regression fixture cleared the original root capability fact, so the service correctly returned no root constraint. Restored the root read fact and retained only the nested write fact needed for this case.
- The second run exposed the implementation bug: `SemanticRegularTypeGraphTypeConstraint` reversed its field handles for contravariance, but `SemanticRegularTypeGraphConstraintDependency` reversed only the points-to facts and content occurrences. Updated dependency creation and its deduplication key to normalize all endpoints together.

### Validation

- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.PreservesContravarianceInNestedPointerFieldConstraint`: passed CTest 2/2 after the fix. The post-fix rebuild took approximately 122.7 seconds because dependent Class Recovery modules were rebuilt; the selected GoogleTest case completed successfully.
- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.*`: passed CTest 2/2; all 19 selected regular-type graph cases passed. The incremental command took 2.40 seconds; the main test target took 0.45 seconds.
- `git diff --check`: passed; Git printed only the repository's configured LF-to-CRLF advisories.
- Mermaid report validation was not rerun because this increment did not edit any generated report snapshots. The larger PSM suite and the other open gates remain unverified.

### Performance and Process Reflection

This increment took about 7 minutes 30 seconds wall-clock from the 07:57 UTC checkpoint. Inspection and edits consumed about 4 minutes 50 seconds; three focused build attempts and the final regular-type filter consumed about 2 minutes 40 seconds. The three focused command durations were 18.07 seconds (fixture assertion failure), 16.75 seconds (two provenance assertions exposed the implementation bug), and approximately 122.7 seconds (post-fix dependency rebuild and pass). The final 19-case filter took 2.40 seconds, with no rebuild. Mermaid validation was skipped because report content did not change. No packages, SQLite-related files, Git path renames, parallel agents, worktree conflicts, or duplicated work were involved. A small synthetic fixture made the mismatch obvious and avoided the cost of generating or refreshing report snapshots.

### Final Outcome

Nested write-capability constraints now have consistent normalized field and points-to provenance. The focused regression and all 19 regular-type graph tests pass. This increment does not complete capability-variance compatibility solving, general polymorphic nested-field closure, the remaining P5 gate, or the active overall Program Semantic Model goal; no commit was made.

## Latest Increment Started — 2026-10-27 08:06 UTC

- P5 audit found field-slot type inference still rejects all affine/array observations, and guard normalization also rejects affine field operands. This leaves otherwise exact array-element read/write and guard contexts disconnected.
- This increment is extending affine field identity only when each index is either a canonical constant or is carried through a unique exact call-argument binding at every projection hop. Ambiguous, computed-without-exact-binding, recursive-activation, malformed, or over-budget routes must remain frontiers/rejections.

## Latest Increment Update — 2026-10-27 08:06–08:37 UTC

### Execution Timeline

- 08:06–08:14 UTC (approx.): Audited the P5 field-slot solver and selected affine element type-view aggregation as the next bounded extension. The implementation groups by owner, base offset, payload width, bit map, and stride shape; runtime indices remain provenance and do not become identity.
- 08:14–08:20 UTC (approx.): The first `ClassRecoveryTypeCapability*.*` run exposed three failures. Two were report/model regressions: projected rows through COPY aliases were rejected by a literal caller-root membership check. The third was a synthetic guard fixture with no function manifest.
- 08:20–08:23 UTC: Added focused diagnostics. They showed caller projections carried exact call-argument edges but their source actual (occurrences 28/29) was a COPY alias of the caller-group root (occurrence 31), so the literal-root check was too strict. Added the function manifest to the isolated guard test.
- 08:23–08:25 UTC: Removed the caller-root literal check while keeping exact receiver call-edge validation against source-owner roots. The 13-case type-capability filter then passed, including both report snapshots.
- 08:25–08:30 UTC (approx.): Optimized affine stride indexing to sort the bounded arena in place, removed an unused per-field shape directory, and added an integration fixture with two Low P-code 2D `PTRADD` equations. Generated a semantic-model report and paired raw Global DFG report.
- 08:30–08:37 UTC: Ran the focused 2D test, the complete 14-case type-capability filter, the 19-case regular-type graph filter, Mermaid validation, and `git diff --check`; all passed.

### Implementation Details

- [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now indexes affine array-element shapes under an independent cap of 1,000,000 terms. A term contributes its signed byte stride to a sorted compact arena; its index occurrence is separately added to relation support. Same owner/base/width/packed-map/stride shape can carry MAY type constraints across distinct runtime indexes. Different stride shapes remain separate. No SameObject, SameType, or ExactBits relation follows from shape equality.
- The fixed candidate row is 48 bytes, so the 250,000-row candidate cap retains at most 12 MB of row payload. The affine arena retains at most 8 MiB of signed 64-bit stride payload. In-place arena sorting eliminates one temporary heap vector per affine field; an unused 16 MiB maximum per-field shape directory was removed.
- Exact projection validation no longer requires the call actual to be literally listed as a caller object-group root. The projected row records the caller owner view and actual; a matched exact call-argument relation must still bind that actual to a root of the source owner. This preserves a type relation for the real COPY alias in `PointeeReadWriteCapabilitiesAcrossMatchedCalls` without accepting an unproven callee receiver.
- [`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) now checks 1D equal/different stride shapes, a permuted 2D stride multiset, index provenance, no identity edges, use-bound propagation, and the explicit affine-term budget frontier. A real Low P-code integration test builds two independent 2D `PTRADD` chains with strides 16 and 4 and swapped row/column values.
- New reviewed report baselines: [`semantic model`](../services/class-recovery/tests/reports/semantic_model/TwoDimensionalArrayElementTypeShapeAcrossIndices.md) and [`raw Global DFG`](../services/class-recovery/tests/reports/global_dfg/control_flow/TwoDimensionalArrayElementTypeShapeAcrossIndices.md). [`reports/README.md`](../services/class-recovery/tests/reports/README.md), [`src/README.md`](../services/class-recovery/src/README.md), and this plan now describe the feature and its guard limitation.

### Problems and Resolutions

- The initial 13-case filter failed three tests: (1) exact COPY-aliased receiver projections were counted unsupported, suppressing one shared-slot assignability relation and making two report snapshots stale; (2) `KeepsGuardedFieldSlotTypeUseWithinTheExactContext` admitted only its unguarded tag candidate because its synthetic model had no function manifest, so typed guard normalization correctly rejected the context. Requiring caller projection provenance plus the exact call argument (instead of actual-as-root identity) restored the legitimate relation; adding one synthetic manifest restored the guard test.
- Adding canonical identity strings to synthetic constants alone did not fix the guard test; the missing function manifest was the actual cause. The final fixture includes stable constant identities as realistic evidence.
- The affine-guard route remains unsupported: local guard-field lookup and guard-key normalization still reject affine address terms. No guard relationship is inferred from matching array stride alone; this limitation is recorded explicitly and remains P5 follow-up work.

### Validation

- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryTypeCapability*.*`: final CTest 2/2 passed; direct executable ran all 14 selected GoogleTests, 14/14 passed in 0.224 seconds. The full dependent-module rebuild after changing the solver took about 109 seconds; the subsequent rebuild after in-place stride indexing and 2D unit coverage took about 106 seconds.
- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RelatesTwoDimensionalArrayElementTypesAcrossIndices`: passed CTest 2/2 in 13.35 seconds including incremental build; selected GoogleTest passed in 11 ms. The first 2D report artifacts were created and reviewed under snapshot VERIFY.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.*`: passed all 19 GoogleTests in 0.579 seconds.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure`: passed 1/1 in 17.59 seconds with the new paired reports present.
- `git diff --check`: passed in 0.12 seconds; only configured LF-to-CRLF advisories appeared. The full Class Recovery suite and the 10-million-operation density/resource gate were not run.

### Performance and Process Reflection

This increment took about 31 minutes wall-clock from the 08:06 UTC checkpoint. Investigation and implementation took approximately 26 minutes; C++ build/test and Mermaid waits consumed roughly 5 minutes. One complete dependent rebuild took about 109 seconds and one more took about 106 seconds; these were needed after solver/interface and test-module changes, not repeated unchanged validations. Four earlier focused test commands took 12.39, 13.03, 12.29, and 13.12 seconds; the first two exposed fixture/setup gaps, the third fixed the guard fixture, and the fourth was a diagnostic report run before the projection correction. A second diagnostic report run took 12.80 seconds. The final focused 2D build took 13.35 seconds. Direct filters took 0.224 seconds (14 capability cases) and 0.579 seconds (19 regular-type cases); Mermaid validation took 17.59 seconds. About 7 minutes were spent reproducing and narrowing the two distinct regression causes; temporary debug output was removed before final verification. No agents, worktree conflicts, rebases, duplicated implementation, or external-storage changes occurred. A single up-front diagnostic assertion for root membership and fixture manifests would have reduced the failed focused iterations.

### Final Outcome

Affine array element type views now aggregate across equal one- and multidimensional stride shapes while retaining dynamic index provenance. The end-to-end Low P-code fixture generates paired reports and checks that relations remain type-only. The capability and regular-type regression filters and report parser pass. Guarded affine index normalization, broader P5 type-constraint work, the complete Class Recovery suite, and the overall Program Semantic Model plan remain open; this increment does not claim the larger goal is complete.

## Verification Follow-up Started — 2026-10-27 08:37 UTC

### Execution Timeline

- 08:38–08:45 UTC: Ran `build.bat class_recovery --test --snapshot-mode=verify`. CTest took 400.51 seconds. The test executable ran 273 cases: 269 passed, one process-isolated case was skipped by design, and three failed.
- 08:45–08:46 UTC: Inspected `LastTest.log` and the generated report diffs. Two failures were stale semantic and raw-DFG snapshots: the updated guard solver withheld type compatibility where a complete caller guard could not prove the source field guard after multi-hop rebasing, and emitted an explicit frontier instead. The prior reports contained the unsupported type relation.
- 08:46–08:48 UTC: The third failure expected 10 memory call-target batch spans in a 100,000-callsite fixture that explicitly has no LOAD fields. The memory-state pass correctly skipped those queries; updated the test to assert the skip attribute and zero target-query batches.
- 08:48 UTC: Copied the four generated reports for the two guarded fixtures into their reviewed snapshot paths.
- 08:48–08:50 UTC: Reran the three formerly failing tests with `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=...`; CTest passed both test targets, including the 39.55-second 100,000-callsite case.
- 08:50–08:51 UTC: Promoted the changed inference semantics to rule set v40, updated identity/snapshot validation for current and historical versions, fixed the affine-stride arena byte-budget comment, and recorded the version change in the plan. A full report rewrite and verify remain pending.

### Implementation Details

- The active worktree contains no SQLite changes and no Git path renames. SQLite is pre-existing in `services/class-recovery/src/semantic_snapshot_quota_ledger.cppm`, where it records snapshot publication quota metadata. “Alpha-renaming” refers to deterministic per-function canonical slots for DFG `unique` temporaries; it is not a file rename. The snapshot store also uses an atomic filesystem rename when publishing a complete generation.
- `class_recovery_stress_tests.cppm` now checks the no-LOAD memory-target-query skip in the large call-fan-in fixture rather than expecting spans for work the service intentionally omits.
- Four snapshots for `S1_4InterproceduralChildReturnViews` and `ProgramSemanticModelMegaInterproceduralRecovery` now display the guard-rejection frontier. The raw Global DFG graph structure is unchanged; its report's embedded semantic model ID changes with the model facts.
- `core/contracts/class_recovery.cppm` now defaults to rule set v40. The Class Recovery identity and snapshot codec recognize v40 while preserving v39 and earlier versions as legacy inputs. No snapshot schema bump is needed because row encodings did not change.

### Problems and Resolutions

- The full suite exposed two reports that expected cross-function field-slot type relations even though the complete typed contexts did not prove the guards equivalent after exact field-path rebasing. The new frontier is conservative and retains the field and call provenance. The existing matching-guard integration and mismatched-guard tests cover the positive and negative paths; the generated reports were updated to the reviewed result.
- One scale test's span-count expectation contradicted the fixture's asserted `model.fields.empty()` condition and the service's no-LOAD fast path. The test now verifies the skip flag and zero memory-call-target batch spans.
- The new affine element-shape inference and generalized multi-hop guard handling change derived facts. Bumped the rule set to v40 so stored models built under v39 cannot masquerade as current; snapshot schema remains stable.

### Validation

- Full VERIFY before the corrections: 269/273 tests passed, 1 intentionally skipped; the three failures are documented above. Mermaid validation passed, parsing 5,233 diagrams across 738 reports in 17.77 seconds.
- Focused rerun after report and telemetry-test fixes: `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate:ClassRecoveryScale.HundredThousandCallerSitesFeedSharedHandler:ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` passed CTest 2/2. The selected GoogleTests passed, including the 39.55-second scale case.
- Snapshot compatibility filter: `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.RejectsSnapshotsWithoutRuleSetIdentity:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively` passed CTest 2/2 after updating the v46 fixture to downgrade v40 to its intended historical v26 marker.
- Full REWRITE: `build.bat class_recovery --test --snapshot-mode=rewrite` passed CTest 3/3. The Class Recovery executable ran 273 cases (272 passed, one process-isolated case skipped); Mermaid validation parsed 5,233 diagrams across 738 reports. CTest total was 406.59 seconds; the executable took 388.57 seconds and Mermaid validation 17.81 seconds.
- Full final VERIFY: `build.bat class_recovery --test --snapshot-mode=verify` passed CTest 3/3 with the same 273-case outcome. CTest total was 406.59 seconds; the executable took 388.57 seconds and Mermaid validation 17.81 seconds. Generated reports compared successfully with the regenerated snapshots.
- `git diff --check` passed; Git printed the configured LF-to-CRLF working-copy advisories only.

### Performance and Process Reflection

The first full VERIFY took 400.51 seconds and surfaced both semantic snapshot drift and one outdated telemetry expectation; the 100,000-callsite test accounts for about 40 seconds of the executable runtime. The focused three-test rerun took about 65 seconds including test compilation and completed without another implementation failure. Snapshot migration validation required an approximately 2.5-minute dependent test rebuild after changing the core contract version. The full REWRITE and final VERIFY each took 406.59 seconds of CTest time, excluding their respective build/reconfigure time; `build.bat` rebuilt the test-module dependency graph after each snapshot-mode switch, adding avoidable workflow overhead. The test output confirmed `sqlite3` is a pre-existing package and no SQLite source was changed. No Git path rename occurred: alpha-renaming is the existing per-function normalization of graph-local `unique` temporaries, and atomic directory rename is existing snapshot publication behavior. No agents or worktree conflicts occurred.

### Final Outcome

The three initial full-suite failures have focused fixes. Snapshot migration coverage, full REWRITE, and final VERIFY now pass with rule set v40, and all regenerated reports parse. Affine guarded-array contexts, the rest of P5, P2/P4/P8/P10/P11/P12, and the overall Program Semantic Model objective remain open. A verified checkpoint commit is being created before continuing into the next open requirement.

## Next P5 Increment Started — 2026-10-27 11:07 UTC

- The latest full suite passed after the v40 rule and report updates, and checkpoint `8e7970b8` was created.
- The current P5 gap is explicit: `find_local_guard_field` and `append_guard_field_key` reject affine address terms, so guards on `object[index].tag` cannot qualify compatible type views of fields in that same exact element. This increment targets local and provably rebased affine guard paths, with strict index provenance; equal stride alone must never merge distinct runtime elements.
- Planned regression coverage: equal owner/base/stride with the same index expression, same stride with different index occurrences, different stride, packed subranges, budget exhaustion, and an end-to-end Low P-code guarded array-element case with a paired semantic/raw-DFG report. Cross-function index substitutions without exact proof must remain explicitly unresolved.

### Affine Guard Implementation Progress — 2026-10-27 11:24 UTC

- `services/class-recovery/src/semantic_type_constraints.cppm` now canonicalizes typed-guard array terms, interns canonical index constants, scopes dynamic index identities by function and occurrence, combines repeated coefficients with overflow checks, includes affine paths in guard formula keys, and requires the guard operand and candidate access to select the same rebased element.
- `KeepsGuardedFieldSlotTypeUseWithinTheExactContext` now includes matching index `i` and a same-stride different index `j`; the conditional relation remains for `i`, while both fields at `j` are rejected. The report's `unrelated_guard_rejection_count` includes these exact-element mismatches.
- Changed inference semantics advance the model vocabulary to v41. Updated codec acceptance, model-identity compatibility, default version, and migration fixtures; schema layout remains unchanged.
- First build attempt failed after 30 seconds on tuple member syntax; corrected to tuple access. The next CTest invocation initially failed the new expected guard-rejection aggregate (actual four, expected two); corrected the expectation. The v41 focused regression plus snapshot migration filter then passed CTest 2/2.
- `build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryTypeCapabilityConstraints.*:ClassRecoveryTypeCapabilityIntegration.*` ran 14 cases: ten synthetic constraints passed, four integration cases reached stale report comparisons because their committed snapshots still identify v40. This is expected report-version drift, not a graph or inference assertion failure; full report REWRITE and VERIFY are pending.
- The first Low P-code integration attempt exposed an implementation gap: all three guarded array accesses had complete typed DNF routes but enclosing context strength `unknown`, which the solver rejected. The solver now accepts `unknown` only when the complete guard routes and each typed predicate validate; it includes predicate strength in the formula identity, and emitted relations remain MAY. The regression then passed after correcting its oracle to accept both compatible-type and assignability rule bundles. A clean run of `build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryTypeCapabilityIntegration.GuardsOnlyTheSelectedAffineArrayElement` passed CTest 2/2 and generated the paired categorized reports.
- Synthetic guard coverage now uses an 8-bit logical tag subrange mapped to memory bits [8,16), with the tag and same-element payload observations sharing the exact affine index. The zero-token DNF budget case still verifies no partial relation publication. Reports are v41; the 14-case type-capability filter and full REWRITE/VERIFY remain pending.
- Remaining for this increment: rerun the type-capability filter in REWRITE mode to refresh its snapshots, validate both new reports, run full REWRITE/VERIFY for all v41 model-identity snapshots, then update this report with exact timings and results.

### Packed Affine Guard Regression Follow-up — 2026-10-27 11:44 UTC

#### Execution Timeline

- After the 11:24 UTC milestone and by 11:44 UTC: Reproduced the synthetic guard regression and added temporary diagnostics. The first three focused runs took 13.75, 14.19, and 15.16 seconds; they showed one unsupported candidate and zero packed candidates. The final diagnostic isolated that `SemanticFieldObservationTable::back()` returns an owning copy, so mutating `back().bit_mappings` never changed the stored fact.
- During the same interval: Updated the test builder to attach the logical bit range and value-to-memory mapping to the owning `SemanticFieldObservation` before appending it. The first corrected run passed in 24.96 seconds. Added explicit packed and affine candidate-count assertions; one follow-up run (13.81 seconds) caught an incorrect expected affine count, corrected from five to six. The final focused run passed CTest 2/2 in 13.78 seconds.

#### Implementation Details

- The packed affine discriminator is now a genuine stored row with logical value bits `[0,8)` mapped to memory bits `[8,16)` within a four-byte access at `items[i] + 0x08`. Its guard formula therefore includes packed coordinates and the exact affine index identity.
- The C++ contract's owning-table semantics are now respected by constructing nested payloads before `push_back`; no production solver change was needed for this particular test failure.
- Updated the P5 design changelog entry to record the table-copy pitfall and the corrected fixture construction.

#### Problems and Resolutions

- The test had appeared to request packed coverage, but `back()` returned a copy and the packed range/mapping mutations were discarded. This made the tag observation an ordinary byte field and hid whether packed coordinates were included in affine guard identity. Constructing the mapping before insertion fixed the fixture; the focused test now passes with one packed candidate.
- The first three diagnostic test invocations failed as described above. They were test-fixture failures, not solver or compiler failures. The temporary verbose assertions were removed; concise packed/affine counts remain in the candidate-count failure message.

#### Validation

- Passed: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryTypeCapabilityConstraints.KeepsGuardedFieldSlotTypeUseWithinTheExactContext` — final CTest 2/2, 13.78 seconds. The selected test explicitly asserts one packed candidate and six affine candidates.
- Earlier failed focused invocations: 13.75, 14.19, and 15.16 seconds while diagnosing the fixture; 24.96 seconds passed after the fixture correction but before the added candidate-count assertions; 13.81 seconds exposed only the test's incorrect expected affine count. These are recorded test-fixture/expectation failures, not production solver failures.
- Pending: full type-capability filter and report snapshot refresh; paired report review and Mermaid validation; full Class Recovery REWRITE and VERIFY at rule set v41.

#### Performance and Process Reflection

This follow-up spans about 20 minutes between recorded milestones. Time was spent inspecting the row-table contract, narrowing the missing mapping, and correcting the fixture and its expected counters; exact CTest durations and outcomes are listed above. Six focused invocations were run: four failed during diagnosis/expectation correction and two passed. The narrow test filter was appropriate. Temporary field-by-field debug assertions were removed after identifying the copy semantics; compact packed/affine count diagnostics remain. No agents, worktree conflicts, or duplicated production changes occurred. In future tests that use row-table contracts, build the complete owning payload before append and assert the stored row's nested arena contents.

#### Final Outcome

Packed bit coordinates are now truly present in the synthetic affine guard fact, and the focused regression passes. The complete P5 gate and broader Program Semantic Model objective remain incomplete; continue with report refresh and full validation before selecting the next plan gap.

## Rule-Set v41 Snapshot Refresh and Full Verification — 2026-10-27 (completed ~12:07 UTC)

### Execution Timeline

- ~11:44 UTC: Started the complete Class Recovery snapshot REWRITE after the v41 rule vocabulary and affine guard behavior changes; it passed around ten minutes later.
- ~11:54 UTC: Started the complete snapshot VERIFY. The mode switch reconfigured CMake and rebuilt 43 scheduled module/test targets; CTest then ran the complete suite.
- ~12:07 UTC: Reviewed `build\Testing\Temporary\LastTest.log`, report-parser output, and `git diff --check`.

### Implementation Details

- REWRITE regenerated the semantic and raw Global DFG snapshots for the current rule set. The resulting worktree contains the expected v41 model identity updates across reports; no source report family or directory was renamed.
- The focused affine-guard scenario remains categorized as `global_dfg/control_flow` and `semantic_model`, with traversal diagrams at the end of each report.
- The current rule default is v41, with v40 and earlier model/snapshot compatibility paths preserved; this increment did not alter the snapshot row schema.

### Problems and Resolutions

- Switching from snapshot REWRITE to VERIFY caused CMake/vcpkg reconfiguration and a 43-step incremental module rebuild. This was build setup, not a test failure.
- Full-suite runtime increased relative to the earlier v40 run. REWRITE's Class Recovery executable took 578.39 seconds; VERIFY's took 480.03 seconds. The test log shows a 22.313-second cancellation test and a 22.783-second snapshot-codec suite, among the main contributors. This work has no performance change intended for ordinary service requests; the unusually long validation duration is recorded as test/build process cost.

### Validation

- Passed: `services\class-recovery\build.bat --test --snapshot-mode=rewrite` — CTest 3/3; Class Recovery executable 578.39 seconds; Mermaid validator 22.00 seconds; total CTest time 600.45 seconds.
- Passed: `services\class-recovery\build.bat --test --snapshot-mode=verify` — CTest 3/3; 274 GoogleTests across 55 suites, 273 passed and one process-isolated test skipped/disabled by design. Mermaid validation parsed 5,247 diagrams across 742 Markdown reports in 20.71 seconds; total CTest time 501.27 seconds.
- Passed: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryTypeCapabilityConstraints.*:ClassRecoveryTypeCapabilityIntegration.*` — CTest 2/2 in 0.20 seconds after the full snapshot rewrite.
- Passed: `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure` — 1/1; 5,247 diagrams across 742 reports parsed in 45.49 seconds before the full rewrite. The full VERIFY parser result above is the final post-rewrite check.
- Passed: `git diff --check`; only the repository's configured LF-to-CRLF advisories were emitted.

### Performance and Process Reflection

Two full snapshot modes were each run once because the rule vocabulary changes every derived model identity. REWRITE took 600.45 seconds of CTest time, including the 578.39-second executable and 22-second Mermaid pass. VERIFY took 501.27 seconds of CTest time after an incremental dependency rebuild; its test executable ran for 480.03 seconds and its Mermaid pass for 20.71 seconds. The mode-switch rebuild had 43 scheduled targets and took roughly two to three minutes by the observed command session; timing is estimated from the tool-call wall time and CTest start boundary. The focused filter took 0.20 seconds with no rebuild. Investigation of the table-copy bug and fixture correction spanned about 20 minutes from the preceding recorded milestone; six focused invocations took a combined 101.5 seconds (four failed on fixture construction or an incorrect test expectation, two passed). No full build was repeated without a validation reason, no unrelated database code changed, and there were no agent/worktree conflicts. A future build wrapper could avoid rebuilding unrelated test translation units when changing only snapshot mode, but that is separate from the current analyzer change.

### Final Outcome

The packed affine guard regression is real and passes. The complete v41 Class Recovery REWRITE and VERIFY both pass, including all current report snapshots and Mermaid syntax validation. The P5 affine guard work is validated locally, but cross-function scalar-index substitution and the rest of P5 remain open. P2/P4/P8/P10/P11/P12 and the full Program Semantic Model objective remain incomplete.

## Rule-Set v42 Exact Scalar-Index Call Projection — 2026-10-27 (completed ~13:19 UTC)

### Execution Timeline

- ~12:59–13:07 UTC: Completed the full snapshot REWRITE after adding exact scalar-index substitution through direct call arguments; CTest took 504.01 seconds.
- ~13:07–13:10 UTC: Switched the build to snapshot VERIFY. CMake reconfigured for the compile-time snapshot mode and rebuilt the class-recovery test dependency set before CTest began; the build portion took about two minutes based on the process start records and tool-call interval.
- ~13:10–13:19 UTC: Completed the full snapshot VERIFY; CTest took 544.80 seconds.
- 13:19 UTC: Reviewed the CTest result, `git diff --check`, and worktree status. The task worktree has no Git-detected path rename.

### Implementation Details

- Direct-call field projection can now substitute a callee-local affine index only when one exact full-width argument edge identifies the actual for that same callsite, invocation context, and guard. Ambiguous or missing actuals withhold the projection and retain a frontier.
- The sorted call-argument handle index is built during the existing binding pass, bounded at 4,000,000 rows (64 MiB row payload), instrumented, and released after projection.
- The Low P-code regression exercises two calls to one helper with different actual indexes and verifies distinct projected caller terms, array stride, field offset, absence of false exact-bits identity, telemetry, and traversal paths. Its paired semantic-model and raw-DFG reports are in the categorized report directories.
- Rule identity is v42; older rule versions remain readable. No snapshot row layout changed.
- The separate main checkout contains the unrelated event-store/SQLite work recorded in its own worktree. No SQLite source or rename was introduced by this class-recovery increment.

### Problems and Resolutions

- The first integration attempt exposed that a callee formal was leaking into caller field evidence instead of the callsite actual. Exact call-boundary rebasing now handles the supported scalar-index case; ambiguity remains explicit rather than being guessed.
- The report's first source sketch used inconsistent element offsets/stride, and the second index was clobbered by a volatile call. The fixture and oracle were corrected to use a consistent 0x20-byte element layout and preserve the second index before the first call.
- Snapshot VERIFY required an incremental rebuild because the mode is a compile-time setting. The rebuild succeeded; no source or snapshot mismatch remained.

### Validation

- Passed focused test: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryRegularTypeGraph.RebasesScalarIndexArgumentForAffineFieldProjectionPerCallsite`; CTest 2/2, selected GoogleTest passed.
- Passed full REWRITE: `services\class-recovery\build.bat --test --snapshot-mode=rewrite`; CTest 3/3, main class-recovery executable 473.53 seconds, Mermaid validation 30.46 seconds, total 504.01 seconds.
- Passed full VERIFY: `services\class-recovery\build.bat --test --snapshot-mode=verify`; CTest 3/3, main class-recovery executable 520.03 seconds, Mermaid validation 24.38 seconds, total 544.80 seconds. The loader-identity test also passed.
- `git diff --check` passed; Git emitted the configured LF-to-CRLF working-copy advisories. Snapshot verification and the Mermaid parser accepted the generated reports.

### Performance and Process Reflection

This validation increment took about 20 minutes wall-clock. The focused CTest was quick; full REWRITE consumed 8.4 minutes, full VERIFY consumed 9.1 minutes, and the snapshot-mode rebuild/configuration added about two minutes before the VERIFY test run. Each full snapshot mode was run once because changing the rule vocabulary invalidates derived report identities. No tests were rerun after a failure in these final full runs. Waiting for the two full modes accounted for almost all wall time; during those waits, only bounded process/log/status inspection was done. No agents, worktree conflicts, rebases, duplicated source edits, or unrelated SQLite changes occurred.

### Final Outcome

The exact direct-formal affine index projection case now has a dedicated integration regression and paired reports; the full REWRITE, full VERIFY, and report parser pass at rule set v42. Computed callee-local indexes, multi-route scalar mappings, and guard-specific array-element contexts remain unsupported. P5 is still open, as are P2/P4/P8/P10/P11/P12 and the complete Program Semantic Model objective.

## Rule-Set v43 Computed Affine Index Projection — 2026-10-27 (focused gate passed ~13:50 UTC)

### Execution Timeline

- ~13:20–13:25 UTC: Extended address-index normalization to retain a source, coefficient, and nonnegative constant only when the complete unsigned range fits each intermediate P-code width.
- ~13:25 UTC: The first focused compile failed because the new fixture named the wrong instruction type and passed traversal origins to the wrong `verify_semantic_reports` parameter. Corrected both test-builder errors.
- ~13:27 UTC: The first semantic test run then correctly rejected the fixture's same-width 32-bit `index + 1`: the source can wrap at `UINT32_MAX`. Changed the positive fixture to zero-extend the 32-bit formal and add one in 64 bits; added a separate negative case that expects an explicit projection frontier.
- ~13:30–13:50 UTC: Advanced the rule identity to v43, updated rule compatibility and documentation, regenerated the complete regular-type graph report family, ran focused VERIFY, migration tests, and Mermaid validation.

### Implementation Details

- `scaled_index` now returns one affine source, a positive coefficient, and a nonnegative constant. It supports exact same-width COPY/CAST, zero-extension, safe shifts, single-source additions/subtractions, and positive constant multiplication. Every intermediate operation checks the source's full unsigned domain against its result width; mixed-source, negative-coefficient, unsupported, or wrapping expressions remain opaque.
- `resolve_address_expression` folds the affine constant into the byte displacement for `INT_ADD` and multiplies it by the element stride for `PTRADD`, while retaining the source occurrence. Exact direct call-argument projection can then substitute the original formal at each callsite.
- Added positive `RebasesComputedScalarIndexArgumentForAffineFieldProjectionPerCallsite` and negative `KeepsWrappingComputedScalarIndexLocalAndReportsProjectionFrontier`. The former projects a widened `index + 1` into two distinct caller views at stride 0x20 and field offset +0x28; the latter retains the computed local value and records one unresolved frontier per callsite.
- Both tests generate paired semantic-model and raw Global DFG reports with backward/forward traversals. Rule identity advances to v43; the serialized row schema is unchanged. Updated class-recovery and test documentation and the design changelog.
- The unrelated SQLite edits remain in the main checkout only. This task worktree has no SQLite paths in its diff and no Git-detected path rename.

### Problems and Resolutions

- The first C++ build failed in test scaffolding: the fixture needs `std::vector<recode::core::Instruction>`, and the report helper takes the three semantic assertion lists before its value-flow and slice-traversal origins. Both were corrected before the next build.
- The initial positive fixture expected same-width unsigned `index + 1` to be affine. That expectation was unsound: the operation wraps for the maximum input. The implementation conservatively left it opaque; the positive fixture was changed to explicit zero-extension, and the negative fixture now locks down the wrapping boundary.
- Switching snapshot mode requires a dependent C++ module rebuild. The rebuilds completed successfully; no test or snapshot mismatch remained after the v43 identity-gate correction.
- The first full v43 REWRITE reached 277 GoogleTests (273 passed, one intentionally skipped, three failed) and exposed that v43 had not been added to two model-identity feature gates inherited from v42. Legacy snapshot migration therefore produced a v23 ID instead of v24, and dependency-resume tests observed unchanged IDs. Added v43 to both gates; the focused rerun of all three formerly failing tests passed, and the second full REWRITE then passed. Full VERIFY remains pending.

### Validation

- Passed: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryRegularTypeGraph.*`; CTest 2/2, full regular-type graph filter including both new cases.
- Passed: `services\class-recovery\build.bat --test --snapshot-mode=verify --gtest_filter=ClassRecoveryRegularTypeGraph.*`; CTest 2/2, snapshots matched.
- Passed: `services\class-recovery\build.bat --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.RejectsSnapshotsWithoutRuleSetIdentity:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively`; CTest 2/2.
- Passed: `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure`; 1/1, all categorized reports parsed.
- Passed: `git diff --check` (exit 0; only the configured LF-to-CRLF advisories appeared). Git status showed no path renames and no SQLite changes in this task worktree.
- The newly added v43 reports show the positive +0x28 result and the negative two `field_projection_scalar_index_argument_unresolved` frontiers. Forward traversals are complete; backward traversal stops at the caller's implicit-entry boundary, as expected.
- Focused post-fix validation: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist:ProgramSemanticModelDependencyResume.RelationUseCursorSurvivesSnapshotAndDrainsBoundedRows`; CTest 2/2 passed, including all three selected GoogleTests. The incremental C++ module rebuild took about 3 minutes 37 seconds; the final test phase took 0.36 seconds.
- First full v43 REWRITE (failed before the identity-gate fix): the main executable ran 277 tests (273 passed, one skipped, three failed) in 447.39 seconds; loader identity and Mermaid checks passed, Mermaid took 31.07 seconds, and total CTest time was 479.00 seconds.
- Post-fix full REWRITE: `services\class-recovery\build.bat --test --snapshot-mode=rewrite`; CTest 3/3 passed, main class-recovery executable 443.78 seconds, Mermaid validator 22.79 seconds, total CTest time 466.60 seconds. Reports were regenerated successfully.
- Post-fix full VERIFY: `services\class-recovery\build.bat --test --snapshot-mode=verify`; CTest 3/3 passed, main class-recovery executable 570.78 seconds, Mermaid validator 18.94 seconds, total CTest time 590.54 seconds. All rewritten reports matched their verification snapshots.

### Performance and Process Reflection

This focused increment took about 52 minutes wall-clock, including the first failed full REWRITE, identity-gate fix, successful full REWRITE and VERIFY, and mode-switch rebuilds. The three-test focused CTest phase took 0.36 seconds after about 3 minutes 37 seconds of incremental C++ module rebuilding. The first full REWRITE took 479.00 seconds and failed three identity/resume tests; the corrected full REWRITE took 466.60 seconds and passed all three CTest targets, including Mermaid validation. The full VERIFY took 590.54 seconds and passed all three targets after an approximately 100-second compile-time mode reconfiguration/rebuild. One initial build failed on test scaffolding, and one fast semantic run rejected the unsafe 32-bit fixture; both findings led to corrections rather than repeated full-suite runs. No agents, worktree conflicts, rebases, or duplicated source implementation occurred.

### Final Outcome

The computed-index projection case is implemented with an explicit no-wrap proof and positive/negative integration coverage. Its categorized reports match the test oracle and parse correctly. The first full v43 report refresh found and localized an inherited identity-version gate omission; the gate is fixed, all three affected focused tests pass, and the complete post-fix REWRITE and VERIFY pass, including report Mermaid validation. P5's multi-route mappings, computed guard-array contexts, pointer-capability variance, and regular recursive-type closure remain open. P2/P4/P8/P10/P11/P12 and the overall Program Semantic Model objective remain incomplete.

## Rule-Set v44 Transitive Computed-Index Projection — 2026-10-27 (implementation in progress)

### Execution Timeline

- 14:30–14:38 UTC: Completed the v43 full REWRITE/VERIFY gate, then traced the remaining P5 gap in field projection: a computed scalar actual can be retained in an intermediate caller view but cannot yet be reduced to that function's formal on the next projection hop.
- 14:38 UTC: Started v44 implementation. The projection pass now parses a computed callee-local index, composes its coefficient and constant into the byte stride/field displacement, resolves the underlying formal through the same exact callsite/context/guard index, and publishes a frontier on missing durable source or checked signed overflow.
- 14:38 UTC: Added a three-function A→B→C Low P-code integration fixture and assertions for the two-hop parent chain, final `base + 0x28 + index * 0x20` equation, traversal origins, and aggregate telemetry.
- 14:45–14:49 UTC: Corrected the raw-report navigation link and clarified the oracle’s caller-index COPY aliases. The focused test passed after these edits; the Mermaid validator parsed 5,349 diagrams across 758 Markdown reports. Full v44 REWRITE/VERIFY remains pending.

### Implementation Details

- Rule set advances from v43 to v44; the snapshot row schema remains unchanged. Equal-width COPY/CAST wrappers are transparent while recovering the local affine source. Successful transitive affine rebases report expansion counts; unsafe or missing mappings remain explicit incomplete frontiers.
- Added paired semantic-model and raw Global DFG report generation to `RebasesComputedIndexAcrossTransitiveCallProjectionHops`; updated class-recovery and test navigation docs.

### Problems and Resolutions

- The first build failed because test scaffolding used an unqualified `StorageLocation` type; switching the lambda parameter to `const auto&` fixed compilation. A later semantic run found the caller fixture had no exact local RDX slice; adding a COPY-out/COPY-back pair materialized the argument. A subsequent assertion expected the caller entry instead of its exact COPY result; it now checks the caller-local COPY alias. Finally, the raw-report README link was corrected from `control_flow` to `interprocedural`.
- Several bookkeeping commands also failed without changing product files: one patch used a mismatched context, a relative patch path resolved against the main checkout instead of the task worktree, and two JavaScript payload encoders were unavailable in the execution isolate (`TextEncoder` and `btoa`). A PowerShell report-edit command also failed parsing because of embedded apostrophes. Re-reading exact lines and using absolute worktree paths resolved these. One CTest inventory command named the nonexistent `services/class-recovery/build` directory; the actual configured build directory is the repository-level `build`. These attempts each returned promptly; exact durations were not captured.

### Validation

- Passed latest focused run: `services\class-recovery\build.bat --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryRegularTypeGraph.RebasesComputedIndexAcrossTransitiveCallProjectionHops`; CTest 2/2 (selected test executable and loader identity), test phase 0.13 seconds.
- Passed `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure`; 1/1, 5,349 diagrams in 758 reports parsed in 37.97 seconds. The generated caller-forward traversal shows the expected COPY, ZEXT, ADD, two call boundaries, PTRADD, and field LOAD path. Its result is marked partial for `unmodeled_dependency_relation`; backward slices are partial at the implicit caller boundary.
- Passed full REWRITE: `services\class-recovery\build.bat --test --snapshot-mode=rewrite`; CTest 3/3, main suite 486.51 seconds, Mermaid validation 35.40 seconds, total CTest 521.95 seconds.
- Passed full VERIFY: `services\class-recovery\build.bat --test --snapshot-mode=verify`; CTest 3/3, main suite 508.92 seconds, Mermaid validation 36.50 seconds, total CTest 548.87 seconds. The VERIFY mode reconfigured vcpkg/CMake and rebuilt the class-recovery test modules in about three minutes before CTest.
- Passed `git diff --check` (exit 0; Git emitted only configured LF-to-CRLF advisories). Final task worktree status has 346 modified paths, including 335 regenerated report baselines; `git diff --summary` reports zero renames and there are zero SQLite/event-store paths.

### Performance and Process Reflection

- V44 took about 35 minutes wall-clock from the 14:38 UTC implementation start through the 15:13 UTC final check. The first ~8 minutes were investigation; code/test edits took several minutes (estimate), and full validation plus waits used about 22 minutes. The initial build/filter attempt failed after about 2.5 minutes on a test compile error; two semantic runs exposed the fixture and assertion issues listed above, but their individual durations were not captured. The focused command ran five times total: one compile failure, two semantic failures, then two passes; the latest CTest phase took 0.13 seconds and its incremental rebuild about 10 seconds. The Mermaid validator ran three times total: standalone 37.97 seconds, REWRITE 35.40 seconds, and VERIFY 36.50 seconds. Full REWRITE ran once (CTest 521.95 seconds); full VERIFY ran once (about three minutes of reconfiguration/build plus CTest 548.87 seconds). `git diff --check` ran twice and passed. The report-edit/patch/path mistakes above consumed roughly one to two minutes (estimate). No agent, worktree conflict, rebase, or duplicated implementation occurred. The v44 identity bump intentionally updates 335 report baselines; the successful full VERIFY confirmed the snapshots match the new generation.

### Final Outcome

- V44 transitive affine-index projection is complete and validated: the three-function fixture, paired reports, corrected navigation, focused test, full REWRITE, full VERIFY, Mermaid parsing, and diff whitespace check all pass. The broader Program Semantic Model objective remains incomplete; P2/P4/P5/P8/P10/P11/P12 and other follow-up items recorded in the design plan remain open.

