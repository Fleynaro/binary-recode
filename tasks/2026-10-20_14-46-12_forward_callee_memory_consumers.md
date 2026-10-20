# Program Semantic Model Forward Callee Memory Consumers

## Task Statement

Continue the active Program Semantic Model implementation after checkpoint `720745f2`. Extend transparent Global DFG forward value flow so a query that starts at a value written by a callee STORE can discover caller-side memory LOADs that consume that write. Preserve exact address and bit-range mappings, call-site paths, branch guards, resolver certainty, and operation provenance. Do not report a dependency as an exact copy unless the mapping proves bit equality. Add focused integration coverage and reviewed Markdown report output; retain existing unresolved and conservative behavior for aliases or incomplete routes. Add bounded telemetry assertions if the change affects query observability, update service documentation and this task report, and run the focused Global DFG and Class Recovery validations. The larger Program Semantic Model goal remains active.

## Execution Timeline

- 2026-10-20 14:46:12 UTC - Started this increment after committing the preceding checkpoint as `720745f2`.
- 14:46-15:05 UTC (approx.) - Traced the existing forward value-flow path, memory LOAD resolver cache, installed reverse-call index, query-local target overlays, checkpoint state, and report generators. Confirmed the normal slice only seeded LOAD resolution from raw `memory_content` edges, which omit the caller LOAD when the starting value is a callee STORE source.
- 15:05-15:30 UTC (approx.) - Implemented resolver-backed caller LOAD discovery, target-validated caller path preservation, query-local reverse target indexing, graph-revision pinning, telemetry, integration assertions, and report narrative updates.
- 15:30-15:44 UTC (approx.) - Debugged a transitive route gap: fragment alternatives already used resolver call context, but whole-value resolver alternatives could omit that context and bypass the new path. Added the reverse-discovered caller-path fallback and STORE/CALL provenance witnesses; the leaf-writer to reader-LOAD route then passed.
- 15:44-15:50 UTC (approx.) - Refreshed affected Markdown snapshots in REWRITE mode and verified their Mermaid traversal diagrams.
- 15:50-15:52 UTC - Final review found an obsolete README limitation and that write-heavy memory-access scans did not consume the reverse-search work budget. Corrected both and rebuilt the focused targets.
- 2026-10-20 15:52:07 UTC - Final recorded time; total elapsed wall-clock duration from task start was 65 minutes 55 seconds.

## Implementation Details

