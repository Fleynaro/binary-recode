# PSM Plan Priority Continuation

## Task Statement

Continue the Program Semantic Model and class-recovery plan in the `global-isolated-dfg` worktree. Audit the remaining plan gates, select an important incomplete requirement, implement it with focused regression coverage, and validate the result. Keep the larger PSM objective active; completing one increment does not complete the overall plan.

## Execution Timeline

- **2026-11-04 18:47:40 UTC** — Started the continuation in the designated worktree.
- **2026-11-04 18:49–18:56 UTC** — Audited unchecked PSM gates and current implementation. Confirmed broad memory modeling and interprocedural memory-to-type evidence remained incomplete; selected a bounded direct-call memory route.
- **2026-11-04 18:55 UTC** — Confirmed C: had 10.72 GiB free, below the documented 20 GiB safety floor for the 10-million-operation L11 run; deferred that storage-heavy tier.
- **2026-11-04 19:47 UTC** — Implemented the exact full-width direct-call STORE-to-LOAD type-flow projection, focused test, telemetry, docs, and paired reports.
- **2026-11-04 20:05 UTC (approx.)** — Full Class Recovery VERIFY completed with 313 passing tests, one intentional skip, and three report snapshot mismatches. The Mermaid validation test passed. The failures were report diffs: two expected new MAY exact-bit relations for valid complete routes, and one newly contextualized incomplete-memory frontier; no runtime assertion failed.
- **2026-11-04 20:15 UTC (approx.)** — Added an explicit negative assertion that an incomplete MAY-alias memory state cannot create an `exact_bits` memory-load relation. Regenerated only the three affected semantic snapshots; the focused REWRITE run passed.
- **2026-11-04 20:23 UTC**: Focused VERIFY passed the three snapshot-sensitive tests. The refreshed full Class Recovery VERIFY and Mermaid validation then passed all targets.

- **2026-11-04 21:18 UTC**: Continued P5 with one complete, structurally matching local caller guard on the interprocedural memory route. Tightened target-marker validation, renamed the guard rejection metric, updated documentation, and generated paired guarded-route reports.
- **2026-11-04 21:31 UTC**: The guarded-route test passed in REWRITE and VERIFY modes. A new full Class Recovery VERIFY is running because the service changed after the earlier full pass.
- **2026-11-04 21:45 UTC**: Full Class Recovery VERIFY passed 3/3 CTest targets in 904.93 seconds, including Mermaid validation. Full Global DFG VERIFY passed 1/1 target in 8.02 seconds.

## Implementation Details

