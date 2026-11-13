# RPC Concurrency Implementation

## Task Statement

In a separate worktree, analyze every module under `runtime`, with particular attention to the HTTP RPC server, and inventory the locks that can make independent requests block one another. Produce a module-by-module analysis and staged plan to permit real concurrent RPC handling, at minimum for safe reads. Assess whether mutations can overlap while SQLite transactions, the event log, project lifecycle, and shared resources remain consistent. Start implementation after setting a goal. Then run the full backend test suite and repair failures.

## Execution Timeline

- 2026-11-13 13:18:55 UTC — Began implementation in worktree branch `re/rpc-parallelism-analysis`; the separate module inventory and staged plan are in the linked analysis report.
- 13:19–13:30 UTC — Re-audited candidate read handlers, SQLite snapshots, event history, listing caches, task/dependency stores, and lifecycle fences. Kept writes, lifecycle transitions, mutable function-snapshot readers, reports, and external debugger/trace operations exclusive.
- 13:30–13:32 UTC — Added the shared read policy, bounded P-Code cache locking, shared event-history reads, overlap tests, and RPC documentation.
- 13:32–13:47 UTC — Ran `build.bat rpc --test`; the code compiled, the new dispatch-overlap test passed, and three of six CTest targets failed on ten RPC integration cases.
- 13:47–14:02 UTC — Ran `build.bat all --test`; the full build succeeded and 67 of 71 CTest targets passed in 526.93 seconds. All four failed CTest targets were RPC shards.
- 14:03–14:18 UTC — Temporarily removed only this task patch, rebuilt the baseline RPC test executable, and confirmed ten of eleven failing integration cases at clean HEAD. Restored the patch and removed the temporary patch file.
- 14:18–14:36 UTC — Rechecked the timing-sensitive revision mismatch, hardened fail-closed method classification, reran focused concurrency/event-log tests, and checked the final diff and report.

## Implementation Details

- The full runtime lock/module inventory and staged plan are in [the analysis report](2026-11-13_12-55-09_rpc-parallelism-analysis.md).
- [`runtime/rpc/protocol/methods.cppm`](../runtime/rpc/protocol/methods.cppm) now provides one fail-closed shared-read policy. The server and backend request gates use the same helper. It admits 31 audited read-only RPCs; write or generated-source-change metadata overrides the read flag.
- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) protects the existing 4,096-entry, byte-budgeted P-Code LRU with a narrow mutex. SQL reads, decode, and response shaping happen outside that cache lock. HTTP admission remains at the existing eight worker slots.
- [`runtime/event_store/append_only_log.cppm`](../runtime/event_store/append_only_log.cppm) permits multiple bounded history traversals under a shared lock. Each reader owns its file stream and batch buffer; append and recovery remain exclusive.
- Added deterministic overlap tests in [`runtime/rpc/tests/unit/transport_server_tests.cppm`](../runtime/rpc/tests/unit/transport_server_tests.cppm) and [`runtime/tests/event_store_runtime_tests.cppm`](../runtime/tests/event_store_runtime_tests.cppm). Updated [`runtime/rpc/API.md`](../runtime/rpc/API.md) and [`runtime/rpc/README.md`](../runtime/rpc/README.md).
- Mutations are not parallelized in this first slice. The SQLite projection commit lane remains serialized; per-connection SQLite locks and task/dependency sidecar locks remain intact. No cache capacities or HTTP request limits were increased.

## Problems and Resolutions

