# Priority 9 Global DFG Corrections — Execution Report

## Task Statement

Resolve the priority 9/10 findings GDFG-R03 through GDFG-R07 from the Global DFG review in the isolated worktree. Correct stale branch guards, incomplete cyclic SSA PHIs, missing or falsely complete interprocedural slice dependencies, flattened relative branches within one Low P-code instruction, and unsound object/tag stability evidence. Add focused regression tests, update only findings that are fully addressed, keep the service independent from runtime integration, document any intentionally conservative fallback, and run the affected C++ build and tests.

## Execution Timeline

- **2026-10-12 17:07:29 UTC** — Started in the isolated worktree at `C:/RE/wt/global-isolated-dfg/re`; confirmed the worktree was clean at base revision `a4a36d456a1f77b533c51f0ba20b263363107d50`. Created this report before implementation.
- **Early implementation** — Traced R03–R07 to `global_dfg_builder.cppm` and `global_dfg_service.cppm`. Replaced storage-wide guard lookup with SSA-linked guard refresh, sealed recursive one-predecessor PHIs, and added the first memory/call/value slice expansions and their regression cases.
- **First validation milestone** — Reviewed the two changed Markdown golden diffs. They exposed the corrected comparison in the irreducible dispatch and corrected mask predicate plus sealed PHIs in the overlapping-subregister loop; refreshed the goldens and reran the focused suite.
- **Slice interaction milestone** — Fixed visited-state identity to include storage, call context, and guard; added matched caller-to-callee bindings and callee-output-to-caller-continuation traversal. Used the filtered call tests to resolve regressions before the next full run.
- **CFG fallback milestone** — Expanded R06 handling to terminal branches that have no decoded machine destination. The focused test caught a complete indirect-switch false positive, so complete explicit `BRANCHIND` successor sets were kept valid while ambiguous direct/conditional cases remain incomplete.
- **Typed slice contract milestone** — Added guarded typed slice edges using the existing `GlobalDfgEdgeKind` contract, documented the API change, and asserted PHI, memory-content, call-argument, and call-effect edge kinds.
- **Final validation and documentation** — The focused service suite passed after all code and contract changes. Updated R03–R07 statuses in the review, recorded residual precision limits, and completed `git diff --check`.

## Implementation Details

- [Builder](../services/global_dfg/src/global_dfg_builder.cppm): branch guards are rebuilt after SSA linking from the exact CBRANCH input, including bounded comparison and boolean expression rendering. PHI creation now appends each value and its reverse use together. Recursive single-predecessor cycle placeholders receive an incoming edge before publication. Unsupported operation-level relative control flow sets explicit incomplete flags and is not reclassified as a tail call.
- [Service](../services/global_dfg/src/global_dfg_service.cppm): global slices track storage, bounded call frames, and guards in their visited states. They traverse PHI uses, reaching memory writes, caller input bindings, and callee exit values matched to the corresponding call effect. Unknown/missing graphs, unresolved effects, and unsupported CFG paths produce incomplete results with a reason. Tag/object evidence is invalidated by base rewrites, intervening calls, and may-alias writes in caller and callee contexts.
- [Public contract](../core/contracts/global_dfg.cppm): added `GlobalDfgSliceEdge` with semantic dependency direction, edge kind, guard, and confidence; `GlobalDfgSliceResult` now returns stable typed edges as well as nodes and alternatives. Query spans report the edge count.
- [Regression tests](../services/global_dfg/tests/global_dfg_tests.cppm): covered reused condition storage, PHI branch conditions, single-predecessor cycle PHIs, terminal and interior relative branches, forward/backward PHI and memory traversal, call argument binding, matched call effects, multiple caller contexts, and caller/callee tag mutation.
- [Markdown goldens](../services/global_dfg/tests/reports/IrreducibleThreeEntryStateMachine.md) and [overlapping-subregister report](../services/global_dfg/tests/reports/OverlappingSubregisterWritesThroughLoopJoins.md): deliberately refreshed after reviewing the generated-versus-baseline diff.
- [Review status](../services/global_dfg/review/2026-10-12_15-48-27_global-dfg-plan-review.md): marked R03–R07 resolved with explicit notes about conservative fallbacks and remaining limits.
- [Service README](../services/global_dfg/README.md), [source README](../services/global_dfg/src/README.md), and [contract README](../core/contracts/README.md): synchronized with typed guarded slice relations and the updated behavior.

## Problems and Resolutions

- The first full build failed after **18.6 s** because a branch-guard fallback inferred `const char*` and was concatenated with `std::string`. Made the fallback explicitly `std::string`; the next build compiled.
- The next full run completed compilation in **19.2 s** but failed **2 of 57 tests** because the two checked-in Markdown reports still showed the old incorrect guards and empty PHIs. Inspected both complete diffs and updated the baselines to the newly asserted behavior.
- An expanded full run failed **2 of 59 tests** in call-output slicing: a top-level function without known callers was treated as an unresolved caller dependency. Tightened exit uncertainty to cases where the current value reaches the exit or known callers can depend on it.
- Three filtered call-slice iterations took **11.1 s**, **19.6 s**, and **20.1 s** and exposed two call/return matching issues: the caller definition did not reach the callee input, then a callee output did not reach its exact caller continuation. Added SSA-identity checks for input bindings, resolved each target's exit state, and matched the call-effect node to the active call frame. The **19.1 s** filtered rerun passed both cases.
- After broadening R06 to ambiguous terminal branches, one full run took **5.45 s** and failed `RecoveredSwitchEdgesPreserveCaseGuards`: the complete explicit indirect-switch table had been marked incomplete. Exempted terminal `BRANCHIND` operations only when their explicit successor set is declared complete. The filtered switch and both relative-branch tests then passed in **26.6 s**.
- The terminal-branch focused wrapper took approximately **112.8 s** while CMake rescanned and rebuilt the module dependency graph. Ninja produced normal progress and completed both selected tests; this was slow dependency scanning/build work, not a hang or code failure.
- No worktree conflicts, parallel-agent changes, or external dependencies occurred. `git diff --check` passed; Git emitted only its existing LF-to-CRLF working-copy notices.

