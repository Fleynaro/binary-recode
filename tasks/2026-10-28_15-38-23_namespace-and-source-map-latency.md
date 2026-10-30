# Execution Report: Preserve Decompiled Namespaces and Speed Up Type Navigation

## Task Statement

Preserve the declaring namespace in generated decompiler output, including constructor calls such as `engine::Asset::Asset`, even if the constructor-call spelling remains pseudocode for now. Investigate and fix the slow `source/map` RPC triggered when selecting a type in Global Search (reported as operation `op_4c7358558a634e1d9867aebcb5dc45c4`). The user has a real migration session running; do not stop or restart it. Run only focused backend tests and do not run the full backend suite.

The user referred to the prior screenshot comparing a report line qualified as `engine::Asset::Asset(...)` with current output `Asset::Asset(...)`; the requested outcome is to retain the namespace. The type-navigation issue should open the type definition promptly instead of waiting on a long `source/map` operation.

## Execution Timeline

- 2026-10-28 15:38:23 UTC: Began this task and created the execution report. Confirmed the backend checkout is `C:\RE\re` and the frontend checkout is `C:\RE\re-vscode`.
- 2026-10-28 15:38 UTC: User clarified that backend validation must remain focused; no complete backend suite is authorized for this task.
- 2026-10-28 15:44 UTC (approx.): Queried Grafana for the exact operation ID. Confirmed `source/map` took 19.22 s, created 2,489 mapping entries, and returned 677,009 bytes. Its trace contained 947 `event_store.read_event` spans totaling about 17.57 s and 1,006 SQLite query snapshots totaling about 1.18 s; RPC lock wait was about 0.02 ms and response serialization/write about 5.6 ms.
- 2026-10-28 15:47 UTC (approx.): Traced the type-map path through the selected file binding, `SourceMappingService::map`, `generated_type_file`, `IProjectQuery::data_type`, and SQLite's existing bounded `data_types_by_identity_checked` API. Confirmed type mapping did an indexed file lookup, then hydrated each member/dependency separately; also found a per-type full-header marker scan that can make source-map range construction quadratic.
- 2026-10-28 15:52 UTC (approx.): Implemented bounded descriptor-closure prefetching shared by selected type mapping and header rendering, one-pass marker section indexing, namespace qualification for resolved function calls, and focused regression assertions.
- 2026-10-28 15:57 UTC (approx.): First focused RPC build compiled the changes, then its selected source-map test failed because the initial test expected zero individual event reads; the operation correctly had two reads for selected type-file binding lookup/materialization. The namespace test passed. Tightened the regression to allow those two fixed binding reads while rejecting per-type event reads.
- 2026-10-28 15:59 UTC (approx.): Re-ran the focused source-map integration test; it passed. Observed two `event_store.read_event` spans for the selected binding and batched descriptor reads for the types.
- 2026-10-28 16:02 UTC (approx.): Added one-pass per-structure identifier indexing so a structure with many fields does not rescan all of its rendered lines for each field. Rebuilt the focused RPC test target and re-ran the selected source-map and namespace tests successfully.
- 2026-10-28 16:06-16:27 UTC: In response to the user's question, checked the generated function-report snapshots and found they had not been regenerated. Ran the focused native-report snapshot test; its first run exposed over-qualification of destructor calls. Added a destructor regression and guard, regenerated the reports, updated only the 29 snapshots with changed C call spellings, and reran the focused integration test successfully.

## Implementation Details

### Namespace-preserving decompiler output

- Updated [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) to qualify resolved direct call spellings with the canonical callee namespace. This covers class-qualified constructor forms such as `Asset::Asset` and bare direct calls while leaving unresolved/indirect calls, member access, and already-qualified calls unchanged.
- The report-generation follow-up exposed that a destructor leaf following `~` could be mistaken for a bare call and qualified as a constructor. The builder now leaves destructor designators intact, with a regression test for `engine::ScriptAsset::~ScriptAsset`.
- The same qualified spelling is used when recovering function source-map entries, so navigation ranges target the rewritten call token.
- Added a focused builder regression in [generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm) that checks both an unqualified constructor spelling and an already-qualified one.
- Regenerated the native function report corpus. Updated only the 29 snapshots whose rendered call sites gained canonical namespace qualification; the two destructor reports retained their correct spelling. Other pre-existing staged snapshot changes were preserved.

