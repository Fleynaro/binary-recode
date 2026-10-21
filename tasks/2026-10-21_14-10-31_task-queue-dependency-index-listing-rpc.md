# Execution Report: Task History Search, Dependency Lookup, and Listing RPC

## Task Statement

Implement and validate the user's four requested improvements:

1. Add Task Queue search across the complete task history. History may be very large, so filtering must happen in SQLite and return bounded pages rather than loading the full history into application memory.
2. Fix dependent-function lookup for PDB-derived structures and their fields. Add an integration test covering engine::Entity, engine::Player, and engine::TextureAsset, including field references.
3. Investigate listing/range timeout operation op_57052e20-6622-475d-9f64-5ca54f1be356, establish its cause, and fix the responsible bottleneck.
4. Run the complete backend test suite, start the paired frontend through pnpm run dev:extension:real:ready, exercise the real backend using runtime/rpc/rpc-agent.bat, look up engine::Player and its dependents, exercise listing and task-history operations, and fix relevant timeouts found during verification.

The user attached a screenshot showing Global Search on the Types tab with Entity selected in the dependent-functions view. It showed a PDB structure-field identity for Entity.name, unknown dependency coverage, zero loaded functions, and an empty-results message. The editor beside it showed the engine::Entity constructor assigning fields including this->name, demonstrating that the field has a real dependent function. Search results contained distinct Entity, Ped, and Vehicle structures, including PDB-derived and test-fixture types.

Retain the earlier constraints: dependency extraction must handle arbitrarily nested member paths such as p->field1->field2[23]; suppress a duplicate decompilation only while its equivalent task is pending, and enqueue a successor if the matching task is already running; enqueue mutation work before appending to events.log; keep the Task Queue component generic and separate from dependency lookup; and preserve SQLite-backed storage rather than moving project-wide data into RAM. Do not change listing instruction materialization/loading unless evidence requires it.

## Execution Timeline

- 2026-10-21 14:10:31 UTC: Started the task and created this report in the paired backend worktree. The main checkout was left untouched.
- 2026-10-21 14:20 UTC: Traced the SQLite task-history query, dependency extractor, generated-source cursor resolution, and project event/queue handoff. Task history already had bounded keyset paging but lacked search.
- 2026-10-21 14:20 UTC: Correlated the reported listing/range operation in Loki/Tempo. The listing/range service stage itself took about 28 ms. The client waited about 35 seconds behind approximately 985 serialized source/resolveSymbol calls; each generated type-header cursor lookup enumerated the full type-file catalog.
- 2026-10-21 14:20-17:55 UTC: Implemented SQLite-indexed task history search, frontend debounced paging, exact type-header path lookup, dependency extractor fixes, task lifecycle corrections, and focused regression/integration coverage. A Ghidra vftable pseudo-symbol was found to be misread as a C character literal, masking later generated field assignments.
- 2026-10-21 14:49 UTC: Focused TaskQueueViewer tests passed. The initial typecheck caught an optional cursor guard; after adding the guard, contracts build and webview typecheck passed.
- 2026-10-21 14:52-14:54 UTC: The first runtime suite exposed a test-only null optional dereference in an existing invalid-replacement test. An isolated run and CDB stack trace identified the bad dependency-row assumption; the test now selects and validates a structure-field access path. The runtime suite then passed 132 tests, with two process-only child cases skipped.
- 2026-10-21 15:30-17:55 UTC: The aggregate integration test was switched from the compact PE fixture to the expanded PDB fixture and narrowed to the three named functions. Once fixture artifact generation and dependency indexing completed, the focused three-type RPC integration test passed.
- 2026-10-21 18:20 UTC: A full webview Vitest run reported 339/340 tests passing; one existing listing-header pinning test hit its 5-second timeout under build contention and two worker update timeouts were reported. The exact listing-header test passed when rerun alone in 2.66 seconds.
- 2026-10-21 18:26 UTC: The first complete backend build/test attempt stopped at compile time because several test and binding adapters still referenced obsolete asynchronous APIs. Updated those references to the current synchronous contracts so the full test graph could compile.
- 2026-10-21 18:31-19:00 UTC: The full build and all 62 registered CTest entries completed in about 25 minutes 34 seconds. All targets built; 59 CTest entries passed and three failed. The failures and contained test cases are recorded below.
- 2026-10-21 evening UTC: A separate stale-artifact race was reproduced in generated-source integration testing. If a task completed or was superseded after a newer request invalidated its artifact but before the waiter observed the result, the waiter returned a conflict instead of joining the successor. Updated the waiter to enqueue/follow the current successor. The focused dependency integration test passed after this change.
- 2026-10-21 evening UTC: A subsequent focused generated-source-map test passed the stale-artifact point but still failed because the fixture header contained no original parameter mapping. This remains a separate source-map limitation.
- 2026-10-21 19:20-19:28 UTC: Rebuilt and launched the real Extension Host with pnpm run dev:extension:real:ready. Live RPC returned dependent functions for Entity, Player, TextureAsset, and fields; decompiler/get returned Player source containing selected_weapon; taskQueue/list returned a bounded historical page; listing/range returned 20 rows.
- 2026-10-21 19:28 UTC: Reviewed the changed-file inventory, confirmed no listing instruction-loading/materialization files were changed, removed an unreferenced schema artifact produced by a snapshot test, and ran git diff --check in both worktrees.
- 2026-10-21 19:30 UTC: Found the UI limit used UTF-16 characters while RPC validates 256 UTF-8 bytes. Added code-point-safe UTF-8 clamping and a Unicode boundary test. The focused component suite passed 3 tests, contracts build passed, and webview typecheck passed.
- 2026-10-21 19:33-19:35 UTC: Gracefully closed the old Extension Host, reran pnpm run dev:extension:real:ready successfully, waited for the new RPC manifest, and rechecked all seven type/field dependency queries, historical task search, global Player search, and listing/range.

