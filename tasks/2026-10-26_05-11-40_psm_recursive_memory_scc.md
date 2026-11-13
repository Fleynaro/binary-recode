# PSM Recursive Memory SCC Continuation

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service specified by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including its required Global DFG extensions, public contracts, observability, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, stress, reporting, and scale tests from the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full objective. This continuation targets the remaining G06 recursive memory/value SCC capability, adds focused regression coverage, and validates the changed behavior without treating one increment as completion.

## Execution Timeline

- 2026-10-26 05:11:40 UTC - Started this continuation and created the execution report before inspecting the next requirement.
- Inspected the in-progress grounded recursive-memory solver and its regression fixture. The first focused VERIFY run compiled successfully but exposed that the solver rejected the fixture before entering the equation proof.
- Confirmed the local call-boundary `residual_unknown_target` field defaults conservatively while the query-time target snapshot resolves the direct self-edge. Removed the redundant local-flag rejection and composed the callee entry-memory alternative with the caller's pre-call state.
- The next VERIFY run passed the new solver assertions but failed the old golden report, as expected after the observable query result changed. Reviewed the generated report and confirmed the independent `0x77` base, guarded `0x99` overwrite, and guarded Unknown frontier before regenerating the snapshot.
- REWRITE generated the new report successfully. Added explicit seed/call provenance and recursive-frontier context assertions, then returned the build to VERIFY and passed the focused regression.
- Ran both recursive-memory integration cases, parsed the Global DFG report set with the Mermaid validator, updated the G06/P8 progress documentation, and checked the scoped diff for whitespace errors.
- Answered the user's SQLite/`rename` question: SQLite is an existing vcpkg dependency used by Class Recovery's durable snapshot store, and the relevant `std::filesystem::rename` promotes a scratch snapshot into a staging generation and then publishes that generation atomically. Neither is introduced by this Global DFG SCC change.

## Implementation Details

- Added `solve_grounded_recursive_memory_overwrite_locked` in [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm). It accepts only an exact absolute memory range, a complete acyclic local CFG, one query-snapshot-proven exhaustive direct self-call, an independently reachable effect-free base return, and a recursive continuation consisting of one exact constant STORE followed by RETURN. Its finite memory approximation is seeded only by the independent function-entry state; the overwrite derives the second state and reaches a fixed point without using the recursive cycle to ground itself.
- The summary returns the base entry-memory marker, the exact post-call constant, and a guarded Unknown activation frontier because the fixture cannot prove recursive termination. The call-output composition replaces the base marker with the caller's state immediately before the call and merges caller/callee guards, provenance, and call contexts.
- Extended [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm) to assert the `0x77` seed and `0x99` overwrite, separate guards, caller seed/call provenance, recursive call/store provenance, the recursive call context on both overwrite and Unknown frontier, span presence, and two fixed-point iterations.
- Regenerated [RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle.md](../services/global_dfg/tests/reports/memory/RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle.md). Its observation now shows the three guarded alternatives and labels the result partial with `recursive_memory_cycle_frontier`.
- Updated the G06 progress record in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), the test guide [README.md](../services/global_dfg/tests/README.md), and the service limitations in [README.md](../services/global_dfg/README.md). These documents keep the general recursive MemorySSA/SCC requirement open and describe this as one bounded exact subset.
- Related to the user's question: [vcpkg.json](../vcpkg.json) already declares `sqlite3`, and [semantic_snapshot_store.cppm](../services/class-recovery/src/semantic_snapshot_store.cppm:890) uses `std::filesystem::rename` to move a completed scratch snapshot into staging before generation publication. This current SCC patch changes neither.
- All unrelated dirty worktree changes were preserved; no files were staged and no commit was created.

## Problems and Resolutions

- The first focused run returned `no_dominating_exact_store` and lacked the expected solver span/provenance. The local call-boundary residual flag was only a conservative default; the exact target snapshot is the proof source. The solver now checks the snapshot's candidate set and residual state instead of rejecting from the stale local flag.
- The first summary design emitted an entry Unknown without supplying the caller's memory. Added call-boundary composition that resolves memory before the call and substitutes it for only the recognized entry marker, retaining the independent Unknown cycle frontier.
- After the behavior worked, VERIFY reported only a snapshot mismatch. The generated report was inspected before REWRITE; subsequent VERIFY passed against the regenerated snapshot.
- The CMake snapshot mode is a compile definition. Switching VERIFY -> REWRITE -> VERIFY caused two dependency/module rebuilds. This was required to update and then verify the checked-in Markdown report.
- No SQLite package or snapshot-publication code was modified for the recursive-memory solver.

## Validation

- `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` — first VERIFY attempt, 1 run, about 1m56s. Compilation succeeded; the test failed on the solver's premature rejection (`no_dominating_exact_store`), absent recursive solver span, and consequent missing provenance/context. This was an implementation failure and drove the corrections above.
- Same focused command after the code fix — 1 run, about 2m49s. All functional/provenance/span assertions passed; VERIFY failed only because the checked-in report still described the previous generic fallback result.
- `services\global_dfg\build.bat --test --snapshot-mode=REWRITE --gtest_filter=GlobalDfgLowPcodeReports.RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` — 1 run, about 1m33s; passed and regenerated the report.
- `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` after adding caller provenance/frontier assertions — 1 run, about 1m44s; VERIFY passed.
- `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.*RecursiveMemory*` — 1 run, about 4s; both recursive-memory integration cases passed.
- `node services\class-recovery\tests\mermaid_validation\validate_mermaid_reports.mjs build\test-reports\global_dfg services\global_dfg\tests\reports` — 1 run, about 35s; parsed 795 Mermaid diagrams across 88 Markdown reports.
- Scoped `git diff --check` — 3 runs, all passed. Git emitted only its existing LF-to-CRLF advisory for Markdown files.
- A full Global DFG or full project suite was not run. The code change is restricted to one recursive-memory transfer shape; focused integration coverage plus all existing recursive-memory cases and report-diagram parsing were selected for this increment. The broader PSM gates remain unverified/open.

## Performance and Process Reflection

Task started at 2026-10-26 05:11:40 UTC. At the final validation point (2026-10-26 05:29:51 UTC), elapsed wall time was about 18m11s. The five focused build/test invocations and the Mermaid validator consumed about 8m41s total; most of that time was waiting for synchronous C++ module builds. Investigation, implementation, test strengthening, report review, and documentation took about 9m30s (estimated from elapsed time minus measured command duration). No agents, worktree conflicts, blocked files, or duplicated edits occurred.

The two snapshot-mode switches accounted for two broad dependent-module rebuilds, even though the actual test body runs in well under one second. This is an expected cost of compile-time snapshot mode. The initial compile also rebuilt the configured CMake graph after inputs changed. The efficient part was limiting all test runs to the recursive-memory cases and using the existing report validator across report roots. A future build setup could reduce this turnaround by making snapshot mode a runtime setting or by isolating report generation from the full C++ module dependency graph; no such build-system change was attempted here.

## Final Outcome

This increment is complete: the narrowly proved recursive-memory equation returns grounded caller and callee alternatives with an explicit conservative cycle frontier; its regression, generated report, telemetry assertion, documentation, and Mermaid syntax validation pass. The broader Program Semantic Model plan is not complete. Multi-member or open-target memory SCCs, symbolic ranges, variable stores, local CFG loops, general recursive value/MemorySSA solving, widening/certificate invalidation, and the remaining plan/stress-fixture gates still require implementation and validation.