## Validation

| Command | Runs | Results and measured durations |
|---|---:|---|
| `.\build.bat global_dfg --test` | 8 | **Final: passed all 61 tests across nine suites.** Durations in order: 18.6 s (compile error), 19.2 s (2 golden mismatches), 16.3 s (pass), 18.9 s (2 call-slice failures), 19.86 s (pass after call fixes), 5.45 s (one switch-classification failure), 3.73 s (pass after switch fix), 2.21 s (final pass after typed slice-edge API). |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.ForwardSliceFollowsBoundCallerStateIntoCallee:GlobalDfgCallBoundary.SlicesMatchCalleeOutputToCallerContinuation` | 4 | 11.1 s (both failed while debugging), 19.6 s (one failed), 20.1 s (one failed), 19.1 s (both passed). |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.IntraInstructionRelativeBranchesRemainExplicitlyIncomplete:GlobalDfgLocalGraph.TerminalRelativeBranchWithoutDecodedTargetIsIncomplete` | 1 | Passed; approximately 112.8 s including module dependency rescan and rebuild. |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.RecoveredSwitchEdgesPreserveCaseGuards:GlobalDfgLocalGraph.IntraInstructionRelativeBranchesRemainExplicitlyIncomplete:GlobalDfgLocalGraph.TerminalRelativeBranchWithoutDecodedTargetIsIncomplete` | 1 | Passed all selected cases in 26.6 s after the complete-switch fallback was corrected. |
| `.\build.bat global_dfg --test --gtest_filter=GlobalDfgSlice.ForwardSliceTraversesPhiInputs:GlobalDfgMemory.BackwardSliceFollowsReachingStore:GlobalDfgCallBoundary.ForwardSliceFollowsBoundCallerStateIntoCallee:GlobalDfgCallBoundary.SlicesMatchCalleeOutputToCallerContinuation` | 1 | Passed all selected typed-edge cases in 23.3 s; rebuilt the affected contract, service, and test modules. |
| `git diff --check` | 1 final check | Passed in approximately 0.3 s. The focused integration tests also compared all generated Markdown report text against checked-in baselines. |

No complete repository build, unrelated test suite, formatter, or static-analysis tool was run. The focused `global_dfg` mode covers the changed contract and service modules; it was also rerun after the new public slice-edge type was added.

## Performance and Process Reflection

- **Wall-clock duration:** 38 minutes 54 seconds, from 17:07:29 UTC to final verification at 17:46:23 UTC. Tool and phase timings below are measured where available and otherwise estimated from the work log and interaction timestamps.
- **Build/test time:** 15 wrapper invocations totaling approximately **5 min 37 s**: eight full focused runs and seven filtered runs. The slowest single command was approximately 112.8 s due to module dependency scanning after CFG changes; the contract API change rebuilt affected core/service/test modules and completed its selected tests in 23.3 s.
- **Investigation:** approximately 8–10 minutes tracing the five reviewed failure paths, checking Low P-code flow and memory semantics, and inspecting generated golden diffs.
- **Editing:** approximately 19–21 minutes across builder/service fixes, focused tests, typed contract edges, documentation, and review status updates.
- **Reporting and final review:** approximately 4–6 minutes. Phase estimates overlap because implementation decisions and validation diagnosis alternated.
- **Feedback loop:** initial whole-target runs caught golden and interprocedural interactions; subsequent filtered runs isolated call, branch, and edge-kind behavior. Re-running the full focused target was justified after cross-cutting service edits and again after changing the public contract.
- **Parallel work:** no agents or parallel worktrees were used, so there were no merge conflicts or duplicated tasks.
- **Improvement for a similar task:** isolate call-slice tests earlier, and run a tiny compile/test filter immediately after changing a shared C++ module contract. That would reduce the number of broad reruns while preserving a final target-wide check.

## Final Outcome

R03–R07 are resolved in the review and protected by focused tests. The checked-in guard and PHI reports now reflect the corrected results, and global slice results expose typed guarded dependencies. R06 is handled with an explicit incomplete fallback rather than operation-level block splitting; that precision upgrade remains follow-up work. R07 remains intentionally conservative for pointer copies, PHI-merged objects, and loop-sensitive alias proofs. Memory effects or call paths without a sound summary remain incomplete instead of receiving a complete label. Priority-8 findings and the broader scale, persistence, architecture-adapter, and real compiled-binary acceptance gates remain outside this task. Runtime and RPC integration were not added.