## Implementation Details

- [sqlite_task_queue.cppm](../runtime/task_queue/sqlite_task_queue.cppm) adds the version 3 SQLite schema migration and a durable FTS5 trigram index over bounded task metadata. Literal query filters are applied before keyset paging and never search serialized task payloads. Short searches use a safe SQLite fallback where trigram matching is unavailable. Task rows stay in SQLite.
- [task_queue.cppm](../runtime/rpc/service/task_queue.cppm), [project_session.cppm](../runtime/project/project_session.cppm), [project_facade.cppm](../runtime/api/project_facade.cppm), and [API.md](../runtime/rpc/API.md) expose the bounded query option and document its 256-byte UTF-8 limit.
- [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx) searches historical matches through the RPC query, debounces input, limits Unicode input to the API's 256 UTF-8 byte ceiling, protects newer searches from stale responses, and pages older/newer matches with a bounded cursor stack. It remains a generic task-history view without dependency discovery or decompiler navigation.
- [index.ts](../../re-vscode/contracts/src/index.ts) adds the optional task-history query contract. [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx) verifies debouncing, replacement of stale rows, bounded forward/backward paging, and the Unicode byte limit.
- [decompilation_snapshot.cppm](../runtime/task_queue/decompilation_snapshot.cppm) preserves arbitrarily nested pointer, field, and array access paths. Its source scanner now distinguishes Ghidra backtick/apostrophe pseudo-symbols such as vftable from C character literals, allowing later field accesses to be indexed. Equivalent duplicate variable bindings with the same canonical type no longer make field access ambiguous; genuinely conflicting types remain incomplete.
- [backend_service_search_tests.cppm](../runtime/rpc/tests/integration/backend_service_search_tests.cppm) adds one PDB integration test for engine::Entity, engine::Player, and engine::TextureAsset, checking type-level dependencies and selected fields. [dependency_index_runtime_tests.cppm](../runtime/tests/dependency_index_runtime_tests.cppm) adds nested access, equivalent-binding, and quoted-pseudo-symbol cases.
- [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) and [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) resolve exact generated type headers through an indexed SQLite path query and skip function-inventory path matching for type/global headers. This addresses the observed RPC backlog without changing listing instruction storage or loading.
- [project_session.cppm](../runtime/project/project_session.cppm) also follows or creates a successor task when a completed/superseded generation has no current artifact, closing the observed waiter race while preserving pending-only deduplication.
- [README.md](../runtime/task_queue/README.md) documents schema version 3, SQLite history search, pending/running semantics, and task lifecycle ownership.

Live dependency queries returned known functions while reporting unknown/incomplete coverage, so the UI must retain its coverage warning. An earlier ready session reported 106 of 356 functions complete and 250 incomplete before the final ready-mode restart.

## Problems and Resolutions

