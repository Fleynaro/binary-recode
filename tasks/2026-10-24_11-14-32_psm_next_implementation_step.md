# PSM Next Implementation Step

## Task Statement

Continue implementing the complete Program Semantic Model and Class Recovery objective from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` in the active worktree. For this increment, add bounded page backing for fixed `SemanticRelationFactRow` records, preserving checked read and copy-on-write semantics, service query behavior, durable snapshot equivalence, telemetry, documentation, and focused regression coverage. Keep relation support/proof/text payload arenas and the larger objective's remaining validation gates accurately documented; do not claim P10 or the overall objective is complete.

## Execution Timeline

- 2026-10-24 11:14:32 UTC: Created this report before inspecting the current implementation state.
- 2026-10-24 11:16 UTC: Audited P1-P12 checklists and current spill/table contracts. P10 still names canonical fact/context/proof storage as an open gate. Selected fixed `SemanticRelationFactRow` storage as the next increment because semantic relations carry the program's value-flow, type-constraint, call-binding, and proof-premise graph and are traversed throughout the service; paging these canonical rows removes another corpus-proportional resident representation while preserving the relation support/text arenas separately.
- 2026-10-24 11:19–11:25 UTC (approx.): Added page-backed relation-row reads and service spill integration, then expanded low-level and resident-versus-paged snapshot/query regressions. Build/module iteration accounted for most of the elapsed time; the selected test executable itself completed in under one second.
- 2026-10-24 11:25 UTC (approx.): The first final-command session was interrupted while new user input arrived, before a reliable test result was available. A second run exposed a test-only assertion that attempted to capture an ordinary INFO lifecycle log through a capture scope that retains only required diagnostics. Removed that invalid assertion; no production behavior change was needed.
- 2026-10-24 11:29 UTC (approx.): Re-ran the focused build/test command; all three selected GoogleTests passed and CTest reported 1/1 target passed.
- 2026-10-24 11:31 UTC: Updated this report and the P10 continuation note; performed the final whitespace check on the increment's files.

## Implementation Details

Added default-on page backing for fixed relation rows through the shared aligned temporary fact-page file and the common per-model/process bounded cache. `SemanticRelationFactTable::view()` now returns a checked row copy so no reference escapes the active page lease; guard replacement reads through the checked provider and keeps copy-on-write isolation. The spill writer pages only the fixed row segment and leaves support occurrences, derivation bundle descriptors/premises, and guard/hypothesis/environment text in the primary mapping. Lifecycle logging and aggregate span attributes identify relation-row paging and its byte count. Public query/snapshot tests compare the resident and paged results and verify round-trip stability. This is a narrow storage increment: it does not bound relation payload arenas or all model memory.

Files changed in this increment:

- [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm): checked value-returning relation-row access and row-segment exposure for the spill writer.
- [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm): relation row page-backing option, common-cache/file integration, and lifecycle telemetry.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm): page/COW, opt-out, public query, and snapshot regressions.
- [`core/contracts/README.md`](../core/contracts/README.md), [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md), and [`services/class-recovery/README.md`](../services/class-recovery/README.md): storage-policy documentation.
- [`todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): P10 continuation and remaining gates.

## Problems and Resolutions

1. An attempted assertion expected a `DiagnosticCaptureScope` to retain the relation paging INFO log. Inspection showed that this scope intentionally captures required diagnostics only; the normal INFO record is not returned through that API. Removed the incorrect test assertion and kept coverage on the actual page-backed row state, shared cache, aggregate span, query results, and snapshot equivalence. The INFO lifecycle log still records `page_backed_relation_facts` and `page_backed_relation_fact_bytes`.
2. The first final test invocation was interrupted after roughly 60 seconds when user input arrived; its session/result was unavailable and the previous `LastTest.log` was stale. Treated it as no validation result and reran the exact command synchronously to obtain a fresh authoritative pass.
3. A PowerShell inspection command containing an unescaped backtick failed to parse; it was read-only and caused no workspace changes. Reissued the inspection with simpler quoting.

## Validation

Command run for the final focused validation:

```powershell
.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages:ClassRecoveryQueryIndexSpillTest.PublicQueriesAndSnapshotReloadRemainStorageIndependent
```

Final run passed: `class_recovery` RelWithDebInfo build succeeded; CTest passed 1/1 target in 0.61 seconds; all three selected GoogleTests passed in 0.18 seconds. `git diff --check` on the increment's touched files passed; Git emitted only its existing LF-to-CRLF working-copy notices.

The same command was attempted three times: first run interrupted before a usable result (about 60 seconds elapsed); second run built and ran three tests, with two passing and one failing only on the invalid INFO-capture assertion; third run passed 3/3. No full Class Recovery suite, full repository suite, Mermaid validation, 200,000-function resource benchmark, or source-body-eviction equivalence check was run in this increment; the focused scope directly covers the changed row provider and its observable query/snapshot behavior, while broad resource gates remain plan-level work.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 16 minutes 41 seconds (11:14:32–11:31:13 UTC). Investigation and code/test/documentation edits occupied roughly 10–12 minutes combined; three build/test command attempts consumed roughly 6–8 minutes, with the final complete module/build path estimated at about 3 minutes from the command runner's 30-second wait intervals. The final test executable ran for 0.18 seconds and CTest for 0.61 seconds, so rebuild latency dominated. The initial interrupted run cost about one minute without a reusable result; the second run's sole failure cost another build cycle and was caused by misunderstanding the diagnostic capture contract, not a production defect. Validation stayed focused because only relation-row paging and its query/snapshot contract changed; broad suite and scale validation would not isolate this increment and remain required at appropriate plan milestones. No agents, parallel worktrees, rebases, or file contention were involved. For a similar task, inspect the telemetry capture semantics before asserting ordinary log contents, and use the narrowest target/test selection before running wider verification.

## Final Outcome

This increment is complete: fixed relation rows can be paged through the shared bounded cache, checked reads and COW remain safe, focused regressions pass, and the P10 plan note is updated. P10 and the overall Program Semantic Model objective remain incomplete. Relation payload arenas and additional context/proof families still need storage review, and the larger plan still requires source-body-eviction equivalence plus representative 200,000-function resource/throughput validation.