- Added a bounded post-binding projection in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). It emits an `ExactBits` relation only for a complete MUST memory fact with one full-width source/mapping, one complete invocation route, one full-width ABI argument relation, unconditional value/caller contexts, and a direct CALL targeting the function that owns the STORE. Transfer strength is the weakest premise, so MAY ABI certainty remains MAY. Guard, callsite context, STORE/LOAD/CALL/ABI provenance, cancellation, work limits, telemetry attributes, and a structured log are retained.
- Added `PropagatesTypeUseAcrossExactInterproceduralMemoryRoute` in [`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm). It checks the callee STORE → caller LOAD path, f32 upper requirement, full-width ranges, provenance, strength/context/guard, span counters, and log output.
- Strengthened [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm): an incomplete MAY-alias fact must not become exact memory-load bit flow.
- Added paired reports under [`semantic_model`](../services/class-recovery/tests/reports/semantic_model/InterproceduralMemoryRouteCarriesTypeUse.md) and [`global_dfg/memory`](../services/class-recovery/tests/reports/global_dfg/memory/InterproceduralMemoryRouteCarriesTypeUse.md). Refreshed snapshots for the two newly supported complete routes and the contextualized incomplete-route frontier.
- Updated the service README and appended dated P5 evidence to [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). A follow-up extends the route to one complete local caller guard only when the LOAD fact, call route, and ABI binding have identical typed predicates and CFG-edge identities. Context IDs and display strings may differ; opaque/malformed or contradictory target markers are rejected. The derived relation keeps the LOAD context and remains weakest-premise MAY. P5 and the overall PSM plan remain incomplete.

## Problems and Resolutions

- The first full-suite run reported three snapshot mismatches. Review showed two valid new MAY relations, each mapping a unique callee STORE value to the matching caller LOAD; both retained complete route provenance and the weakest premise certainty. The third diff only added the invocation context to an existing incomplete MAY-alias frontier. No incorrect ExactBits route appeared in the unknown-pointer report.
- Direction was verified against fixture Low P-code and memory-state rows: the callee STORE is the source, and the caller LOAD output is the destination. Reversed caller-STORE-to-callee-LOAD propagation was rejected as the wrong memory-state direction.
- The fixture's direct-call ABI argument relation is MAY under the Global DFG contract. The projection therefore intentionally retains MAY for exact bit mapping and propagated type evidence; it does not upgrade confidence based on an exact address substitution.
- The guarded fixture interns three related contexts with different IDs/display strings. Requiring ID or text equality rejected a valid path; comparing complete typed guard routes, including predicate and CFG-edge identities, accepted the intended case. Code review also found that a matching branch guard must not excuse a malformed or contradictory `target(...)` marker; target markers are now independently checked against the direct callee.
- The full suite is expensive: its prior run took about 842 seconds. Windows command execution returns after at most 30 seconds, so build/test sessions required bounded continuation calls; the module build also recompiled much of the Class Recovery test target.
- L11 remains deferred because available disk was below its checked-in 20 GiB preflight requirement; this task did not weaken that guard.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryTypeCapabilityIntegration.PropagatesTypeUseAcrossExactInterproceduralMemoryRoute` — passed during implementation.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryTypeCapabilityIntegration.PropagatesTypeUseAcrossExactInterproceduralMemoryRoute` — passed during implementation.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY` — prior full run executed 317 tests: 313 passed, one intentional skip, and three failed only because expected reports had not yet been refreshed. The Mermaid validator passed (about 39 seconds). Exact failure lines and generated reports are in `build/Testing/Temporary/LastTest.log` from that run; subsequent focused commands replaced this CTest log.
- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryStress.InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState:ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossDirectCall:ClassRecoveryStackMemoryIntegration.ResolvesPassedStackObjectThroughDirectLeafCall` — passed; all three selected tests passed in about 0.063 seconds. Build/reconfigure took about 182 seconds.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStress.InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState:ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossDirectCall:ClassRecoveryStackMemoryIntegration.ResolvesPassedStackObjectThroughDirectLeafCall` — passed; all three selected tests passed in about 0.063 seconds. Build/reconfigure took about 150 seconds.
- `git diff --check` — passed; Git emitted only expected LF/CRLF working-copy notices.
- Focused guarded-route REWRITE and VERIFY both passed. The focused VERIFY CTest run passed its two selected CTest targets; compile/reconfigure took about 98 seconds and test execution 0.45 seconds. The paired reports show the field-route source, caller branch context, full-width ABI binding, exact `[0,32)` memory-load relation, MAY strength, and matching guard. The full Class Recovery VERIFY passed all three CTest targets in 904.93 seconds (849.94 seconds for the test target and 54.95 seconds for Mermaid validation). Full Global DFG VERIFY passed 1/1 CTest target in 8.02 seconds.
- `git diff --check` passed. `ctest --test-dir build -N` listed the repository-wide CTest inventory but many targets were absent from this focused build directory; this listing was not treated as validation.

## Performance and Process Reflection

- Elapsed wall time from task start to the guarded-route VERIFY milestone was about 163 minutes. The initial plan audit took about 8.5 minutes; exact editing-versus-investigation time was not separately timed. The prior full suite took about 842 seconds. The new guarded focused REWRITE rebuilt 36 Ninja steps in about 175 seconds; the first VERIFY reconfigured and rebuilt 43 steps in about 130 seconds, then passed in 0.45 seconds. The final Class Recovery suite took 904.93 seconds; its main test target took 849.94 seconds and the Mermaid validator took 54.95 seconds. Global DFG CTest took 8.02 seconds; its target build compiled ten steps.
- For the earlier full-width route, the full suite first exposed three expected snapshot changes; the focused snapshot rewrites and three-test VERIFY fixed that before one full passing run. For the guarded-route edit, the focused REWRITE/VERIFY passed first, followed by one full passing Class Recovery suite and one full passing Global DFG suite. This avoided repeated 15-minute Class Recovery runs during small edits.
- Windows' 30-second command-return limit required several session continuations for each focused rebuild. The command runner exposed this limit; no source or worktree conflict occurred, and no parallel agent was used.
- A faster next pass would build the test target once, run focused REWRITE and VERIFY against that binary, then reserve one full suite run for the final milestone. The design's existing disk preflight should remain in place for L11.

## Final Outcome

The exact full-width direct-call memory-to-type path now handles one complete matching caller guard, with conservative MAY handling, typed-context checks, target-marker validation, focused coverage, telemetry, logs, and paired reports. The guarded test passes in REWRITE and VERIFY; full Class Recovery (3/3 CTest targets) and Global DFG (1/1 target) VERIFY both pass. P5 still has important incomplete work, including range-aware partial/packed transfers and the wider recursive/polymorphic constraint gate; the overall PSM objective remains active.
