# Interprocedural Memory Type-Flow Routes

## Task Statement

Continue the important open P5 work in the Program Semantic Model plan by investigating interprocedural memory routes and alternatives. The initial investigation found an existing exact reader -> relay -> writer memory route that Class Recovery preserves in its memory facts and Global DFG traversal but does not yet project into type constraints. Implement exact contiguous type flow across this proven multi-hop direct-call route, validating each target and full-width ABI memory-base binding. Preserve the source and destination bit ranges, guard/context, weakest certainty, and every call/store/load provenance edge. Do not merge alternative values or promote MAY evidence to MUST; leave incomplete, ambiguous, scattered, unsupported, or context-incompatible routes unresolved. Extend the integration fixture and stable semantic/Global DFG reports, then run focused validation.

## Execution Timeline

- **2026-11-04 23:40 UTC**: Started a focused investigation after contiguous partial memory type-flow validation passed.
- **2026-11-04 23:40 UTC**: Existing fixtures showed the higher-priority missing case is a single exact two-hop route (`reader -> relay -> writer`); multi-alternative projection still needs separate guard and certainty work and is not folded into this change.
- **2026-11-04 23:48 UTC (approx.)**: Extended the memory-to-type scan to validate ordered call targets and exact argument bindings across every direct-call hop, with hop-count telemetry and a bounded route scan.
- **2026-11-04 23:51–23:56 UTC (approx.)**: Corrected a `direct_target` API assumption and a duplicate test iterator; the first compile attempts failed before execution.
- **2026-11-04 23:58 UTC (approx.)**: The first executing fixture confirmed the transitive relation and MAY propagation; the test incorrectly expected an explicit full `[0,32)` evidence range for a 32-bit source. Changed the assertion to require the whole-value sentinel.
- **2026-11-05 00:02 UTC (approx.)**: Focused snapshot REWRITE passed after the correction and after replacing temporary per-hop index vectors with bounded, on-demand target lookup.
- **2026-11-05 00:04 UTC (approx.)**: Snapshot VERIFY passed after a CMake/vcpkg reconfigure and 43-task rebuild.
- **2026-11-05 00:05–00:07 UTC**: The memory-state and type-capability selection passed 24 GoogleTests; Mermaid validation passed on all 6,552 diagrams in 897 reports. Updated the service README and P5 plan.

## Implementation Details

