# Global Memory Traversal

## Task Statement

Determine whether Global DFG models global variables as shared memory across function graphs. If cross-function global-memory traversal is missing, implement it. Add an integration test in which one function reads a global variable and two other functions write it, and verify the resulting traversal and report.

## Execution Timeline

- 2026-10-15 23:49:30 UTC — Confirmed the existing isolated `re/global-isolated-dfg` worktree and created this report before implementation.
- Inspected the service memory records, cross-function slice logic, snapshot publication, report generator, and existing integration coverage. Found only function-local/call-context memory resolution; unrelated absolute-address accesses were not connected by slices.
- Added an interval-sorted constant-address memory index, cross-function STORE-to-LOAD May edges, exact byte-range metadata, incomplete-result markers, telemetry attributes/logs, and a new multi-function report fixture.
- Initial compilation caught an out-of-scope operation reference in the new traversal helper. Changed it to use the operation ID retained by the current memory-access record.
- Targeted test then exposed that ordinary Debug logs are filtered from the required-diagnostic capture API. Removed that mismatched log-capture assertion while retaining span-attribute assertions and the production Debug log.
- The first full suite found two real modeling issues: a dead STORE was indexed, and an existing out-parameter fixture assigned the same absolute address to three independent local objects. Added known-CFG reachability filtering, kept direct caller/callee accesses on their matched call-effect path, and gave those local fixture objects separate addresses.
- Removed a generic prose change after it caused 39 unrelated golden-report mismatches. The new report explains global flow through its own scenario description and edge labels; only the two intentionally affected reports were rewritten.
- Appended the new edge kind after existing enum values to preserve their numeric compatibility, bounded interval-record scans by the query alias budget, and added a snapshot reload assertion for index reconstruction.
- Final full Global DFG suite passed with 129 tests and report snapshots in VERIFY mode after all code and report changes.

## Implementation Details

- Added `GlobalDfgEdgeKind::global_memory_content` at the end of the public enum to preserve existing numeric values. `GlobalDfgSliceEdge` now optionally carries the exact shared byte range for this relation. See [global_dfg.cppm](../core/contracts/global_dfg.cppm).
- Added an overflow-checked absolute interval helper and an interval index grouped by Low P-code memory space. The index is rebuilt with the service graph indexes and swapped during portable snapshot publication. Resolved CFG reachability excludes dead accesses; incomplete CFGs conservatively retain uncertain blocks. See [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm).
- Backward LOAD traversal and forward STORE traversal now discover overlapping opposing accesses from installed function graphs. They add May edges, preserve STORE provenance on backward alternatives, keep byte overlap on the edge, bound candidates by the query policy, and report `global_memory_order_unknown` because cross-function execution order is not inferred. Known direct caller/callee pairs continue through the existing matched call-effect mechanism.
- Slice spans include `recode.global_dfg.global_memory_edge_count`; a bounded Debug log records when each traversal direction discovers cross-function global-memory edges.
- Added [GlobalVariableReadConnectsToWritersAcrossFunctions](../services/global_dfg/tests/global_dfg_integration_tests.cppm) and its checked-in [Markdown report](../services/global_dfg/tests/reports/memory/GlobalMemoryVariableFlowsAcrossFunctions.md). The test models one 8-byte read, one 8-byte write, one overlapping 4-byte write at `+4`, a disjoint write, and an unreachable matching write. It checks both traversal directions, exact overlap ranges, May certainty, provenance, telemetry, and exclusion controls.
- The same integration test saves and reloads a portable snapshot, then verifies that the restored service rebuilds both global-memory edges before queries resume.
- Updated [OutParameterWritesRespectKnownAndUnknownAliases.md](../services/global_dfg/tests/reports/memory/OutParameterWritesRespectKnownAndUnknownAliases.md) alongside its fixture: each simulated caller-local field now has a unique address, matching its source-level local-object intent instead of making all three independent locals appear to be one global cell.
- Documented the supported fixed-address behavior and alias/order limitations in the [service README](../services/global_dfg/README.md) and [test README](../services/global_dfg/tests/README.md).

## Problems and Resolutions