- **Listing/range timeout:** The listing query was fast; the delay accumulated before it behind serialized source cursor RPCs. Exact SQLite type-header lookup and skipping irrelevant full function-inventory path matching removed the identified repeated catalog scans. The current live listing/range request returned 20 rows without a timeout. Listing instructions remain on their prior SQLite-backed materialization path.
- **Missing structure-field results:** The scanner treated the Ghidra engine::Entity pseudo-vtable printer token as a C character literal and masked the rest of the function. It now masks that token only. A duplicate same-type binding ambiguity was also corrected, with a regression test for conflicting types.
- **Stale durable artifact race:** A waiter could observe completed/superseded task state after a newer request made the old artifact invisible. It now queues/follows the successor; the focused dependency test passed after the fix.
- **Unicode input bound:** HTML maxLength counts UTF-16 units, but the RPC limit counts UTF-8 bytes. The component now truncates only at Unicode code-point boundaries and tests the exact 256-byte limit.
- **Full backend failures:** The complete suite exposed cache admission pressure in one architecture end-to-end test, 20 RPC integration failures across source mapping/prototype/local-variable/snapshot expectations, and one debugger concurrency test expecting conflict but receiving a timeout. These are retained in the final validation record rather than hidden or fixed by increasing RAM. A focused source-map retry after the waiter fix progressed further but still had no parameter mapping for FUN_140001300.
- **Test/environment retries:** A focused build briefly failed copying a locked DLL while the ready Extension Host was open. The host was closed cleanly, the focused build/test was rerun, and the final ready session was relaunched. One final RPC helper invocation used a malformed instance ID and made no backend request; discovery provided the correct live instance and all subsequent checks succeeded.
- **Snapshot artifact cleanup:** A backend snapshot test created an unreferenced schema file in the fixture tree. It was removed after confirming no fixture referenced it.

## Validation

### Frontend

- pnpm --filter @recode/webview exec vitest run tests/taskQueueViewer.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1: initial run passed 2 tests in 19.97 seconds Vitest time and 24.04 seconds command wall time; final Unicode-boundary rerun passed all 3 tests in 20.09 seconds Vitest time and 23.7 seconds command wall time.
- pnpm --filter @recode/contracts build and pnpm --filter @recode/webview typecheck: initially passed in 7.36 seconds combined; after the Unicode clamp, the separate reruns passed in 1.4 and 8.6 seconds.
- Full webview Vitest suite: 339/340 tests passed. One unrelated CodeDataListing header-pinning test timed out at 5 seconds under build contention and two worker update timeout errors occurred. The exact test passed alone in 615 ms (2.66 seconds Vitest invocation). The full-run worker flags were not retained in the shell history.
- pnpm run dev:extension:real:ready from the paired frontend worktree: final build and Extension Host launch succeeded twice. The last relaunch followed the Unicode input change and took about 41.8 seconds across the build/launch calls; the backend remained live for RPC checks.

### Backend

- build.bat runtime --test: first run failed one of 134 cases due a test-only null access-site assumption; isolated repro took 0.24 seconds and CDB identified the dereference. Rerun passed 132 cases with two child-only skips; CTest executable time 23.35 seconds and command wall time about 30 seconds.
- build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.DependentLookupFindsEngineAggregateTypesAndFields: passed after selecting the expanded PDB fixture and driving durable artifact publication; CTest wrappers passed 3/3, primary fixture 21.70 seconds, 21.74 seconds total.
- build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes after the successor fix: failed after 144.62 seconds (138.073 seconds in the fixture): no parameter source mapping was available in functions/FUN_140001300/FUN_140001300.h.
- build.bat rpc --test: an earlier full RPC-only run reached the configured 1,800.14-second CTest timeout after 179 cases across 29 suites. The later all-target run below completed, so this timed-out attempt is recorded as an earlier failed validation rather than the final suite result.
- build.bat all --test: the first attempt stopped at compile time in 24.7 seconds on stale API usage in test/binding adapters. After compatibility updates, the complete build succeeded and all 62 CTest entries ran in 1,533.58 seconds: 59 passed, 3 failed.
  - architecture_end_to_end_tests: NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles failed because the shared runtime cache rejected the requested listing scope. An isolated reproduction failed in about 61.81 seconds.
  - recode_runtime_rpc_tests: 20 contained cases failed: PdbUniversalResolvesFixtureFunctionAndGlobalNames; PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations; ProjectLifecycleAndWorkspaceInitialization; FunctionReportGenerationPreservesImportedTailWrapperCalls; FunctionReportGenerationPreservesPdbMethodNamespaces; RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter; GeneratedSourceMapsResolveFunctionsAndTypes; GeneratedFunctionParameterRenameUsesStableSourceMapIdentity; RepeatedImplicitParameterRenamePreservesCanonicalName; GeneratedLocalSymbolRenameAndTypeAssignmentUsesStableIdentity; GeneratedLocalArrayMapsDimensionsAndAcceptsMultidimensionalPointerType; OrdinaryFunctionPrototypeCanBeReplacedAndRestored; FunctionGetRecoversUndefinedDecompilerParametersForEditing; SnapshotTargetMetadataRetainsUndefinedEightAbiWidth; SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions; SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal; AdditionalAnalyzerSnapshotExamples for example_mutual_alpha and example_qsort_function; and RestoredSnapshotScenarios for AndGeneratedRunnerSupportEightPositionalArguments and PairsMutualRecursionReturnWithItsDynamicFrame.
  - win_dbg_eng_tests: DebuggerFixture.DuplicateExecutionOperationIsRejected timed out on its second synchronous execution call instead of receiving the conflict expected by the test.