- Extended `class_recovery.interprocedural_memory_type_transfers` to accept an ordered route with one or more hops when each hop is a complete direct CALL, targets the next route function, has one full-width `call_argument` relation for the memory base, and has a complete address binding. The last hop must target the function owning the STORE.
- The source remains one contiguous mapping whose memory interval exactly covers the entire LOAD. Scattered mappings, multiple sources/alternatives, indirect targets, and incomplete or ambiguous routes remain rejected. The source context must be unconditional; every intermediate call context and route guard must be unconditional. The reader's first call context may be used only when its typed guard matches the LOAD, and the memory fact's ordered target markers are checked against the entire route.
- The emitted MAY `ExactBits` relation retains every route CALL and argument endpoint, leaf STORE, destination LOAD, the exact bit intervals, and the full route guard. Route-hop work consumes the existing `maximum_work_items` budget; OTel span and structured log expose scanned hop count, accepted transitive relation count, and maximum accepted depth.
- Extended `ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` with an f32 consumer after its memory LOAD. It verifies the route relation from the leaf STORE value to caller LOAD, both call hops in provenance, the f32 upper requirement propagated as MAY, OTel/log attributes, and generated paired reports. For a full 32-bit source, type evidence correctly uses the whole-value sentinel while the relation itself records `[0,32)`.
- Removed temporary route-index vectors after reviewing the 200,000-function scale target; the scan derives each next target index from the already-present route rows and checks guard target markers in one pass, avoiding a second per-hop heap allocation.
- Updated the [Class Recovery README](../services/class-recovery/README.md) and [P5 plan continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Paired reports: [semantic model](../services/class-recovery/tests/reports/semantic_model/OrdinaryFieldStoreAcrossTransitiveCalls.md) and [Global DFG](../services/class-recovery/tests/reports/global_dfg/interprocedural/OrdinaryFieldStoreAcrossTransitiveCalls.md).

## Problems and Resolutions

- The first compile treated `GlobalDfgCallBoundary::direct_target` as an address object; it is an optional offset. The route check now compares that offset and the caller graph's address space with the next function entry.
- The first route-test compile redeclared the existing `reader_load_operation` iterator. Removed the second declaration and reused the validated iterator.
- The first executed route test failed only because the test expected explicit `[0,32)` type evidence for a full-width 32-bit value. The model correctly propagated floating-point upper-use evidence as MAY using the whole-value sentinel; the oracle now checks that representation and still requires exact `[0,32)` relation ranges.
- One VERIFY build invoked a CMake/vcpkg reconfigure and rebuilt 43 dependency/test tasks. This was build-tree setup/recompilation, not a test or dependency failure; the resulting focused VERIFY passed.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` — after fixing the compile and oracle issues, the test passed. CTest took 0.24 seconds on the final REWRITE; the build recompiled the service and test modules.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls` — passed both registered CTest entries, total 0.37 seconds, after the CMake reconfigure/rebuild.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.*:ClassRecoveryTypeCapabilityIntegration.*` — all 24 selected GoogleTests passed; the test executable took 1.04 seconds and both CTest entries passed in 1.07 seconds.
- `ctest --test-dir build -R class_recovery_mermaid_validation --output-on-failure` — passed in 24.80 seconds; parsed 6,552 Mermaid diagrams across 897 Markdown reports, including the regenerated two-hop semantic and raw Global DFG report.
- `git diff --check` on the changed service, test, and reports — passed; only Git's expected LF-to-CRLF working-copy warnings were reported.
- The full Class Recovery suite was not rerun for this increment. The 24 directly related memory/type tests plus corpus-wide Mermaid parsing were used for this checkpoint; the immediately preceding full suite took 830.76 seconds and passed all three CTest targets.

## Performance and Process Reflection

- Total wall-clock time was about 27 minutes (23:40–00:07 UTC). Investigation, source/test edits, and documentation took approximately 19 minutes; build, compile, link, and validation waits totaled approximately 8 minutes.
- The focused REWRITE command ran five times: three attempts failed before a valid pass (one API compile error, one duplicate declaration, and one incorrect test expectation); the last two REWRITE runs passed. The focused VERIFY ran once and passed after a CMake reconfigure. The 24-test memory/type filter ran once and passed; Mermaid validation ran once and passed.
- The failed API compile returned in 19.6 seconds. The duplicate-declaration build was interrupted after about 70 seconds once the compile error was known while unrelated parallel object builds continued. The first test assertion failure took about 80 seconds including build/link and test execution. A corrected REWRITE took about 20.5 seconds; rebuilding after the final route-memory adjustment took about 2 minutes 10 seconds. The VERIFY CMake reconfigure and 43-task rebuild took about 2 minutes 20 seconds. Selected test and Mermaid durations are recorded above.
- The build wrapper's reconfigure invalidated many module BMIs and test objects, so rebuild time dominated the actual tests. No agents, worktree conflicts, or duplicated feature work occurred. Direct target checks and the bounded route-hop counter were retained without adding per-route persistent rows or full-project indexing.
- A faster workflow would have inspected the `direct_target` contract before compiling, reused the existing LOAD iterator when adding assertions, and confirmed the whole-value sentinel before the first test run. After those corrections, focused tests and full report parsing gave fast validation without repeating the 14-minute full suite.

## Final Outcome

- Exact contiguous memory-to-type flow now reaches through a validated multi-hop direct-call route and carries its MAY type requirement, source interval, full call/store/load provenance, and ordered target guard. The existing transitive fixture now exercises the f32 use and its categorized reports.
- This increment does not close multiple reaching alternatives, indirect call hops, guarded intermediate helper contexts, scattered maps, general aliasing, or the remaining P5 solver gates. The full Class Recovery suite was not rerun after this change. No commit was made.