### Type navigation latency

- Added a request-scoped type-descriptor cache and bounded closure prefetch in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm). It reads only the selected type-file IDs, their declaration dependencies, and pointer/array (plus the existing Ghidra `ulong64` alias) wrapper chains, using `IProjectQuery::data_types_by_identity_checked` in batches capped by the contract limit. It does not enumerate the project type catalog.
- Shared that cache with `generated_type_file`, avoiding a second set of one-event-per-type reads while rendering the selected header. Header rendering now batch-prefetches its dependency closure as well, including when a deferred header must be materialized.
- Added spans and counters for descriptor owners, requested/result counts, batch count, and compatibility single-lookup fallback count.
- Updated [mapping.cppm](../runtime/rpc/service/source/mapping.cppm) to index `// <recode-type id=...>` section boundaries in one pass instead of rescanning all lines for each type. This removes the `type-count × header-lines` marker lookup.
- The same file indexes only the selected structure's names (type, fields, enum values, and signature parameters) while scanning that section once. Range construction then uses that small index instead of repeatedly searching the section for every field. Unusual non-identifier spellings retain the original exact search as a compatibility fallback.
- Added an integration assertion to [backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm): mapping/materializing one selected type header must use bounded descriptor-batch reads and must avoid per-type `event_store.read_event` calls; up to two fixed reads for the selected file binding are allowed.

### Expected impact and resource cost

- The reported 947 type event reads are replaced by bounded batch requests (the SQLite entity query hydrates event records in chunks of 400 IDs); exact batch count depends on the selected file's direct dependency closure. Marker discovery and token indexing scan each rendered section once, then range lookup is hash-based for ordinary identifiers.
- Temporary memory is scoped to one selected header and its direct referenced descriptors, plus one selected structure's requested token index at a time. Each database API request is bounded by `maximum_project_model_type_descriptor_lookup_count`; all request-local data is released with the RPC. No project-wide catalog or persistent cache is added.
- The full source-map response was 677 KB in the observed operation, so response construction and transfer remain proportional to the selected generated header's mapping entries.

## Problems and Resolutions

- `source/map` looked like a generic slow RPC, but the exact Grafana trace showed its time was in repeated type-event hydration, not lock contention or response serialization. Resolution: use the existing identity-index batch query and share its request-local descriptors across mapping and rendering.
- The source-map range builder searched for each type marker from the beginning of the entire rendered file. Resolution: index marker IDs and section bounds in one source pass.
- Field range lookup also rescanned the containing type section once for every field. Resolution: build the set of needed token positions while scanning that one section, retaining the previous exact search only for unusual non-identifier tokens.
- The decompiler artifact builder preserved canonical function identity but did not use the callee namespace when a native call spelling omitted it. Resolution: qualify only names resolved to canonical callees, before computing source ranges.
- The first focused native-report snapshot run failed because the checked-in reports still contained unqualified direct calls. It also revealed that the new qualification pass rewrote the leaf of two destructor calls. Resolution: skip call spellings immediately after `~`, verify with a dedicated unit test, update the 29 affected reports, and rerun the snapshot test successfully.
- The first regression assertion was overly strict: the on-demand-header path performs two bounded reads for the selected file binding itself. The observed two reads are independent of the number of type descriptors; the test now asserts no more than these two and separately requires at least one descriptor-batch query.
- A focused build printed one CMake module-output-location disagreement while reconfiguring, but Ninja continued, linked the backend and test executable, and returned success. The warning did not recur on the last build and no focused test failed because of it.
- The user's active real migration was not stopped, restarted, or re-run. No live RPC call was made against that process, so the original GTA project's post-change source-map time remains unmeasured.

## Validation