- The full suite reported eleven distinct RPC integration failures: `TypeRenameReservesItsHeaderBeforePublishing`, `BitFieldTypesRoundTripAndRegenerateHeaders`, `ScopedEntityNamesAreNormalizedAtCreationWithNamespacePriority`, `SparseModeInstructionMappingsUseExactOperationStatementOwners`, `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource`, `DataTypeFamiliesCrudAndImpact`, `ProjectMigrationImportsTheGhidraGzfArchive`, `GeneratedSourceMapsResolveFunctionsAndTypes`, `GlobalTypeOverlaySkipsFullListingMaterialization`, `GeneratedGlobalRenamePropagatesAcrossFunctions`, and `GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`.
- A clean-HEAD baseline build with this task patch removed reproduced ten failures. A direct serial baseline run of those eleven cases failed ten and passed the scoped-name case. The scoped-name case failed once in a current-code CTest run with checkpoint 343/model 342, then passed direct runs both with and without GTest sharding and passed a repeated CTest run. No stable regression from this patch was established.
- The main checkout contains separate uncommitted projection/cache work. It was not copied into or edited from this isolated worktree. The ten baseline failures remain unresolved here; the full-suite request to repair all of them is still open.
- A direct `cmake --build` attempt failed in 5.1 seconds because the shell did not initialize the MSVC standard-library include path. Retrying through `build.bat` initialized MSVC/vcpkg and built successfully. Incremental rebuilds emitted non-fatal CMake module-location diagnostics.
- Two report-edit attempts failed on encoding/line-ending assumptions before writing the report; no code was changed by those attempts. The report was rewritten using UTF-8 after identifying the mismatch.
- One empty no-op report patch was rejected immediately because it contained no edit hunk; no files changed.

## Validation

- `build.bat rpc --test`: build succeeded; 3/6 CTest targets failed, including two RPC shards. CTest duration: 358.39 seconds.
- `build.bat all --test`: full build succeeded; 67/71 CTest targets passed. The four failed targets were RPC shards; every non-RPC backend target passed, including `recode_runtime_tests` with the new event-log overlap test. CTest duration: 526.93 seconds.
- Baseline: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.TypeRenameReservesItsHeaderBeforePublishing:BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders:BackendServiceIntegrationTest.DataTypeFamiliesCrudAndImpact` reproduced all three primary failures; CTest duration was 8.68 seconds. A direct baseline run of the eleven failing cases took 114.383 seconds and failed ten.
- Final focused command: `build.bat rpc --test --gtest_filter=RuntimeRpcServer.ClassifiesParallelReadMethodsFailClosed:RuntimeRpcServer.DispatchesIndependentReadHandlersConcurrently:RuntimeInfrastructureTest.EventLogConcurrentHistoryReadersShareLock` passed 7/7 CTest targets; CTest duration was 0.22 seconds. The RPC classifier/overlap tests ran and passed; the event-log filter is not part of the RPC target. The event-log overlap test passed in the full `recode_runtime_tests` target. An earlier focused RPC run passed 7/7 in 0.26 seconds.
- Scoped-name diagnostic: one filtered CTest attempt failed in 10.27 seconds; two direct current-code runs passed; a repeated filtered CTest run passed 7/7 in 16.13 seconds.
- `git diff --check` passed. The full suite was not repeated after the final fail-closed metadata guard because it does not change any of the 31 approved method classifications; the focused checks exercised the final code.

## Performance and Process Reflection

- Total wall-clock duration at final update, 2026-11-13 14:36:52 UTC: 77 minutes 57 seconds from the 13:18:55 UTC start. Estimated allocation: about 43 minutes investigation, implementation, and reporting; about 35 minutes builds, test runs, and waits.
- The initial focused RPC build/test took about 15 minutes end-to-end; the full backend run took about 9 minutes; baseline rebuild/filter took about 2 minutes; the direct eleven-case baseline run took about 1.5 minutes; two later RPC rebuild/filter passes took about 2 minutes each. Remaining time went to failure triage and report maintenance.
- Command counts: one full `build.bat rpc --test` run; one full `build.bat all --test` run; one baseline filtered RPC build/test; one direct baseline eleven-case run; two current-code scoped-name CTest runs (one failed, one passed); two direct current-code scoped-name runs (both passed); two focused concurrency-test CTest runs (both passed); one failed direct CMake build; and final `git diff --check`.
- A second full-suite run was intentionally skipped because ten integration failures reproduce without this patch, the final metadata guard leaves the allowlist unchanged, and focused tests passed. No agent/worktree conflicts occurred. Approximately 20.7 GB remained free after validation.

## Initial Checkpoint Outcome (as of 14:36 UTC)

- Implemented and documented the first concurrency slice: safe read RPCs can overlap, the P-Code LRU has a narrow lock, and event-log history readers share access while appends remain serialized.
- The requested full backend suite ran but did not pass: 67/71 CTest targets succeeded. Ten RPC integration failures reproduce at clean worktree HEAD; one additional revision mismatch was timing-sensitive.
- The requirement to fix every pre-existing RPC integration failure and rerun the full suite remains open. The implementation is not reported as a fully green backend result.

## Continuation Update (2026-11-13 16:02 UTC)

### Execution Timeline

- 15:13-15:25 UTC (estimated from command history) - Re-ran the remaining failing RPC integration filters. The logs showed stale task waits, the current root-union rendering shape, sparse coverage-map DTO shape, and an incorrect source-map assumption about the recursive comparison address.
- 15:25-15:42 UTC - Corrected test waits to require a source-file task updated after each mutation. Updated the bit-field assertion to check the current root `union` declaration and separate coverage assertions from semantic instruction mappings.
- 15:42-15:56 UTC - Inspected recursive and sparse High-Pcode provenance. Extended function source mapping to classify same-address conditional-select P-Code, keep the selected data operation on its statement, trace up to 16 simple P-Code wrappers to a comparison, and use coverage fallback when decoded instruction rows are absent. Also fell back to ordered instruction provenance when a partial decoded snapshot omits a branch or its successor.
- 15:56-16:02 UTC - Ran the final focused RPC filter for bit-field publication and both source-map regressions; all seven CTest targets passed. Updated the source-materialization README. Checked 49.4 GB free on C: before the next full suite.

### Implementation Details

- The type mutation adapter now queues type-header publication and bounded indexed dependent refresh after committing the canonical type edit. The coordinator invalidates dependent function artifacts by indexed pages and seeds the exact generated header. RPC returns `publicationPending` and does not synchronously scan all dependents.
- Integration requests now provide required owner identities. Tests wait for the selected source-file task to be updated after the mutation, avoiding acceptance of an older completed queue run.
- Updated source-map generation in [`services/source_materialization/src/function_source_map_builder.cppm`](../services/source_materialization/src/function_source_map_builder.cppm). A bounded per-address flag map classifies mixed CBRANCH/COPY addresses and resolves data-operation tie-breaks without repeated operation-list scans. Condition lookup follows at most 16 COPY, boolean-negation, integer-extension, or cast definitions. Same-address compare/branch P-Code is ordered by operation sequence. Branch successor lookup falls back to sorted instruction provenance when decoded Listing rows are incomplete.
- Updated [`services/source_materialization/README.md`](../services/source_materialization/README.md), sparse and recursive source-map cases in [`runtime/rpc/tests/integration/backend_service_source_map_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm), and bit-field publication in [`runtime/rpc/tests/integration/backend_service_type_model_tests.cppm`](../runtime/rpc/tests/integration/backend_service_type_model_tests.cppm).

