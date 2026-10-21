# Project Interprocedural Guards into Memory Facts

## Task Statement

Continue the Program Semantic Model implementation in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` after checkpoint `a03f82ef`. Advance the open P4/G07 work by implementing a bounded, sound increment of typed guard projection across exact call bindings into memory-related semantic facts. Preserve caller and callee context identity, retain alternatives when guards differ, and leave unprovable facts unknown rather than merging them. Add focused machine-only tests, required telemetry, synchronized English documentation, and run the narrowest relevant validation followed by the focused Class Recovery suite. Create a checkpoint commit after the validated increment and continue the broader objective.

## Execution Timeline

- 2026-10-21 03:51:49 UTC - Started the next P4 increment after committing relation-backed resumable use observations as `a03f82ef`; created this report before deeper investigation.
- 2026-10-21 03:53 UTC - Audited P4/G07 history and existing no-write, alias, volatile/atomic, and interprocedural route coverage. Found that the exact no-write proof returned before the route's typed caller CFG context was rebound.
- 2026-10-21 03:54 UTC - Moved callsite-context binding and missing-context reporting ahead of the no-write shortcut; expanded the conditional constructor/no-write machine test to require both guarded callsite contexts.
- 2026-10-21 03:59–04:02 UTC - The first focused VERIFY run passed the semantic assertions but identified four expected stale report snapshots. Inspected the generated diffs, then rewrote only the four affected semantic/raw reports.
- 2026-10-21 04:02–04:05 UTC - Ran the complete focused Class Recovery suite; both the GoogleTest executable and Mermaid report validation passed.
- 2026-10-21 04:06 UTC - Strengthened the machine test to bind each route to the expected equality constant (`kind == 1` or `kind == 2`) and to assert the aggregate typed-context span counter. Updated source/test READMEs and the P4 progress record.
- 2026-10-21 04:07–04:10 UTC - The strengthened focused test and a final full focused suite passed in VERIFY mode; reviewed snapshots and diff hygiene before checkpointing this increment.

## Implementation Details

- Updated [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) so every memory invocation route binds its exact caller CFG context before the proven-no-write early return. A missing typed context for a nontrivial resolver guard marks the route incomplete and keeps the explicit `memory_state_invocation_caller_context_unavailable` frontier, including on no-write hops. The route's existing `caller_context_id` remains the durable link to typed predicates; no caller/callee SSA identities are merged.
- Updated [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) to require both branch-specific no-write callsites to retain distinct context IDs, each scoped to its caller and carrying the expected equality constant. Existing no-write memory-preservation and unknown-target widening assertions remain in place. The test also checks the bounded build-span count for retained typed invocation contexts.
- Refreshed the two semantic and two raw DFG report snapshots for the changed route presentation. Both branch calls now resolve to distinct typed context handles; the semantic reports retain the machine `kind == 1` and `kind == 2` predicate rows.
- Updated the service and test navigation docs and appended a dated P4 progress note to the [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). P4/G07 remains open.
- The existing aggregate build span already reports typed invocation-context counts, so this fix reuses bounded instrumentation rather than adding per-route telemetry.

## Problems and Resolutions

- The first VERIFY run ended with snapshot-comparison failures, not code or assertion failures: the semantic and raw Global DFG reports include the newly recovered caller contexts and consequently have new model identities. The test's semantic assertions passed and Mermaid validation passed. Regenerated and inspected only the four snapshots produced by this test; later VERIFY runs passed.
- One attempted parallel validation orchestration did not await the nested command results, so it lost that invocation's output. Process inspection showed the launched build had exited; the full suite was rerun with captured output and passed. No code or workspace state was lost.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget` in VERIFY mode - build succeeded and the targeted assertions passed; CTest returned 1 only because two semantic and two raw DFG snapshots were stale. Mermaid validation passed in 22.76 s. Total command elapsed about 180 s, mostly recompiling after reconfiguration.
- `services/class-recovery/build.bat --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget` - passed both CTest entries (targeted GoogleTest 0.15 s; Mermaid validation 26.20 s; total CTest 26.70 s). Rewrote exactly four affected snapshots.
- `services/class-recovery/build.bat --test` - full focused suite passed both entries (Class Recovery GoogleTest executable 16.49 s; Mermaid validation 23.94 s; total CTest 40.63 s).
- Re-ran the targeted filter after adding exact constant-to-callsite and telemetry assertions - passed both entries (targeted GoogleTest 0.11 s; Mermaid validation 35.62 s; total CTest 35.77 s).
- Final `services/class-recovery/build.bat --test` in VERIFY mode - passed both entries (Class Recovery GoogleTest executable 11.98 s; Mermaid validation 27.36 s; total CTest 39.37 s). Ninja reported no build work.
- `git diff --check` passed after all code, documentation, and snapshot edits. Mermaid validation confirms the refreshed reports still parse.

## Performance and Process Reflection

- Total elapsed time from report start to the current review is about 19 minutes. Investigation and diff review took about 3 minutes; code, test, documentation, and report edits took about 4 minutes; the rest was build/test waiting.
- Validation command counts: targeted VERIFY once (about 180 s; snapshot-only failure), targeted REWRITE once (about 122 s), full focused suite twice (about 147 s and 40 s), strengthened targeted VERIFY once (about 64 s), plus one validation invocation whose output was lost through an orchestration mistake (estimated 70 s including process drain; it was not relied on for results). The CTest durations are recorded above.
- The expensive commands each followed CMake cache reconfiguration between VERIFY and REWRITE; the module-heavy build recompiled many test partitions. Once cache and objects were stable, the final no-work full suite completed in about 40 s. No worker agents, worktree conflicts, rebases, or blocked files occurred.
- Concrete process improvement: avoid nesting tool promises in arrays without awaiting the promise inside each array item; this caused the one lost-output validation. For snapshot work, inspect generated diffs first and group rewrites before restoring VERIFY, which avoided additional code-driven snapshot retries.

## Final Outcome

- The no-write call path now preserves two distinct caller typed contexts and their exact `kind == 1` / `kind == 2` machine guards; semantic and raw reports expose the retained routes; focused tests, snapshot checks, and Mermaid validation pass. A checkpoint commit is being created for this completed increment.
- The full Program Semantic Model objective remains active. Remaining P4/G07 work includes broader guard substitution, symbolic alias-driven memory updates, path-sensitive epochs, lifetime, and additional nested/inline/array/global/TLS/stack/unknown-call contracts.