- Added `call_sites_by_candidate_entry` to [`core/contracts/global_dfg.cppm`](../core/contracts/global_dfg.cppm) as a deterministic derived reverse index for immutable query-target overlays. The helper rebuilds sorted, unique call-site lists from both resolved candidate facts and pending candidate entries.
- Updated [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to rebuild the reverse overlay index before publishing initial and subsequent static-dispatch feedback epochs.
- Extended [`services/global_dfg/src/global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) so forward value-flow resolves candidate LOADs in bounded callers of the source function. It merges installed callers with query-overlay callers, validates each edge against the query's target snapshot, keeps distinct invocation paths, and reuses the existing resolver projection and provenance handling. The query pins every contributing LOAD, STORE, provenance, and CALL graph revision for cursor continuation safety.
- Counted every inspected caller memory access against `maximum_visited_states`, including skipped writes, so a write-heavy function cannot bypass the bounded reverse-search work budget.
- Added reverse-memory span attributes for caller sites, call paths and depth, scanned functions and LOADs, resolved LOADs, fallback use, and incomplete searches. Existing value-flow span and frontier results continue to describe relation precision and unresolved memory.
- Extended [`services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) with forward queries starting at callee STORE values. Coverage checks branch-specific byte mapping, exact 32-bit leaf-to-reader flow through two caller edges, STORE/CALL witnesses, guards, and aggregate reverse-search telemetry.
- Refreshed the paired Global DFG and Semantic Model reports under [`services/class-recovery/tests/reports`](../services/class-recovery/tests/reports), including a rendered explanation of forward traversal from branch STORE values and a transitive leaf-value route.
- Updated [`services/global_dfg/README.md`](../services/global_dfg/README.md) to describe bounded reverse caller discovery accurately and clarify that it is not a full-program memory-alias index.

## Problems and Resolutions

- **Forward query stopped at the callee.** Raw slice edges did not seed the caller LOAD, so the existing worklist had no consumer to follow. Added bounded reverse caller discovery and fed caller LOADs through the same memory resolver used by ordinary value flow.
- **Transitive route was absent for a whole-value resolver alternative.** The resolver returned a value identity without `memory_components` or a usable call-context prefix, so the fragment-specific fix did not cover it. Used the target-validated reverse caller path for this alternative and attached the exact STORE and CALL witnesses.
- **A test initially compared incompatible identities.** Low P-code storage locations and Global DFG node IDs are distinct types. The assertion now compares the operation's SSA input IDs that identify the transferred value.
- **A compile attempt used `root_ref` before its declaration.** Moved the stable root reference before the new graph-retention helper and rebuilt.
- **Snapshot verification initially detected changed reports.** The diagrams and narrative intentionally gained new forward routes; regenerated the reviewed baselines in REWRITE mode, then reran VERIFY successfully.
- **Final documentation and work-bound review found stale behavior text and uncharged write scans.** Updated the README and charged each memory access inspected by reverse caller search.
- A shell investigation used `tail`, which is unavailable in the PowerShell environment; replaced it with `Select-Object -Last`. This did not affect source or validation.

## Validation

- `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls:ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` - passed; the selected tests and Mermaid report validation passed. This run refreshed the four affected Markdown baselines. Approximate command duration: 2 minutes 30 seconds, based on the recorded build/test session.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned` - passed, 1/1 CTest target. The GoogleTest case and target-overlay reverse-index assertions passed; CTest duration was 0.39 seconds, excluding the build.
- `.\build.bat class_recovery --test --snapshot-mode=verify` - passed, 2/2 CTest targets. `class_recovery_tests` took 29.11 seconds and `class_recovery_mermaid_validation` took 44.52 seconds; CTest total was 73.67 seconds. The wrapper's build/reconfiguration added approximately 2 minutes, based on the recorded session.
- Final focused verification after the last budget/documentation change: `.\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsOrdinaryFieldStoreAcrossTransitiveCalls:ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` - passed, 2/2 CTest targets. The selected binary tests passed and Mermaid validation took 19.82 seconds; total CTest time was 19.94 seconds. Build plus validation command duration was approximately 82.5 seconds.
- Final focused Global DFG verification: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned` - passed, 1/1 CTest target. The test took 0.07 seconds and total CTest time was 0.10 seconds; build plus validation command duration was approximately 42.5 seconds.
- `git diff --check` - passed after implementation and again during final review; Git emitted only expected LF-to-CRLF working-copy notices.
- Intermediate iterations exposed compile/test failures described under Problems and Resolutions. The exact count of all intermediate retries was not preserved in the execution transcript; successful REWRITE and VERIFY focused invocations and the final checks are enumerated above. The full Class Recovery VERIFY suite passed before the final work-budget-only adjustment; the affected Class Recovery cases and report validator passed again after it.
- Formatting and static-analysis commands were not run because the repository instructions prohibit them unless requested.

## Performance and Process Reflection

- **Total wall-clock:** 65 minutes 55 seconds (14:46:12-15:52:07 UTC).
- **Estimated active time:** about 18 minutes investigation, 21 minutes editing/debugging, 22 minutes builds and test waits, and 5 minutes final documentation/diff review. These are rounded estimates because the earlier command durations were not all retained after context compaction.
- **Validation command counts:** the focused branch/transitive Class Recovery selection ran successfully once in REWRITE and once in final VERIFY; the full Class Recovery VERIFY suite ran once; the focused query-overlay Global DFG case ran twice (one earlier successful run and one final run). The same selections also had intermediate failing iterations while resolving compile and route issues; their exact count is unavailable.
- The two final focused wrapper commands spent about 125 seconds in total waiting/building and validating (82.5 and 42.5 seconds). The full Class Recovery suite added approximately 2 minutes of build time plus 73.67 seconds of CTest time. The earlier snapshot refresh took about 2 minutes 30 seconds. Rebuilding dependent C++ module units was the main cost; the preserved build directory was reused and no clean rebuild was needed.
- A broader feature suite was run at the milestone because the change touches the shared Global DFG module and report generator. The final post-adjustment checks were focused on the two changed behaviors to avoid repeating the full suite after only tightening the scan budget and correcting documentation.
- No parallel agents, worktree conflicts, rebases, or duplicated edits occurred. The only tooling retry was replacing unavailable PowerShell `tail` with `Select-Object -Last`; intermediate compiler and test failures are documented above.
- A similar task would be faster with test assertions for both resolver result shapes (fragment-backed and whole-value alternatives) added before the implementation change, and with command timing captured automatically in the execution report. Building a narrow Global DFG test fixture for callee STORE to caller LOAD would also reduce the repeated Class Recovery module rebuilds during route debugging.

## Final Outcome

- Forward transparent value flow now reaches caller LOAD consumers from callee STORE values across bounded, target-validated direct and transitive call paths. Exact ranges, branch guards, resolver certainty, and STORE/CALL provenance are retained; unresolved or over-budget routes remain explicitly partial.
- The relevant focused tests pass and the full Class Recovery feature suite passed in snapshot VERIFY. The paired reports were regenerated and Mermaid validation passed.
- The broader Program Semantic Model objective remains active. This increment does not implement the complete semantic index or claim full-program alias discovery; the reverse memory scan is bounded to the source function's validated caller closure.
