# Program Semantic Model Memory-Contract Continuation

## Task Statement

Continue the Program Semantic Model work after checkpoint `3ed80142` by reviewing the remaining P4/G07 memory-analysis gaps and implementing a query-scoped Global DFG contract for an exact direct callee proven not to write memory. Preserve conservative behavior when no such fact exists, add integration coverage and reviewed Markdown reports, and keep the broader implementation objective active until all required design gates are complete. Before committing, also verify that volatile and atomic LOADs remain explicit traversal barriers. Run the narrowest relevant validation and document any remaining limitations.

## Execution Timeline

- 2026-10-21 07:04:32 UTC - Created this report before investigation. The previous checkpoint was `3ed80142`.
- Reviewed the P4/G07 design and existing memory-resolution behavior. Chose an immutable, revision-pinned query overlay field rather than changing installed graphs or the shared target catalog.
- Added an exact direct-target no-write contract, validation, telemetry, memory-history resolution, traversal coverage, and a generated memory report. The first generated traversal exposed that the DFG slice still trusted a coarse historical unknown-effect bit; changed it to consult the exact point query.
- Expanded the regression with malformed-target rejection, installed-body precedence, graph immutability, telemetry assertions, and report observations.
- Final review exposed a volatile/atomic LOAD barrier condition that was too narrow. Corrected it and added a paired volatile/atomic traversal test and report.
- 2026-10-21 07:34:29 UTC - Final focused VERIFY, Mermaid validation, and staged diff checks passed. Total elapsed wall time from report creation to this update: approximately 29 minutes 57 seconds.

## Implementation Details