- Focused checks after the all-target run include the dependency test and generated-source-map test above. The full suite was not rerun after the small successor-waiter change.
- Final git diff --check completed without whitespace errors in both worktrees. CTest output was retained under the build directory; no formatter or static analyzer was run because repository instructions prohibit those unless requested.

### Live RPC

Using the live instance discovered from the paired worktree:

- search/global for Player returned the PDB-derived engine::Player type and its field results.
- function/dependents returned: engine::Entity, 6 functions; Entity.name, 1; engine::Player, 5; Player.selected_weapon, 4; engine::TextureAsset, 3; TextureAsset.width, 2; TextureAsset.height, 2. All queries correctly reported unknown coverage because project-wide indexing was still partial.
- decompiler/get for the Player constructor returned source containing this->selected_weapon.
- taskQueue/list with query function-536871 returned a 10-row page and a continuation cursor, demonstrating bounded SQLite-backed history search.
- listing/range for 20 rows returned successfully in both ready sessions; the final session returned listing version 1940.

## Performance and Process Reflection

- Total wall time from the report start at 2026-10-21 14:10:31 UTC through the final live checks at about 19:35 UTC was approximately 5 hours 25 minutes.
- Estimated active time allocation: about 65 minutes editing, 55 minutes investigating behavior and telemetry, 185 minutes building/running/waiting for tests, and 14 minutes recovering from tool/environment retries. These are estimates from command durations and timeline gaps.
- Exact expensive validation durations: RPC-only CTest timeout 1,800.14 seconds; complete backend build/test 1,533.58 seconds; focused source-map test 144.62 seconds; focused dependency integration 21.74 seconds; focused runtime CTest executable 23.35 seconds; focused TaskQueueViewer runs 24.04 and 23.7 seconds; final contracts build and webview typecheck took 1.4 and 8.6 seconds; final ready-mode build/launch took about 41.8 seconds. The earlier ready-mode backend rebuild compiled 322 Ninja steps.
- The RPC-only suite was allowed to reach its full configured timeout once. The full all-target suite then supplied the requested complete backend run. Repeating either after the final narrow waiter change was avoided; the new behavior was checked with its focused dependent-function integration case and the source-map repro.
- The first expanded-fixture dependency attempt spent roughly three minutes on unrelated broad analysis; later runs imported only the three required fixture functions. The source cursor timeout diagnosis avoided changing listing storage or increasing RAM.
- DLL locking from an open Extension Host caused one failed build attempt; closing and relaunching the host resolved the environment issue. No parallel agents, rebases, or worktree conflicts occurred.
- The full webview suite exposed a timing-sensitive listing test under build contention; the isolated rerun passed. The full-suite command line was not retained, which limits exact reproducibility of its worker configuration.
- No formatter or static analysis was run. No full-project suite beyond the explicitly requested all-target CTest run was invoked.

## Final Outcome

Implemented and live-verified SQLite-backed Task Queue history search, PDB structure and field dependency lookup, nested field-path extraction, and the source cursor bottleneck fix for listing/range timeouts. The ready Extension Host remains available in the paired worktree. The listing instruction loading/storage path remains SQLite-backed and unchanged. The full backend suite was executed, but it is not green: 59 of 62 CTest entries passed, and the failures listed above remain follow-up work. Live dependency coverage is unknown/incomplete, so the UI correctly retains its warning while showing known matches.
