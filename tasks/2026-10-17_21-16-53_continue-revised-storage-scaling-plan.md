# Continue the Revised Storage Scaling Plan

## Task Statement

Continue implementing the user-revised storage scaling plan in the dedicated backend worktree, starting at the first unfinished item. Do not implement compatibility with the superseded legacy storage model. The project has no hypothesis system, so skip tasks and task clauses that require hypothesis creation, evidence, selection, provenance, or dependency graphs; defer T21. For each completed subtask, run the complete backend test suite and create a separate commit before proceeding. Reuse the existing single build directory, do not launch the frontend, and maintain the requested goal. Continue through the remaining plan within these constraints.

## Execution Timeline

- 2026-10-17 21:16:53 UTC - Resumed the storage scaling task and created this report before inspecting the active plan item.
- 2026-10-17 21:16-21:18 UTC - Confirmed the existing goal was absent and created it. Verified the dedicated re/storage-scaling branch, the single existing build directory, and revised plan status: T10 complete and T11 next. Confirmed commit 75357d9e reverted the superseded-format migration.
- 2026-10-17 21:18-22:30 UTC - Implemented T11, recorded measurements, ran focused validation and the complete backend suite. After the final RPC change, one parallel full-suite run hit a shared test-report cleanup race (61/62); the serial full-suite rerun passed 62/62. Final T11 diff review passed and T11 was committed separately after the serialized suite passed.
- 2026-10-17 22:32:39 UTC - Began T12 and created tasks/2026-10-17_22-32-39_t12_verified_projection_fast_open.md before source investigation.
- 2026-10-17 23:04 UTC - User clarified that the repository has no hypothesis system and instructed us to ignore roadmap points that require one. Updated the attached roadmap to defer T21 and hypothesis-dependent clauses, while retaining independent graph-cache, storage, branch, and analyzer work.

## Implementation Details

T11 is “Remove redundant bulk event payload/history/FTS write amplification.” It uses stable event IDs to retrieve selected payloads from the authoritative current event log, keeps compact searchable event summaries in SQLite, and avoids per-instruction history rows for chunk publications. T10 remains complete. Superseded storage compatibility readers, dual reads, upcasters, rollback support, and migration tools remain expressly out of scope. The T11 10K comparison removed 3,141,632 allocated SQLite bytes and 10,001 SQL executions; measured address-query P95 was slightly higher, so no query-latency win is claimed. The 10M benchmark verified the chunk-history behavior. Details are in the T11 report at tasks/2026-10-17_21-18-20_t11-remove-redundant-event-history-writes.md.

The active goal covers sequential completion of the remaining revised roadmap, with a complete backend test suite and one separate commit after each subtask. Compatibility with superseded storage formats is excluded. Hypothesis-dependent roadmap work is also excluded because the repository has no hypothesis system; the attached plan records this scope. Use the one preserved build directory and do not launch the frontend.

## Problems and Resolutions

T11's post-edit parallel suite encountered a race in shared build/test-reports cleanup/writes. Running the full suite serially resolved it and passed all 62 tests. Other implementation and validation issues and their resolutions are recorded in the T11 report.

## Validation

T11 focused runtime, RPC, integration snapshot, storage scaling, T10/T11 comparative benchmark, and 10M chunk benchmark checks passed as documented in the linked report. The final post-edit command $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat all --test passed 62/62 tests; CTest reported 730.60 s. T11 was committed separately after the final complete suite passed.

## Performance and Process Reflection

Start time: 2026-10-17 21:16:53 UTC. The T11 implementation consumed about 74 minutes through 22:32:23 UTC; overall task elapsed time was about 75 minutes 30 seconds. T11's report records measured build, test, benchmark and wait durations, estimates for investigation/editing time, retries, and the artifact race. The task used one paired worktree, one root build directory, no frontend session, and no parallel agents. Continue using targeted checks during implementation and reserve the complete backend suite for each subtask's final gate as requested.

## Final Outcome

T11 is implemented and its final complete backend test suite has passed. T11 is committed separately. T12 is now active; runtime validation passes after fixes, while the full backend suite and benchmark remain pending. Compatibility work for superseded storage models is excluded from this task and subsequent plan execution. Hypothesis-dependent work is excluded until a hypothesis system exists; T21 is deferred, while separable non-hypothesis work in other roadmap tasks remains in scope.