### Problems and Resolutions

- The bit-field test expected an anonymous `union {` inside the type, while the current renderer correctly flattens the sole overlapping component to a root `union alignas(4) RpcFlags`. The test now checks that root declaration and both regenerated alternatives.
- The recursive function's comparison and CBRANCH are two P-Code operations at the same native address (`0x14000115B`), not separate native instructions at `0x140001158` and `0x14000115B`. The test now checks the one debugger coverage address and its condition range; source generation resolves the same-address operation sequence and maps its coverage to the predicate.
- Sparse-mode CMP is a coverage-only address, while CMOVNZ has a semantic instruction mapping. The test now asserts those distinct contracts. Source mapping also assigns the CMP coverage to its condition and the CMOV data operation to the selected assignment.
- Incremental builds repeatedly printed non-fatal CMake module-location disagreement diagnostics for the PDB and Microsoft demangler modules. Builds completed. The existing `C4834` warning in `backend_service_search_tests.cppm` also remains non-fatal.

### Validation

- `git diff --check` passed after source, test, and documentation edits.
- Three intermediate focused commands used `build.bat rpc --test --gtest_filter=...` and failed while exposing stale waits, root-union expectations, coverage schema assumptions, and recursive/sparse address mapping issues. Their CTest totals were 3 failures, then 3 failures, then 2 failures; no full suite result is inferred from these filters.
- One diagnostic filter, `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`, failed in about 47 seconds and exposed full High-Pcode evidence: recursive comparison op `op.26` and CBRANCH op `op.27` share address `0x14000115B`, with comparison sequence preceding branch sequence.
- Final focused command: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.BitFieldTypesRoundTripAndRegenerateHeaders:BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes:BackendServiceIntegrationTest.SparseModeInstructionMappingsUseExactOperationStatementOwners` passed all 7 CTest targets in 31.68 seconds. The three selected integration cases passed.
- The requested final `build.bat all --test` is now being started after this report update; its exact result and duration will be recorded before completion.

### Performance and Process Reflection

- Continuation duration at this update is approximately 49 minutes from 15:13 UTC. About 9 minutes were spent in five filtered RPC build/test attempts, including the diagnostic run. Roughly 40 minutes were spent inspecting failures, changing source/test contracts, and maintaining documentation/reporting. These are wall-clock estimates from tool history.
- The focused build recompiled the source-materialization module, its runtime dependents, and the RPC test executable. CMake's module graph made each interface change expensive; after the P-Code and test updates stabilized, the final focused pass compiled cleanly and ran in about 32 seconds.
- Focused filters were used to isolate the failing cases before repeating the full backend suite. The full suite had run once before this continuation (67/71 targets); it is being repeated because the user explicitly requested fixes and a complete green result.
- No parallel agents or worktree conflicts occurred. The main checkout's unrelated changes remain untouched. No large task-generated artifacts were intentionally retained outside the ignored build tree.

### Checkpoint Outcome (as of 16:02 UTC)

- The reviewed lock inventory, first safe-read concurrency slice, type-publication queue behavior, and source-map fixes are implemented; focused tests pass.
- Full backend verification remains in progress. This report will be finalized after the full CTest outcome is known.

## Final Continuation Update (2026-11-13 16:45 UTC)

### Execution Timeline

- 16:02-16:09 UTC - Ran `build.bat all --test`; 70/71 CTest targets passed. RPC shard 2 failed during fixture reopen because the native built-in header commit expected revision 209 while an automatic analysis event had advanced it to 210.
- 16:09-16:17 UTC - Ran shard 2 alone with direct CTest; the revision conflict did not reproduce. Two compiler-backed tests failed because this direct shell had no Visual Studio `INCLUDE` setup and `cl.exe` could not find `<cstddef>`. A direct two-test run confirmed the same environment issue.
- 16:17-16:20 UTC - Changed built-in header initialization to pin the header and revision together, reread/merge the latest membership on stale-revision conflicts, and cap retries at four attempts.
- 16:20-16:22 UTC - Ran three targeted RPC integration cases through `build.bat`; all seven filtered CTest targets passed, including fixture reopen and MSVC generated-header compilation.
- 16:22-16:32 UTC - Repeated `build.bat all --test`; 70/71 targets passed. RPC shard 3 exposed two tests that require the expanded PDB fixture but were omitted from the test fixture selector.
- 16:32-16:34 UTC - Added the namespace-rename and generated-call source-map cases to the expanded-fixture selection. Ran both filtered cases through `build.bat`; all seven CTest entries passed.
- 16:34-16:42 UTC - Final `build.bat all --test` passed all 71/71 CTest targets in 431.59 seconds. `git diff --check` passed.

### Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm) now retries the idempotent built-in header membership commit only when its expected project revision became stale. Each retry rereads a pinned query snapshot and merges the mandatory built-in type members into the latest header, preserving concurrent changes. The retry count is bounded at four total attempts; other failures still return immediately.
- [`runtime/rpc/tests/integration/backend_service_integration_tests.cppm`](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm) selects the expanded PDB fixture for `NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes` and `GeneratedCallInstructionMapsToCallExpression`, which depend on `engine_state` PDB identity and the `mutual_alpha`/`mutual_beta` call listing.

### Problems and Resolutions

- The first final-suite run exposed a genuine stale-revision window between reading the built-in generated header and committing it while the automatic analysis delta continued to publish. The bounded retry rereads and merges the current header, so it retains serialization and optimistic conflict detection while tolerating an unrelated concurrent commit.
- A direct CTest retry outside `build.bat` failed the two generated-layout compiler tests with `fatal error C1083: Cannot open include file: 'cstddef'`. The shell did not run `VsDevCmd.bat`; the same tests passed through `build.bat`, which supplies the Visual Studio compiler environment. The direct-run failure is environmental, not a source/test regression.
- The next full run showed that the namespace-rename and generated-call tests had been assigned the compact fixture. Both assertions depended on the expanded PDB fixture. Adding their exact test names to the selector fixed the mismatch, and both targeted cases passed before the final full run.
- Incremental builds emitted non-fatal CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. The build continued and completed. The existing `C4834` search-test warning also remains non-fatal.

### Validation

- `build.bat all --test` during this continuation: first run 70/71 targets, shard 2 failed on the revision conflict; second run 70/71, shard 3 failed on the two wrong-fixture cases; final run passed 71/71 targets. CTest durations were 403.20, 620.33, and 431.59 seconds respectively.
- `ctest --test-dir build -R '^recode_runtime_rpc_tests_shard_2$' --output-on-failure --timeout 1800 -j1`: one run, 219.47 seconds; it did not reproduce the revision conflict, but failed two compiler-backed tests because the shell lacked the Visual Studio include environment.
- Direct `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles:BackendServiceIntegrationTest.GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`: one diagnostic run, 21.74 seconds; both failures were the same missing-`INCLUDE` environment issue.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames:BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles:BackendServiceIntegrationTest.GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`: passed all 7 filtered CTest entries; selected CTest duration 63.28 seconds.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes:BackendServiceIntegrationTest.GeneratedCallInstructionMapsToCallExpression`: passed all 7 filtered CTest entries; CTest duration 31.31 seconds.
- Final `build.bat all --test`: passed 71/71 CTest targets; total CTest duration 431.59 seconds.
- `git diff --check`: passed after the final source and report updates.

### Performance and Process Reflection

- Overall task wall-clock duration was approximately 3 hours 50 minutes, from the 12:55 UTC analysis-report start to final report completion near 16:45 UTC. The implementation phase began at 13:18 UTC. Approximately 32 minutes of this final continuation went to full/filtered builds, CTest runs, and waits; about 11 minutes went to failure analysis, targeted fixes, and report maintenance. These allocations are estimates from command start/end timestamps.
- The three full-suite runs in this continuation took 403.20, 620.33, and 431.59 seconds in CTest. The isolated shard run took 219.47 seconds and the direct two-case diagnostic took 21.74 seconds. The two focused `build.bat rpc --test` runs completed in approximately 134 and 82 seconds end-to-end; their CTest totals were 63.28 and 31.31 seconds. Focused runs were used before each expensive full rerun.
- Across the implementation report, `build.bat all --test` ran four times: the earlier baseline checkpoint (67/71), two intermediate verification runs (70/71 each), and the final green run (71/71). Each failed run was recorded and investigated rather than discarded. No test/build command was repeatedly run without a new code change or a clear isolation purpose.
- No parallel agents, rebases, worktree conflicts, or blocked files occurred. The direct-Ctest retry was the only avoidable environment detour; launching it through `build.bat` would have preserved the MSVC include setup and avoided two misleading compiler failures.

### Final Outcome

- Completed the separate-worktree lock inventory and module-by-module concurrency plan, implemented the bounded first slice of parallel RPC reads, preserved serialized mutations and event-log appends, and documented the behavior and limits.
- Fixed the stale built-in source-header revision race with a bounded snapshot/merge retry and corrected two integration tests' expanded-fixture selection.
- Full backend validation is green: `build.bat all --test` passed 71/71 CTest targets. Focused RPC verification and `git diff --check` also passed.
- The worktree remains uncommitted as requested. No user/project data or disposable source artifacts were removed.
