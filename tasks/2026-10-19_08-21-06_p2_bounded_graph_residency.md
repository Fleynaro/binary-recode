# P2 Bounded PSM Graph Residency

## Task Statement

Continue the Program Semantic Model implementation by addressing the remaining P2 requirement in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: stop retaining every selected Global DFG graph body throughout the whole-program build. Introduce bounded, short-lived graph acquisition and a compact cross-stage representation only if the actual dependencies can be preserved correctly. Extend cancellation and short-lock tests where needed. The repository currently retains installed bodies independently of consumer leases, so do not claim total process-memory eviction or a whole-repository memory bound. Keep the overall Program Semantic Model goal active until all planned requirements are complete.

## Execution Timeline

- 2026-10-19 08:21:06 UTC — Started this follow-up after checkpoint commit `dc76eb69`; created this report before investigation.
- 08:21–08:24 UTC — Traced `FunctionWork`, whole-build graph references, inventory paging, lease semantics, and the P2 progress notes. Confirmed `FunctionWork` keeps shared graph bodies and Global DFG also retains installed bodies in its repository.
- 08:24–08:25 UTC — Added bounded cancellation polling within durable node-identity construction and a large-single-function regression.
- 08:25–08:27 UTC — Ran the focused Class Recovery build/test command. The command completed successfully after approximately 150 seconds, including a first-time module/test rebuild and focused CTest execution.
- 08:29–08:30 UTC — Reviewed test logs and the diff, updated the design-plan progress note, and recorded the remaining graph-residency limitation.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now checks the caller cancellation callback every 256 operation/value records while building durable node identities. Cancellation marks the identity-index and parent build spans with `cancelled_during_node_scan`, emits a bounded diagnostic log, and returns a typed cancellation without publishing a model.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) adds `LargeFunctionCancellationIsPolledInsideNodeScan`. Its one-function fixture has more than 256 Low P-code operations; cancellation occurs at the first in-scan polling boundary, the callback re-enters Global DFG inventory, and the test checks the typed error and span stage. The existing between-function cancellation test remains in the focused run.
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this cancellation progress and explicitly leaves bounded graph residency open.
- A simple substitution of explicit leases for shared graph handles would not bound memory: leases count concurrent holders but the repository retains current graph bodies, while keeping one lease per `FunctionWork` would hit the configured lease cap. Releasing old bodies safely also requires a graph-revision-pinned compact handoff or a repository snapshot/reload contract; the PSM currently depends on exact graph records across later stages.

## Problems and Resolutions

- **Graph residency cannot be safely claimed from the current APIs.** `GlobalDfgFunctionInventoryPage` pages metadata, but `FunctionWork` stores a `shared_ptr` for each graph and PSM later reads operation, value, call-boundary, guard, CFG, and memory-access records from those bodies. `lease_local_graph` only limits explicit lease holders and does not evict repository-owned graph bodies. Replacing each pointer with a lease would keep the same bodies resident and exceed the lease cap for a sufficiently large inventory. No unsafe pointer-to-lease substitution was made. A true fix still needs an immutable source snapshot plus stage-specific compact facts and/or a repository body-release/reload contract.
- **Cancellation was only checked at function boundaries during durable identity indexing.** Large functions could therefore delay cancellation through several dense passes. Added a 256-record poll interval in each identity/occurrence loop and tested it with a single large function. The callback executes after the graph has been acquired and without a Global DFG publication lock held; the regression proves inventory re-entry succeeds.

## Validation

- `.\build.bat class_recovery --test "--gtest_filter=ClassRecoveryMutationTest.LargeFunctionCancellationIsPolledInsideNodeScan:ClassRecoveryMutationTest.MidBuildCancellationPreservesPreviousGeneration" --snapshot-mode=verify` — passed. CTest: 2/2 tests; GoogleTest: both selected mutation tests passed. The Mermaid validator parsed 4,319 diagrams across 595 reports. Build configuration: `RelWithDebInfo`.
- Test durations from `build/Testing/Temporary/LastTest.log`: Class Recovery executable 0.10 seconds (two selected tests); Mermaid validation 19.39 seconds; CTest total 19.77 seconds. The full command wall time was approximately 150.2 seconds because the preserved build recompiled the affected C++ module and dependent test modules.
- `git diff --check` — passed.
- No full project build/test, formatting, or static-analysis command was run. Those checks are outside this focused cancellation change and are not required to establish the selected behavior.

## Performance and Process Reflection

- Total elapsed wall time at this report update: approximately 9 minutes 7 seconds (08:21:06–08:30:13 UTC).
- Investigation took approximately 3 minutes; editing and diff review approximately 2 minutes; build/test execution approximately 2 minutes 30 seconds. Waiting on the command runner accounted for about 2 minutes 30 seconds of the build interval. These estimates are based on tool timestamps and reported command durations.
- The focused build/test command ran once. It yielded after the command runner's 30-second initial wait and required two 60-second resumptions before completion; this was a tooling wait pattern, not a retry or code failure. Test execution itself took 19.77 seconds.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. The broader feature build rebuilt many module dependents because this preserved build had not yet compiled the current dependency graph; subsequent focused runs should be faster.
- A similar investigation would be faster if Global DFG exposed a coherent source snapshot object with bounded per-body access and if PSM stages were already separated into local extraction and compact interprocedural fact consumption. That API boundary is required before a safe residency refactor.

## Final Outcome

- **Completed in this slice:** cancellation is now polled within a large function's durable node-identity scan; typed failure, telemetry stage, re-entrant callback, and existing cancellation behavior are covered by passing focused tests.
- **Still open:** bounded whole-build graph-body residency and broader stage-level cancellation/short-lock coverage. The P2 gate and the overall Program Semantic Model goal remain active. No claim of repository eviction or bounded total graph memory is made.