- `git diff --check` — passed after implementation.
- Focused build/test, run 1: `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.PreservesNamespaceOnConstructorCalls:BackendServiceIntegrationTest.SelectedTypeSourceMapMaterializesMissingIndexedHeader` — build succeeded; namespace test passed; source-map test failed only on the initial assertion that individual event reads must be zero (observed two selected-file binding reads). The RPC target ran only the two selected GoogleTests; the build wrapper also ran the two small patch-SDK test executables.
- Focused build/test, run 2: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SelectedTypeSourceMapMaterializesMissingIndexedHeader` — passed, 3/3 registered CTest targets (the selected RPC test plus the two small patch-SDK suites); CTest total 6.72 s. This build printed a CMake module location disagreement but exited successfully.
- Focused build/test, run 3 after per-structure token indexing: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SelectedTypeSourceMapMaterializesMissingIndexedHeader` — passed, 3/3 registered CTest targets; CTest total 6.30 s.
- Direct focused confirmation after the final build: `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.PreservesNamespaceOnConstructorCalls:BackendServiceIntegrationTest.SelectedTypeSourceMapMaterializesMissingIndexedHeader` — 2/2 GoogleTests passed. The source-map integration case took 800 ms; namespace qualification took 0 ms.
- The initial integration fixture call was also observed at 970 ms before the final range-index refinement. These are fixture end-to-end test durations, not a direct timing of `source/map` on the 2,489-entry GTA type header.
- Follow-up focused namespace unit tests: `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.PreservesNamespaceOnConstructorCalls:RuntimeRpcGeneratedFunctionArtifact.PreservesNamespaceOnDestructorCalls` — 2/2 passed, under 1 second.
- Focused report generation, first run: `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles --snapshot-mode=verify` — failed after 100.41 s because the stored reports lacked the new canonical call qualification; this run also caught the destructor qualification issue.
- Focused report generation after the destructor fix: same command — failed after 98.35 s on 29 stale report snapshots. Updated those generated snapshots from `build/test-reports/native-function-report-generation` only.
- Focused report verification after snapshot updates: same command — passed, 1/1 registered integration test in 61.76 s. A normalized comparison of all generated reports and checked-in snapshots found zero content differences.
- Full backend tests were not run, as requested. The active user-started migration remains untouched. No post-change real-project RPC timing was collected.

## Performance and Process Reflection

Task start time: 2026-10-28 15:38:23 UTC. Final checkpoint: 2026-10-28 16:27 UTC, total wall time about 49 minutes. The initial phase used about 8 minutes for Grafana/source investigation, 13 minutes for implementation/review, and 7 minutes for focused build/test work. The report follow-up consumed about 6 minutes of measured build/test wall time plus code/report review. Three focused `build.bat rpc --test` commands ran (about 170 s, 24 s, and 93 s); the follow-up focused RPC rebuild after adding the destructor regression took about 100 s. Three focused native report-generation runs took 100.41 s (failed on stale baselines and exposed the destructor bug), 98.35 s (failed on the 29 stale baselines after the code fix), and 61.76 s (passed after snapshot updates). The report test's analyzer setup and report generation dominate its runtime. Two direct focused GoogleTest confirmations ran in the initial phase (about 8 s and 7 s), followed by the two-case constructor/destructor check (under 1 s). The initial source-map assertion failed because it expected zero rather than two fixed type-file binding reads; the destructor issue was caught during report regeneration and fixed. CMake/Ninja rebuilt 437 steps on the first focused build, 40 steps after a module-interface edit, and 261 steps in the follow-up RPC rebuild due to the C++ module dependency graph; the final integration verification needed no rebuild. The build wrapper includes two small patch-SDK test executables under the RPC filter. No full backend suite, frontend build, or migration rerun was performed. No parallel-agent/worktree conflict occurred. A future narrow test-only build target could avoid rebuilding and linking the backend executable while an interactive migration session is running.

## Final Outcome

Resolved both requested code issues and added regression coverage. The source-map hot path now uses selected-file-scoped batch descriptor reads and linear section/token indexing; the constructor-call source spelling retains its namespace. Focused RPC build/tests passed. The full backend suite was intentionally skipped. The real migration process was not restarted, so actual GTA performance after a backend reload still needs a user-controlled or later safe runtime check. No commit was created.
