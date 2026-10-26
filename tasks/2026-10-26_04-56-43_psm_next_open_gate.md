# Program Semantic Model: Next Open Gate

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`, required Global DFG extensions, public contracts, service behavior, observability, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, stress, report, and scale tests. Inspect the current worktree and plan evidence, choose the next materially incomplete requirement, implement it with focused coverage, and validate it. Keep the full objective active until every requirement and gate is complete; do not claim that a focused increment finishes the program.

## Execution Timeline

- 2026-10-26 04:56:43 UTC - Started this continuation, created the execution report before examining the next open gate.
- 2026-10-26 04:58-05:02 UTC - Audited the recursive memory-write resolver and clarified the storage references visible in the worktree. The snapshot quota ledger using SQLite is already present in `HEAD`; the current uncommitted snapshot-streaming change adds a scratch-file-to-staging `rename`, while the staging-generation publication `rename` predates it.
- 2026-10-26 05:03-05:10 UTC - Extended the bounded recursive return equation proof to keep left, logical-right, and arithmetic-right shifts as explicit transforms, including narrower literal shift counts. Expanded the existing recursive bit-vector integration fixture, regenerated its Markdown golden, ran related recursive-return regressions, and parsed the affected report category.

## Implementation Details

Preserved all existing worktree changes in `C:/RE/wt/global-isolated-dfg/re`. G06 remains the active Global DFG gap. During this increment, `proven_grounded_recursive_return_locked` was extended so `INT_LEFT`, `INT_RIGHT`, and `INT_SRIGHT` can participate in a bounded, straight-line recursive return transform chain. For shifts, the first input remains the returned value and the shift count must be a constant in a nonempty storage range no wider than `uint64_t`; ordinary binary transforms still require a same-width literal. No operation is folded or presented as a copy. The test fixture uses three narrow (four-byte) shift-count constants over an eight-byte RAX value and asserts all intermediate operations/call sites remain in provenance, optimized/reference route parity, and both traversal directions.

The recursive memory writer regression still intentionally retains a partial Unknown frontier: its grounded base exists, but the nonzero recursive branch does not decrease or otherwise prove termination. The existing iterative memory summary only proves no-write closure (and exact disjoint writes), so removing that Unknown would require a stronger returnability/value-memory SCC proof.

The SQLite code is in the already committed `services/class-recovery/src/semantic_snapshot_quota_ledger.cppm` and tracks snapshot generations, aggregate disk bytes, and a crash-recovery journal. The current diff in `services/class-recovery/src/semantic_snapshot_store.cppm` introduces streaming snapshot publication; its added scratch-to-staging rename promotes a fully flushed/hash-checked scratch file within the repository. The existing staging-to-final-generation rename remains the atomic visibility boundary. This clarification does not change the selected Global DFG workstream.

## Problems and Resolutions

The first explanation to the user overstated that `rename` was unchanged. A direct `git diff`/`git show HEAD` comparison corrected it: the existing final-generation rename predates this diff, but the streamed scratch-file promotion rename is new in the current uncommitted snapshot-store work. SQLite itself is not a new dependency in this worktree diff; its ledger module is already tracked and unchanged.

The recursive memory fixture could be misread as a failing/incomplete solver case. Inspection confirmed that its unchanged recursive argument deliberately leaves termination uncertain; retaining an Unknown frontier is the sound behavior until the shared recursive memory/value SCC equations can prove a complete normal-return set.

The first focused VERIFY run compiled the new code and passed its semantic assertions but failed the Markdown snapshot comparison because the fixture had changed and its report still described the old operations. Regenerating the report with the repository's explicit REWRITE mode fixed this; the following VERIFY run passed. The first Mermaid-validator invocation passed a report file where the script expects directories, producing `ENOTDIR`; rerunning on the containing `control_flow` directory parsed the reports successfully.

## Validation

Focused implementation and validation; no full Global DFG, Class Recovery, or whole-PSM suite was run.

- `rg -n "target_preserves_memory_space_locked|resolve_call_output_locked|resolve_function_exit_locked|RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle" ...` — located the current resolver helpers and regression; completed in under one second.
- PowerShell source-range inspection of `global_dfg_service.cppm` (lines 12160-12400 and 15300-15410) and `global_dfg_integration_tests.cppm` (lines 7800-7945) — confirmed the memory summary is no-write/disjoint-write analysis and the fixture preserves a conservative recursive frontier; completed in under one second per command.
- `git show HEAD:...semantic_snapshot_quota_ledger.cppm` and `git show HEAD:...semantic_snapshot_store.cppm` compared with `git diff -- ...semantic_snapshot_store.cppm` — confirmed SQLite and final-generation rename pre-exist, while streamed scratch promotion is new in the worktree; completed in about one second.
- `git status --short` confirmed a heavily modified pre-existing worktree; all changes were preserved.
- `services/global_dfg/build.bat --test --gtest_filter=GlobalDfgLowPcodeReports.GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance` — failed after about 91 seconds only because VERIFY found the expected stale Markdown report; the test assertions themselves ran successfully before report comparison.
- `services/global_dfg/build.bat --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgLowPcodeReports.GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance` — passed in about 79 seconds and regenerated `services/global_dfg/tests/reports/control_flow/GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance.md`.
- `services/global_dfg/build.bat --test --snapshot-mode=verify --gtest_filter=GlobalDfgLowPcodeReports.GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance` — passed in about 75 seconds.
- Focused five-case VERIFY filter covering the changed bit-vector fixture, grounded one-call transform, ungrounded one-call transform, grounded mutual computed returns, and ungrounded mutual computed returns — passed in 3.3 seconds with no rebuild.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs services/global_dfg/tests/reports/control_flow` — passed in 1.35 seconds; parsed 27 Mermaid diagrams in 5 reports. The first attempt with a single `.md` path failed in 2.4 seconds because this validator only accepts directory roots.
- `git diff --check -- <the five changed source/doc paths>` — passed in 0.5 seconds; only the repository's LF-to-CRLF advisory was printed.

No test result is claimed for the full PSM objective, which remains incomplete.

## Performance and Process Reflection

Task started at 2026-10-26 04:56:43 UTC. At the 05:10:59 UTC update, elapsed wall time was 14 minutes 16 seconds. This continuation spent an estimated 4 minutes inspecting resolver behavior and clarifying the SQLite/rename references, about 2 minutes editing source/tests/docs, roughly 4 minutes building/testing, about 3 minutes waiting for the compile-mode rebuilds, and the rest reviewing the generated report and updating this record. The first focused VERIFY, REWRITE, and second VERIFY each rebuilt the shared test module because snapshot mode is a compile-time switch; together these checks took about 4 minutes. The final five-case run reused the build and took 3.3 seconds. The single-file Mermaid invocation was a tooling-usage error and cost about 2.4 seconds; the directory-root retry took 1.35 seconds. No parallel agents or worktree conflicts. One broad Git status output in the preceding inspection was unnecessarily large and truncated; later status checks were path-scoped. For similar report changes, keep the explicit rewrite/verify pair but avoid extra full rebuilds by reviewing the generated report before switching the compile-time mode back.

## Final Outcome

In progress. Added and validated bounded recursive symbolic shift transforms in Global DFG, updated the recursive bit-vector fixture and its generated report, and documented the increment. G06 still lacks shared recursive value/MemorySSA solving, recursive memory equations, general expression/loop support, and broader certification/widening; the broader PSM, stress-plan, and scale gates also remain incomplete. Keep the full objective active.