- **Compile error in the first build:** the slice helper was outside the later per-operation scope, so `operation` was undefined. It now uses `access.operation`, which is the stable ID owned by the current memory record. The subsequent build compiled.
- **Test expected a Debug log from the wrong capture API:** `DiagnosticCaptureScope` retains mandatory diagnostics only; normal Debug records can be filtered by logging configuration. The production log remains Debug-level and the integration test validates the unfiltered slice-span count instead.
- **Dead access produced a false global edge:** the first implementation indexed every graph memory record. The interval index now excludes blocks proven unreachable from the function entry and retains all blocks only when CFG facts are incomplete or the entry block cannot be identified.
- **Unrelated caller-local fixtures shared one synthetic absolute address:** this made separate local objects look like one global. The out-parameter fixture now uses distinct addresses for its alias, disjoint, and unresolved caller locals. Direct caller/callee shared accesses are also kept on the existing context-matched memory path.
- **Broad report text caused unrelated snapshot churn:** a common DFG-section sentence changed in every report. It was removed; the new global-flow report has scenario-specific explanation and its Mermaid edge labels include the memory space, address, byte width, certainty, and unknown-order marker.
- **Remaining precision boundary:** only normalized absolute constant-address accesses are indexed. Symbolic/dynamic pointer aliases and a total ordering between unrelated functions are not inferred; those remain explicit precision limits.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GlobalVariableReadConnectsToWritersAcrossFunctions` — first run failed compilation because the traversal helper referenced an out-of-scope local operation; 30.2 seconds. After changing the reference to `access.operation`, a retry compiled but failed one test assertion because Debug logs are not retained by the required-diagnostic capture; 62.8 seconds. After correcting the capture assertion, the focused test passed 1/1 in 20.4 seconds.
- `.\build.bat global_dfg --test` — first full run reported 39 stale report snapshots caused by a shared prose change; 7.95 seconds wall time, 5.77 seconds in CTest, with 90/129 passing. The generic text change was removed instead of refreshing unrelated reports.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GlobalVariableReadConnectsToWritersAcrossFunctions --snapshot-mode=rewrite` — passed while creating the first report baseline; 51.1 seconds including reconfiguration. The test later gained explicit dead-writer coverage, so its report was regenerated in a later pass.
- `.\build.bat global_dfg --test --snapshot-mode=verify` — a subsequent full run found two report differences: an unreachable STORE appeared in global traversal and the out-parameter fixture reused one absolute address for three source-level local objects; 55.6 seconds, 127/129 passed. Both causes were fixed.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GlobalVariableReadConnectsToWritersAcrossFunctions:GlobalDfgBoundaryIntegration.UnreachableCalleeExitsDoNotPolluteReturnOrMemory:GlobalDfgBoundaryIntegration.OutParameterWritesRespectKnownAndUnknownAliases --snapshot-mode=verify` — the unreachable-callee case passed; the other two reached their expected snapshot mismatches before baseline refresh; 61.6 seconds.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.GlobalVariableReadConnectsToWritersAcrossFunctions:GlobalDfgBoundaryIntegration.OutParameterWritesRespectKnownAndUnknownAliases --snapshot-mode=rewrite` — passed, 2/2 tests; updated only the new global report and the corrected out-parameter report; 47.4 seconds.
- `.\build.bat global_dfg --test --snapshot-mode=verify` — passed all 129 tests and existing reports in 54.2 seconds; CTest reported 5.39 seconds for the executable.
- After appending the new enum value to preserve existing numbers, the focused new integration test passed in 62.7 seconds including dependent module rebuild. A full VERIFY run then passed 129/129 in 8.5 seconds.
- After adding the scan budget and snapshot reload assertion, final `.\build.bat global_dfg --test --snapshot-mode=verify` passed all 129 tests and report snapshots; 57.8 seconds wall time, with 4.73 seconds reported by CTest.
- `git diff --check` — passed on the final diff with no whitespace errors.
- Formatting and static-analysis tools were not run because the repository instructions prohibit them unless explicitly requested.

## Performance and Process Reflection

- Wall-clock duration from the recorded task start (2026-10-15 23:49:30 UTC) to final report review (2026-10-16 00:13:20 UTC) was about 24 minutes.
- Approximate effort split: 5 minutes investigating existing memory and traversal behavior, 7 minutes implementing and correcting the index and fixtures, 8.7 minutes in build/test commands and their waits, and 3.3 minutes reviewing reports, diffs, and this execution report. The split is an estimate from the 12 measured wrapper command durations and the work sequence.
- Twelve Global DFG build/test wrapper commands were run: seven completed successfully, five exposed an intermediate compile/assertion/snapshot issue, and each issue was corrected before the final run. Snapshot-mode switches caused several CMake reconfigurations and rebuilds of roughly 45–63 seconds; the CTest execution itself was 4.7–5.8 seconds on full runs. The required wrapper kept the project build configuration consistent, but baseline rewrites cost more than test execution.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. The main avoidable delay was changing the shared snapshot-mode cache multiple times; future report changes should batch expected baselines into one REWRITE pass and return to VERIFY once.

## Final Outcome

- Implemented bounded cross-function traversal between overlapping fixed-address LOAD/STORE operations and added a dedicated integration report with reverse and forward Mermaid graphs.
- The test verifies overlap widths, fan-in from two writers, disjoint and unreachable exclusions, incomplete ordering, provenance, span attributes, and portable snapshot index reconstruction.
- Direct caller/callee pairs retain context-matched call-effect behavior; symbolic pointer alias analysis, runtime integration, and whole-program execution ordering remain outside this change.