- Added `no_write_call_targets` to [`GlobalDfgQueryAnalysisMemoryOverlay`](../core/contracts/global_dfg.cppm). The contract is limited to memory writes for exact direct targets and explicitly does not imply behavior for registers, returns, exceptions, lifetime, or indirect/residual targets.
- [`global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) validates bounded target lists and nonempty address spaces, publishes a bounded OTel target-count attribute, and skips only an absent-body exact direct call covered by the pinned query overlay. An installed body remains authoritative. The backward memory slice now follows exact query-point completeness rather than retaining the coarse graph-wide unknown flag after the query has closed the effect. Volatile and atomic LOADs independently retain their specific barrier reason.
- Added machine-backed integration cases to [`global_dfg_integration_tests.cppm`](../services/global_dfg/tests/global_dfg_integration_tests.cppm): `ExactExternalNoWriteContractPreservesMemoryHistory` verifies default Unknown behavior, exact MUST preservation of a prior STORE, slice provenance, malformed overlay rejection, installed-body precedence, graph immutability, and OTel attributes. `VolatileAndAtomicLoadsRemainMemoryTraversalBarriers` verifies both reasons when a known STORE precedes the marked LOAD and no unknown call is present.
- Added categorized reports under [`reports/memory/`](../services/global_dfg/tests/reports/memory/): [ExactExternalNoWriteContractPreservesMemoryHistory.md](../services/global_dfg/tests/reports/memory/ExactExternalNoWriteContractPreservesMemoryHistory.md) and [VolatileAndAtomicLoadsRemainMemoryTraversalBarriers.md](../services/global_dfg/tests/reports/memory/VolatileAndAtomicLoadsRemainMemoryTraversalBarriers.md). The second report shows partial backward traversal with the exact volatile/atomic frontier and complete forward traversal from each read value.
- Updated the [Global DFG service README](../services/global_dfg/README.md), [test README](../services/global_dfg/tests/README.md), and appended a scoped progress note to [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- PowerShell did not resolve `build.bat` from the current directory without an explicit relative path. The first invocation failed in about 0.16 seconds; later invocations used the accepted current-directory path form.
- The first report-backed test run failed because automatic traversal-origin selection chose a value with no forward consumer. The fixture was amended to make the loaded value flow through a return register.
- Initial VERIFY failed because the new golden did not exist yet. Ran the test once in REWRITE mode, reviewed the generated output, and then returned to VERIFY mode.
- The initial no-write report showed `unknown_memory_effect` still dominating the DFG slice even though the exact point query had resolved the target. Updated the slice to keep that frontier only when the point query remains unresolved; the final report now reaches the preserved STORE.
- The first compile of the volatile/atomic regression failed because `GlobalDfgSliceOrigin` requires an interned `GlobalDfgId`, not `StorageLocation`. The test now finds the SSA operation-output identity in the graph before querying.
- Snapshot-mode switches caused CMake/vcpkg reconfiguration and module rescans more than once. This added build time; subsequent slices should generate a new golden only once, then use VERIFY without changing snapshot mode.
- Git emitted a line-ending warning for the long design-plan Markdown file (LF may be converted to CRLF on a later write); `git diff --check` still passed.

## Validation

- `.\build.bat global_dfg --test --snapshot-mode=REWRITE --gtest_filter=GlobalDfgLowPcodeReports.VolatileAndAtomicLoadsRemainMemoryTraversalBarriers` - passed; the final build and report rewrite took about 55.6 seconds, and the test executable completed in 0.06 seconds. This rewrote the second memory report without a terminal blank line.
- `.\build.bat global_dfg --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgMemory.*:GlobalDfgLowPcodeReports.*` - passed; final build/reconfiguration took about 56.6 seconds and the registered test executable completed in 0.39 seconds. It verified the new reports plus the existing focused memory/report cases.
- `node .\validate_mermaid_reports.mjs ..\..\..\global_dfg\tests\reports` from `services/class-recovery/tests/mermaid_validation` - passed in about 3.1 seconds: 631 diagrams parsed across 68 reports.
- `git diff --cached --check` - passed after staging the final edits; only expected LF-to-CRLF warnings for new Markdown files were emitted.
- Earlier focused iterations for the no-write contract included REWRITE and VERIFY runs, memory/report-filter runs, and a Mermaid pass over the then-current 67 reports. One initial compile/test attempt and one missing-golden VERIFY attempt failed as recorded above; subsequent corrected runs passed.
- The full repository test suite was not run. Validation was scoped to the affected Global DFG integration executable and all checked-in Global DFG report diagrams because this increment changes only the Global DFG memory query contract and reporting.

## Performance and Process Reflection

- Total elapsed wall time was about 29 minutes 57 seconds, from 07:04:32 to 07:34:29 UTC. Investigation and review took an estimated 8 minutes, source/test/doc editing about 8 minutes, and builds, tests, and their waits about 12 minutes; report maintenance and final diff review used the remainder. These estimates are approximate because individual shell output did not expose every edit interval.
- The focused CTest executable was run repeatedly as report snapshots were created and corrected; the final VERIFY run took about 56.6 seconds including a CMake/vcpkg reconfiguration and module rebuild, while the test itself took 0.39 seconds. Report REWRITE was needed once per new golden, then repeated only to remove its terminal blank line. Repeated snapshot-mode transitions caused avoidable build setup cost.
- One integration compile failed and was corrected; one early focused test failed because its chosen origin had no consumer; one VERIFY failed only because the new golden was not yet present; one shell invocation failed due PowerShell command lookup. No parallel agents or worktrees were used, so there were no merge or coordination conflicts.
- For a similar slice, identify the report category and traversal origin before the first build, generate the golden in one REWRITE pass, and then run one focused VERIFY filter without toggling build modes. This should avoid unnecessary reconfiguration and repeated module scans.

## Final Outcome

Completed this memory-query increment and its focused validation. Query sessions can now state that a specific absent-body direct callee does not write memory; the default remains conservative, installed bodies override the external fact, and graph state stays unchanged. Volatile/atomic traversal barriers now have direct regression and report coverage.

This does not complete the Program Semantic Model goal. There is still no PSM-owned persisted external-memory contract provider, general write-range/call-effect summaries, symbolic alias-driven strong/weak updates, general epoch/lifetime modeling, or full P4/G07 byte/bit solving. Those gates remain open in the design plan. The tested changes are ready for a checkpoint commit before work continues on the next open memory-analysis slice.
