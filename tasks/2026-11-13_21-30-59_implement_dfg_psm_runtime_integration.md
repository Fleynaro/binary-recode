# Execution Report: Implement Global DFG and PSM Runtime Integration

## Task Statement

Implement the runtime integration described by [`todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) in the `worker-20261113-new` backend worktree. Integrate project-derived Low P-code with Global DFG and PSM; provide durable, indexed storage and bounded page/lease access; schedule whole-program analysis through resumable durable task work; expose typed RPC APIs; integrate DFG and PSM inspection into the frontend; add observability and the plan's required tests, keeping scale/stress suites opt-in. Preserve source/generation coherence, may/must uncertainty, transparent bit-range/interprocedural traversal, bounded RAM/disk use, project-open latency, and RPC latency requirements. Follow repository instructions, maintain an English execution report in this worktree, and report acceptance gaps honestly. Work toward the complete plan rather than stopping after a prototype.

## Execution Timeline

- 2026-11-13 21:30:59 UTC: began the implementation goal in the `worker-20261113-new` integration worktree; checked branch, staged state, free disk, and revised integration plan.
- 2026-11-13 21:30-22:15 UTC: added the first runtime Global DFG source adapter and bounded project-query instruction cursor contract, including Low P-code decode fallback for persisted instruction bytes without stored P-code.
- 2026-11-13 22:15 UTC: found that canonical project instructions are split across direct SQLite instruction events and immutable Listing chunks. Replaced the direct-only page path with a bounded ordered merge keyed by address and publication sequence; added span counters for both page streams.
- 2026-11-13 22:20-22:26 UTC: the real fixture exposed context-sensitive x86-64 decoding. Empty context decoded `8b0526200000` as 16-bit `MOV AX,[DI]` (2 bytes), while the project instruction is 64-bit `MOV EAX,dword ptr [...]` (6 bytes). Preserved Listing processor-context facts in the page contract and added explicit project architecture defaults to the source adapter.
- 2026-11-13 22:27 UTC: `RealExecutableCompletesNativePipeline` passed with the merged chunk/direct source stream and context-aware Low P-code decode. Updated module documentation with verified behavior and remaining boundaries.
- 2026-11-13 22:30 UTC: strengthened the same real-project test to pass the captured input through `make_global_dfg_service()->build_function`, then assert a real local graph and its build span. The focused test passed again.
- 2026-11-13 22:34 UTC: re-audited the delivery gates and runtime persistence boundaries. Confirmed the task queue already supports persistent logical tasks and bounded `yield_task`, the ObjectStore supports immutable checked writes/range reads but exposes no pack-aware collection, and the current integration remains a project-test vertical slice rather than a runtime-owned analysis lifecycle.
- 2026-11-13 22:37-22:46 UTC: added an ObjectStore-backed `IGlobalDfgFunctionBodyStore`, a namespaced locator table in the existing projection, auxiliary projection-connection access, and an isolated runtime-program-analysis test module. Corrected namespace syntax and test assertions after focused runs; the final body-store test passed.
- 2026-11-13 22:47-22:55 UTC: wired the source provider and canonical Global DFG service into `ProjectSession`/`ProjectFacade`. Project open initializes only the bounded derived-store handle; an explicit per-function build captures the current project revision, validates it around source loading/build, and drops a stale graph if the project changed. The real PE fixture now exercises this runtime-owned path.
- 2026-11-13 22:57-23:10 UTC: extended the canonical body store with a function-keyed, graph-revision index and a one-row latest-body lookup. Catalog writes now validate/decode the canonical per-function Global DFG input before indexing it; logical erasure removes the function index and object reference in one SQLite transaction. Reworked the test fixture to use the real versioned/checksummed Global DFG body codec.
- 2026-11-13 23:11-23:18 UTC: separated `source_body_revision` from `graph_revision` in the body-store metadata contract. The canonical Global DFG publisher passes both without decoding its freshly serialized large body a second time; the runtime index now supports exact `(function, source revision)` lookup. The previous overload remains as a compatibility path for body-store clients that do not pass metadata.
- 2026-11-13 23:19-23:26 UTC: added a bounded keyset page for the newest body locator per stable function key, versioned the new derived index table as `_v2` to avoid treating an earlier in-progress catalog layout as a migration target, and implemented checked cold graph restoration through `IGlobalDataFlowService::build_function`. Extended the store test for multi-revision pages, cursor continuation, close/reopen and reconstructed graph parity.
- 2026-11-13 23:27-23:43 UTC: added `ProgramAnalysisCatalog` in the existing project projection for fenced DFG-generation staging, exact coverage validation, atomic active-generation publication, immutable membership pages, and active summary lookup. Review/testing caught and fixed idempotent row replay after lease takeover, empty-generation counts (`SUM(NULL)`), and SQLite signed-counter bounds. Wired O(1) catalog initialization and bounded summary/page reads through `ProjectSession` and `ProjectFacade`.
- 2026-11-13 23:36 UTC: the first catalog build failed at compile time because a `string_view` row tag was used to initialize an owning SQL parameter. Replaced it with an explicit owning string conversion; the failed build took 15.9 seconds and no test was run.

## Implementation Details

- Added [`runtime/program_analysis/source_provider.cppm`](../runtime/program_analysis/source_provider.cppm), which keyset-pages function inventory and function-body instructions, validates body/resource bounds and instruction identities, decodes missing Low P-code through an injected project decoder, and builds value-only Global DFG inputs without High P-code.
- Added [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and included the source adapter in `ReCode::RuntimeProject` through [`runtime/project/CMakeLists.txt`](../runtime/project/CMakeLists.txt).
- Added a range-scoped instruction cursor contract to [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm), with exclusive address continuation, durable row sequences, and per-instruction processor context.
- Added indexed address-range keyset SQL to [`runtime/storage/sqlite_entity_query.cppm`](../runtime/storage/sqlite_entity_query.cppm) and projection forwarding in [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm).
- The file-backed projection merges direct instruction events with immutable Listing chunk rows by address and publication sequence. Both sources use bounded keyset reads; the merge does not materialize project-wide instructions. The page retains the winning Listing processor-context override for context-sensitive decode.
- Extended the real executable project-runtime integration test in [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) to build a Global DFG input from a bounded function page, verify chunk-backed instruction coverage, and capture source-provider/projection spans.
- The real-project integration test now also builds the selected project's Low P-code input with the canonical Global DFG service, checks the function identity and nonempty operation graph, and verifies the `global_dfg.service.build_function` span.
- Audited the current integration plan gates and task queue/ObjectStore contracts. Existing task queue semantics can support a persistent task stage, but safe program-artifact publication and pack-aware GC still need explicit catalog protocol and tests. The ObjectStore has immutable verified `write_bytes`, `read_range`, and `verify` operations; no deletion/reclamation API was found in its public surface.
- Added [`runtime/program_analysis/object_body_store.cppm`](../runtime/program_analysis/object_body_store.cppm). It writes canonical input bodies as immutable ObjectStore objects and stores only `(locator, object_id, byte_length)` in the indexed `program_analysis_global_dfg_bodies` table within the existing projection. Reads verify the complete object, then materialize it through bounded 16 MiB reads. Erasure removes the logical mapping only; pack bytes remain as safe orphans until pack-aware GC exists.
- Added [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm), with an indexed generation/member catalog on the existing project projection. Staging membership is immutable and idempotent across lease takeover; the generation row owns the monotonic claim fence. Publication validates the captured source revision, fence, and exact membership counts in one SQLite transaction before changing the active-generation pointer. Empty projects and explicit partial coverage are represented. Only sealed generations expose bounded keyset pages.
- Added `SqliteProjectionStore::open_auxiliary_connection()` so derived catalogs use the existing projection database/location, including the same shared-memory gate when RAM mode is selected. Added [`runtime/program_analysis/tests/object_body_store_tests.cppm`](../runtime/program_analysis/tests/object_body_store_tests.cppm) and its module README; the test covers write/reuse/conflict, checked read, catalog reopen, logical erase, and span presence.
- `ProjectSession::open()` now creates the ObjectStore-backed body-store owner using an auxiliary projection connection; initialization does not walk functions or construct graphs. `ProjectSession::global_dfg_service()` lazily composes the existing Global DFG service with that durable body store and resolves the Microsoft x64 register profile through the active Sleigh decoder.
- Project open also initializes the DFG-generation catalog on a second auxiliary connection without enumerating functions. `ProjectFacade` exposes active-generation summary and bounded membership-page reads. The real executable test confirms that a local single-function graph build does not accidentally publish a whole-program generation.
- `ProjectSession::build_global_dfg_function()` and its [`ProjectFacade`](../runtime/api/project_facade.cppm) forwarder make an explicit project function build through the project-derived Low P-code provider. A runtime mutex serializes this local-build path. The implementation compares the project revision before source acquisition, immediately before graph construction, and after construction; revision drift removes the just-built local graph and returns a typed source-changed failure rather than keeping a mixed-epoch result.
- Updated the real executable integration test to use the `ProjectSession` entry point and assert its runtime span and durable-body write. Its decode context comes from the active language ID (`x86:LE:64:*`) rather than a short configuration hint (`x86-64`), which Sleigh does not accept as an equivalent context selector.
- [`runtime/program_analysis/object_body_store.cppm`](../runtime/program_analysis/object_body_store.cppm) additionally indexes validated immutable records by canonical function identity plus graph/body revision. This lookup is an exact indexed query (`function_key=? ORDER BY body_revision DESC LIMIT 1`) with no project-wide scan and can locate the latest body after reopening a new store instance.
- The DFG body-store write contract has metadata-aware overloads; existing implementations continue to work through virtual compatibility forwarding. The runtime ObjectStore implementation records both graph publication revision and the original source-body revision, and supports an indexed exact-source lookup (`function_key=? AND source_body_revision=? ORDER BY body_revision DESC LIMIT 1`). This avoids the earlier design error of treating process-local graph revision as source freshness.
- Body catalog latest-per-function enumeration is keyset-paged and bounded to 512 records plus one look-ahead. SQL selects the row with no higher graph revision under that function key; it does not load all function identities into memory. The catalog is intended for explicit background restore, not ProjectSession opening.
- Added `restore_global_dfg_function_body`, which reads the checked ObjectStore object, decodes the standalone canonical input format, validates the function-key and graph-revision relation against the catalog row, then rebuilds through the existing canonical service. It does not add a second DFG builder or resolver.

## Problems and Resolutions

- Initial project target configuration rejected the new module because its directory was missing from the CMake module file-set base directories. Added `runtime/program_analysis` to the file set.
- Imported project instruction rows commonly have bytes but no persisted Low P-code. Added an injected native Sleigh decode callback and checked address, length, and bytes before accepting returned P-code.
- A new SQL range-cursor query initially had an unmatched parenthesis. Corrected it.
- The first bounded function inventory page did not overlap Listing records. Changed test selection to locate a function with Listing-backed instructions.
- Direct instruction events alone omitted chunk-backed instructions. The projection now merges both indexed sources and chooses the newest publication for duplicate addresses.
- Empty processor context selected Sleigh's 16-bit x86 mode for an x86-64 PE. Preserved per-row Listing context and added caller-provided architecture defaults. The fixture supplies x86-64 defaults; production composition must derive defaults from the project's architecture instead of assuming x86-64 globally.
- A test compile error iterated `std::expected` rather than its contained vector; corrected it. A later contract rebuild exposed `std::optional` deduction errors in the stream merge; replaced them with explicit `std::optional<core::Address>` types.
- The first ObjectStore body-store run failed because its namespace used `/`, while ObjectStore accepts one path-safe component. Replaced it with `global-dfg-function-body`. Two later runs failed only on exact captured span outcome assertions; the test now verifies the stable span names while continuing to assert operation results separately.
- One inspection command used Unix `head` in PowerShell and failed; repeated the read with PowerShell-native selection. No source state changed from that tooling mistake.
- The first `ProjectSession`-level real-executable integration run failed because the composition used the configured architecture label `x86-64` to select Sleigh defaults. The decoder's actual language ID is `x86:LE:64:*`; using that ID fixed the mismatch, and the same runtime path then decoded the fixture in 64-bit mode and passed.
- The body-store catalog index initially could not be meaningfully tested with arbitrary placeholder bytes because it now decodes canonical function identity and revision. Replaced the placeholder with a real one-instruction Low P-code input encoded by Global DFG's checksummed codec; this also makes malformed body persistence fail at the storage boundary.
- Passing the original function-local revision through the body-store contract changed a heavily imported public C++ module and caused a 218-step dependent rebuild. No code failure occurred; broad module rebuild fanout was the dominant elapsed time.
- The first cold-restore test run failed only because it asserted a specific captured span `outcome` value, while the telemetry capture omits that value for this span. The assertion was narrowed to the stable span name; graph reconstruction and catalog assertions had already passed.

## Validation

- `.\build.bat global_dfg --test`: passed before implementation; focused suite completed in 2.88 seconds (stress tests disabled).
- `.\build.bat class_recovery --test`: passed before implementation; loader-identity tests took 0.42 seconds and the ordinary class-recovery suite took 218.75 seconds (stress tests disabled).
- `.\build.bat project`: passed after module file-set and diagnostic fixes; runtime project and Global DFG targets compiled.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline`: iterative runs exposed missing P-code, missing Listing-chunk coverage, a test-source compile issue, missing x86-64 context, and a stream-merge compile issue; all were corrected.
- Latest exact command `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.RealExecutableCompletesNativePipeline` passed: 1/1 CTest target; selected GoogleTest passed in 5.22 seconds; total build/test driver wall time was 21 seconds. Stress tests remained disabled by default.
- After adding the canonical Global DFG build assertion, the same focused command passed again: 1/1 CTest target, 5.22-second selected test, and 19-second driver wall time.
- Re-ran the focused test after the canonical service-build assertion: 1/1 CTest passed, 5.22-second selected test, 19-second driver wall time.
- `.\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.*`: four focused invocations. The first ran through an approximately 104-second dependent rebuild and failed namespace validation; the second took ~12 seconds and failed span assertions; the third took ~16 seconds and failed only an erase-span outcome assertion; the final took ~15 seconds and passed 1/1 CTest. The test itself ran in 0.20 seconds.
- `ProgramAnalysisObjectBodyStore.*` latest outcome: 1/1 focused CTest passed; the GoogleTest body took 0.20 seconds. The suite validates persistence/reopen of the body locator and checked ObjectStore content, but not graph-page persistence.
- `ProjectRuntimeTest.RealExecutableCompletesNativePipeline` latest outcome after runtime ownership and context correction: 1/1 focused CTest passed; selected test ~5.20 seconds and CTest ~5.24 seconds. The test confirms project-owned provider -> Global DFG build -> ObjectStore-backed canonical body write and expected OTel spans.
- `ProjectSession` runtime compilation after the public runtime integration changes took about 45 seconds including build driver startup and the final test run; one preceding focused attempt failed on the architecture-context mismatch noted above.
- Latest exact command ` .\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.*`: passed, 1/1 CTest; CTest took 0.91 seconds and the build driver took 47.0 seconds. It verifies canonical codec validation, idempotent write/conflict, function-keyed latest-body lookup, catalog close/reopen durability, atomic logical erase, and OTel span presence.
- Latest command ` .\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.*:ProjectRuntimeTest.RealExecutableCompletesNativePipeline`: passed, 1/1 CTest target; selected runtime test took 5.20 seconds and CTest 5.24 seconds. The public-contract dependent rebuild required 218 Ninja steps and about 129 seconds wall time. The body-store test now also verifies source revision metadata and exact-source indexed lookup after reopening.
- ` .\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.*` after adding latest-per-function keyset paging and cold restore: first run failed on the span-outcome assertion (build/test took ~67 seconds); corrected test passed on rerun, 1/1 CTest, GoogleTest 0.19 seconds / CTest 0.24 seconds, incremental driver 10.5 seconds. The successful test covers three body revisions across two functions, latest-body selection, continuation, object verification after connection reopen, restore through a new Global DFG service, and logical erase of one revision.
- ` .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*` initially failed compilation due to the SQL parameter ownership issue above (15.9 seconds). After correction it passed 1/1 CTest; driver 9.4 seconds and selected GoogleTest 0.14 seconds.
- ` .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*:ProjectRuntimeTest.RealExecutableCompletesNativePipeline` passed 1/1 CTest after runtime catalog wiring; 42.8 seconds total across one 30-second tool yield and one 12.8-second completion wait. Selected real-project test took 5.13 seconds / CTest 5.16 seconds. Stress tests remained disabled.
- One project-query contract change triggered a broad dependent C++ module rebuild which failed at the stream's optional type deduction after roughly 90 seconds. The next rebuild completed successfully. Earlier SQL syntax and test-source compilation failures were also recorded above.

## Performance and Process Reflection

- Wall-clock task duration at this update: approximately 132 minutes from the report's 21:30:59 UTC start to 23:43 UTC.
- Validation used focused Global DFG, class-recovery, runtime-project compilation, and one real executable integration test. The ordinary class-recovery suite is expensive (~219 seconds), so it was run only as a baseline and will not be repeated for unrelated edits.
- Since the initial runtime project build, focused project-test iterations have exposed and corrected test-source compile, fixture-selection, missing chunk coverage, x86 context, optional deduction, and Session composition issues. GoogleTest runtime for the focused real-project case remains about 5.2 seconds; C++ module rebuilds range roughly 17-130 seconds, and a public Global DFG contract edit triggered 218 dependent Ninja steps.
- The project-query contract change caused a broad dependent C++ module rebuild. A smaller focused source-provider test before expanding the contract would reduce feedback time, although the real fixture was necessary to reveal the missing Listing context and chunk source.
- Investigation traced the direct event query, immutable Listing chunk query, publication sequence semantics, Sleigh context defaults, and the real fixture. This revealed input-coverage and correctness requirements that fake-only tests would not have shown.
- No subagents, worktree conflicts, rebases, or duplicate edits were involved. The next iteration should implement one storage/repository slice at a time, validating narrow contracts before wiring the project-wide task.
- Adding a Runtime C++ module and projection API caused broad C++ module dependency scanning on the first build; later focused runs rebuilt only the adapter/test objects. Continue with one storage/repository slice at a time and avoid public core-contract changes unless a demonstrated integration need requires them.
- The Session-level test caught a production composition bug that the source-provider-only test did not: architecture defaults must follow the instantiated decoder language ID. Keep the real-project focused test wired through the production owner as later repository/task work is added.
- Catalog development took approximately 17 minutes including queue-fencing review, implementation, a compile retry, two focused validations, and ProjectSession/Facade wiring. Tests prove catalog-level writer takeover and checkpoint reuse, but no dispatched project-wide build task consumes the catalog yet.

## Final Outcome

- Runtime Global DFG / PSM integration is not complete. ProjectSession can build a real local graph from bounded Low P-code pages; canonical inputs are immutable ObjectStore payloads indexed by locator, stable function identity, graph revision, and source-body revision. Exact-source lookup, latest-per-function pages, cold reconstruction, and DFG generation staging/publication are covered. No project-wide worker uses the generation catalog yet, and this remains short of the planned graph-page repository and generation-pinned interprocedural query resolver. Project open remains bounded. PSM persistence/build, durable whole-program task execution, typed RPC, frontend visualization, pack-aware GC, scale gates, and most planned acceptance tests remain outstanding.

## Progress Update — 2026-11-14 00:03 UTC

### Execution Timeline

- 2026-11-13 23:43-2026-11-14 00:03 UTC: implemented and dispatched the persistent project-level DFG-only build task. It consumes bounded function pages, checkpoints and yields, records explicit availability frontiers, reconciles graph revisions, validates exact coverage, and publishes through the fenced DFG catalog. Added a real executable integration test and reopen verification.
- The first end-to-end attempt failed because an empty membership cursor serialized as a one-element JSON array. Corrected the cursor serialization and verified the payload through the queue's persisted task record.

### Implementation Details

- ProjectSession and ProjectFacade now admit/query the stable build task. Its explicit product selection is DFG-only and must not be presented as a completed PSM bundle.
- The worker processes at most eight source functions per invocation and at most 128 staged DFG memberships per reconciliation invocation. Checkpoints follow catalog writes; the active generation is swapped only after source-revision and coverage validation.
- The project-runtime integration test verifies task completion, function-page reads, coverage arithmetic, project close/reopen, durable generation identity, durable completed task status, and coalescing a repeated request.

### Problems and Resolutions

- The worker initially rejected its own persisted initial payload. Inspection showed membershipCursor was encoded as [null], because a brace-initialized nlohmann JSON value selects the initializer-list constructor. Replaced it with direct JSON null/string assignment.
- One run of the reopened-task coalescing assertion returned a new run, while an instrumented rerun passed with the persisted generation and revision matching. Keep this assertion in repeated/final validation; treat it as a potential intermittent queue/revision issue until ruled out.

### Validation

- Command: .\build.bat project --test --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration
- Result: passed, 1/1 CTest target; selected GoogleTest took about 3.18 seconds and the incremental build/test driver about 15.6 seconds.
- Command: .\build.bat project --test --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration:ProgramAnalysisCatalog.*
- Result: passed, 1/1 CTest target after the initial cursor fix; this run preceded adding reopen assertions. The subsequent focused run including reopen passed. Stress tests remained disabled by default.

### Performance and Process Reflection

- Total elapsed wall time is approximately 152 minutes since the recorded 2026-11-13 21:30:59 UTC start. About 40 seconds of focused build time and roughly 6 seconds of test execution were spent diagnosing the cursor defect; the larger dependent C++ module rebuild dominated the first retry.
- Focused project tests were used because this slice changes the project task lane and catalog integration. A complete backend run remains necessary after more integration work; it is not repeated after each local edit.
- No parallel agents, worktree conflicts, or rebases were involved.

### Final Outcome

- The durable DFG-only worker is implemented and its end-to-end test passes with project reopen. This is a limited vertical slice, not completion of the integration plan.
- Still outstanding: persisted graph pages and generation-pinned resolver reads; PSM task stage, durable indexed PSM queries and bundle publication; typed backend RPC; frontend adapters/visualization; source-writer CAS; pack-aware GC; P2 whole-build memory closure; P11/P12 and scale/cold-query acceptance gates.
## Progress Update — 2026-11-14 00:29 UTC

### Execution Timeline

- 2026-11-14 00:03-00:29 UTC: added DFG source-revision coalescing, made reopen schedule stale retained analysis, added DFG-only `programAnalysis/build` and `programAnalysis/status` RPC methods, and added an RPC integration test.
- The first RPC end-to-end run failed with `Project source changed while the DFG generation task was queued or running` at project revision 152. The project was still publishing ordinary source facts after the DFG request. After adding the bounded source-refresh mailbox, debounce and stable-task latest-revision replacement, the same focused RPC scenario passed.
- The first focused project test then failed because it expected the persisted task to remain `completed` immediately after reopen. The new freshness behavior correctly restarted stale work. Updated the test to assert the last-good generation remains available and then wait for the task to publish the reopened project's latest revision.

### Implementation Details

- EventBus callbacks now retain only the newest event sequence when a DFG product has been requested. A single background worker waits 75 ms, then enqueues the stable task at the current projection revision; later commits coalesce into the next refresh. Close stops this mailbox. Project open discovers existing task/catalog rows with indexed reads and schedules a refresh when either is stale.
- `programAnalysis/build` admits DFG-only work and explicitly rejects PSM requests until a PSM product can be published. `programAnalysis/status` separates task-attempt state from the last published DFG generation and reports freshness, coverage, and `programSemanticModel: null` without loading the function inventory.
- Added [backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm). Updated the project DFG worker reopen test to cover stale last-good retention and refresh.

### Problems and Resolutions

- The source-change race exposed that a failed task alone is insufficient when the source is still advancing. The coalescer now replaces the persistent task input with the latest observed project revision rather than retrying every individual event. It submits no work until a DFG build has been explicitly requested or a retained DFG product/task is found on reopen.
- A reopen assertion was stale after the implementation began correctly treating a revision change as a reason to refresh. Reworked it into a bounded wait for a current published generation and retained the stable task-identity/reuse assertions.
- One `git diff --check` invocation reported only Git's LF-to-CRLF normalization notices for two edited files; it reported no whitespace errors.

### Validation

- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration`: first run failed because the old test expected the reopened task to be immediately completed while the new source-refresh worker had correctly restarted it. After updating the test, the focused run passed: 1/1 CTest target, selected test 3.95 seconds, driver 19.44 seconds.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: passed after the source-refresh fix, 7/7 CTest targets, 4.85 seconds CTest time. The initial failed RPC run before the fix is recorded above. This build recompiled dependent RPC module/test objects and took about 114 seconds wall time.
- Direct executable validation from `build`: `runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: 1/1 selected test passed in 2.38 seconds (4.27 seconds including test-environment setup).
- `git diff --check`: no whitespace errors; only line-ending notices.
- Stress tests remained disabled by default. No full backend suite or frontend validation was run in this progress slice.

### Performance and Process Reflection

- Elapsed task time is approximately 178 minutes from the recorded 2026-11-13 21:30:59 UTC start. This slice spent about 2 minutes on the RPC dependency rebuild, 45 seconds on the initial project target rebuild, and 19 seconds on the corrected focused project test; investigation and code iteration accounted for the remainder. The prior RPC source-race failure led to one coalescer implementation pass and one verification run.
- The project test was initially run against an assertion that no longer matched intended stale-generation behavior. The failure clarified the lifecycle contract; adjusting the test to check last-good availability plus eventual current publication gave more meaningful coverage.
- No subagents, rebase, worktree conflict, or duplicated parallel work occurred. C++ module rebuild fanout remains the main feedback cost. The new RPC methods currently validate only admission/status; graph query, PSM persistence/query, frontend, GC and scale gates remain unimplemented.

### Final Outcome

- DFG-only durable build now has a backend RPC surface and source-change coalescing; the attempt/published distinction is visible to callers. Focused runtime and RPC tests pass after the expected test-contract adjustment.
- This remains a partial implementation of the integration plan. The DFG task still binds freshness to the global projection revision and can rebuild for unrelated project events; source dependency fingerprinting/CAS is still required. DFG graph-page persistence, generation-pinned traversal/query RPC, PSM build/storage/query, bundle publication/pins/GC, frontend visualization, source-writer CAS, memory admission and large-scale release gates remain open.

## Progress Update — 2026-11-14 01:41 UTC

### Execution Timeline

- 2026-11-14 00:29-01:41 UTC: added indexed exact-membership lookup for one function in a sealed DFG generation, exposed keyset-paged generation membership through `programAnalysis/dfg/functions`, and added a generation-checked graph repository that cold-restores one selected local graph from its durable Low P-code body and returns a move-only scoped lease.
- Added `programAnalysis/dfg/functionSummary` as the first function-scoped graph read route. It reports block/CFG/operation/value/memory/call counts plus CFG completeness without returning unbounded graph bodies.
- Added catalog, cold restore/lease, stale-project-revision, and RPC paging/summary assertions. Updated Runtime Program Analysis and RPC documentation.

### Implementation Details

- `ProgramAnalysisCatalog::dfg_generation_function` performs the composite `(generation_id,function_key)` point lookup and rejects staging generations. Its test covers built, unavailable, and missing members plus span presence.
- `graph_repository.cppm` checks the active generation and current project revision, reads one membership row, parses the stable function key, reuses a resident exact graph or restores its exact immutable body through `restore_global_dfg_function_body`, verifies graph revision/identity, and returns a bounded service-owned graph lease.
- ProjectSession and ProjectFacade expose the lease operation. The RPC membership page has a server cap of 128 and uses the existing indexed keyset query. The summary releases the lease when request serialization ends.
- Added a new C++ module to `runtime/program_analysis`; its hierarchy and ownership are documented in that module's README.

### Problems and Resolutions

- Initial catalog compilation used a nonexistent generic `DiagnosticCode::not_found`; this project's diagnostic vocabulary has no such code. Replaced it with `resource_unavailable` while keeping the detailed missing-member message.
- RPC test compilation rejected integer literal `1` in the project JSON helper; changed the page-size values to explicit `std::int64_t`.
- The first GraphRepository and ProjectSession compiles rejected returning a `const` move-only graph lease. Removed `const` from both local `expected` values so the lease moves correctly.
- Adding a C++ module caused CMake/Ninja to regenerate a large module dependency graph and rebuild many RPC modules. This was dependency-graph churn, not a test failure. CMake also printed existing analyzer module-location disagreement diagnostics during one RPC dyndep scan; the build continued and the final target linked.

### Validation

- `.\\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*`: passed, 1/1 CTest target; selected catalog test completed in 0.26 seconds. One earlier attempt failed at compile time on the invalid diagnostic enum and was corrected.
- `.\\build.bat project --test --gtest_filter=ProgramAnalysisGraphRepository.*:ProgramAnalysisObjectBodyStore.*`: passed, 1/1 CTest target; selected suite completed in 0.69 seconds. The initial build exposed the move-only const-return error; the corrected build passed.
- `.\\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: passed, 7/7 CTest targets after the new RPC route and assertions; CTest completed in 5.79 seconds. An earlier compile attempt rejected JSON page-size literals; the corrected build and test passed.
- Direct executable: `build\\runtime\\rpc\\tests\\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: 1/1 test passed in 2.396 seconds (4.439 seconds including environment setup).
- `git diff --check`: passed; only the repository's LF-to-CRLF notices remain.
- Stress tests remained disabled. The full backend suite, PSM semantic suite, frontend tests, and scale/resource gates have not been run in this slice.

### Performance and Process Reflection

- Total task elapsed time is about 250 minutes from 2026-11-13 21:30:59 UTC to this update. This slice took about 72 minutes wall time; roughly 7 minutes were focused builds/test execution, with the remainder spent tracing module and graph-service contracts, implementing the repository/RPC path, and diagnosing two compile-fix iterations. The largest individual build was the RPC module regeneration (about 3 minutes wall time).
- Focused checks were used because the changes touch the project catalog, graph loading boundary, and RPC surface. The large backend suite would add substantial rebuild/test cost without validating more of this narrow path; it remains required before the integration goal is complete.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. Adding a module creates significant first-build CMake module-graph churn; subsequent validation should remain incremental now that the module graph has been regenerated.

### Final Outcome

- Function membership is now directly addressable and can be paged over RPC. One exact graph can be checked, cold-restored, and leased through the project API; the RPC exposes its bounded summary. These focused tests pass.
- This is still a partial integration. Canonical graph node/edge pages, generation-pinned interprocedural traversal RPC, persistent indexed PSM fact queries, target-overlay persistence/reload, retention/pinning/pack-aware GC, source dependency CAS, frontend visualization, P2 whole-build memory closure, mandatory PSM semantic gates, and P12 scale/resource certification remain open.


## Progress Update — 2026-11-14 01:49 UTC

### Execution Timeline

- 2026-11-14 01:44-01:49 UTC: added the first bounded graph-section RPC page after the existing exact-generation membership and summary routes; documented the wire contract and extended the existing end-to-end RPC test to fetch operation, value, and CFG-edge sections.

### Implementation Details

- `programAnalysis/dfg/functionPage` selects one function from the active fresh DFG generation and returns up to 128 rows from one of six sections: blocks, CFG edges, operations, values, memory accesses, and call boundaries. It retains local IDs, ordered operand/edge references, addresses, storage ranges, call metadata, and graph revision.
- Offset pages are deterministic within the generation-pinned immutable graph. Spans record generation, graph revision, section, offset, response row count, total rows, and continuation state.
- Updated [API.md](../runtime/rpc/API.md) and [README.md](../runtime/rpc/README.md) to explain the page shape and the important limitation: the current repository cold-restores one complete function graph before slicing its response; a durable per-section graph page codec and giant-function memory gate are still required.

### Problems and Resolutions

- The first test draft used a JSON type enum that this repository does not expose. Replaced it with the public `is_string()` predicate.
- CMake printed existing analyzer BMI location disagreement diagnostics while regenerating RPC test module dependencies. They were non-fatal; production and test targets linked.
- The selected-function page API currently bounds returned rows and bytes approximately by the fixed 128-row cap, but does not yet bound the cold-restored function body itself. This remains an explicit plan limitation and cannot be described as a complete persistent graph-page implementation.

### Validation

- `git diff --check`: passed; only repository LF-to-CRLF notices for already edited files.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: passed, 7/7 registered CTest entries, 4.91 seconds CTest time. Build and test target regeneration took about 79 seconds wall clock and recompiled dependent RPC modules.
- Direct executable `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: passed, 1/1 selected test in 2.31 seconds (4.15 seconds including environment setup).
- The one unrelated existing `C4834` warning remains in `backend_service_search_tests.cppm`; no new compiler warnings were emitted for the changed program-analysis test or RPC service.
- Stress tests remained disabled. No full backend, PSM semantic, frontend, or scale/resource gate was run.

### Performance and Process Reflection

- This progress slice ran for about 5 minutes wall-clock from its first commentary update. Investigation and implementation took roughly 2 minutes; the RPC compile/link and filtered CTest command took about 79 seconds; the direct test and diff check took about 5 seconds. One build command returned a live session at the command runner's 30-second boundary and required two continuation reads to obtain its final result.
- The initial focused RPC command was appropriate because this change adds only a backend wire route and modifies its existing integration fixture; the direct GoogleTest run confirmed the CTest filter actually selected and executed the new assertions.
- No agent delegation, worktree contention, or duplicate work occurred. One avoidable test API mismatch was fixed before the successful build. C++ module dependency regeneration remains the main feedback cost.

### Final Outcome

- The backend now has a bounded, generation-pinned function-local graph section page suitable for a future viewer adapter; focused RPC validation passes.
- This is one additional integration slice, not plan completion. Durable graph page storage, lazy interprocedural value-flow RPC, PSM indexed query service, source-manifest/CAS, retention and GC, frontend visualization, P2 memory closure, and full semantic/scale acceptance gates remain open.


## Progress Update — 2026-11-14 02:03 UTC

### Execution Timeline

- 2026-11-14 01:49-02:03 UTC: added the project-scoped transparent value-flow page route on top of the existing Global DFG pager, a bounded wire cursor carrying its generation/root pin, forward/backward range input, structured transition/frontier serialization, and an end-to-end telemetry assertion. Expanded graph-section rows with named value kinds, def-use uses, register-composition facts, CFG transfer/case metadata, and memory-space/base facts.

### Implementation Details

- Added global_dfg_value_flow_page to ProjectSession and ProjectFacade. It calls the same session-owned IGlobalDataFlowService::value_flow_page; it does not duplicate traversal semantics.
- programAnalysis/dfg/valueFlowPage validates that the root function is built in the current active generation, accepts a persistent value ID plus optional half-open bit ranges, and returns canonical node references, exact/computed/unresolved mappings, opcode witnesses, guards, call chains, and structured frontiers. Its cursor carries the immutable generation/root wrapper and the service-owned continuation tokens as decimal strings, avoiding JSON integer precision loss.
- Requests cap result rows at 256 and state expansions at 512; both function-section and value-flow responses are capped at 1 MiB serialized JSON. The RPC span includes the selected direction, row/frontier/work counts, target snapshot version and serialized bytes; the integration test asserts calls reach global_dfg.query.value_flow_page.
- Updated the API contract and RPC README with wire behavior and remaining limitations.

### Problems and Resolutions

- RPC cursor continuation initially defaulted omitted direction to forward, which would reject a backward continuation. Continuation now infers the original direction from its validated cursor when the caller omits direction, and rejects an explicit mismatch.
- Graph value kind initially exposed only the enum's numeric representation. Changed the endpoint to stable readable names and included the value's ordered reverse uses, register-composition rule and call-site identity for UI navigation.
- CMake repeatedly reported existing analyzer BMI location disagreement diagnostics during test dyndep generation; it continued and all targets linked. The only compiler warning remains an unrelated C4834 in the search integration test.

### Validation

- git diff --check: passed, with only existing LF-to-CRLF normalization notices.
- First added graph-section paging build and test passed: .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration (7/7 CTest entries, 4.91 s CTest; ~79 s build wall time); direct GoogleTest selected scenario passed (1/1; 2.31 s).
- After value-flow RPC, serialization, telemetry and test changes, the same focused build/test passed (7/7 CTest entries, 4.71 s CTest; incremental build and dependency regeneration took about 91 s wall time).
- Direct executable after the final build passed the selected integration test (1/1; 2.26 s selected test, 4.37 s including fixture setup).
- Stress tests remained disabled. The full backend suite, PSM semantic gates, frontend tests, and scale/resource gates have not been run.

### Performance and Process Reflection

- This slice took approximately 14 minutes wall time, with around 4 minutes in two RPC build/test cycles and roughly 1 minute running the direct integration check; the remaining time was spent tracing the Global DFG cursor/policy contract, wiring the facade, and shaping bounded JSON DTOs.
- Two full dependency builds were necessary: the first after adding the cross-module session/facade API rebuilt 106 targets and took about 122 seconds; the next focused incremental build took about 18 seconds. No failed build or test occurred in this slice.
- The test explicitly checks telemetry ownership, forward and backward query directions, section continuation, typed rows and bounded cursors. It does not prove a multi-function call transition was found in the sampled imported binary; canonical Global DFG integration tests remain the separate semantic oracle for that behavior.
- No agent delegation, worktree contention, rebase, or duplicated changes occurred.

### Final Outcome

- Runtime now exposes a bounded function-section viewer contract and pages from the existing transparent value-flow engine. This is a meaningful query/API layer, with exact/computed/unresolved semantics retained.
- Overall plan remains incomplete: durable per-section DFG page codec, cross-restart target overlays and cursors, actual interprocedural cold traversal acceptance, indexed persistent PSM facts/groups/fields, whole-build P2 memory closure, source-scoped CAS, retention/GC, frontend visualization, complete semantic suite, and scale gates remain to be implemented and verified.


## Progress Update — 2026-11-14 02:46 UTC

- Extended the frontend integration with an initial Global DFG Explorer using generation-pinned, bounded RPC pages. It renders local operations, SSA values and storage ranges, CFG blocks/edges, memory effects, and call boundaries; it also exposes backward/forward transparent bit-range traversal and bounded continuation.
- Added shared transport guards for the new RPC envelopes and host-side read-only method classification. The UI correlates each action with the existing extension-host operation root so the backend's nested RPC spans remain attributable.
- Frontend focused validation before the latest telemetry wrapper: `pnpm typecheck` passed; Webview focused tests passed 4/4; extension backend-client tests passed 29/29. Since the last instrumentation/UI refinements were applied after those runs, these checks must be repeated before treating the frontend slice as validated.
- Remaining frontend gaps include a PSM inspector and broader multi-function graph navigation. The integrated `dev:extension:analysis` build/launch and complete frontend unit suite are still pending.
## Progress Update - 2026-11-14 04:26 UTC

### Execution Timeline

- 2026-11-14 03:25-03:27 UTC: retried the focused runtime RPC build after closing this worktree's analysis-profile backend process. The first attempt stopped while compiling an RPC integration translation unit with MSVC C1083 (Permission denied on a generated object); the retry regenerated the Ninja graph and completed.
- 2026-11-14 03:27 UTC: directly ran the selected PSM publication/query integration test from the RPC test executable.
- 2026-11-14 03:30-04:26 UTC: ran backend/frontend acceptance checks and investigated repeated Webview Vitest worker RPC timeouts.

### Implementation Details

- The PSM query-index materializer now publishes the bounded function-group and field-evidence tables from the sealed snapshot. RPC exposes function-scoped group pages and group-scoped field pages, with explicit generation IDs, row caps, serialized-response caps, decoded bit mappings, and OTel spans. The paired Webview includes a function-first Program Semantics inspector for these pages.
- The integration test exercises the PSM group route and, when rows are present, a field page; it checks the query span. Runtime RPC API/module documentation records the bounded read contract.

### Problems and Resolutions

- The first focused RPC build failed with C1083 while writing a compiler-generated object file. ACL inspection found normal inherited permissions and no active build process; the immediate retry succeeded, so no source or permissions change was made.
- Full Webview runs execute every test successfully but repeatedly report two Vitest internal onTaskUpdate RPC timeouts after completion. The test files and individual cases report 471/471 passed. A threads-pool experiment was interrupted after prolonged concurrent load and showed progress markers without a complete result; it is not treated as validation. Process inspection found separate Vitest jobs running from C:/RE/re-vscode, outside this paired worktree; they may have contributed to contention, but causation is unconfirmed.

### Validation

- ./build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput: passed after one failed C1083 attempt; 7/7 registered CTest entries passed (CTest total 7.37 s; build command returned after about 30 s).
- build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput: passed, 1/1 selected test; 5.649 s test time, 7.657 s including fixture setup.
- pnpm typecheck: passed for contracts, Webview, and extension (16.21 s).
- pnpm --filter recode-vscode test: passed, 269/269 extension tests and 21/21 observability tests (about 67 s total).
- pnpm test:unit: all 471 Webview tests across 45 files passed, but command exited nonzero with two Vitest internal Timeout calling onTaskUpdate errors (354.11 s total). Repeating the Webview suite with dot reporter produced the same 471 passes and two internal errors (344.82 s). Therefore the full frontend test command is not yet a clean pass.
- A Webview threads-pool full-suite experiment was interrupted after prolonged execution; it is recorded as an exploratory failed validation, not a product test failure.
- Stress/scale tests, backend full-suite gates, PSM semantic gates, project reopen/recovery, and representative resource measurements remain outstanding.

### Performance and Process Reflection

- This update took about 61 minutes wall-clock, including roughly 14 minutes of Webview full-suite execution, 1.5 minutes of backend RPC build/test, 1 minute of extension tests, and 16 seconds of typecheck. The rest was test-runner diagnosis and plan/code inspection.
- Each default single-worker Webview suite takes about 5.8 minutes and repeats the same internal timeout. The alternate threads experiment consumed several minutes and was stopped; it did not produce a complete result. Further full-suite retries should wait until concurrent test jobs are absent or use an isolated runner with measured resource headroom.
- No source changes were made in response to the C1083 environment error. No commits or staging changes were made.

### Final Outcome

- The runtime PSM group/field query slice builds and its selected end-to-end RPC test passes; frontend typing and extension tests pass. The full Webview suite is not clean because Vitest reports internal worker updates timing out after all cases pass.
- The overall integration plan remains active. Important remaining work includes durable per-section DFG paging, richer persisted PSM contexts/relations/proofs/tags, task fencing and restart/fault tests, source-manifest/CAS, generation pin/GC lifecycle, caller/callee UI bridge, project-open and large-scale RSS/latency evidence, and remaining mandatory semantic gates.

## Progress Update - 2026-11-14 07:28 UTC

### Execution Timeline

- 2026-11-14 04:30-07:28 UTC: investigated the source-map regression exposed by focused RPC validation, corrected its ordering/provenance rule and fixture assertion, then reran the relevant backend and DFG/PSM suites. Reviewed current body-store and graph-repository limits to select the next implementation slice.

### Implementation Details

- Updated `services/source_materialization/src/function_source_map_builder.cppm` so a comparison and its CBRANCH at the same native instruction address can establish branch-condition provenance when the comparison precedes the branch in P-code sequence. The observed High P-code for `recursive_score` maps both `INT_LESS` and `CBRANCH` to `0x14000115B`.
- Added a fallback that promotes sparse branch-coverage anchors into semantic instruction mappings only when decoded/P-code evidence establishes a branch relationship, using available condition ranges or a balanced condition expression. Removed a speculative adjacent-address heuristic after inspection showed it was not the actual case.
- Updated the `GeneratedSourceMapsResolveFunctionsAndTypes` regression to assert the actual same-address `<` and `goto` mapping. Documented the behavior in `services/source_materialization/README.md`.
- Current persistent body storage stores one canonical Low P-code input envelope per function revision as an immutable ObjectStore object plus an indexed SQLite locator. `graph_repository.cppm` restores the entire local graph through the canonical builder and only then exposes bounded RPC pages. Independently persisted graph sections and bounded cold restoration remain open and are the next implementation target.

### Problems and Resolutions

- A parallel MSVC/Ninja RPC build (`--parallel 4`) failed after about 20.8 seconds with C3474 because compiler module interface (`.ifc`) outputs for `function_source_map_builder` and `sqlite_projection_store` were written concurrently. Rebuilt with `--parallel 1`; this is a build-tool race, not a source failure.
- A direct ABI integration test launched outside `VsDevCmd.bat` failed because its child `cl.exe` could not locate MSVC's `cstddef` header (C1083). Re-running under the configured x64 developer environment passed.
- The first CTest selection reported two targets as `Not Run` because their executables had not been built: `class_recovery_query_index_spill_tests` and `class_recovery_source_node_tests`. Built both targets serially and reran them; both passed. The other three selected DFG/PSM targets had passed.
- A selected generated-source-map test originally expected the comparison and branch to have different native addresses. The actual High P-code showed the same address for both; the test and builder rule now use P-code sequence ordering for that case.

### Validation

- Serial RPC test-target build under the x64 MSVC developer environment: passed; the build took about 4 minutes due to module dependency regeneration. Existing non-fatal CMake module-location disagreement diagnostics and one unrelated C4834 warning remain.
- Six focused RPC integration tests (`GeneratedSourceMapsResolveFunctionsAndTypes`, global type overlay, cross-function rename, aggregate ABI, DFG publication, PSM publication): passed, 6/6; selected GoogleTest time 43.139 seconds.
- `ctest --test-dir build -R "^(global_dfg_tests|class_recovery_tests|class_recovery_query_index_spill_tests|class_recovery_source_node_tests|class_recovery_loader_identity_tests)$" --output-on-failure`: Global DFG, main PSM/class-recovery, and loader identity tests passed (2.78 s, 210.64 s, and 0.31 s respectively); two entries were initially `Not Run` because their executables were missing. This failed validation command is retained here.
- Built `class_recovery_query_index_spill_tests` and `class_recovery_source_node_tests` serially (16.7 s), then reran the missing selection: passed 2/2 in 0.61 seconds. Together with the first run, all five selected DFG/PSM executables passed.
- `source_materialization_tests` passed twice before the final same-address adjustment; final source-map behavior was covered by the six passing RPC integration tests. Full backend, scale/resource gates, and frontend integrated launch remain unverified.

### Performance and Process Reflection

- This continuation consumed approximately 3 hours wall-clock since the previous report entry, including about 4 minutes for the serial RPC build, 43 seconds for the six-test RPC filter, 211 seconds for the main PSM suite, and 17 seconds to build the two initially missing test binaries. Remaining time went to diagnosing the incorrect source-map expectation, inspecting actual High P-code provenance, and reviewing durable graph-body restoration boundaries.
- The parallel build retry and no-environment ABI run were avoidable setup failures; serialized MSVC module builds and running compiler-dependent test fixtures inside `VsDevCmd.bat` are the reliable workflow. Building CTest targets explicitly before selecting them avoids misleading `Not Run` results.
- Validation focused on directly affected source-map and DFG/PSM paths. It does not satisfy the plan's full acceptance matrix or memory/scale requirements. No agent delegation, worktree conflict, staging, or commit occurred.

### Final Outcome

- The source-map issue and its test oracle are corrected, and the targeted RPC plus five relevant Global DFG/PSM test suites pass.
- Runtime integration remains incomplete. The graph repository still reconstructs a full function graph from a canonical Low P-code body before paging; durable page-level graph encoding, lifecycle fencing/GC, stronger PSM persistence, broader task recovery, complete UI navigation, and scale/resource validation remain outstanding.
## Progress Update - 2026-11-14 07:49 UTC

### Execution Timeline

- 2026-11-14 07:28-07:36 UTC: validated frontend TypeScript and focused DFG/PSM viewer tests, then launched the required integrated profile.
- 2026-11-14 07:36-07:45 UTC: recovered from a parallel MSVC module-output race by rerunning the integrated real-backend build serially; the extension host started successfully.
- 2026-11-14 07:45-07:49 UTC: reran the complete Webview suite to close its previous Vitest timeout concern and updated the Runtime Program Analysis README so it describes the current RPC surface and its actual paging limitations.

### Implementation Details

- Updated [runtime/program_analysis/README.md](../runtime/program_analysis/README.md) to reflect the current DFG function-section and transparent value-flow RPCs, the PSM group/field SQLite read projection, and the paired DFG/PSM inspectors. It now explicitly says graph-section paging currently restores/leases a whole function graph before slicing and that the PSM projection does not yet expose context/proof/relation/dispatch/tag/explanation query families.
- No runtime behavior changed in this validation/documentation slice.

### Problems and Resolutions

- The first integrated profile launch failed after about 27 seconds when Ninja/MSVC compiled modules in parallel and encountered a `.obj` permission error plus `.ifc` C3474 output collision. The retry set `CMAKE_BUILD_PARALLEL_LEVEL=1`; the resulting 446-step build and extension host launch succeeded.
- Vite emits a bundle-size advisory above 500 kB; it is informational, with the frontend production build completing successfully.
- The complete Webview rerun passed all cases and did not reproduce earlier worker-level timeout errors.

### Validation

- `pnpm typecheck`: passed for contracts, Webview and extension (17.2 seconds).
- Focused Webview viewer/validator tests: passed, 6/6 (18.33 seconds).
- Extension-host/observability tests: passed, 269/269 plus 21/21 (about 56 seconds).
- Full Webview suite: passed, 471/471 across 45 files in 243.64 seconds.
- Initial `pnpm run dev:extension:analysis`: failed from the known parallel MSVC `.obj`/`.ifc` race. Serial retry `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; pnpm run dev:extension:analysis` passed, built the real RPC backend, packaged the extension, prepared a fresh temporary ready fixture and launched the isolated Extension Development Host. Process inspection confirmed the generated isolated profile.
- Backend DFG/PSM and focused RPC test results are in the prior report sections; no stress or scale gate has been run here.

### Performance and Process Reflection

- Approximately 13 minutes elapsed for this continuation: about 8 minutes for the successful serial backend/profile build and launch, 243.64 seconds for the full Webview suite, and roughly 90 seconds for focused frontend validation. The parallel build retry cost about 27 seconds before failing.
- Running the official full Webview suite alone provided a clean exit without another pool experiment. Serial MSVC compilation remains the reliable choice in this worktree because of the generated module artifact race.
- No agent delegation, worktree conflict, rebase, staging, or commit occurred.

### Final Outcome

- Frontend typecheck and all current Webview, extension-host, and observability unit tests pass; the integrated analysis profile launches successfully. The Runtime Program Analysis README now matches delivered endpoints and states the cold-restore limitation honestly.
- Overall plan completion is still blocked by major unimplemented gates: durable per-section graph storage/cold bounded restoration, richer PSM persistent query families, bundle pinning and pack-safe GC, complete caller/callee UI navigation, whole-program memory closure, and representative scale/resource validation.
## Progress Update - 2026-11-14 08:05 UTC

### Execution Timeline

- 2026-11-14 07:50-08:05 UTC: extended the Global DFG viewer navigation, verified it with focused and full Webview checks, then relaunched the paired ready-mode analysis profile.

### Implementation Details

- The Global DFG viewer can open a reached function in a linked companion pane while retaining the caller graph and traversal. The companion is pinned to the traversal's DFG generation and refuses to load if the active generation changed before the companion query began.
- Added UI coverage for the two-pane caller/callee view and generation mismatch, and documented the behavior in the paired Webview README.

### Problems and Resolutions

- The first focused validation exposed malformed JSX after adding a conditional panel; wrapped the traversal area and linked-function list in a single flex column.
- Follow-up focused assertions initially expected a cross-function node to render twice and later matched an accent-sensitive concatenated label. Assertions were changed to verify the stable node text and the existence of two viewer panes. A separate assertion also initially matched both the viewer title and traversal label; it now handles both matches.
- `git diff --check` in this worktree first reported one extra blank line at EOF in `runtime/project/project_session.cppm`. Removed only that final duplicate CRLF; the check now passes. Git still emits existing LF-to-CRLF advisory warnings for three modified C++/plan files.

### Validation

- `pnpm typecheck`: passed for contracts, Webview, and extension after the latest viewer changes (about 11 seconds).
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/GlobalDfgViewer.test.tsx`: passed, 2 tests (1.46 seconds).
- `pnpm --filter @recode/webview test`: passed, 45 files / 472 tests (226.21 seconds).
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; pnpm run dev:extension:analysis`: passed; frontend and extension compiled, the backend artifact was reused because C++ sources were unchanged, packaging completed, and the isolated ready-mode Extension Development Host launched (9.63 seconds).
- `git diff --check` passed in both worktrees after the EOF cleanup. No staging or commit was performed. C: had approximately 840 MB free after validation, so subsequent large builds/tests must account for the reduced disk headroom.
- No backend source behavior changed in this slice; backend focused suites remain as recorded in the prior update. Stress/scale and full runtime acceptance gates remain outstanding.

### Performance and Process Reflection

- This continuation took about 15 minutes wall-clock. The full Webview suite took 226.21 seconds; the integrated profile build/launch took 9.63 seconds because the unchanged backend was reused; typecheck took about 11 seconds and the focused viewer test took 1.46 seconds.
- Fast feedback caught one JSX syntax error and three over-specific UI assertions before the full suite. The full suite was run once after the final UI changes. There were no worktree conflicts, rebases, agent delegation, or duplicated builds.

### Final Outcome

- The linked-function UI now preserves caller context and generation identity, and its full Webview suite and required analysis-profile launch pass. This completes only the frontend navigation slice; durable per-section DFG pages, richer persistent PSM query families, safe bundle pin/GC, whole-build memory closure, and large-scale acceptance remain incomplete.
## Progress Update - 2026-11-14 08:41 UTC

### Execution Timeline

- 2026-11-14 08:05-08:41 UTC: reran Global DFG and Class Recovery CMake/CTest workflows in shared snapshot `verify` mode, followed by focused runtime catalog/task and RPC tests.
- Global DFG verify completed after a 42-step serial target build; its registered suite passed 1/1 (CTest: 1.61 seconds; command wall time about 114 seconds including rebuild).
- Class Recovery verify completed after a 131-step serial dependency/test build; both registered CTest targets passed (2/2). `class_recovery_tests` took 208.41 seconds and loader-identity took 0.35 seconds; total test time was 208.44 seconds and end-to-end command time was about 9 minutes 15 seconds.
- Focused runtime RPC tests passed 2/2 (6.30 seconds). Project/catalog/body-store/graph-repository tests passed 4/4 (5.52 seconds).

### Implementation Details

- No backend behavior changed during this validation slice. The previously documented runtime API and storage implementation remain as described in [runtime/program_analysis/README.md](../runtime/program_analysis/README.md).
- Confirmed again that cold function-section reads restore a whole function graph before slicing, and that the persistent PSM query projection currently supports group and field pages only. These remain high-priority plan gaps; this validation does not claim the full integration plan is complete.

### Problems and Resolutions

- The first snapshot-verify invocation's large tool response was truncated before its completion status could be captured. Process inspection showed its build was still active; after it exited, the verify command was rerun with bounded output capture and completed successfully, so no result is inferred from the truncated attempt.
- Ninja printed `premature end of file; recovering` while reloading its state file. It recovered and completed the requested builds; no compiler or test failure followed.
- Serial module builds temporarily reduced free C: space to about 0.38 GB. It recovered to about 0.60 GB after validation. Stress tests were disabled by default in both build workflows; no scale suite was run.

### Validation

- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat global_dfg --config=RelWithDebInfo --test --snapshot-mode=verify`: passed, Global DFG target/suite 1/1.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --config=RelWithDebInfo --test --snapshot-mode=verify`: passed, registered Class Recovery targets 2/2; stress tests excluded by the normal runner.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration:BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: passed 2/2.
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration:ProgramAnalysisCatalog.*:ProgramAnalysisObjectBodyStore.*:ProgramAnalysisGraphRepository.*`: passed 4/4.
- `git diff --check` passed in both backend and frontend worktrees (backend emitted only existing LF-to-CRLF advisory messages).
- A prior `ctest -N -R "GlobalDfg|ClassRecovery|ProgramAnalysis|RuntimeProject|RuntimeRpc"` found no matching registered tests; the targeted `build.bat` workflows and direct GoogleTest executables above were used instead.

### Performance and Process Reflection

- This validation continuation lasted about 36 minutes wall-clock. The Global DFG serial build/verify took about 114 seconds. The Class Recovery build plus tests took about 9 minutes 15 seconds, including the 208.44-second suite execution. Focused project and RPC tests took 5.52 and 6.30 seconds respectively; diff checks and disk inspection were under one second each.
- An initial Global DFG output capture was unusable because of response truncation, so the bounded-output verification was run again. Ninja's recovered state led it to re-evaluate/rebuild the selected dependency graph; builds were kept serial because the MSVC module pipeline has previously collided under parallel compilation.
- No source/test failure, staging, commit, agent delegation, worktree conflict, or rebase occurred. Stress/scale certification and large-project memory/latency measurements were intentionally not run in this focused validation slice.

### Final Outcome

- The latest Global DFG, Class Recovery, project persistence, and runtime RPC checks pass in snapshot-verify/current normal-test modes. The previously implemented analysis profile remains launched and its frontend checks are recorded in the paired frontend report.
- The overall task remains active and incomplete. The most material open plan gates are durable per-section DFG storage and bounded cold graph reads, richer typed PSM persistence/query families, bundle pinning and pack-aware reclamation, full-depth caller/callee navigation, PSM whole-build memory closure, and representative scale/resource validation.## Progress Update - 2026-11-14 09:57 UTC

### Execution Timeline

- 2026-11-14 08:41-09:57 UTC: persisted outgoing PSM object-group relationships, connected the bounded relation page through the project facade/RPC/frontend, added SQL-plan assertions for all PSM index pages, and reran focused backend/frontend validation.
- The project catalog CTest target passed 1/1 with the Google Test filter selecting the catalog publication/page test; CTest reported 42.50 seconds.
- The focused RPC executable passed the DFG-only publication and DFG-then-PSM publication cases, 2/2 in 6.01 seconds.
- The paired frontend full suite passed 472/472 Webview tests and 269/269 extension plus 21/21 observability tests.
- The required integrated analysis profile launched successfully after a serial backend rebuild.

### Implementation Details

- Added durable directed object-group relation rows, generation completion counts, bounded keyset reads and a programSemantics/groupRelations RPC with request validation, response limits, spans and attributes. The PSM materializer sorts/deduplicates outgoing relation IDs and rejects self-links, missing group IDs, cancellation and count overflow.
- The Program Semantics inspector requests relation pages alongside field pages and displays their target group IDs as navigable group selections.
- Removed duplicate secondary indexes for the function-to-group and field tables: their WITHOUT ROWID primary keys already match the page filter/order prefixes. New databases rely on those primary keys. As required for development-stage projection changes, older project projections must be recreated; no migration was added.
- Added EXPLAIN QUERY PLAN checks for group memberships, fields and relations. Each must use the corresponding primary-key search, and the test rejects a scan of the fact table.
- Updated runtime/program_analysis/README.md, RPC API documentation and the paired Webview README.

### Problems and Resolutions

- The RPC build wrapper started all registered CTest RPC shards despite the requested Google Test filter. The shards created many temporary project copies and reduced free C: space to under 30 MiB while using approximately 2.4 GiB of aggregate process working set. I terminated only that task-owned CTest process tree and removed only its PID/time-matched test temp directories; free space recovered to about 485 MiB. This interrupted suite has no pass/fail result. The two intended RPC tests were then run directly and passed.
- The first frontend integrated build failed after about 30 seconds with MSVC output permission/C3474 module artifact errors under parallel compilation. A serial retry with CMAKE_BUILD_PARALLEL_LEVEL=1 completed the 448-step backend build and opened the ready-mode Extension Development Host successfully.
- A direct CMake target request briefly reported unknown target because the integrated launch had configured BUILD_TESTING=0. The normal project test wrapper re-enabled tests, rebuilt the filtered target and passed.
- Ninja reported a premature end-of-file recovery during reconfiguration; it recovered and completed. Vite also emitted its non-fatal large-bundle advisory.

### Validation

- Focused RPC: the executable filtered to BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration and BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput passed 2/2 (6.01 seconds).
- Project/catalog: CMAKE_BUILD_PARALLEL_LEVEL=1 with build.bat project --config=RelWithDebInfo --test --snapshot-mode=verify --gtest_filter=ProgramAnalysisCatalog.FencedStagingRecoveryAtomicPublicationAndKeysetPages passed CTest 1/1 (42.50 seconds). The Google Test case includes all three EXPLAIN assertions.
- Frontend: pnpm typecheck passed (10.38 seconds); focused relation viewer/validator tests passed 5/5 (3.85 seconds); full Webview suite passed 45 files / 472 tests in 252.86 seconds; pnpm --filter recode-vscode test passed 269 extension tests and 21 observability tests (about 51 seconds).
- Integrated UI: CMAKE_BUILD_PARALLEL_LEVEL=1 with pnpm run dev:extension:analysis passed, rebuilt the real backend, packaged the extension and launched a ready-mode Extension Development Host.
- git diff --check passed in both worktrees. Stress and large-scale acceptance tests remain unrun.

### Performance and Process Reflection

- This continuation covered about 76 minutes wall-clock. The main costs were the serialized C++ module rebuilds (about 8 minutes for the integrated profile and about 5 minutes for the filtered project target), the 252.86-second full Webview run, and roughly 51 seconds for extension-host tests. Focused RPC tests took about 6 seconds.
- The broad CTest invocation was an avoidable mistake: the requested gtest filter did not keep CTest from starting every RPC shard. I stopped it before disk exhaustion, recovered its generated temp projects, and switched to direct Google Test execution for the two RPC cases. Future focused RPC checks should invoke the test executable directly unless the CTest shard selection is verified first.
- Switching BUILD_TESTING off for the integrated runtime build and back on for project tests forced extra dependency graph/BMI work. Serial module compilation avoided the parallel output race. No agent delegation, worktree conflict, rebase, staging or commit occurred. C: ended with about 334 MiB free.

### Final Outcome

- Directed PSM relations now persist and appear in the inspector, and the three existing PSM page paths have query-plan regression coverage with redundant indexes removed for fresh projections.
- Overall integration is still incomplete. Durable section-level DFG storage and bounded cold reads, context/proof/dispatch/tag/explanation PSM queries, ObjectStore pack-safe GC and reader pins, complete whole-build memory closure, crash/fault coverage, and representative scale/resource gates remain open. The goal stays active.

## Progress Update - 2026-11-14 12:55 UTC

### Execution Timeline

- 2026-11-14 12:52-12:55 UTC (approx.): added a cold-restored interprocedural value-flow integration test, ran it once, traced its exception to malformed JSON null encoding in DFG section pages, and fixed the codec plus a regression assertion.
- The serial Ninja target build completed successfully (86 steps; about 2 minutes 20 seconds observed across this continuation). The new test then ran for 8.2 seconds and failed while decoding a call-boundary row.

### Implementation Details

- Added `ProgramAnalysisRpcValueFlowCrossesColdRestoredCallBoundary` to [runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm). It discovers an actual built caller/callee pair and argument from persisted pages, closes and reopens the project, then requests bounded forward value flow and checks that the cold-restored traversal crosses the call boundary with repository/traversal spans.
- The first run exposed `directTarget: [null]` for call boundaries with no direct target. `nlohmann::json{nullptr}` invokes initializer-list construction here, yielding a one-element array rather than JSON null. Replaced all such null alternatives in [runtime/program_analysis/graph_page_codec.cppm](../runtime/program_analysis/graph_page_codec.cppm) with explicit `Json(nullptr)` construction. The integration test now validates that a present direct target is an integer and an absent one is actual JSON null before accessing it.

### Problems and Resolutions

- The initial new-test run failed with `bad variant access` while decoding an unknown-target call row. The serialized row showed `directTarget` as `[null]`; the root cause was the initializer-list overload described above. The codec and regression assertion are fixed, but the focused test must be rerun before this issue is considered resolved.
- Ninja recovered a truncated state file and consequently rebuilt a broad dependency set. Compilation was kept serial after an earlier parallel MSVC C++ module build collided on an IFC output. No source compile error occurred in this serial build.

### Validation

- `cmd /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && ninja -C "C:\RE\wt\worker-20261113-new\re\build" -j1 "runtime/rpc/tests/recode_runtime_rpc_tests.exe"'`: passed, 86 Ninja steps.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowCrossesColdRestoredCallBoundary`: failed once in 8.2 seconds before the codec fix, as described above. It has not yet been rerun against the fix.
- `git diff --check` and the post-fix focused run remain pending.

### Performance and Process Reflection

- This continuation's observed validation time so far is about 2 minutes 30 seconds: approximately 2 minutes 20 seconds for a serial 86-step Ninja build and 8.2 seconds for the failing focused test, plus short source inspection/patching. The test ran once; the executable build ran once. The broad rebuild was caused by Ninja state recovery, not by the changed sources. No agent delegation, worktree conflict, rebase, staging or commit occurred.
- A focused RPC integration test was used because the defect is in the durable page JSON boundary and call traversal. Serial module compilation was necessary to avoid known MSVC IFC write collisions.

### Final Outcome

- Fixed malformed JSON null representation for every nullable DFG page field and added direct-target contract validation to the cold-restored call traversal test.
- The new test is not yet validated after the fix. The larger runtime integration goal remains active with the open plan gates recorded above.
## Progress Update - 2026-11-14 13:29 UTC

### Execution Timeline

- 2026-11-14 12:52-13:29 UTC (about 37 minutes wall-clock): investigated and fixed the DFG page JSON scalar/null encoding defect; added and refined the RPC value-flow persistence test; reran focused RPC/project validation and final diff checks.
- Serial Ninja builds: an 86-step build completed in about 2 minutes 20 seconds; a 141-step dependency rebuild took about 5 minutes; a 95-step rebuild after the final codec changes took about 7 minutes; four incremental 5-step builds took roughly 7-26 seconds each. Ninja printed CMake dyndep module-location errors for two analyzer modules on these builds, but each build returned exit code 0 and linked the test target.
- Focused test iterations: the original call-boundary assumption failed, then the traversal test had two expected setup/argument failures; after narrowing the test to the actual fixture and waiting for a current generation, the focused test passed. The final three-test RPC filter passed 3/3 in 22.3 seconds; the durable project generation test passed 1/1 in 17.5 seconds.

### Implementation Details

- Corrected every scalar optional construction in [runtime/program_analysis/graph_page_codec.cppm](../runtime/program_analysis/graph_page_codec.cppm). `nlohmann::json{nullptr}` produced `[null]`, and brace construction with an optional string or integer produced one-element arrays. The codec now uses `Json(nullptr)` for null and `Json(value)` for scalar values. Object initializers remain object initializers.
- Added [runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm), including `ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen`. The test inspects bounded first pages for built functions and validates nullable target, CFG-edge, value, and memory-access fields; it reopens the project, waits for a generation current at the reopened source revision, and runs forward value-flow through the runtime RPC. It also checks the generation-pinned repository and canonical Global DFG traversal spans.
- A temporary `nlohmann::json` probe verified output for brace versus parenthesis construction: `[null]`, `["target"]`, `[42]`, and `null` respectively. Its source, executable, and object were removed after the probe.

### Problems and Resolutions

- The first interprocedural test variant assumed the existing real binary fixture had a resolved direct call to a built callee. The fixture produced 99 call-boundary rows but zero integer `directTarget` fields, so no matching caller/callee pair exists in this fixture. The test no longer claims to verify crossing that boundary; it covers persisted call-target field types and a value-flow request on a published generation after reopen. Runtime cross-function traversal still needs a dedicated runtime fixture with resolvable direct calls before that specific acceptance claim can be made.
- A test run after the first reopen saw a stale generation because project loading advanced the source revision. The test now waits for a completed attempt with `freshness=current` before issuing the query. A second reopen was deliberately removed: the current project open path advances revisions again, so it cannot provide a clean cold-cache/current-generation check in this fixture.
- One test iteration exceeded the public `workItems` maximum (1024 versus the allowed 512); the request now uses 512.
- A short compiler probe first used an incorrect nlohmann include path, then invoked `cl` outside the Visual Studio developer environment. Both attempts failed before compilation (<1 second each); using the repository's `build/vcpkg_installed` include directory and `VsDevCmd.bat` succeeded in 3.6 seconds.
- The incremental Ninja dependency scan repeatedly emitted CMake's `Disagreement of the location` errors for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` modules. Ninja nevertheless continued, compiled and linked successfully, and returned exit code 0. This tooling/configuration diagnostic remains unexplained and should be cleaned up separately if it recurs in routine builds.

### Validation

- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration:BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen:BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: passed 3/3 (22.3 seconds) against the final rebuilt RPC test executable.
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration`: passed 1/1 (17.5 seconds).
- The final incremental RPC test target build passed and linked successfully. Ninja printed the analyzer-module dyndep diagnostics noted above.
- `git diff --check`: passed; output contains only existing LF-to-CRLF advisory messages.
- `rg -n 'Json\\{nullptr\\}|Json\\{\\*|Json\\{core::format_address' runtime/program_analysis/graph_page_codec.cppm`: returned no matches (expected).
- A full backend suite, frontend suite, optional stress suite, crash/fault suite, and large-binary scale certification were not run in this continuation.

### Performance and Process Reflection

- Total wall-clock time was approximately 37 minutes. Editing/investigation and the small JSON probe took about 8 minutes; serial compilation/linking took about 15 minutes cumulatively, mostly because C++ module dependencies were re-evaluated; focused tests took about 2 minutes total; the remaining time was command wait/observation and validation overhead. Individual durations are estimates from command outputs and monotonic tool waits.
- The RPC suite was run as a focused three-test filter, not as the full target, because the defect was isolated to persisted graph-page JSON and runtime traversal. The project suite was limited to the durable DFG lifecycle case. Earlier failed variants were retained in the timeline rather than hidden.
- The first test design overreached the actual binary fixture's call-target coverage; collecting explicit counts (99 boundaries, zero resolved direct targets) prevented a false claim and led to a narrower, valid persistence/traversal test. A purpose-built multi-function Low P-code runtime fixture would be the right next validation improvement.
- Ninja's broad module rebuilds and recurring dyndep diagnostics cost the most time. A narrower test library or a target-specific module dependency build would improve iteration speed; serial execution remains necessary to avoid MSVC IFC output collisions. No agent delegation, worktree conflict, rebase, staging, or commit occurred.

### Final Outcome

- Malformed null and scalar optional DFG page fields are fixed, and focused project/RPC tests pass. The new runtime test covers generation persistence after reopen and bounded value-flow through the RPC.
- This does **not** complete the overall integration plan. A runtime fixture that proves cross-function cold traversal, richer PSM query families, ObjectStore reachability/pins and pack-aware GC, whole-build memory closure, crash recovery, and representative scale/resource certification remain open. The task goal stays active.
## Progress Update - 2026-11-14 14:42 UTC

### Execution Timeline

- 2026-11-14 13:36-14:42 UTC (about 66 minutes): designed and implemented exact-revision cold graph restoration for generation-pinned runtime access, added a persisted two-function interprocedural test, traced and fixed source-revision bookkeeping, rebuilt the runtime project target, and reran focused tests.
- The first runtime test compile/build completed in about 41 seconds, but its first run failed in 0.2 seconds: the fixture initially compared source revision against graph revision and the graph repository rebuilt at a newly allocated revision. The diagnosis identified two separate revision identities and exact restore was added.
- First full dependency rebuild after the core interface edit ran about 5 minutes before a compile error. The compile error was an invalid assumption that `IGlobalDfgFunctionBodyStore` has a latest-record query; it does not. Replaced that with a service-owned, body-free source-revision map paired atomically with each persisted locator. The next serial rebuild took about 4 minutes and completed successfully. Final test-only incremental rebuild took 7.8 seconds.

### Implementation Details

- Added `IGlobalDataFlowService::restore_function_at_revision` in [core/contracts/global_dfg.cppm](../core/contracts/global_dfg.cppm). Runtime passes the persisted graph revision and original source-body revision separately.
- Refactored the canonical service publication path in [services/global_dfg/src/global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) so ordinary `build_function` still allocates a new graph revision while exact restoration keeps the immutable generation's graph revision and advances the allocator beyond it. Conflicting already-installed revisions are rejected.
- Added compact source-body revision metadata beside the function body locator. Single builds, batches, dependent graph rebuilds, deletion, and portable-snapshot replacement now keep the locator/revision pair coherent. This avoids conflating the graph revision used in stable node IDs with the caller-owned source revision.
- Updated [runtime/program_analysis/object_body_store.cppm](../runtime/program_analysis/object_body_store.cppm) to restore through the exact-revision operation. Updated module/service documentation to record the behavior.
- Added `ProgramAnalysisGraphRepository.ForwardSliceCrossesColdRestoredCallerAndCalleeBodies` to [runtime/program_analysis/tests/object_body_store_tests.cppm](../runtime/program_analysis/tests/object_body_store_tests.cppm). It persists synthetic caller/callee Low P-code, publishes both as one generation, creates a fresh zero-cache Global DFG service, restores the functions in reverse graph-revision order, confirms the callee operation ID survives exactly, then runs a forward slice through the caller's RCX definition into the callee and asserts call-argument provenance plus cold reload/repository spans.

### Problems and Resolutions

- An initial implementation tried to query the latest body-store revision from `IGlobalDfgFunctionBodyStore`, but that capability is intentionally not part of the storage contract. The build rejected it. The service now keeps the source revision alongside the body locator in its own existing function metadata directory and publishes/swaps them together.
- The initial cold-restore fixture revealed that normal graph construction allocated a new global graph revision. That made an older generation member fail identity validation when it was restored after a newer member. A distinct exact restore path now preserves the generation revision; ordinary source publication remains monotonic and unchanged.
- One earlier assertion incorrectly assumed original source revisions equal service-assigned graph revisions. The body store intentionally persists both values separately; the test was corrected to validate each identity against its own source.

### Validation

- `cmd /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && ninja -C "C:\RE\wt\worker-20261113-new\re\build" -j1 "runtime/project/tests/recode_project_tests.exe"'`: passed after the exact-restore/source-revision changes (84-step dependency rebuild; about 4 minutes). The earlier rebuild failed once on the invalid body-store lookup assumption and is recorded above.
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProgramAnalysisGraphRepository.*:ProgramAnalysisObjectBodyStore.*:ProgramAnalysisCatalog.*:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration`: passed 5/5 (13.59 seconds) after the final test assertion was added.
- `git diff --check`: passed; only existing line-ending advisories were printed.
- Full Global DFG, full RPC, frontend, optional stress, crash/fault, P2 memory, and large-scale suites were not run in this continuation.

### Performance and Process Reflection

- Total wall-clock was about 66 minutes. Investigation and implementation took roughly 12 minutes; serial compilation waited about 9 minutes cumulatively across the failed and successful dependency rebuilds; focused tests took about 14 seconds before the final repeat and 13.59 seconds for the final combined filter; remaining time was command wait and validation overhead. Durations are estimated from tool execution timestamps.
- The final test command ran twice after functional implementation (first 8.12 seconds before the identity assertion, then 13.59 seconds after it); the first pre-fix test run failed once. The test executable rebuild ran twice, once broad after the contract interface changed and once incremental after strengthening the assertion.
- Serial Ninja was necessary for MSVC C++ modules. Broad dependency invalidation from a core contract change was expected; isolating exact restore behind a Global DFG service API still requires the contract module and its consumers to rebuild. No agent delegation, worktree conflict, rebase, staging, or commit occurred.

### Final Outcome

- Runtime now has a passing synthetic proof that a generation-pinned, durable caller-to-callee DFG route can be traversed after cold restoration, with stable operation identities and typed call-argument provenance.
- This closes one concrete Phase 2 runtime integration gap, not the overall plan. PSM typed query families and proof/context/dispatch/tag access, object reachability pins and pack-safe GC, complete whole-build memory bounds, crash/fault coverage, complete frontend semantics, and representative scale/resource certification remain open. The active goal remains unchanged.
## Progress Update - 2026-11-14 15:04 UTC

### Execution Timeline

- 2026-11-14 14:42-15:04 UTC (about 22 minutes): inspected the persisted PSM query index and added a generation-pinned direct group-summary RPC with keyset-paged function contributors. Added a reverse covering SQLite index and plan assertion, then rebuilt project/RPC targets and ran focused catalog, repository, task, and RPC tests.
- First serial build reached the changed RPC module and failed in about 3 minutes because `JsonValue::array()` was ambiguous between the static factory and accessor. Replaced it with the explicit `JsonValue::Array` container. The second build then completed successfully in about 6 minutes; CMake printed the existing analyzer IFC module-location disagreement but Ninja continued.

### Implementation Details

- Added `PsmGroupSummary`, `PsmGroupContributor`, and `PsmGroupSummaryPage` value records plus `ProgramAnalysisCatalog::psm_group_summary_page` in [runtime/program_analysis/analysis_catalog.cppm](../runtime/program_analysis/analysis_catalog.cppm). It returns one complete-generation group header and bounded contributor identities ordered by function key.
- Added covering index `idx_program_analysis_psm_function_group_by_group_v1` for `(psm_generation_id, group_id, function_key, function_root_count)`. The group header uses its existing `(generation, group)` primary key; contributor paging does not scan unrelated function memberships.
- Exposed the query through [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) and [runtime/api/project_facade.cppm](../runtime/api/project_facade.cppm), and added `programSemantics/group` in [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm), [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm), and [runtime/rpc/protocol/methods.cppm](../runtime/rpc/protocol/methods.cppm). The response carries generation ID, field/root/relation counts, incompleteness/layout/region flags, paged contributors, and continuation state. OTel span attributes record the pinned PSM generation, group ID, result count, continuation state, and encoded response bytes.
- Updated [runtime/rpc/API.md](../runtime/rpc/API.md) and module docs to describe the indexed access path and request bounds.
- Extended [runtime/program_analysis/tests/analysis_catalog_tests.cppm](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) with deterministic multi-page contributor checks and an `EXPLAIN QUERY PLAN` assertion for the reverse index. Extended [runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) to check the RPC payload and span.

### Problems and Resolutions

- The first compile rejected an ambiguous `JsonValue::array()` expression. The implementation now constructs a typed `JsonValue::Array` and the RPC module compiles.
- The first full dependency build reported CMake disagreement about analyzer module IFC locations, but continued through the dependency graph and linked the targets. This remains a build-system diagnostic rather than a code failure.
- A preexisting RPC integration test emits one unrelated `[[nodiscard]]` warning in `backend_service_search_tests.cppm`; it did not fail the build.

### Validation

- `ninja -C build -j1 runtime/project/tests/recode_project_tests.exe runtime/rpc/tests/recode_runtime_rpc_tests.exe` under the VS 2026 developer environment: passed after the JSON fix. The first attempt failed only on the ambiguity above.
- `build\\runtime\\project\\tests\\recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.*`: passed 1/1 (0.16 seconds).
- `build\\runtime\\project\\tests\\recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.*:ProgramAnalysisGraphRepository.*:ProgramAnalysisObjectBodyStore.*:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration`: passed 5/5 (11.0 seconds).
- `build\\runtime\\rpc\\tests\\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: passed 1/1 (9.2 seconds).
- `build\\runtime\\rpc\\tests\\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*`: passed 3/3 (13.7 seconds), including DFG-only publication, post-reopen value flow, and PSM publication/query.
- `git diff --check`: passed; output has only repository LF-to-CRLF advisory messages.
- Full backend, frontend, optional stress, failure-injection, whole-build memory, and large-binary scale suites remain unrun.

### Performance and Process Reflection

- This continuation took about 22 minutes wall-clock. Investigation/design and implementation took approximately 6 minutes; serial build/tool wait took approximately 12 minutes across one failed and one successful attempt; focused test execution took about 25 seconds; remaining time was documentation, diff checks, and process observation. Timings are estimates based on command wall times and tool waits.
- Project test filter ran twice (catalog-only once; five-test analysis/task filter once); RPC PSM test ran once alone and the three-test `ProgramAnalysisRpc*` filter ran once. The isolated PSM RPC test is included again in the final three-test pass.
- The 204-step initial rebuild was expensive because a PSM catalog/interface change invalidated numerous module consumers. Serial execution is required by the repository's MSVC IFC constraints. No agent delegation, worktree conflicts, rebases, staging, or commits occurred.

### Final Outcome

- A missing foundational PSM inspection operation is now queryable from SQLite without loading the complete semantic snapshot, with deterministic contributor pagination and an asserted indexed query plan.
- This closes only part of the planned PSM query surface. Contextual node views, rich group evidence, type/layout expansion, dispatch resolution, proof/explanation, frontiers/tags, ObjectStore pins/GC, frontend runtime binding, bounded build memory, crash recovery, and scale certification remain open; the active goal continues.
## Progress Update - 2026-11-14 15:55 UTC

### Execution Timeline

- 2026-11-14 15:04-15:55 UTC (about 51 minutes): added a durable typed-context projection for PSM branch/caller context, connected it to the RPC and PSM inspector, and added backend/catalog/frontend contract tests. Audited the local build configuration after the first focused build command could not find test targets.
- The first test executable build command failed immediately because the existing CMake cache had BUILD_TESTING=OFF; the old executables were stale artifacts and their target names were not present in the active build graph. Reconfigured the existing build with BUILD_TESTING=ON (7 seconds, dependencies already installed), confirmed the targets, and started a serial focused build of the Project and RPC test binaries. That build was still running at approximately 221/490 current RPC-related steps; the new catalog and ProjectSession modules had compiled successfully so far.
- The first new PSM Viewer test failed twice on test-query ambiguity: typed predicates appear both in the compatibility list and authoritative route list, and the function key also appears in the contributor list and context detail. Updated expectations to assert both intentionally repeated entries. Subsequent webview tests pass.

### Implementation Details

- Added PsmContextIndexRow, a SQLite context table keyed by (psm_generation_id, context_id), and a separate context-index state row to [analysis_catalog.cppm](../runtime/program_analysis/analysis_catalog.cppm). Context rows are hidden until both the context projection and the PSM query index are sealed. Index reuse now requires a complete context state; old development projections with no context projection are rebuilt from their semantic snapshot.
- PSM publication in [project_session.cppm](../runtime/project/project_session.cppm) now stores each context once with caller alternatives, conjunctive references, function-scoped stable operand anchors, typed predicate operator/certainty/width/mask, and route-local AND/OR formulas. It validates occurrence references and checks the durable row count before sealing. Numeric masks are serialized as decimal strings to avoid JavaScript precision loss.
- Added a direct lookup through the project session/facade and the generation-pinned programSemantics/context RPC route, including OTel attributes, 1 MiB response checks, and malformed stored-JSON handling. Registered the method in the RPC protocol table and documented its composite-primary-key cost.
- Added the PSM inspector's “Inspect typed context” action to [ProgramSemanticsViewer.tsx](../../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx). The UI explains route conjunctions versus caller/route alternatives and shows typed predicate anchors, evidence, masks, and widths. Added contract and extension-boundary validators plus focused frontend tests.
- No new directories or commits were created.

### Problems and Resolutions

- The build directory had tests disabled, so the initial ninja request correctly returned “unknown target.” Reconfigured only its CMake test option; no source, project database, or build output was deleted.
- New UI tests initially failed because getByText assumed guard atoms and function keys appeared once, while the UI intentionally shows both the flattened compatibility predicate list and route formula, and both contributor and predicate provenance. Assertions now verify the expected duplicate count.
- The current context projection stores one JSON row per interned context, bounded to 4 MiB per row, and the RPC response to 1 MiB. Very large single contexts can be indexed but cannot currently be fetched through this endpoint; sub-row context pagination is not implemented yet and remains a query-surface limitation.

### Validation

- cmake -S C:\RE\wt\worker-20261113-new\re -B C:\RE\wt\worker-20261113-new\re\build -DBUILD_TESTING=ON: passed (7 seconds; existing vcpkg dependencies reused).
- pnpm --filter @recode/contracts build: passed (twice, about 2 seconds each).
- pnpm --filter @recode/webview typecheck: passed; pnpm --filter recode-vscode typecheck: passed (each about 2 seconds).
- pnpm --filter @recode/webview test -- ProgramSemanticsViewer.test.tsx programAnalysisValidation.test.ts: passed 5/5 (2.40 seconds). An earlier run failed on duplicate UI text expectations and was fixed.
- pnpm --dir extension exec tsx --test tests/backendClient.test.ts: passed 30/30 (two runs, about 1.7 seconds each).
- cmake --build ... --target recode_project_tests recode_runtime_rpc_tests --parallel 1: CMake reported unknown targets because tests were disabled. ninja -C build -j1 runtime/project/tests/recode_project_tests.exe runtime/rpc/tests/recode_runtime_rpc_tests.exe likewise failed before compilation for the same reason.
- ninja -C build -j1 runtime/project/tests/recode_project_tests.exe runtime/rpc/tests/recode_runtime_rpc_tests.exe after reconfiguration: running with no compile error observed at the last poll; catalog and project-session modules compiled. Record final build and focused test results after completion.

### Performance and Process Reflection

- Wall-clock so far is about 51 minutes. Most time was spent reviewing PSM context storage contracts and implementing its durable wire path; frontend checks and fixes used about 15 seconds of command time. The C++ focused build has spent several minutes rebuilding module dependency graphs after enabling CMake tests; serial compilation is required by the current MSVC module setup.
- The first two frontend runs each exposed one incorrect unique-text assertion; both were corrected rather than suppressing the test. CMake setup reused installed dependencies and took under 10 seconds. No agent/worktree conflicts, rebases, staging, or duplicate source work occurred.
- Full end-to-end status after the build is pending. The PSM proof/dispatch/tag/explanation families, ObjectStore pins and safe physical GC, full build-memory proof, crash matrix, and scale certification remain open plan items.

### Final Outcome

- The PSM inspector can now request and display a selected field's typed guard/caller context directly from the indexed durable projection after restart, without decoding the whole PSM snapshot. Exact Boolean guard structure and stable value/operation provenance are retained in the response.
- The feature is implemented but this progress update is not overall task completion. The focused C++ build and runtime tests are in progress; remaining integration-plan phases and their acceptance gates still need work.

## Progress Addendum — 2026-11-14 16:56 UTC

### Execution Timeline

- 2026-11-14 15:55-16:56 UTC (about 61 minutes): completed the required integrated `pnpm run dev:extension:analysis` launch. Frontend contracts, webview, extension, and the production backend build succeeded; the analysis-profile VS Code Extension Development Host launched. The webview build printed its existing large-chunk advisory.
- 2026-11-14 16:10-16:56 UTC (overlapping inspection/build work): closed the source-revision publication race in the durable analysis catalog. `ProgramAnalysisCatalog` now requires the owning project ID, and DFG/PSM publication reads `projection_checkpoint.sequence` after `BEGIN IMMEDIATE` and before any active-pointer update. Since source projection writes also advance the checkpoint transactionally, they serialize against the source check and cannot commit between freshness validation and bundle activation.

### Implementation Details

- The project session now opens `ProgramAnalysisCatalog` with the stable project ID. DFG and PSM activation reject missing or mismatched projection checkpoints inside the same SQLite write transaction as generation sealing and active bundle swap.
- Added catalog tests for a changed checkpoint before DFG publication and before PSM publication. Both tests assert conflict and then restore the pinned source revision so the normal successful publication path remains covered.
- Updated `runtime/program_analysis/README.md` to document this transaction-level source CAS behavior.

### Problems and Resolutions

- A direct `cmake --build build --target recode_project_tests` attempt failed before source compilation because the direct shell did not initialize a valid MSVC standard-library include environment (`<algorithm>` was not found). The repository `build.bat` wrapper initialized the Visual Studio Developer environment and the focused target compiled successfully.
- The integrated analysis-profile launcher reconfigured the shared build with `BUILD_TESTING=OFF`, so the first direct attempt could not find the project-test target. Reconfigured tests through CMake, then used the repository wrapper for compilation and execution. Stress tests remained disabled.

### Validation

- `pnpm run dev:extension:analysis` in the frontend worktree: passed. Frontend bundles and the production backend built, and the analysis Extension Development Host launched.
- `cmake -S . -B build -DBUILD_TESTING=ON`: passed in about 6 seconds; installed dependencies were reused.
- `.\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*:ProgramAnalysisGraphRepository.*:ProgramAnalysisObjectBodyStore.*`: passed. The changed C++ modules compiled and CTest completed successfully.
- `build/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.*:ProgramAnalysisGraphRepository.*:ProgramAnalysisObjectBodyStore.*`: passed 4/4 test cases (about 0.63 seconds), including new stale-source publication checks for both products.
- `git diff --check`: passed; only existing line-ending warnings appeared.
- The full project/RPC suites and optional stress suites were not run in this slice.

### Performance and Process Reflection

- This task has been active for about 19.5 hours since its initial start. The latest implementation/validation block took about 61 minutes. The integrated profile took several minutes and rebuilt the backend; the focused project test build took about 2 minutes after CMake setup. One direct build attempt lost time to the missing compiler environment; using the repository wrapper resolved it. No worktree conflicts, rebases, or duplicated edits occurred.

### Final Outcome

- The source-revision race between freshness validation and DFG/PSM publication is closed and covered by focused tests; the integrated analysis profile launched successfully.
- This does not complete the integration plan. Remaining work includes the other PSM query families and provenance, generation pins and pack-aware reclamation, crash/recovery coverage, broader RPC/project tests, whole-build memory bounds, large-scale latency/resource evidence, and final acceptance review. No commit was made.

## Validation Addendum — 2026-11-14 17:02 UTC

- `.\build.bat project --test`: passed the complete registered project-test executable, 1/1 CTest target, in 57.56 seconds (CTest wall time 57.61 seconds). Opt-in stress tests remained disabled.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`: did not run. The integrated analysis profile left `recode-backend.exe` active; Windows denied overwriting the executable and a dependent DLL, so the build wrapper exited before RPC compilation or test execution. I kept the launched profile session open. This is an environment/process lock, not an RPC test failure.

## Progress Addendum - 2026-11-14 18:26 UTC

### Execution Timeline

- 2026-11-14 18:26 UTC: completed the PE relocation-inventory provenance path for project-backed machine data and added an explicit persisted completeness bit to the PSM data manifest (snapshot schema v58).
- The first focused Class Recovery build failed because the new test used the SHA-256 helper without importing recode.core.digest; added the missing import. The next build compiled successfully but exposed one expected-report mismatch caused by the existing no-relocation digest fast path. Refreshed that report through the shared snapshot rewrite mode, restored verify, and reran the focused suite.

### Implementation Details

- Runtime's machine-data provider now derives supported relocation facts and PE byte order from the parsed image, but only treats the inventory as exhaustive while the project memory epoch still matches that image. Unsupported relocation types, GZF/no-PE inputs, or later memory writes conservatively mark the inventory incomplete.
- Global DFG machine-data manifests and bounded reads carry relocation-inventory completeness. Class Recovery retains exact byte coverage while withholding module-relative and whole-image identities when the relocation inventory is incomplete. Pointer metadata reads also require complete relocation facts before interpreting an empty relocation result as an exact target.
- Added schema-v58 persistence for the completeness field and kept schema-v57 migration fixtures explicit. Added a Class Recovery regression test that decodes an incomplete inventory from the snapshot and verifies that no whole-image identity appears.
- Updated current-schema documentation and the runtime module README with the PE provenance and conservative fallback rules. Updated the deterministic PartialSourceDataInventoryKeepsCoverageUnknown golden report for the intended no-relocation normalized-digest representation.

### Problems and Resolutions

- Initial Class Recovery compilation failed on an omitted recode.core.digest import in the new test. Added the import; the translation unit then compiled.
- The focused verify run then failed at a semantic Markdown golden comparison because no-relocation normalized digests now reuse their exact byte digest. The machine-data coverage and identity assertions passed. Rewrote the single affected snapshot via --snapshot-mode rewrite, switched back to verify, and confirmed the focused suite passes against the refreshed snapshot.

### Validation

- .\build.bat project --test --gtest_filter=ProjectGlobalDfgMachineDataProvider.*: passed, 4/4 tests, covering relocation facts, endian propagation, incomplete inventory, and canonical digest consistency. The target build took about 95 seconds on its first rebuild.
- .\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity:ClassRecoveryIdentityTest.IncompleteRelocationInventorySuppressesModuleAndImageIdentities:ClassRecoveryIdentityTest.DerivesImageSetIdentityAcrossRelocationFormulaKinds:ClassRecoverySnapshotTest.DefaultsSchema54TypeEvidenceToWholeValue: passed after restoring verify mode; CTest passed both registered executables (focused Class Recovery tests plus loader-identity tests) in about 1.6 seconds. The rebuild caused by changing the shared snapshot-mode compile definition took about 130 seconds.
- .\build.bat class_recovery --test --snapshot-mode rewrite --gtest_filter=ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity: passed and refreshed the affected golden report. The mode switch rebuilt the affected module-based test executable in about 3 minutes.
- .\build.bat global_dfg --test --gtest_filter=GlobalDfgMachineData.*: passed the registered Global DFG test executable; the machine-data inventory contract tests passed with snapshot mode set to `verify`.
- `git diff --check`: passed after the schema, README, test, and report updates; Git printed only the repository's existing LF-to-CRLF advisory for modified text files.
- No optional scale/stress tests were enabled. The full Class Recovery suite and large-scale memory/latency acceptance gates remain open.

### Performance and Process Reflection

- The overall goal has now been active for about 21 hours. This latest relocation/schema correction took approximately 20-30 minutes of hands-on work, plus two expensive test-module rebuilds of roughly 2-3 minutes each because the shared snapshot mode changes a compile definition consumed by the test helper. A focused executable rerun after compilation took under 2 seconds. One failed build and one stale-golden verify failure were retained in this report and corrected. No worktree conflicts, rebases, or parallel-agent duplication occurred.
- The project-provider test used the narrowest target and passed. The Class Recovery check included the related snapshot migration and identity cases. Reconfiguring rewrite and then verify was necessary to use the repository-wide snapshot mechanism; no optional stress suite ran.

### Final Outcome

- PE relocation inventory uncertainty is represented in the machine-data and PSM contracts, survives durable snapshot round-trip, and blocks unsupported ASLR-stable identities. The focused provider and Class Recovery validations pass with report snapshot mode restored to verify.
- The runtime integration plan remains active and incomplete; the remaining production gates are listed above and in the plan. No commit was made.

## Validation Addendum - 2026-11-14 18:43 UTC

### Execution Timeline

- 2026-11-14 18:30-18:43 UTC (about 13 minutes): built the runtime RPC library, then built and ran the focused RPC integration target after confirming no backend process was holding the worktree executable. The build and CTest run completed without publishing artifacts to the main checkout.
- 2026-11-14 18:42 UTC: reran the two foundational machine-data test groups directly from their freshly built executables and ran `git diff --check`.

### Implementation Details

- Confirmed runtime RPC compiles with the new durable program-analysis path and program-analysis test translation unit. The test target links against the current project/catalog implementation rather than relying on the previously built frontend-profile binary.
- The shared snapshot setting is back at `RECODE_TEST_SNAPSHOT_MODE=verify`.

### Problems and Resolutions

- A direct `cmd.exe /c` attempt to seed a Visual Studio environment failed because the nested command-line quoting was parsed incorrectly. The repository `build.bat rpc_compile` wrapper supplied the required MSVC environment and compiled the RPC library without touching the published backend.
- The earlier profile-locking condition had cleared; `build.bat rpc --test` completed in the current worktree and reported its build directory as its own publication directory. No process was terminated.

### Validation

- `.\build.bat rpc_compile`: passed; compiled `recode_runtime_rpc` and its project/service dependencies.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`: passed all 7 registered CTest entries, including the 4 RPC test shards and their patch SDK companions, in 15.78 seconds of CTest time.
- `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`: passed 4/4 cases: DFG generation/status, value-flow traversal after reopen, PSM publication, and RPC metadata uniqueness.
- Direct Global DFG machine-data filter: passed 2/2 cases. Direct project machine-data-provider filter: passed 4/4 cases. Class Recovery filtered identity/snapshot filter: passed 4/4 cases (CTest also ran the loader identity executable).
- `git diff --check`: passed; only line-ending advisories appeared. Optional scale tests remain disabled.

### Performance and Process Reflection

- Cumulative goal duration is about 21 hours. This validation block took about 13 minutes. `rpc_compile` required approximately 2 minutes; building the RPC test target took several minutes because CMake rebuilt module BMI dependencies and the integration executable. Test execution itself took about 16 seconds. The two direct machine-data test filters took under 1 second total. The direct environment bootstrap attempt was discarded before affecting tracked files; no retry build was needed after using `build.bat`.
- The previous analysis-profile process lock was no longer present, so no user process was stopped. No worktree conflicts, rebases, or parallel-agent duplication occurred.

### Final Outcome

- Runtime RPC program-analysis code and the durable DFG/PSM integration tests compile and the selected RPC tests pass. The machine-data and Class Recovery identity/schema checks also pass with report snapshot verification enabled.
- This remains a progress update. The full Class Recovery suite, remaining PSM proof/dispatch/tag/explanation queries, whole-build memory bounds and measurements, restart/GC/fault matrix, and scale/latency gates are still incomplete. No commit was made.

## Validation Addendum - 2026-11-14 19:10 UTC

### Execution Timeline

- 2026-11-14 18:45-19:10 UTC (about 25 minutes): corrected schema-v58 migration fixtures, refreshed deterministic report snapshots under the repository's shared rewrite mode, restored verify mode, and completed the full Class Recovery test suite.

### Implementation Details

- Exported the existing schema-v58-to-v57 snapshot downgrade helper for test use. Legacy schema-v42/v43/v44 fixtures now first remove the v58-only relocation-inventory completeness fact and downgrade the manifest version before lowering the root schema marker. This keeps migration tests valid without weakening production rejection of impossible mixed-version snapshots.
- Regenerated the report goldens affected by the corrected no-relocation digest normalization. The complete diff audit found 12 changed report files with 46 insertions and 46 deletions; all changed report lines were inventory/source digest fields or the expected schema-v58 wording. No model identity or ruleset-version labels were introduced.

### Problems and Resolutions

- The first full Class Recovery run completed 300 tests, skipped one opt-in process-quota case, and failed 22 cases. Ten cases had stale schema-v57 string assertions after the intentional schema-v58 bump; two migration fixtures changed only the outer schema marker while retaining v58-only manifest facts; the remaining failures were deterministic report snapshot differences caused by the no-relocation digest correction.
- Updated schema assertions, fixed the legacy fixture downgrade path, and refreshed snapshots only after reviewing the complete report diff classification. The focused migration tests then passed before running the complete suite.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState:ProgramSemanticModelDependencyResume.SnapshotPreservesAndDrainsPointerDeltaWorklist`: passed both migration cases after the fixture correction; the test executable was rebuilt, then CTest completed in 0.42 seconds.
- `.\build.bat class_recovery --test --snapshot-mode rewrite`: passed both registered Class Recovery CTest targets; the main suite completed in 181.63 seconds. The rewrite updated the expected digest/schema report rows.
- `.\build.bat class_recovery --test --snapshot-mode verify`: passed both registered CTest targets; the main suite ran 323 cases across 56 suites, with 322 passed and one intentionally skipped process-quota child case, in 267.40 seconds. The loader-identity target passed in 0.59 seconds. `build/CMakeCache.txt` confirms `RECODE_TEST_SNAPSHOT_MODE=verify` afterward.
- `git diff --check`: passed before the full verify run; Git emitted existing LF-to-CRLF advisories only. Opt-in stress tests remained disabled.

### Performance and Process Reflection

- The complete Class Recovery suite takes approximately 3-4.5 minutes depending on build/load conditions; switching the shared snapshot compile definition caused a module-test rebuild before both rewrite and verify. The migration-filter executable ran in under one second once built. One initial full run was intentionally used to classify all failures; the focused rerun isolated the two invalid legacy fixtures before spending another full run on rewrite and verify. No worktree conflicts, process termination, or parallel-agent duplication occurred.

### Final Outcome

- The current schema-v58 Class Recovery tests, report snapshots, and historical migration fixtures now pass with snapshot verification enabled. The integration plan remains incomplete: durable query families, the whole-build P2 memory cap, generation pins and pack-aware GC, crash/restart recovery, full runtime/frontend acceptance, and scale evidence remain open. No commit was made.

## Validation Addendum - 2026-11-14 19:32 UTC

### Execution Timeline

- 2026-11-14 19:10-19:32 UTC (about 22 minutes): implemented the first additional PSM query family, `programSemantics/dispatch`, as a durable SQLite projection plus bounded runtime RPC; added catalog and RPC integration coverage, updated API/module documentation, and ran both focused test targets.
- 2026-11-14 19:17 UTC: began the PSM dispatch catalog/RPC implementation after reviewing the existing query-index state machine and PSM snapshot's indirect-call records.

### Implementation Details

- Added a compact dispatch table keyed by `(psm_generation_id, function_key, callsite_anchor)`. PSM build now projects each indirect-call target record in batches of at most 64, retaining the stable callsite reference, candidate function/entry identities, machine-data reads and relocation metadata, value-flow witnesses, and unresolved-residual status.
- Dispatch rows share the query-index writer fence and are removed when abandoned staging is restarted. Sealing checks the persisted dispatch row count against the model count; reads join the sealed generation index, with exact callsite and stable keyset selectors. This keeps runtime requests independent of PSM snapshot decoding.
- Added `programSemantics/dispatch` to method metadata and backend routing. The handler validates bounded selectors, parses required proof fields, limits pages to 128 records and JSON responses to 1 MiB, and records generation/function/page-size/byte-count attributes on its span.
- Added catalog coverage for pre-seal invisibility, exact selection, keyset continuation, missing anchors, invalid selectors, page limits, span emission, and the primary-key query plan. Added an RPC integration check through a published PSM generation, with an exact-anchor follow-up when the project fixture provides a dispatch fact.
- Updated the RPC API and runtime module documentation. Semantic proof DAG, semantic-tag, and full explanation query families remain unimplemented; this slice does not complete the integration plan.

### Problems and Resolutions

- The first project test build reconfigured the existing CMake tree and spent roughly 95 seconds rebuilding the project modules; the targeted catalog test then passed. No source compile failure occurred.
- The focused RPC test build recompiled the RPC C++ modules and the integration test executable (about 3 minutes). The RPC handler and test module compiled successfully, and all registered CTest companions passed.
- A direct two-test run initially exposed a protocol-coverage mismatch: the new method was registered in metadata and backend dispatch, but omitted from the explicit dispatcher list in `RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`. Added the missing method, then reran both cases successfully.
- The incremental RPC build printed CMake module-location disagreement diagnostics for two unrelated analyzer modules during dyndep regeneration, but Ninja continued, the changed test compiled and linked, and the focused CTest/direct runs passed.
- The RPC integration fixture may have no indirect-call record for its first built function, so that test validates the empty-page contract and conditionally validates exact lookup when a result exists. Positive record content and pagination are deterministically covered at the SQLite catalog layer.

### Validation

- `RECODE_TEST_SNAPSHOT_MODE` remained `verify`; optional scale/stress tests remained disabled.
- `.\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*`: passed the project test executable (CTest 1/1; target runtime 2.21 seconds). The incremental/configure/build stage took about 95 seconds.
- `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: passed all 7 registered CTest entries, including RPC shards and patch-SDK companions, in 10.30 seconds; incremental module/test build took about 3 minutes.
- The first direct combined RPC+protocol command failed after the PSM RPC case passed because the explicit method coverage array omitted the new method. After fixing it, `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` passed all 7 CTest entries in 9.58 seconds; direct execution of the same two GTest cases passed 2/2 in 8.89 seconds.
- `git diff --check -- runtime/rpc/API.md runtime/rpc/README.md`: passed. Full-task diff includes pre-existing worktree edits from earlier plan phases and was not treated as a clean-slate diff.

### Performance and Process Reflection

- This implementation/validation slice used about 27 minutes of wall time: approximately 9 minutes of hands-on inspection/editing and around 6 minutes waiting for five build/test invocations; the remainder was test planning, failure diagnosis, documentation, and report maintenance. The project validation ran once; RPC validation ran four times (the initial endpoint-only wrapper run, one failed combined direct run, one successful wrapper rerun, and one successful direct two-case rerun). The long RPC rebuild was necessary because the endpoint changed multiple C++ modules and an integration translation unit; the narrow project target validated catalog SQL separately. No agent/worktree conflicts or duplicated implementation occurred.
- Future query-family work should keep the same vertical-slice order: catalog contract and `EXPLAIN`, then facade/RPC, then one focused integration test, followed by documentation. Avoid a full backend test run until the currently open RPC/project edits settle.

### Final Outcome

- The indirect-call dispatch facts now have a durable, sealed SQLite read projection and a bounded generation-pinned RPC surface, with focused catalog and RPC validation passing.
- The program-analysis integration goal remains active and incomplete. Proof/explanation/tag queries, build-memory closure, comprehensive source/fault/restart/GC handling, frontend consumers, whole-task test suites, and large-project latency/RSS acceptance remain outstanding. No commit was made.

## Follow-up Validation Addendum - 2026-11-14 19:54 UTC

### Execution Timeline

- 2026-11-14 19:33-19:54 UTC (about 21 minutes): strengthened the dispatch RPC integration assertions for telemetry and invalid selectors, diagnosed the span-capture filter, and rebuilt the RPC test target after the shared telemetry change.

### Implementation Details

- Extended the test-only span-attribute capture allowlist to retain `recode.program_analysis.*`. Production OpenTelemetry export behavior and limits are unchanged.
- The RPC test now checks that the dispatch span retains the selected function key and serialized response byte count, and rejects a request that combines an exact callsite selector with a keyset cursor.
- Added the new RPC method to the explicit dispatcher-method coverage test after its initial mismatch failure.

### Problems and Resolutions

- The first combined direct test run passed the PSM RPC case but failed metadata coverage because the explicit direct-dispatcher list did not include the newly registered RPC method. Added the missing list entry; subsequent protocol test passed.
- The first telemetry assertion could see the RPC span name and `recode.result` but not the endpoint's PSM attributes. Root cause was the test-only `retain_captured_span_attribute` prefix allowlist, which did not include `recode.program_analysis.*`. Added the prefix and reran the full focused check successfully.
- Updating the shared telemetry module forced a broad C++ module rebuild (297 primary build steps plus 384 test/module steps). It completed successfully; existing analyzer warning output and CMake module-location diagnostics did not prevent linking or CTest.

### Validation

- Failed direct combined run before the dispatcher-list fix: PSM dispatch RPC test passed, method metadata coverage failed because one listed method was missing.
- Failed `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` before extending telemetry capture: the endpoint span was captured but the PSM attributes were excluded by the capture allowlist.
- Failed `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput` with the diagnostic attribute-key list; it confirmed only `recode.result` was retained before the prefix was enabled.
- After the fixes, `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` passed all 7 registered CTest entries in 9.21 seconds.
- Direct `runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher` passed 2/2 cases in 9.02 seconds.
- The shared telemetry and RPC source/test targets compiled successfully. `RECODE_TEST_SNAPSHOT_MODE` remains `verify`; optional stress tests remain disabled.

### Performance and Process Reflection

- This follow-up took about 21 minutes, including roughly 5 minutes of hands-on diagnosis/editing and more than 4 minutes waiting for the broad rebuild; the balance was test execution and report maintenance. The RPC validation series had eight test invocations total, with three failures (one dispatcher allowlist omission and two runs exposing the same telemetry-capture omission) before final passing wrapper and direct runs. The shared telemetry filter was a small code edit with a wide module dependency fan-out; the later rebuild was required to verify both capture behavior and endpoint tests. No worktree/agent conflicts occurred.

### Final Outcome

- Focused dispatch catalog, RPC, dispatcher metadata, request-boundary, and telemetry-attribute checks pass. The overall runtime integration goal remains open; this update does not claim plan completion or full-suite validation.

## Follow-up Validation Addendum - 2026-11-14 20:39 UTC

### Execution Timeline

- 2026-11-14 20:12-20:39 UTC (about 27 minutes): completed the field-evidence reverse-lookup slice, verified the RPC and protocol cases, reviewed the remaining plan gates, and updated this execution report.

### Implementation Details

- Added a bounded `programSemantics/fieldEvidence` reverse lookup keyed by a stable operation or content anchor. The query returns the matching field-group postings with a keyset cursor and a fixed maximum page size.
- To preserve fast project-open behavior, postings use a new independent `program_analysis_psm_field_anchor_v1` table rather than adding secondary indexes over the existing PSM field table. New PSM generations populate the postings transactionally; a separate state row marks the anchor index complete only when the PSM query index seals and the expected posting count matches.
- The stable PSM generation fingerprint was advanced to `psm-query-index-v3`. Existing generations without a sealed anchor-postings state return a typed rebuild-required error instead of silently reporting no evidence.
- Added facade, catalog, RPC metadata/dispatch, protocol validation, API documentation, telemetry and focused tests. The paired extension contract now contains typed request/result shapes and validation; extension-host dispatch checks them and does not classify this read as a write notification.
- The plan remains incomplete. The next major gates are runtime persistence/reload for actual project-derived DFG pages, remaining PSM indexed query families (node views, tags and bounded explanations), durable task/recovery/publication behavior, and frontend explorers.

### Problems and Resolutions

- The first attempt to run the updated RPC executable used an incorrect path under `runtime/rpc/tests`; located and ran the actual executable at `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe`.
- An earlier incremental build was initially blocked by the backend launched by the integrated frontend profile. The process belonged to the main checkout rather than this worktree and was left untouched. The worktree test build subsequently finished; this avoided stopping another checkout's process.
- The latest field-evidence RPC integration test now rejects a malformed composite cursor in addition to checking the successful lookup and dispatcher metadata.

### Validation

- `RECODE_TEST_SNAPSHOT_MODE=VERIFY` direct execution of `build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher`: passed 2/2 tests in 8.656 seconds.
- The worktree RPC build command completed after the field-evidence test source changed. Its live CMake process took longer than the recorded 55-second wait window; the precise total build duration was not recoverable from the detached command output.
- `git diff --check` was invoked across the broad worktree, but Git emitted line-ending normalization warnings for many pre-existing/generated report edits. The earlier focused diff check for the dispatch slice passed. The report itself was normalized to correct the historical `.build.bat` command typo.
- Available disk and `RECODE_TEST_SNAPSHOT_MODE` will be rechecked before the next broad build. Optional stress tests remain disabled by default.

### Performance and Process Reflection

- This slice took about 27 minutes wall-clock: approximately 8 minutes of investigation/editing, about 7 minutes waiting for C++ module/test compilation, and the remainder for test execution, plan review, and reporting. One focused executable run covered the changed RPC and dispatcher metadata; the broad incremental compile was needed because C++ modules and an RPC integration test changed. One command failed due to a wrong test-executable path and was corrected immediately. No repository files outside the two active worktrees were modified, and no agent/worktree conflict occurred.
- For follow-on API slices, first identify the concrete test executable path from the CMake build tree, and prefer a direct filtered GTest run after the required target has been built. This avoids losing result output through a long detached build session.

### Final Outcome

- Stable-anchor PSM field-evidence lookup, its sealed postings projection, typed frontend contract, bounded RPC surface, observability and focused validation are implemented.
- The overall integration goal remains active and incomplete; the next work proceeds against the unchecked phases and acceptance gates in `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`. No commit was made.

## Follow-up Validation Addendum - 2026-11-14 20:53 UTC

### Execution Timeline

- 2026-11-14 20:39-20:53 UTC (about 14 minutes of active implementation, plus about 3 minutes of integrated-profile build time): connected the new field-anchor query to the PSM inspector, added focused UI coverage, and rebuilt/launched the analysis profile as required for frontend changes.

### Implementation Details

- The field card now offers separate reverse lookups for its operation and content anchors. Results show matching group/field identity, read/write role, byte offset and width, certainty, and packed-bit range where present. The UI keeps a bounded local result page and requests further results only through the backend keyset cursor.
- The extension-host operation root is named `program_analysis.psm.field_evidence.operation` or `.content`; the stable anchor remains in the RPC request but is not copied into the operation name or telemetry attributes.
- Added `programSemantics/fieldEvidence` to the webview RPC result validator dispatch, so responses pass the shared runtime contract validation before React sees them. The shared contract and extension-host route were already part of the backend field-anchor slice.
- The related observation list intentionally leaves group selection in the current inspector; it exposes identities and field coordinates but does not yet open a different function's graph. Global DFG source-anchor navigation remains a separate unfinished plan gate.

### Problems and Resolutions

- The first interaction test after adding operation correlation failed because the fake API records the third `operation` argument even when it is `undefined`, while the assertion expected exactly two arguments. Updated the assertion and omitted an absent cursor property from first-page params. The focused test then passed.
- The integrated profile rebuild recompiled the 450-step C++ module graph. It completed and opened the ready analysis profile with the backend built from this paired worktree; the existing large webview chunk warning remains non-fatal.

### Validation

- `pnpm exec vitest run tests/ProgramSemanticsViewer.test.tsx tests/programAnalysisValidation.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: passed 6/6 tests after correcting the first assertion.
- `pnpm run typecheck`: passed contracts build, webview typecheck, and extension typecheck.
- `pnpm exec prettier --check webview/src/components/ProgramSemanticsViewer.tsx webview/src/lib/rpcClient.ts webview/tests/ProgramSemanticsViewer.test.tsx`: passed after formatting the modified component and test.
- `git diff --check -- webview/src/components/ProgramSemanticsViewer.tsx webview/src/lib/rpcClient.ts webview/tests/ProgramSemanticsViewer.test.tsx`: passed.
- `pnpm run dev:extension:analysis`: backend and frontend build succeeded; the VS Code Extension Development Host started for `C:\RE\wt\worker-20261113-new\re-vscode` using its ready profile.
- Available disk before the integrated build: approximately 30.7 GB free. Snapshot tests in the C++ focused runs used explicit `RECODE_TEST_SNAPSHOT_MODE=VERIFY`; optional stress runs were not enabled.

### Performance and Process Reflection

- This UI slice took roughly 17 minutes wall-clock from first edit through the integrated profile launch: about 5 minutes editing and test diagnosis, 3 minutes of focused checks, about 3 minutes waiting for the mandated 450-step backend/frontend launch build, and the remainder for review/reporting. The focused UI/validator suite ran twice (the first run exposed the assertion mismatch; the second passed). The extension typecheck ran twice. Formatting was checked once before and once after `prettier --write`. The integrated build was run once. A full frontend suite was not run because the affected component and shared validator have dedicated focused tests; the integrated profile compiled both frontend and backend.
- The full profile build is expensive for a small UI addition because changes elsewhere in the worktree invalidated much of the C++ module graph. Keep this requirement at the feature boundary, but use narrow webview tests/typechecks during iteration as done here. No inter-worktree changes or agent conflicts occurred.

### Final Outcome

- The PSM inspector now consumes the durable field-anchor reverse index and the webview validates its response at the transport boundary. Interaction, cursor paging, typechecks, formatting and the ready-profile build/launch pass.
- The overall integration plan remains active and incomplete. Typed semantic relation/proof/tag queries, source-anchor navigation across the Global DFG viewer, durable lifecycle/fault and GC gates, whole-build memory and representative scale measurements, and complete plan acceptance remain outstanding. The integrated ready profile is left running. No commit was made.

## Follow-up Validation Addendum - 2026-11-14 21:58 UTC

### Execution Timeline

- 2026-11-14 21:51-21:58 UTC (about 7 minutes wall-clock): completed the PSM node-view reverse index viewer connection, added a regression case for opaque stable function keys, updated runtime API/module documentation, and rebuilt/launched the paired analysis profile.
- The mandatory integrated profile build spent about 3 minutes 22 seconds in the 450-step native C++ rebuild, then prepared the extension package and started the real-ready VS Code Extension Development Host.

### Implementation Details

- Added a DFG-node-to-PSM-object-view navigation section in [`ProgramSemanticsViewer.tsx`](../../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx). It pins both published generation IDs, requests an indexed `programSemantics/nodeViews` page, lists matching object groups, and follows the stable `afterGroupId` cursor without fetching a whole PSM snapshot.
- Connected the selected value/operation in [`GlobalDfgViewer.tsx`](../../re-vscode/webview/src/components/GlobalDfgViewer.tsx) to that inspector through an `Inspect PSM views` action. The selected node carries its existing stable `functionKey` directly; the inspector does not split the key to reconstruct a function ID or issue a redundant identity lookup.
- Documented exact node-kind/local-ID fields, the root-occurrence-only semantics, generation sealing, keyset and row/byte bounds, and the rebuild-required case for older development generations in [`API.md`](../runtime/rpc/API.md) and [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md). Updated the catalog test index in [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md).
- Added a component regression that opens node views with an opaque key containing `@`, verifies exact key propagation into both indexed PSM requests, and proves that this path does not call `functionForId`.

### Problems and Resolutions

- A formatter check initially used frontend paths relative to the backend worktree and referenced a nonexistent validation source path. Re-ran Prettier against the actual test path, formatted it, and used correct paired-worktree paths; final formatting checks pass.
- The node-view identity initially reused the parent viewer's parsed `functionId`. This introduced unnecessary dependence on the stable-key encoding. The node view now carries its exact `functionKey` through the PSM request and validates that its DFG and PSM generations still match the currently published pair.
- The native profile rebuild emitted existing CRLF normalization warnings while CMake reconfigured, and Vite reported its existing large webview chunk warning. Both were non-fatal: the full backend linked and the ready profile started.

### Validation

- `pnpm run typecheck` from the frontend worktree: passed contracts build, webview typecheck, and extension-host typecheck (27.4 seconds).
- `pnpm exec vitest run tests/GlobalDfgViewer.test.tsx tests/ProgramSemanticsViewer.test.tsx tests/programAnalysisValidation.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: passed 3 files and 10 tests (11.44 seconds test duration).
- `pnpm --filter recode-vscode exec tsx --test tests/backendClient.test.ts tests/writeOperationNotifications.test.ts`: passed 40/40 tests (7.65 seconds).
- `pnpm exec prettier --check` on all modified frontend component, validation, and test files: passed. Focused `git diff --check` on backend API/catalog/session/RPC and frontend viewer/client/test files: passed.
- The earlier focused C++ catalog plus RPC validation under `RECODE_TEST_SNAPSHOT_MODE=VERIFY` passed the catalog coverage and the DFG→PSM publication/node-view RPC tests; the CTest wrapper reported 7/7 registered cases passed. The initial RPC run failed because the query-index fingerprint version was `v4` before activation but `v3` at snapshot publication; both sides were aligned to `v4`, and the retry passed.
- `pnpm run dev:extension:analysis`: completed its real backend/frontend build and started the ready-mode VS Code Extension Development Host for the paired worktree. Vite's large-chunk warning was informational. The profile is left running.
- Available C: drive space before the profile build was about 27.5 GB. Optional stress lanes remained disabled. No stress flag was enabled by this validation.

### Performance and Process Reflection

- This addendum covered about 7 minutes wall-clock. The UI edits and doc changes took about 2 minutes; the frontend typecheck took 27.4 seconds; focused browserless component tests took 11.44 seconds; extension client tests took 7.65 seconds; the mandated integrated profile rebuild/launch took about 3 minutes 22 seconds. One initial formatter command failed from an incorrect working directory/path and was immediately corrected. The first contract test run had previously exposed stale built shared-contract output; rebuilding `@recode/contracts` resolved it. The first node-view RPC integration attempt exposed the v3/v4 salt mismatch; the corrected retry passed.
- Validation stayed focused on the changed RPC and UI paths, then used the integrated profile to compile both frontend and backend as required for this frontend change. Full project/unit and release-scale gates have not been run by this addendum; the integration goal remains active. No worktree conflict or duplicate agent work occurred.

### Final Outcome

- DFG node selection can now open the corresponding root-indexed PSM object groups through bounded, generation-pinned RPC pages. Group field/context/frontier inspection remains in the existing PSM inspector, with the same durable query API.
- Node-view lookup, UI, docs, tests, typechecks, focused formatting, and paired analysis-profile launch passed. This completes one frontend/API navigation slice only; it does not close the broader persistence, lifecycle, GC, memory, scale, or full-plan acceptance gates. No commit was made.

## Addendum — Field-aware PSM node views and RPC/UI validation

### Task Statement

Extend the selected Global DFG node to PSM navigation so a DFG node can lead to semantic groups through both object-root occurrences and directly observed field operations/content values. Persist the new reverse postings under a versioned projection, validate the local DFG IDs through the runtime RPC path, update the frontend/API descriptions, rerun relevant frontend and backend checks, and relaunch the paired analysis profile. Stress tests remain opt-in.

### Execution Timeline

- 2026-11-14 22:18–22:37 UTC (about 19 minutes): confirmed the paired backend process was stopped without touching the main checkout, rebuilt and ran the RPC test scope, added an RPC-level field-operation/content-value lookup check, corrected its first compile error, reran RPC CTest, formatted and retested the frontend, and rebuilt/launched the integrated analysis profile.
- The initial RPC build reconfigured the test-enabled C++ module graph (343 build steps followed by 441 test-configuration steps) and took about 2 minutes 16 seconds. The updated test retry took 48.7 seconds including its CTest run. The paired profile build reconfigured and rebuilt its 450-step graph and took about 2 minutes 35 seconds.

### Implementation Details

- Expanded PSM node-view postings in [`project_session.cppm`](../runtime/project/project_session.cppm) to index each semantic object group from its root occurrences and from every field's direct operation and optional content occurrence. The composite node identity retains the DFG `nodeKind` and function-local ID, so operation and value IDs remain disjoint. A function whose only group evidence is a field endpoint receives a membership row with zero roots.
- Versioned the node-view SQLite posting/state tables to `v2` and the PSM query-index identity to `psm-query-index-v5` in [`analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) and [`project_session.cppm`](../runtime/project/project_session.cppm). Reads now require the v2 field-aware projection to be sealed; older development generations return a rebuild-required condition instead of silently serving incomplete root-only results.
- Extended the catalog tests in [`analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) to cover a field-only function membership, direct operation and content postings, duplicate suppression, and bounded reads. Extended [`backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) to follow runtime memory-access operation/value IDs through `programSemantics/nodeViews` and require field-bearing object views.
- Updated [`API.md`](../runtime/rpc/API.md), [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), and [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) to explain the expanded but intentionally bounded node-view scope and rebuild rule. Updated and formatted the paired frontend components [`ProgramSemanticsViewer.tsx`](../../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx) and [`GlobalDfgViewer.tsx`](../../re-vscode/webview/src/components/GlobalDfgViewer.tsx).

### Problems and Resolutions

- The first RPC-test edit passed a `std::string_view` directly into the project's JSON initializer, which does not implicitly construct a JSON value. The focused build failed after 23.2 seconds. The test now explicitly materializes `std::string`; its retry and RPC CTest passed.
- During test-target dyndep generation, CMake printed module-location disagreements for the PDB and Microsoft demangler module names. These diagnostics were nonfatal: the test target linked and all RPC-scope CTest cases passed. The underlying generated-module diagnostic remains for a separate build-system investigation.
- A first focused Vitest command ran from the monorepo root, where `vitest` is not installed as a root executable. It exited immediately. Re-running through `pnpm --filter @recode/webview exec` found the package-local binary and passed.
- Prettier initially reported `ProgramSemanticsViewer.tsx`; formatting it resolved the issue and the check passed.
- Earlier in this slice, the profile-only CMake configuration did not contain the project test target. Switching to the repository-supported `build.bat project --test` path enabled and passed the focused catalog test. One catalog run exposed a stale reference to the old node-view table in cleanup; removing that obsolete cleanup and updating the fixture's group membership expectations resolved it.

### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*`: passed the focused catalog CTest target after the v2 projection change; the final incremental build/test portion took about 7.6 seconds. The earlier failed attempts were caused by an absent test target and then the stale v1 cleanup query; both were corrected.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: after the test fix, all 7 CTest cases registered for the RPC build scope passed (including the RPC test executable and its shards; CTest total about 18.6 seconds). The stress lane was reported disabled by default.
- The RPC integration assertion exercised field-view resolution from both a memory-access operation ID and its content-value ID when content provenance is present.
- `pnpm run test:unit` in the paired frontend worktree completed successfully. Its final output included successful webview and extension-host suites; the command had been running across the context boundary, so its exact wall duration was not retained.
- `pnpm run typecheck`: passed (about 32 seconds).
- `pnpm --filter @recode/webview exec vitest run tests/GlobalDfgViewer.test.tsx tests/ProgramSemanticsViewer.test.tsx tests/programAnalysisValidation.test.ts --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: passed 3 files / 10 tests (37.0 seconds).
- `pnpm exec prettier --check` for the two modified viewer components and `git diff --check` for the affected backend/frontend files passed.
- `pnpm run dev:extension:analysis`: completed the paired frontend/backend build and started a ready-mode VS Code Extension Development Host. Vite's existing large-chunk warning and Git line-ending normalization notices were nonfatal.
- Free space on C: before the profile rebuild was about 29.9 GB. No optional stress flag was enabled.

### Performance and Process Reflection

- This addendum covered about 19 minutes wall-clock. Most time was spent waiting for two broad C++ module graph rebuilds (about 2 minutes 16 seconds for the RPC test-enabled build and about 2 minutes 35 seconds for the mandated integrated profile), plus the 37-second focused frontend suite. The test edit took about 2 minutes including correction. One root-level test invocation and one compile attempt failed quickly and were immediately redirected/fixed; there were no agent or worktree conflicts.
- Validation included the complete frontend unit command and typecheck, focused viewers, the project PSM catalog target, the RPC build scope, and the integrated analysis profile. Optional class-recovery stress lanes and the release-scale P2/P11/P12 gates were not run; they remain outstanding and prevent claiming plan completion.

### Final Outcome

- The PSM reverse-node index and viewer now include direct field operation and field-content occurrences in addition to object roots, with durable v2 postings and versioned generation identity. The RPC test verifies that local DFG memory IDs resolve through the runtime projection.
- The changed frontend/backend slice builds and its focused validations pass. The CMake module-location diagnostic is still present but nonfatal. This remains one integration slice: the broader plan's whole-build memory, lifecycle/GC, complete semantic projections, optional stress corpus, real-program scale, and full-suite gates are not complete. No commit was made.

## Addendum - PSM process-memory span measurements and RPC validation - 2026-11-14 22:59 UTC

### Task Statement

Add bounded process-memory observations to the runtime PSM build span, register and document a focused unit test, and validate the project and RPC integration build/test paths in the paired backend worktree. Treat the measurements as diagnostic evidence only; they do not replace a total analysis-memory admission limit or the plan's P2 scale gate.

### Execution Timeline

- 2026-11-14 22:54-22:59 UTC (about 4 minutes 30 seconds of active work): checked the in-flight RPC build, verified the project test result from the preceding build, inspected the sampler integration and P2 requirements, reran the selected RPC build/test command after its output had been truncated, and updated this report.
- The initial RPC build process was still compiling after the paired VS Code profile lock was removed. A finite wait confirmed its process exit, but the command output had been truncated by the tool. The exact command was rerun with incremental build state; it completed in 19.33 seconds, including a 10.34-second CTest run.

### Implementation Details

- Added [`process_memory_sampler.cppm`](../runtime/program_analysis/process_memory_sampler.cppm), which samples Windows backend-process working set and private commit at PSM-span start/end and every 100 ms. Sampling cadence is clamped to 10-1000 ms; telemetry keeps bounded integer counters and explicitly labels the scope as `backend_process_during_psm_stage`.
- Wired the sampler into [`project_session.cppm`](../runtime/project/project_session.cppm) after the PSM writer fence is acquired, registered the module and Windows `Psapi` dependency in [`CMakeLists.txt`](../runtime/project/CMakeLists.txt), and registered [`process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) with the runtime project test target.
- Documented the measurement boundary and test in [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`tests/README.md`](../runtime/program_analysis/tests/README.md).
- This is observability, not enforcement: the sample is process-wide, can include concurrent unrelated backend work, can miss peaks shorter than its sampling interval, and does not cap allocations. P2 remains open; this validation did not establish a representative large-program memory baseline.

### Problems and Resolutions

- The first RPC build attempt failed immediately with an access-denied error because the paired ready-mode VS Code session still had the worktree backend DLL loaded. Stopped only that task-owned worktree profile/backend; the main checkout processes were left untouched.
- The next RPC command was active while the tool output was truncated. Rather than infer its test result, waited for its process to exit and reran the exact command. The rerun completed with an explicit 7/7 CTest pass.
- The project sampler test validates span attributes and platform availability, not a hard RSS cap. This distinction is recorded in the test and module documentation; no memory-limit claim is made.

### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --gtest_filter=ProgramAnalysisProcessMemorySampler.*`: passed the focused project CTest target (1/1). The preceding build compiled and linked the sampler, test, `project_session.cppm`, and Windows `Psapi` dependency; its full native build took a little over 2 minutes.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: passed 7/7 registered CTest cases; CTest took 10.34 seconds and the full incremental command took 19.33 seconds. The selected PSM integration test completed and the stress lane remained disabled by default.
- The PSM integration assertions continue to verify that the DFG generation is published first, the PSM points to that exact generation, and function/group/node-view RPC reads use the published generation. The isolated sampler test checks the typed memory-counter attributes.
- Available C: space during the checks was approximately 28.9 GB. No commit was made, and no files were staged.

### Performance and Process Reflection

- This addendum took about 4 minutes 30 seconds of active wall time, excluding the preceding project-test build and the RPC build that was already running when this continuation began. The project test build took a little over 2 minutes; the final RPC build/test command took 19.33 seconds. One RPC command output was truncated, so the command was rerun once to obtain an authoritative visible result. The earlier DLL lock cost one failed attempt and was resolved by stopping only the paired worktree profile.
- Validation was focused because this slice adds one runtime module and one project test, while the RPC test covers the actual DFG-to-PSM publication path. A full project suite, optional stress tests, and scale measurements were not run here. No parallel agents or cross-worktree edits occurred during this slice.

### Final Outcome

- PSM build spans now expose bounded sampled process working-set/private-commit observations and the focused sampler test passes. The RPC DFG-to-PSM publication path also passes its registered test scope.
- The full plan remains active. Whole-build memory admission and P2 dense-scale measurement, generation/object/pack GC and crash lifecycle gates, remaining P11/P12 coverage, and other open plan milestones have not been completed. The sampler does not close or claim the P2 requirement.

### Addendum — Restore the explicit disabled-scale runner

#### Task Statement

Make the documented `build.bat class_recovery --test --run-disabled --gtest_filter=...` path actually execute an explicitly selected GoogleTest whose name starts with `DISABLED_`. Keep disabled scale tests excluded from ordinary runs, reject unbounded or unsupported invocations, fail if the selected filter runs no case, and run the independent Class Recovery loader/report companion checks after the direct invocation.

#### Execution Timeline

- 2026-11-15 00:40-00:48 UTC: confirmed the 200,000-function dense gate's live startup preflight and disk requirements, found that `--run-disabled` was documented but unrecognized by the current `build.bat`, restored the previously documented bounded runner behavior, and exercised its positive and negative paths.

#### Implementation Details

- Restored the `--run-disabled` parser and validation in [`build.bat`](../build.bat): it requires `--test`, an explicit `--gtest_filter`, Class Recovery mode, and no VTune profile. It runs only the selected Class Recovery test binary with `--gtest_also_run_disabled_tests` and `--gtest_fail_if_no_test_selected`, captures output in a randomized temporary path, requires a GoogleTest `[ RUN ]` marker, and then runs loader-identity and Mermaid CTest companions without rerunning the aggregate test executable.
- The regular `--include-stress-tests` configuration remains separate and opt-in; ordinary test runs still exclude configured high-cardinality cases. A specifically named `DISABLED_...` case needs the stricter `--run-disabled` route.

#### Problems and Resolutions

- The first attempted 200k command returned success but did not run the disabled case: `--run-disabled` was ignored by this checkout's `build.bat`, so only the usual CTest targets ran. Restoring the parser and direct runner fixed the false-green path.
- A Python `subprocess.run(shell=True)` negative-filter probe returned zero even though the nested build script printed its selected-test failure. Repeating the same call through explicit `cmd.exe /d /v /c "call ... & echo wrapper_exit=!errorlevel!"` exposed the true wrapper result (`wrapper_exit=1`). The command runner validation now checks the explicitly propagated batch exit code.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; build.bat class_recovery --test --run-disabled --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: the restored wrapper directly ran the selected disabled GoogleTest and the test **safely skipped at its startup resource guard**: 7,350,755,328 bytes available system commit versus its required 24 GiB. Loader identity passed (1/1, 0.02 seconds); the wrapper returned success for the expected guarded skip plus companion check. This is not a completed scale measurement or P12 pass.
- `build.bat class_recovery --test --run-disabled --snapshot-mode=VERIFY`: rejected before build/test with exit code 2 because the explicit filter is mandatory.
- `cmd.exe /d /v /c "call build.bat class_recovery --test --run-disabled --gtest_filter=NoSuch.DisabledCase --snapshot-mode=VERIFY & echo wrapper_exit=!errorlevel!"`: selected no test and confirmed `wrapper_exit=1`; companion CTest was not reached.
- The no-op command was not counted as stress-test validation. The PSM RPC admission test still passed 7/7 registered CTest entries (12.68 seconds), and the process-admission project test passed 1/1 (0.02-second test body).
- Before the guarded attempt, system telemetry reported 6,555,967,488 bytes available commit and 20.9 GiB free on C:. The actual dense-test preflight measured 7,350,755,328 available-commit bytes at startup. It exited before allocating or writing the dense fixture.

#### Performance and Process Reflection

- The runner's first-use selected-case command completed in 2.18 seconds because the test exited at its preflight and did not build the 200k graph. The missing-filter and unmatched-filter checks completed in under three seconds each. The earlier incorrect no-op also completed in 3.25 seconds but was not useful validation; inspecting its CTest target list exposed that the requested GoogleTest had never run.
- This change adds no work to default CTest. The direct test path is bounded to one explicit GoogleTest filter; it retains existing scratch capture cleanup and resource preflights.

#### Final Outcome

- The explicit disabled-test route now matches the root and Class Recovery README instructions and fails closed for absent or unmatched selections. The 200k dense gate was not performed because this process lacked its required available commit; this run records a safe skip, not an acceptance pass. P12 remains open.

### Addendum — Frontend and backend validation after process admission

#### Task Statement

Validate the integrated Global DFG / Program Semantic Model runtime path after adding process-wide PSM build admission. Run frontend type/unit checks, launch the real analysis profile, run the complete affected Runtime Project, RPC, Global DFG, and Class Recovery suites in snapshot verification mode, and enable and execute the Mermaid report validator where the environment permits. Keep opt-in stress lanes disabled by default and report guarded scale skips as non-passes.

#### Execution Timeline

- 2026-11-15 00:53-01:34 UTC: ran frontend validation and the real integrated profile, then the full affected backend lanes, installed the validator's lockfile-pinned test dependencies, and executed the report validator.
- The first project test invocation used `build.bat` without a PowerShell relative-path prefix and failed immediately; the corrected `.\build.bat` invocation was used thereafter.
- The first full RPC attempt stopped before building because the integrated profile still held the backend DLL. The process list confirmed that the holder belonged to the profile launched in this task. Only that isolated task-owned Extension Development Host process tree was stopped; the RPC run was then retried successfully. The integrated profile was launched again after tests and left running.

#### Implementation Details

- No product source was changed in this validation addendum. The installed `services/class-recovery/tests/mermaid_validation/node_modules` contains dependencies installed from the existing lockfile solely to register and run the documented Markdown report validator.
- `pnpm run dev:extension:analysis` built the contracts, webview, extension, and the real backend, prepared the ready fixture, and launched the real backend plus the paired worktree's VS Code Extension Development Host. After tests, the same launch command reused the unchanged backend build and started a fresh ready profile.
- The ObjectStore audit remains unchanged: body and graph-page object publication and catalog reference insertion cross separate APIs, no bundle/read pin protocol protects in-flight readers, and safe generation/object GC has not been implemented. No physical-object deletion was attempted.

#### Problems and Resolutions

- PowerShell does not search the current directory for batch commands by bare name. The first `build.bat project --test` attempt failed with “The term 'build.bat' is not recognized”; `.\build.bat project --test` then built and ran the suite successfully.
- The RPC test build correctly rejected replacement of a DLL held by the task's active extension profile. The profile's unique temporary user-data directory and extension path identified its process tree; after stopping only that tree, the RPC build/test completed successfully. The profile was relaunched after validation.
- CMake printed nonfatal module-location disagreement diagnostics while generating Ninja rules for existing analyzer/core module targets. Ninja continued, linked all selected test binaries, and every selected CTest target passed. A pre-existing `C4834` warning also appeared in an unrelated search integration test.
- The first validator-dependency cleanup command was rejected by the automatic safety review. No deletion occurred; the ignored, lockfile-installed test dependencies were preserved. This does not affect source files or the test results.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; pnpm typecheck`: passed contracts, webview, and extension type checks in 22.9 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; pnpm test:unit`: passed. Webview Vitest reported 45 files and 476 tests passing (238.18 seconds); extension unit/node suites reported 269 tests passing (61.84 seconds), with the additional source-mapping node suite passing 18/18. This includes the Global DFG viewer, Program Semantics viewer, RPC DTO validation, and component RPC client tests.
- `pnpm run dev:extension:analysis`: passed twice. The first invocation built all frontend targets and the native real RPC backend (452 Ninja steps) and started the ready-mode Extension Development Host. The final invocation reused the backend build, rebuilt frontend artifacts, and started a fresh ready profile in 9.94 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test`: passed `recode_project_tests`, CTest 1/1 in 53.45 seconds, including the source provider, body/page stores, catalog, process memory sampler, and PSM build admission tests.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test`: passed 6/6 CTest entries, including the full RPC integration executable, three shards, and SDK tests. Total CTest time was 395.00 seconds. The PSM admission/retry/publication RPC test is included in the full RPC coverage.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat global_dfg --test`: passed `global_dfg_tests`, CTest 1/1 in 2.71 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat class_recovery --test`: passed both registered targets; the main semantic/recovery suite took 198.39 seconds and loader identity passed in 0.41 seconds. Disabled scale cases remained excluded.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat class_recovery_spill --test`: passed CTest 1/1 in 0.57 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat class_recovery_source_node --test`: passed CTest 1/1 in 0.12 seconds.
- `npm ci --ignore-scripts --no-audit --no-fund` in `services/class-recovery/tests/mermaid_validation` installed 162 lockfile-pinned packages in 23.82 seconds. `cmake -S . -B build` reconfigured the existing build, and `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure` passed 1/1 in 25.89 seconds.
- `build.bat class_recovery --test --run-disabled --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY` was also run in this work session. The selected test executed its resource preflight and safely skipped at 7,350,755,328 available commit bytes versus a 24 GiB requirement. No dense fixture was allocated or written. This is not a P12 scale pass.

#### Performance and Process Reflection

- Frontend typecheck took 22.9 seconds. The full frontend unit command took approximately five minutes wall-clock; the test runners reported 238.18 seconds for webview Vitest and 61.84 seconds for extension tests. The first full frontend build/backend integrated launch took approximately 131 seconds due to a 452-step real backend build; the final incremental relaunch took 9.94 seconds.
- Runtime Project CTest took 53.45 seconds. RPC CTest took 395 seconds after a large 437-step test build. Global DFG took 2.71 seconds; Class Recovery took 198.42 seconds; spill and source-node suites took 0.57 and 0.12 seconds. Mermaid validation took 25.89 seconds after a 23.82-second dependency setup and a 6-second CMake reconfigure.
- The RPC DLL lock caused one sub-second failed build attempt; stopping the task-owned profile resolved it. The malformed PowerShell batch invocation also failed in under a second and was corrected immediately. No agent, worktree, or rebase conflicts occurred.
- Full runtime lanes were run at a validation milestone rather than after every small change. The 200k stress case remained opt-in and was only used to verify its safe resource guard because the host did not meet its preflight. A future run needs a host with at least the documented 24 GiB available-commit and 20 GiB temporary-disk budgets to measure P12.

#### Final Outcome

- The frontend type/unit checks, integrated ready-profile launch, full Runtime Project and RPC CTest targets, Global DFG, Class Recovery, spill, source-node, and Mermaid report validation all pass in snapshot `VERIFY` mode.
- The process-wide admission change is covered by direct concurrency tests and the durable RPC retry/publication path. The opt-in 200k test runner fails closed and correctly skips before allocation when resources are insufficient.
- This validation does not close the integration goal: P2's enforceable per-build whole-process residency, P11/P12 representative-scale certification, safe bundle/read pins and object-generation GC, and outstanding proof/semantic-tag query coverage remain incomplete. Do not claim production-scale certification or full completion while those gates remain open.

### Addendum — Direct-call recovery and reopened interprocedural RPC traversal

#### Task Statement

Strengthen runtime integration coverage so a real exported caller/callee fixture proves that a durable DFG generation can be traversed across a direct call after project reopen. Correct Global DFG's handling of direct call targets when Low P-code represents the target with a non-constant varnode but decoded instruction flow has an exact direct target. Keep cold-body restoration assertions scoped to a deliberately cold repository test rather than assuming a reopened runtime has an empty cache.

#### Execution Timeline

- 2026-11-15 02:25-02:37 UTC (approximate): diagnosed the focused RPC failure, inspected the project and graph-cache lifecycle, corrected the telemetry assertion to match runtime cache semantics, and reran the RPC and Global DFG regression checks.
- The RPC test required three failed focused runs before a passing run. Each failed validation returned in 14.8, 22.9, and 22.9 seconds; the passing validation returned in 22.8 seconds. The focused Global DFG regression returned in 2.1 seconds.

#### Implementation Details

- In [`services/global_dfg/src/global_dfg_builder.cppm`](../services/global_dfg/src/global_dfg_builder.cppm), direct CALL classification now also uses an exact decoded direct `FlowInfo` target when the P-code target varnode is not constant-space. Indirect calls are not reclassified as direct. The builder adds a bounded telemetry counter for this recovery path.
- [`services/global_dfg/tests/global_dfg_tests.cppm`](../services/global_dfg/tests/global_dfg_tests.cppm) adds a regression with a register-valued P-code target and an exact direct flow target.
- [`runtime/rpc/tests/fixtures/program_analysis_call_flow_fixture.cpp`](../runtime/rpc/tests/fixtures/program_analysis_call_flow_fixture.cpp) and its Windows-only CMake target provide an exported caller/callee PE used by the RPC integration test. The test now selects a pre-call x64 RCX definition from persisted graph pages, closes and reopens the project, and asserts that a bounded RPC value-flow traversal reaches the selected callee through the exact selected callsite.
- [`runtime/rpc/tests/fixtures/README.md`](../runtime/rpc/tests/fixtures/README.md) and [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md) describe the fixture and its ownership.

#### Problems and Resolutions

- The RPC test initially assumed an ABI data argument must appear as an explicit Low P-code CALL input. The fixture confirms that this is not guaranteed; the test now obtains the argument's machine-register value from the caller's persisted value section and correlates it with the direct call boundary.
- The production call-boundary builder originally required the P-code target varnode itself to be constant-space. For this real fixture the decoded `Instruction.flow` is the authoritative exact direct target, so the call boundary was incorrectly marked unknown. The builder now accepts that exact flow target only for direct call flow kinds; a focused regression covers the adapter shape.
- Two successive telemetry assertions incorrectly inferred a cold cache from project reopen: the first expected two `reload_function_body` spans, and the second expected two graph-repository leases. The runtime legitimately retains/warm-loads graphs according to its service cache policy and leases the traversal origin through the repository, so neither is a sound cold-read oracle for this RPC test. The RPC assertion now verifies the repository lease for the generation-pinned origin and the actual caller-to-callee transition. Exact cold caller/callee restoration remains tested by [`runtime/program_analysis/tests/object_body_store_tests.cppm`](../runtime/program_analysis/tests/object_body_store_tests.cppm), which creates a fresh Global DFG service with a zero-byte body cache.
- A prior compile attempt in this continuation failed because the Global DFG instruction index contains raw pointers rather than owning smart pointers. The lookup was corrected to use the raw pointer directly; subsequent build/test runs compiled successfully.
- CMake printed the existing nonfatal C++ module location disagreement messages for analyzer modules during two RPC rebuilds. Ninja continued, linked the target, and the final focused run passed.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen --snapshot-mode=VERIFY`: final run passed all 7 registered CTest entries (the focused RPC integration executable, its three shards, and the patch SDK companions); total CTest time 7.13 seconds, with the selected RPC test passing in 7.05 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.DirectCallFlowRecoversTargetFromNonConstantPcodeTarget --snapshot-mode=VERIFY`: passed 1/1 CTest target; selected GoogleTest passed in 0.06 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen --snapshot-mode=VERIFY` had three recorded failures before the final pass: first the stale `reload_function_body >= 2` expectation (14.8 s), then the unsound `cold_restore >= 2` expectation (22.9 s), then the unsound requirement for two repository lease spans (22.9 s). The final assertion checks the actual runtime contract and passed (22.8 s total command time).
- No full runtime suite, complete integration plan, representative 200k scale workload, or end-to-end crash/GC matrix was run as part of this addendum.

#### Performance and Process Reflection

- This continuation took approximately 12 minutes wall-clock including inspection and edits. About 83 seconds were spent in four focused build/test commands (the first run, two diagnostic retries, the passing RPC retry, and Global DFG regression); most remaining time went to tracing repository/cache lifecycle and refining the test oracle.
- The first two retry cycles repeated the test without surfacing enough evidence about span attributes and cache lifecycle. Inspecting the graph-repository implementation and the existing zero-byte-cache unit test clarified the ownership boundary and avoided adding an RPC-only cache policy hook.
- No edits were made in the frontend checkout during this addendum, and no worktree/agent conflicts occurred.

#### Final Outcome

- The exact interprocedural RPC route is now verified after reopening a durable project generation, and the Global DFG direct-call fallback has a passing regression test. Existing zero-cache unit coverage remains the cold-restoration oracle.
- P2 memory boundedness, full query-family coverage, durable generation pin/read-lease and safe GC behavior, P11/P12 scale evidence, and other unchecked items in the integration plan remain open. This addendum does not mark the overall integration goal complete.

### Addendum — Reopen RPC traversal uses a real caller/callee binary

#### Task Statement

Verify a real runtime DFG value-flow request after project reopen crosses a direct call in a durable generation, using a focused PE fixture. Correct direct-call target recovery when decoded instruction-flow metadata carries a precise direct target but the corresponding Low P-code target varnode is non-constant. Keep the test bounded and preserve an independent zero-cache test as the oracle for cold body restoration.

#### Execution Timeline

- 2026-11-15 02:20-03:09 UTC (approximate): built the focused caller/callee fixture, traced the first RPC failure to call-target classification, added a Global DFG fallback and regression, refined the RPC telemetry expectations to match runtime cache lifetime, and reran the full Global DFG, Class Recovery, RPC, and Runtime Project suites plus the opt-in 10k density test.
- The first RPC run returned failure after 14.8 seconds due to the old `reload_function_body` expectation. The next run failed a too-strong cold-restore assertion after 22.9 seconds. The following run failed a two-lease expectation after 22.9 seconds. The corrected RPC test passed in 22.8 seconds. The Global DFG regression passed in 2.1 seconds.

#### Implementation Details

- [`services/global_dfg/src/global_dfg_builder.cppm`](../services/global_dfg/src/global_dfg_builder.cppm) now recovers a direct CALL target from the decoded source instruction's exact `FlowInfo` when its P-code target is not a constant-space varnode. The source flow must be an exact direct or conditional call, so this does not turn unresolved CALLIND into direct calls.
- [`services/global_dfg/tests/global_dfg_tests.cppm`](../services/global_dfg/tests/global_dfg_tests.cppm) has a focused regression that supplies a register P-code target plus an exact direct decoded flow target.
- [`runtime/rpc/tests/fixtures/program_analysis_call_flow_fixture.cpp`](../runtime/rpc/tests/fixtures/program_analysis_call_flow_fixture.cpp) and the Windows-only fixture target contain exported noinline caller/callee functions. [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) selects the caller's pre-call RCX value from persisted graph pages, reopens the project, then verifies that bounded RPC traversal returns the exact callsite bridge into the selected callee.
- [`runtime/rpc/tests/fixtures/README.md`](../runtime/rpc/tests/fixtures/README.md) and [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md) now document the fixture and test ownership.

#### Problems and Resolutions

- The first fixture/test design assumed Low P-code would expose the ABI argument as a CALL input. The actual representation did not; ABI input resolution is performed by Global DFG at query time. The test now seeds from the caller's persisted RCX value definition preceding the selected direct call.
- The new RPC test exposed a production gap: some provider adapters represent a decoded direct target as a non-constant CALL varnode while retaining the exact target in `Instruction.flow`. The call-boundary builder previously discarded this direct target. It now uses the exact flow target for direct call kinds and has a regression test.
- The first runtime assertion treated project reopen as proof that both caller and callee graph bodies were cold. They were already resident under the project service's bounded cache, so there were no `reload_function_body` spans. A second assertion expected two repository-lease spans, but the API pins the traversal origin and Global DFG follows the call internally. The RPC test now asserts the actual API behavior: the origin is generation-pinned, and a transition reaches the exact selected callee through the selected callsite. Cold body reloading remains covered by the dedicated zero-byte-cache GraphRepository test.
- One intermediate production compile failed because the function index stores raw pointers, not smart pointers; the lookup was corrected to use the raw pointer. Subsequent RPC and Global DFG builds succeeded.
- CMake emitted nonfatal module-location disagreement diagnostics for existing analyzer modules during RPC rebuilds; Ninja completed and the focused test target linked successfully.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen --snapshot-mode=VERIFY`: final run passed all 7 CTest entries, including the selected RPC target and its three shards; total CTest time 7.13 seconds, selected integration case 7.05 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.DirectCallFlowRecoversTargetFromNonConstantPcodeTarget --snapshot-mode=VERIFY`: passed CTest 1/1; focused regression took 0.06 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat global_dfg --test --snapshot-mode=VERIFY`: full Global DFG test target passed 1/1; CTest took 2.55 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --gtest_filter=ProgramAnalysisGraphRepository.ForwardSliceCrossesColdRestoredCallerAndCalleeBodies --snapshot-mode=VERIFY`: passed Runtime Project CTest 1/1; focused cold-storage test took 0.36 seconds (16.98 seconds including incremental module rebuild).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --snapshot-mode=VERIFY`: full Runtime Project suite passed CTest 1/1 in 45.69 seconds (45.53 seconds test time), including body/page stores, catalog, cold interprocedural body restore, process memory sampling, and PSM admission tests.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat class_recovery --test --snapshot-mode=VERIFY`: passed all 3 registered tests, including the main semantic suite (275.76 seconds), loader identity (0.39 seconds), and Mermaid report validation (51.79 seconds); total CTest time 327.59 seconds. Optional stress cases remained disabled.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --snapshot-mode=VERIFY`: passed all 6 registered CTest entries. The main RPC executable passed in 294.43 seconds; shards passed in 425.74 and 408.93 seconds; the remaining shard and patch SDK runtime target also passed. Total CTest time was 425.88 seconds. This includes the new reopened interprocedural traversal case.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: passed the selected 10k density GoogleTest (CTest 2/2, 132.37 seconds total including loader identity). The generated performance artifact at `build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md` records 10,000 functions and 500,000 Low P-code operations; peak semantic-build private bytes were 1,117,851,648 (1,024,819,200 above baseline), peak working set 1,237,282,816, detached graph projection estimate 175,568,890 bytes, and 582,443,064 bytes of fixed-table payload spilled. This is a bounded 10k measurement, not a 200k pass.
- The same generated performance report shows a 103,709 ms semantic build duration. The 200k case was not invoked: the current host sample was about 13.4 GB available system commit, below its explicit 24 GiB preflight. C: had about 39 GB free, enough for its 20 GiB temporary-volume minimum; available commit was the blocker. Existing earlier 200k preflight skips remain skips, not performance passes.
- Three earlier RPC attempts failed due to incorrect test assumptions, as described above; they are retained in this report rather than being counted as passes.
- No representative 200k scale run or crash/GC matrix was part of this addendum.

#### Performance and Process Reflection

- This continuation occupied approximately 49 minutes wall-clock. The RPC focused attempts and final full suite consumed about 510 seconds in total, Runtime Project validation 46 seconds, the full Global DFG command 5 seconds, the full Class Recovery command 328 seconds, and the opt-in 10k stress command 132 seconds of CTest time; the remainder went to source inspection, fixture/test edits, lifecycle tracing, resource checks, and reporting. Repeated RPC retries occurred because the initial assertions conflated project reopen, body-cache coldness, and repository lease count. The existing zero-cache repository test provided the correct separation. The Class Recovery, RPC, and 10k executables emitted little or no progress output while long-running processes were active; process CPU checks confirmed work was continuing, so they were allowed to finish.
- No frontend checkout edits or worktree conflicts occurred. The focused command was used because the failure was isolated to the RPC integration scenario; a complete validation matrix remains necessary after the remaining implementation work.

#### Final Outcome

- The reopened runtime RPC traversal now proves an exact direct caller-to-callee route, and the production DFG builder correctly consumes exact direct `FlowInfo` targets even when the low P-code target is non-constant.
- The overall integration plan remains incomplete. P2 whole-build residency, full PSM query-family compatibility, bundle/read pins and safe GC, and the mandatory P11/P12 scale gates remain open.

### Addendum — Corrected RPC fixture identity assumption

#### Execution Timeline

- 2026-11-15 03:12–03:16 UTC (approximate): investigated a focused RPC regression after adding a test-only filter that expected native export names to appear in Global DFG function keys. Removed that unsupported identity assumption and reran the focused RPC scenario.

#### Implementation Details

- In [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm), direct call selection now follows the actual runtime contract: function keys are address-derived `FUN_*` identities, and native fixture export names are not part of those keys. The test selects a direct edge to a different body in the deliberately small fixture and verifies the selected callsite through the pre-call ABI value and returned interprocedural transition.

#### Problems and Resolutions

- The first attempt to further constrain the test used `dfg_rpc_fixture_caller` and `dfg_rpc_fixture_callee` substrings. It failed because the P-code ingestion path does not propagate PE export names into `FunctionKey`; this was a test-oracle problem, not a production graph regression. Replaced the name checks with address-derived membership in the set of bodies actually built from the fixture. No production behavior was weakened.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen --snapshot-mode=VERIFY`: passed all 7 registered CTest entries; the focused RPC executable completed in 5.79 seconds and the full command in 20.69 seconds. CMake printed existing non-fatal analyzer-module location disagreement diagnostics while Ninja continued and completed the target.
- The preceding over-constrained focused invocation failed after a full 381-step reconfiguration/build (approximately 106 seconds across the bounded command wait); diagnostics showed synthesized function keys such as `FUN_140001000@ram:...` alongside exact direct targets, which identified the faulty fixture-name assumption.

#### Performance and Process Reflection

- The correction was localized to one test predicate. One full rebuild was spent on the failing over-constraint; after removing it, the incremental focused RPC command passed in 20.69 seconds. No unrelated suites were rerun because this was a test-selection-only correction and the broader RPC/DFG/Project/Class Recovery validation above remains current for production code.

#### Final Outcome

- The RPC integration scenario again passes while asserting the actual persisted direct-call/value-flow route. The full runtime-integration plan remains incomplete; the open blockers listed in the previous Final Outcome still apply.

### Addendum — Cooperative PSM memory envelope at publication

#### Task Statement

Add a bounded whole-process private-memory growth safeguard to the exclusive PSM build stage, make a final synchronous sample immediately before activating the published PSM generation, and verify deterministic budget behavior and the real build-and-publish path. Preserve the existing rule that this sampled safeguard is not presented as a strict allocator or whole-build scale certification.

#### Execution Timeline

- 2026-11-15 03:32–03:44 UTC (approximate): verified the existing `sample_now` hook, added a final pre-activation sample and budget telemetry assertions, then rebuilt and ran focused Runtime Project and RPC PSM publication tests.
- The Runtime Project focused command took approximately 40.6 seconds including incremental module rebuild; its selected test completed in 0.13 seconds.
- The RPC focused command took approximately 107.6 seconds including the broad C++ module rebuild; its selected integration executable completed in 11.21 seconds and all seven registered CTest entries passed in 11.30 seconds.

#### Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) now samples process memory at the final practical point before the catalog activates a new PSM generation. If the cooperative growth envelope has been crossed, activation is refused and the durable error identifies the PSM memory-envelope stage.
- [`runtime/program_analysis/tests/process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) asserts that the owning span exposes whether the budget was enforced, whether it was exceeded, the configured threshold, and sampled peak growth. The tests use a deterministic synthetic budget for threshold behavior and do not induce host memory pressure.
- The runtime ceiling remains a 6 GiB increase in process-private bytes above the first PSM-stage sample. The sampler includes unrelated backend activity and can miss brief peaks; Class Recovery observes it only at cooperative cancellation checkpoints. A final synchronous sample narrows the activation race but cannot make the sampled policy an allocator-level cap.

#### Problems and Resolutions

- The sampler already exposed a synchronous sample method, but the PSM publication path checked only the periodic sampler result after snapshot creation. The PSM worker now invokes the synchronous sample before its final budget check and SQLite pointer swap.
- The host-independent test must not depend on creating real memory pressure. The budget primitive receives synthetic private-byte values, while the span test checks schema and availability-specific enforcement state.
- CMake emitted the existing unrelated C4834 warning in `backend_service_search_tests.cppm` during RPC test rebuilding; compilation and all selected tests succeeded.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --gtest_filter=ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.* --snapshot-mode=VERIFY`: passed CTest 1/1; focused test time 0.13 seconds; incremental build plus test command approximately 40.6 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput --snapshot-mode=VERIFY`: passed all seven registered CTest entries; selected RPC integration executable 11.21 seconds, total CTest time 11.30 seconds, full build/test command approximately 107.6 seconds.
- Both commands explicitly set `RECODE_TEST_SNAPSHOT_MODE=VERIFY`. Optional stress lanes remained disabled.
- No representative 200k run, hard allocator cap, proof/tag/explanation query family, generation read pin, or physical pack-aware GC was validated by this addendum.

#### Performance and Process Reflection

- This addendum took approximately 12 minutes wall-clock. About 148 seconds were spent in the two build/test commands, including module rebuilds; the remaining time went to verifying the publication boundary, reviewing PSM query gaps, and updating this report.
- The RPC build recompiled many C++ module dependents because the Runtime Project module interface changed. The focused test filter was appropriate for behavior verification, but the complete RPC suite remains part of later milestone validation.
- No frontend edits, worktree conflicts, staging, or commits occurred.

#### Final Outcome

- The PSM worker now performs a synchronous sampled growth check immediately before activation, and focused Project plus real RPC PSM publication tests pass.
- This is a containment improvement only. It does not close the plan's P2 whole-build residency or 200k scale gate. Typed PSM relations/proofs/tags/explanations, generation read pins and safe pack-aware GC, broader fault recovery, and the remaining mandatory frontend/scale gates remain outstanding.

### Addendum — Full-width PSM identities and on-demand CALLIND inspection

#### Task Statement

Continue the runtime integration by preserving uint64 Global DFG identities across SQLite and JSON/RPC boundaries, exposing the existing PSM CALLIND dispatch facts through the shared TypeScript contract and the Program Semantics inspector, and verifying the changed backend and frontend paths. Keep all validation in snapshot `VERIFY` mode and leave opt-in stress lanes disabled.

#### Execution Timeline

- 2026-11-15 04:58–05:00 UTC (approximate): added exact uint64 identity checks to the PSM publication integration scenario and reviewed the updated node-view/relation schema.
- 2026-11-15 05:00–05:09 UTC: wired typed dispatch contracts and validation through the frontend RPC boundary, added the on-demand CALLIND inspector and tests, then corrected one brittle test text query after its first failure.
- The focused backend command rebuilt affected C++ modules and ran for approximately 124 seconds; focused frontend tests took 14.43 seconds; Python schema check took under one second.

#### Implementation Details

- Runtime node-view and typed relation posting keys store exact uint64 local IDs as canonical decimal text. RPC emits a number only inside JavaScript's safe-integer range and a decimal string above it. This avoids both SQLite signed-integer loss and JSON/JavaScript rounding.
- Dispatch DTOs now have shared and extension-side validators and are routed through the frontend RPC client. The PSM inspector fetches dispatch pages only when expanded and displays bounded candidate, entry, image-read, value-flow, residual-unknown, and incomplete-expression evidence.
- The focused test verifies the exact production dispatch request and renders the candidate together with its entry address. The corrected assertion accounts for the candidate and address being one list item.

#### Problems and Resolutions

- The first UI assertion searched for a candidate name as a standalone text node, but the inspector renders the function key and entry address in a single list item. The initial targeted run failed 1 of 8 tests; changed the assertion to match the combined rendered text and reran successfully.
- CMake printed non-fatal module-location disagreement diagnostics for two analyzer IFC files while Ninja was rebuilding the RPC target. The target continued through linking and all registered CTest entries passed; no source workaround was needed.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput --snapshot-mode=VERIFY`: passed all 7 registered CTest entries after the full-width test changes; total CTest time 31.61 seconds, plus incremental module rebuild. Optional stress tests remained disabled.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; pnpm --filter @recode/webview test -- tests/ProgramSemanticsViewer.test.tsx tests/programAnalysisValidation.test.ts`: initial attempt failed 1/8 due only to the brittle exact-text matcher; corrected rerun passed 2 test files and 8/8 tests in 14.43 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; pnpm --filter @recode/contracts python:check`: passed; generated Python RPC schema is current at 151 methods and 5 notifications.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; pnpm typecheck`: passed the contracts, webview, and extension TypeScript checks earlier in this continuation, before the assertion-only correction.
- The focused catalog query plan and high-ID lookup tests passed in the preceding Runtime Project focused run (recorded in the prior addendum).

#### Performance and Process Reflection

- This continuation took approximately 12 minutes wall-clock. About 124 seconds were spent in the RPC build/test command and 15 seconds in the focused frontend suite; the remainder was spent reviewing exact integer behavior, updating contracts/UI, and reporting. One test rerun was necessary after discovering that the rendered candidate and address intentionally share one text node.
- Focused tests were selected because changes were limited to RPC ID encoding/decoding, PSM query publication, dispatch DTO validation, and one inspector. No worktree conflicts or staging/commit operations occurred.

#### Final Outcome

- The changed node-view/relation and dispatch identities preserve full uint64 values without JavaScript rounding, and on-demand CALLIND evidence is available in the PSM inspector.
- The overall runtime integration plan remains incomplete. PSM tag overlays and richer complete explanations, source-manifest completeness, generation read pins and physical pack-aware GC, broad crash/fault recovery, the P2 whole-build residency closure, and representative 200k scale gates remain open. The frontend integrated-session launch and the remaining focused/full validation matrix are still pending.

### Addendum — RPC conflict rebasing and grouped-source include ownership

#### Task Statement

Continue implementing the DFG/PSM runtime integration plan, resolve the reproduced RPC integration failures, and rerun the full RPC validation. Signature mutations must tolerate concurrent project revision changes without discarding edits to other signature fields. Regrouped generated implementations must resolve callee headers by current function ownership so generated C++ remains compilable after files move.

#### Execution Timeline

- 2026-11-15 05:37–06:16 UTC (approximate): reproduced the signature revision conflict from the preceding full RPC run, implemented bounded signature rebasing, then reran the full RPC suite.
- The first post-change full RPC run took 440.25 seconds and exposed a separate grouped-source include defect. Its targeted reproducer/build took 61.9 seconds; the final full RPC run took 465.69 seconds.

#### Implementation Details

- [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm) now applies return-type, parameter-type, and parameter-name changes against a fresh pinned function snapshot. On optimistic revision conflict it rereads the signature and retries only the requested field update, preserving concurrent changes to other signature fields. Retries are capped at 40 attempts with 25 ms intervals; telemetry records retry count and commit outcome.
- [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) now batch-resolves callee declaration owners by stable function identity before composing grouped implementations. Stale header paths are rewritten to current owners, intra-file callee includes are removed, and unresolved external dependencies remain conservative.
- [`runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm`](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm) now asserts that regrouping removes the retired `classes/initial/EntityMethods.h` include, retains `classes/grouped/EntityMethods.h`, and compiles the generated implementation with MSVC.
- [`runtime/rpc/tests/unit/http_protocol_tests.cppm`](../runtime/rpc/tests/unit/http_protocol_tests.cppm) includes the two PSM query method names in its dispatcher metadata coverage list.

#### Problems and Resolutions

- A full RPC run before the signature retry fix failed `GeneratedFunctionHeadersImportUsedPrimitiveAliases` with `Project revision changed before commit`. The mutation previously submitted a whole signature based on a snapshot whose revision could become stale while background project events committed. The new retry rereads the canonical signature and rebases only the selected parameter or return-type edit.
- The first full RPC run after that fix passed the previously failing source mutation but exposed `StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles`: the generated grouped `.cpp` still included the retired `classes/initial/EntityMethods.h`. The include path came from a prepared callee artifact; caller/callee source ownership had moved, while the implementation composer relied on its captured include path. Current owner lookup and path rewriting resolved the stale dependency.
- The initial filtered build command failed before compiling after a patch-context mismatch; no partial edit was applied. The patch was reapplied against the exact current source block and compiled successfully.
- CMake printed existing non-fatal module IFC location disagreement diagnostics during the focused grouped-source build. The RPC target linked and tests ran successfully.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedFunctionHeadersImportUsedPrimitiveAliases --snapshot-mode=VERIFY`: passed 7/7 registered CTest entries; selected RPC executable time 33.57 seconds, total CTest time 34.14 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles --snapshot-mode=VERIFY`: passed 7/7 registered CTest entries; selected executable time 31.65 seconds, total CTest time 31.90 seconds. The test also compiled the grouped implementation with MSVC.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --snapshot-mode=VERIFY`: passed all 6 registered CTest entries, including the main RPC executable and all three shards; total CTest time 465.69 seconds. The main executable and shards reported no failed GoogleTests. Optional stress tests remained disabled.
- The preceding unsuccessful full RPC attempt is retained as validation evidence: 5/6 CTest entries passed; the failure was the grouped-source stale include above. The previous revision-conflict failure occurred in the full run before the retry implementation.

#### Performance and Process Reflection

- This continuation took approximately 39 minutes wall-clock. Roughly 15 minutes were spent in three full/targeted RPC test commands, about one minute in the grouped-source rebuild, and the remainder in failure-log inspection, code changes, and report updates.
- The expensive full RPC suite was run after a code change that fixed two distinct integration failures; the filtered commands first narrowed each issue. The first full run after the signature fix was necessary because it surfaced the independent stale include path. The final full run passed.
- No other worktree was modified, no agents were used, and no changes were staged or committed. The previously launched frontend analysis profile had been stopped by exact PID before native rebuilds to avoid locked backend DLLs; launch it again after the remaining native validation.

#### Final Outcome

- The complete RPC test suite now passes with bounded signature-conflict rebasing and compilable regrouped implementations.
- The runtime integration plan remains active and incomplete. This addendum does not close the source-manifest machine-data/effect coverage, whole-build P2 residency, PSM tag/explanation query set, read pinning and pack-aware GC, broad crash-recovery matrix, P11/P12 acceptance, or representative 200k-function release-scale gates.

### Addendum — Full RPC rerun and current callee-header ownership

#### Task Statement

Continue the implementation and validation of the runtime DFG/PSM integration plan. Resolve the second failure found by the full RPC suite, rerun focused and full RPC validation, and preserve the generated-source compileability requirement after structure methods are regrouped.

#### Execution Timeline

- 2026-11-15 05:52–06:16 UTC (approximate): inspected the failing grouped implementation and its ownership planner; updated include resolution to use current callee identities; rebuilt the RPC modules and reran the focused test and full RPC suite.
- The focused regrouping command took about 62 seconds including rebuild and test execution. The full RPC run took 465.69 seconds.

#### Implementation Details

- [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) prepares the bounded set of source artifacts for a grouped implementation, resolves the union of their callee declaration owners in batches of at most 250, and rewrites includes by stable function identity. Moved external callees use their current header paths, intra-file callees do not retain retired standalone headers, and dependencies with no current owner remain included conservatively.
- The grouping integration test now checks both the absence of the retired header path and the presence of the current shared header before asking MSVC to compile the generated `.cpp`.

#### Problems and Resolutions

- The full RPC run after signature conflict rebasing passed the signature-edit scenario but failed `StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles`. Its generated implementation retained `classes/initial/EntityMethods.h` after the callee's declaration moved to `classes/grouped/EntityMethods.h`; the compile failure established that cached path strings were stale even though function identity remained stable.
- The composer now performs one set-oriented ownership lookup over callees, rewrites stale include paths to current declaration owners, and retains unknown external paths when current ownership cannot be proven. This avoids one query per call edge and preserves the conservative fallback.
- An initial large patch did not match the exact current source context and changed no files; the implementation was reapplied in smaller blocks and compiled.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles --snapshot-mode=VERIFY`: passed all 7 CTest entries; the selected RPC executable passed in 31.65 seconds and compiled the grouped implementation with MSVC.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --snapshot-mode=VERIFY`: passed all 6 registered CTest entries, including the main integration executable and all three shards. The main executable took 340.70 seconds; shard 1 took 465.45 seconds, shard 2 385.78 seconds, shard 3 325.39 seconds; total CTest time was 465.69 seconds.
- Opt-in scale/stress lanes remained disabled. Earlier focused signature-mutation validation is recorded in the preceding addendum.

#### Performance and Process Reflection

- This continuation took approximately 24 minutes wall-clock. About 8.8 minutes were spent in the full RPC CTest run, one minute in the focused rebuild/test, and the rest in failure analysis, implementation, and report maintenance.
- The earlier full RPC attempt was useful because it identified a compiler-level artifact defect that unit-level ownership tests did not exercise. The regression assertion now documents the old/new path invariant; generated source compilation remains part of this acceptance test.
- No other worktree was modified; no files were staged or committed.

#### Final Outcome

- The complete RPC suite passes after fixing the revision-rebase and stale grouped-header failures.
- Overall plan completion is still pending. Whole-build P2 memory residency, machine/effect source-manifest completeness, PSM tag and full explanation query surfaces, bundle generation read pins, safe physical ObjectStore/pack GC, the complete fault matrix, P11/P12, and 200k release-scale gates remain unresolved or unvalidated.

### Addendum — Bounded PSM explanation RPC and viewer integration

#### Task Statement

Continue implementing the Global DFG / Program Semantic Model runtime integration plan. Add the planned bounded PSM explanation query so a client can inspect a relation claim together with its proof-DAG items and their parent links, integrate it into the PSM inspector and shared RPC contracts, and validate the native and frontend paths.

#### Execution Timeline

- 2026-11-15 06:31–06:40 UTC (approximate): inspected the persisted relation/proof projection and frontend inspector, then added the indexed response, RPC dispatch, shared contract, and tests.
- The native build and filtered CTest pass took about 75 seconds; the directly selected integration test took about 7 seconds. Frontend contract build/type-check and focused tests took approximately 20 seconds on the successful run. One failed frontend assertion was corrected and rerun successfully.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now returns the exact relation row with each bounded proof page. The relation is selected through the existing `(generation, relationIndex)` key; proof records still use the `(generation, relationIndex, proofIndex)` key. The request reads no unrelated relations or proof streams.
- [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), and [`runtime/rpc/protocol/methods.cppm`](../runtime/rpc/protocol/methods.cppm) add `programSemantics/explain`. It returns the relation claim plus at most 16 proof items, stable parent references to the root relation or a support bundle, continuation state, a 1 MiB response cap, and RPC/catalog spans with generation, relation, item-count, response-size, and completeness attributes. Unknown persisted proof kinds are rejected as corrupt instead of being assigned a guessed parent.
- [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) checks the relation root, proof parent references, absent-relation behavior, and both RPC/catalog spans. [`runtime/rpc/tests/unit/http_protocol_tests.cppm`](../runtime/rpc/tests/unit/http_protocol_tests.cppm) includes the method in dispatch metadata coverage.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md), the shared contracts in `re-vscode/contracts/src/index.ts` and `programAnalysisValidation.ts`, and the generated Python RPC contract were updated. [`re-vscode/webview/src/components/ProgramSemanticsViewer.tsx`](../../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx) now consumes the combined endpoint and visually nests bundle premises/provenance under the bundle identified by the parent reference.

#### Problems and Resolutions

- The first frontend type-check exposed an insufficiently narrowed `unknown` proof payload in the new validator; the validator now narrows the item before checking its discriminant and parent relation.
- The first viewer assertion expected text spanning two separate DOM nodes, which Testing Library correctly did not treat as one text match. The assertion now targets the dedicated parent-label node; the focused viewer suite passes.
- The first Prettier check found formatting changes in the edited contract, validator, viewer, and tests. The affected files were formatted; the subsequent check passed.
- The first native build emitted existing non-fatal CMake module IFC location disagreement diagnostics. The build and tests completed successfully; this change did not alter the unrelated analyzer module layout.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration --snapshot-mode=VERIFY`: passed all 7 CTest entries; the selected RPC executable took 7.39 seconds on the latest run.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`: passed the selected integration case, including the new explanation assertions (5.119 seconds test time).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.FencedStagingRecoveryAtomicPublicationAndKeysetPages --snapshot-mode=VERIFY`: passed the catalog test after adding an `EXPLAIN QUERY PLAN` assertion that the explanation root relation is sought by its `(generation, relationIndex)` primary key.
- `pnpm --filter @recode/contracts typecheck`, `pnpm --filter @recode/webview typecheck`, and `pnpm --filter @recode/webview test -- ProgramSemanticsViewer programAnalysisValidation`: passed; 8 focused frontend tests passed. The first test attempt failed only on the overly broad text matcher described above; the corrected rerun passed.
- `pnpm exec prettier --check` over the six edited frontend contract, validator, viewer, and test files passed after formatting.
- `pnpm --filter @recode/contracts python:check` and `python runtime/rpc/python/tools/generate_contract.py --check`: passed for the generated 152-method RPC contract and 702 DTO definitions.
- Optional stress lanes were not enabled or run.

#### Performance and Process Reflection

- This continuation took approximately 18 minutes wall-clock. Roughly 5 minutes were spent on editing and contract integration, about 3 minutes on inspection and build diagnostics, and about 4 minutes on native/frontend validation; remaining time was tool startup and report updates. The focused native build was run twice because the strict proof-kind validation was added after the initial successful build. The focused frontend tests were run three times: the first new assertion matched across split DOM nodes, the second run passed after correction, and a final run validated the formatted files.
- Keeping the relation seek and proof-page seek inside the existing catalog method avoided an additional standalone-model load and limited the storage access to the exact immutable relation and requested proof page.
- No commits were created, no changes were staged, and no other worktree was modified.

#### Final Outcome

- A bounded, generation-pinned relation explanation endpoint is available to backend clients and the PSM viewer. The focused native and frontend checks pass.
- This is a useful PSM query improvement, not closure of the integration plan. The whole-build P2 memory gate, semantic tag overlay persistence/query, source-manifest machine/effect completeness, generation read pins and pack-aware GC, crash/reopen fault matrix, remaining P11/P12 cases, and representative 200k-function scale validation remain open.

### Addendum — Explicit release for abandoned Global DFG value-flow cursors

#### Task Statement

Continue implementing the runtime Global DFG / Program Semantic Model integration plan. Expose the existing Global DFG value-flow cursor release capability through the runtime facade and RPC, keep generated client contracts current, and release abandoned traversal worklists when the viewer replaces or closes a traversal. Preserve bounded, idempotent behavior and verify the native and frontend paths.

#### Execution Timeline

- 2026-11-15 07:00–07:25 UTC (approximate): inspected the existing Global DFG release implementation, added runtime/RPC wiring and frontend teardown behavior, then validated both worktrees.

#### Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) and [`runtime/api/project_facade.cppm`](../runtime/api/project_facade.cppm) now route cursor release to the session-owned Global DFG service. Release removes the retained traversal result/worklist or succeeds when the service has already expired it.
- [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), and [`runtime/rpc/protocol/methods.cppm`](../runtime/rpc/protocol/methods.cppm) add the read-state-only RPC `programAnalysis/dfg/valueFlowReleaseCursor`. It accepts the exact cursor object unchanged, validates every cursor field and full-width decimal identity, returns an idempotent `releasedOrAlreadyExpired` result, and records spans through the RPC/runtime/Global DFG layers without exporting raw cursor IDs as telemetry attributes.
- [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) verifies release and repeated release from a real retained traversal, plus RPC and service spans. [`runtime/rpc/tests/unit/http_protocol_tests.cppm`](../runtime/rpc/tests/unit/http_protocol_tests.cppm) covers method metadata dispatch.
- The paired frontend contract/validator and [`re-vscode/webview/src/components/GlobalDfgViewer.tsx`](../../re-vscode/webview/src/components/GlobalDfgViewer.tsx) now release the previous direction's cursor before starting a replacement traversal, release both retained cursors when a function reload resets the view, and best-effort release cursors on unmount. Continuation pages keep the same session and do not accidentally release the in-flight worklist. The viewer regression test checks unmount cleanup.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md) documents process-local expiry, explicit release, and the fact that release affects transient query memory only. The generated Python RPC schema/client was refreshed to 153 methods and 704 DTO definitions.

#### Problems and Resolutions

- The first paired frontend type-check used the stale `contracts/dist` declarations, so TypeScript did not see the newly added method. Building the contracts package first refreshed declarations; a separate type error from optional `useRef` initialization was fixed by initializing both refs with `undefined`.
- The first runtime CMake regeneration printed existing module IFC location disagreement diagnostics for unrelated analyzer modules. Ninja continued, all edited modules and the RPC integration executable compiled, and CTest returned success. The diagnostics did not affect this change.
- A release call can race natural cursor completion, cache eviction, or viewer shutdown. The API deliberately treats already-absent sessions as success; UI cleanup is best-effort and never replaces the visible query error.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration --snapshot-mode=VERIFY`: passed all 7 CTest entries on the final run; the filtered RPC test executable took 7.64 seconds. The command took about 97 seconds including C++ module and test rebuilds. It was run twice during this slice; the first run passed before adding final explicit cursor/span assertions, and the second passed with those assertions.
- `pnpm --filter @recode/contracts build`, `pnpm --filter @recode/contracts typecheck`, `pnpm --filter @recode/webview typecheck`, and `pnpm --filter @recode/webview test -- GlobalDfgViewer`: passed; the viewer suite passed all 3 tests. The initial type-check attempt failed on the stale generated declarations and uninitialized optional refs, then passed after correction.
- `pnpm exec prettier --check` for the five changed frontend source/test files passed.
- `pnpm --filter @recode/contracts python:check` and `python runtime/rpc/python/tools/generate_contract.py --check`: passed for 153 RPC methods and 704 DTOs.
- Opt-in stress lanes remained disabled; no commits were made and no files were staged.

#### Performance and Process Reflection

- This continuation took approximately 25 minutes wall-clock. About 8 minutes went to code inspection and implementation, approximately 3 minutes to frontend contract/test iterations, and about 3 minutes of wall time to the two focused native build/test commands; the remainder was tool handoffs, review, and report updates. The native build was repeated once because its first successful run preceded the final release assertions. Frontend typecheck/test was rerun after refreshing generated declarations and fixing ref typing. No parallel agents or worktree conflicts were involved.
- Runtime release itself is bounded by the existing cursor-cache lock and erases one session entry; the API performs no graph traversal, database scan, or project-wide lookup. Viewer cleanup intentionally ignores already-expired/error responses so unmount does not block navigation.
- The next similar RPC slice can be faster by building the paired contracts package before invoking frontend typecheck and by adding the route to the C++ method inventory and generated Python contract in one checklist pass.

#### Final Outcome

- Clients can explicitly release abandoned Global DFG value-flow continuation memory, and the viewer now uses that capability during replacement and teardown. Backend and frontend focused validation pass.
- The overall runtime plan remains active. P2 whole-build memory residency, semantic-tag overlay persistence/query, complete source manifest and effect coverage, generation read pins and pack-aware physical GC, broad crash/fault matrix, remaining P11/P12 gates, and representative 200k-function scale validation remain open.

#### Integrated frontend profile follow-up

- 2026-11-15 07:27–07:36 UTC (approximate): the first `pnpm run dev:extension:analysis` launch failed at the extension's exhaustive RPC notification map after adding `programAnalysis/dfg/valueFlowReleaseCursor`; the map also exposed an earlier missing entry for `programSemantics/explain`. Added explicit read-only `null` classifications for both methods.
- `pnpm --filter recode-vscode build` passed after the correction. The repeated `pnpm run dev:extension:analysis` command exited successfully, built the frontend and native backend, prepared the ready workspace, and started the VS Code Extension Development Host. Vite emitted only its existing nonfatal large-chunk warning.
- The failed launch was an extension type error, not a backend/runtime failure. The successful profile launch completes the required integrated frontend check for this cursor-lifecycle slice.

### Addendum — Primary PE source-manifest capture for runtime PSM builds

#### Task Statement

Continue the Global DFG / Program Semantic Model runtime integration. Feed the PSM builder provider-established primary-image provenance rather than only the architecture's language identifier. The capture must be content-qualified, use the mapping and architecture associated with the loaded image, and explicitly represent the runtime's primary-only module inventory as partial. Add focused coverage for the manifest contract and exercise the actual PSM build path.

#### Execution Timeline

- 2026-11-15 07:36–08:55 UTC (approximate): traced the PSM source-manifest input, PE loader facts and current project image owner; implemented a reusable runtime capture helper, wired it into PSM build, and added a real-PE provider test plus PSM RPC integration validation.
- A full native dependency build was necessary after the previous integrated profile left its backend process holding the output files. The successful build reused the configured worktree and ran at parallelism 3.

#### Implementation Details

- [`runtime/program_analysis/machine_data_provider.cppm`](../runtime/program_analysis/machine_data_provider.cppm) now exports `capture_primary_pe_source_manifest`. It delegates canonical architecture/image identity and mapping validation to Class Recovery's PE source-manifest builder, always selects `partial` inventory coverage, and emits bounded low-cardinality spans/log fields.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) snapshots the loaded image, architecture and primary artifact under the project lock. It recomputes the digest from the exact immutable parsed-image bytes, rejects any mismatch with the pinned artifact descriptor, constructs the checked `PeLoadResult` facts, and passes the resulting module map to Class Recovery. Non-PE or unavailable-image projects keep an architecture-only/unknown fallback and do not claim module coverage.
- [`runtime/project/tests/machine_data_provider_tests.cppm`](../runtime/project/tests/machine_data_provider_tests.cppm) loads the checked-in PE fixture through the production loader and verifies exact image digest, module identity, base/extent, architecture, partial inventory semantics, absent image-set identity and capture-span attributes.
- The PSM RPC integration still verifies the task's DFG-to-PSM publication and query behavior. An initial assertion tried to inspect the worker span from a synchronous test capture scope; durable task dispatch intentionally did not inherit that test-local capture. The assertion was moved to a direct provider-level test rather than changing production telemetry propagation solely for the test.

#### Problems and Resolutions

- The first focused build attempt could not refresh `recode-backend.exe` and `abseil_dll.dll` because the successfully launched analysis profile still had its backend open. Process inspection identified the exact child from this worktree's temporary ready profile; only that backend process was stopped, leaving VS Code open.
- The next default-parallel CMake build failed to create two unrelated SDK patch IFC outputs (`C3474`). A direct CMake retry was also invalid because it bypassed the repository's Visual Studio Developer Prompt and could not find `stddef.h`. Re-running through `build.bat` at parallelism 3 provided the required compiler environment and progressed.
- The first PSM integration run failed only on the test's non-propagated async span capture. The runtime source-manifest code was compiled; the test was corrected to capture the new helper synchronously. A subsequent missing `export` keyword for the helper was exposed by the project test build and fixed.
- A prior PSM test run also reached CTest but failed because the async capture assertion could not see the background span. The corrected helper test and subsequent PSM RPC integration run passed.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --gtest_filter=ProjectGlobalDfgMachineDataProvider.CapturesPrimaryPeWithContentIdentityAndPartialModuleCoverage --snapshot-mode=VERIFY`: passed; the selected project test passed in 0.06 seconds and CTest passed its one selected target.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput --snapshot-mode=VERIFY`: passed; all 7 registered CTest entries passed, including the selected PSM publication/query integration case (14.71 seconds).
- Both checks ran in `VERIFY` snapshot mode. Optional stress tests remained disabled.
- Failed commands were retained in this report: an access-denied build due to the profile backend, an `unknown target` command before test-target reconfiguration, a direct CMake attempt without MSVC initialization (`stddef.h` missing), one high-parallelism IFC-output failure, one initial compile before `export` was added, and the first async-span-based test assertion.

#### Performance and Process Reflection

- This slice took approximately 39 minutes wall-clock, including roughly 4 minutes of implementation, 3 minutes of focused test execution, and about 60 minutes of build/setup latency while the worktree regenerated a large C++ module graph; the remainder was diagnosis and report maintenance. The lower-parallelism native rebuild took about 3 minutes wall-clock across the initial build and incremental recompiles. The PSM RPC integration command was run twice: the first run built successfully but failed its test-only async capture assertion; the second passed. The project provider test was run twice: once to expose the missing module export, then again after correction and passed. The complete RPC target rebuilt once from the command wrapper and passed all registered test targets; optional stress lanes were not enabled.
- The synchronous provider test now directly covers source identity and partial coverage, while the live PSM integration covers publication. This avoids coupling test correctness to which telemetry context a durable background dispatcher propagates.
- No files were staged or committed. The integrated frontend profile was not re-launched in this backend-only slice; it had succeeded earlier, before the source-manifest backend change.

#### Final Outcome

- Runtime PSM builds now receive a checked, content-qualified primary PE mapping when one is available and do not misstate the primary-only module inventory as exhaustive.
- This does not close full source/effect dependency capture, whole-build P2 memory residency, semantic-tag overlay persistence/query, generation read pins and safe pack-aware GC, the complete crash/fault matrix, or P11/P12 scale certification. The overall integration goal remains active.

### Addendum - Persisted PSM semantic-tag assignment pages and viewer

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration. Expose assignments already contained in an immutable PSM generation through a bounded, indexed and generation-pinned RPC read. Persist these rows as part of the PSM query projection, fence writes and seal them with an exact row count, add a lazy frontend inspector with stable full-width keyset continuation, refresh generated contracts, and validate native and frontend behavior. Keep source-model assignments explicitly distinct from user-seeded TagOverlay generations.

#### Execution Timeline

- 2026-11-15 08:53-09:10 UTC (approximate): resumed focused RPC validation, fixed the test's explicit signed JSON integer, added a lazy frontend pagination regression, ran the full webview suite, and launched the integrated analysis profile.

#### Implementation Details

- `runtime/program_analysis/analysis_catalog.cppm` stores immutable PSM tag assignments in generation-scoped ordinal rows, indexes exact labels, fences batch writes with the PSM writer lease, keeps staged rows invisible, verifies row counts before sealing, and queries only sealed generations.
- `runtime/project/project_session.cppm`, `runtime/api/project_facade.cppm`, and `runtime/rpc/service/task_queue.cppm` materialize assignments in bounded batches and expose the read-only `programSemantics/tags` endpoint. The RPC accepts an exact-label filter and full-width assignment cursor, caps page size, emits bounded telemetry, and reports `source: psm_generation` with `overlayId: null`.
- `runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm` checks publication visibility, page bounds, empty filtered results, invalid negative cursor rejection and RPC/catalog spans. `runtime/program_analysis/tests/analysis_catalog_tests.cppm` checks staged invisibility, row-count sealing, keyset/filter behavior and the label index query plan.
- Frontend RPC contracts and validators include the tag page. `re-vscode/webview/src/components/ProgramSemanticsViewer.tsx` adds a collapsed-on-load inspector and keyset pagination. `re-vscode/webview/tests/ProgramSemanticsViewer.test.tsx` verifies lazy loading, all-context display and continuation of a cursor larger than JavaScript's exact integer range. Generated Python RPC artifacts now describe 154 methods and 5 notifications.
- The endpoint exposes only assignments in the PSM model. It does not accept user seeds, invoke `build_tag_overlay`, store a separate immutable TagOverlay, join overlay bindings into ordinary queries, or attach an overlay to the published bundle.

#### Problems and Resolutions

- The first RPC build rejected the negative cursor test because an untyped `-1` was ambiguous in the custom JSON value initializer list. The test now explicitly passes `std::int64_t`; the RPC executable then built and all seven registered RPC CTest entries passed.
- The first formatting check found three nonformatted frontend files; Prettier was applied to those files and the final check passed.
- An initial parallel diff inspection pointed to a mistyped paired-worktree path. No files were modified through that command; subsequent commands used the correct frontend worktree.
- The full frontend suite is slow because it runs one worker and includes long DOM-layout tests; it completed normally without changing the repository test concurrency policy.
- The previous source-manifest addendum's 79-minute duration estimate was incorrect. Its performance section now records the approximately 39-minute interval and states that per-command timings were not reliably captured.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput --snapshot-mode=VERIFY`: passed; all seven registered RPC CTest entries passed, and the selected integration executable took 15.06 seconds. The first attempt failed at compile time on the test initializer and was corrected before the passing run.
- `pnpm --filter @recode/webview typecheck` and `pnpm --filter recode-vscode typecheck`: passed after formatting.
- `pnpm --filter @recode/webview test -- ProgramSemanticsViewer.test`: passed, 5 tests including the new lazy tag-page case.
- `pnpm --filter @recode/webview test`: passed, 45 files and 478 tests in 226.91 seconds.
- `pnpm --filter @recode/contracts python:check`: passed; Python RPC schema is current at 154 methods and 5 notifications.
- `pnpm exec prettier --check` over changed frontend contract, validator, transport, viewer and test files: passed.
- `pnpm run dev:extension:analysis`: passed. Frontend production build, native backend build, extension packaging and ready-mode VS Code Extension Development Host launch completed. Vite emitted its nonfatal large-chunk warning. The command took approximately 95 seconds including the native build; exact profiling was not captured.
- Snapshot checks used `VERIFY`; optional stress tests remained disabled. No files were staged or committed.

#### Performance and Process Reflection

- This continuation took approximately 17 minutes wall-clock (08:53-09:10 UTC). Editing and review took about 5 minutes; the focused RPC rebuild/test took about 63 seconds after the initial compiler failure; the full frontend suite took 226.91 seconds; the integrated profile took about 95 seconds, including the 454-step native module rebuild. Remaining time was inspection and task-report maintenance. The full webview suite ran once; the targeted component suite ran once; webview and extension typechecks each ran once after formatting; the focused RPC command ran twice (one compile failure, one passing run). No parallel-agent or worktree conflict occurred.
- The RPC route performs one generation-scoped keyset seek and serializes at most the bounded page. UI loading is explicit and collapsed by default, so opening a function does not fetch tag assignments eagerly.
- This implementation closes indexed reads for PSM-owned tag assignments only. The overall integration task remains active; this increment does not satisfy separate TagOverlay, P2, GC/read-pin, full fault-matrix or P11/P12 gates.

#### Final Outcome

- Runtime clients and the PSM inspector can query stable, paged semantic-tag assignments from a published PSM generation, with writer fencing, seal-count validation, exact cursor continuity and trace coverage. Focused backend validation, the full frontend suite and the required integrated profile launch pass.
- User-created immutable TagOverlay persistence and linkage remain a separate planned capability. The integration plan is not complete and no completion claim is made.
### Addendum - Reject divergent PSM tag-index resume rows

#### Task Statement

Continue the runtime DFG/PSM integration by making tag-index retries safe: an identical repeated assignment must remain idempotent, but a resumed writer must not silently preserve stale data when it supplies different contents for an already occupied ordinal. Add focused regression coverage and verify the project catalog and RPC consumers.

#### Execution Timeline

- 2026-11-15 09:10-09:31 UTC (approximate): reviewed the new generation tag-index retry path, changed its conflict handling to compare the complete existing row in SQLite, added identical/divergent retry assertions, and ran project catalog and RPC integration validation.

#### Implementation Details

- `runtime/program_analysis/analysis_catalog.cppm` now uses a conditional SQLite upsert for the `(psm_generation_id, assignment_index)` key. Exact duplicate rows are successful idempotent retries. If the tag label, semantic domain, context, or evidence strength differs, the conditional update affects no row and the batch fails with `conflict`; the staged transaction rolls back.
- `runtime/program_analysis/tests/analysis_catalog_tests.cppm` repeats one exact assignment and then tries to reuse its ordinal with a different tag. It requires the first to succeed and the second to fail with the conflict diagnostic.

#### Problems and Resolutions

- The first RPC validation after the project test rebuilt the catalog could not refresh `recode-backend.exe` and `abseil_dll.dll`: the analysis profile's backend child still held those files open. Process inspection identified only the exact backend executable from the requested worktree. I stopped that PID, left the VS Code window open, and reran the RPC build successfully.
- The native module build re-scanned dependencies and grew from the initially printed 345 build actions to 443 after dyndep discovery. This was build-graph work rather than a source failure; the build completed without compiler errors.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.FencedStagingRecoveryAtomicPublicationAndKeysetPages --snapshot-mode=VERIFY`: passed the focused catalog test and its one CTest target; 0.34 seconds in CTest. The command took about 101 seconds including CMake/vcpkg checks and rebuilding dependencies.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput --snapshot-mode=VERIFY`: passed all seven registered RPC CTest entries; the main RPC test executable took 15.28 seconds. The successful command took about 130 seconds including module dependency scanning and rebuild.
- The first invocation of the RPC command failed in 0.41 seconds before compilation because the profile backend owned locked output files. It was rerun after stopping only that process.
- Snapshot mode was `VERIFY`; optional stress cases remained disabled. No files were staged or committed.

#### Performance and Process Reflection

- This continuation took approximately 21 minutes wall-clock (09:10-09:31 UTC). The catalog test build took about 101 seconds, the RPC rebuild/test about 130 seconds, and the failed lock check 0.41 seconds; the remainder was code review, targeted test edits and report maintenance. The catalog command ran once; the RPC command ran twice (one environment lock failure and one passing run). No parallel agents or worktree conflicts occurred.
- SQLite performs the duplicate comparison inside the existing bounded batch transaction; it adds no per-assignment read query and does not change the read index or steady-state page cost.
- A more efficient continuation would avoid invoking a broad test wrapper while the integrated profile's backend owns the binary output directory, or stop that exact backend before the build when a rebuild is known to be required.

#### Final Outcome

- Staged PSM tag assignment writes now reject divergent retries while preserving exact idempotent continuation, and both project-catalog and RPC validation pass.
- The separate persisted/user-seeded TagOverlay, P2 whole-build memory gate, generation reader pinning and pack-aware GC, full crash/fault matrix, and P11/P12 scale gates remain open. The integration goal remains active.
#### Integrated profile restoration

- 2026-11-15 09:31-09:36 UTC (approximate): after the focused native test rebuild replaced the backend executable, reran `pnpm run dev:extension:analysis` so the paired ready-mode VS Code Extension Development Host no longer depended on the stopped backend process. The frontend build, extension typecheck/package, backend build, and Extension Development Host launch all succeeded. Vite again emitted its existing nonfatal chunk-size warning. The build took about five minutes because it recompiled the same 454-action C++ module graph; the command finished successfully and left the updated profile running.
### Addendum - Reuse unchanged DFG graph pages across metadata revisions

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration by safely reusing a prior sealed function graph when a new project revision changes only generated-source navigation metadata. Reuse must be admitted only when the exact function-plus-instruction source revision and the local DFG compatibility policy match. Page references must be copied in bounded SQLite batches, without materializing graph/page payloads in RAM. Add unit and runtime integration coverage, update module documentation, and validate under snapshot VERIFY mode.

#### Execution Timeline

- 2026-11-15 (late morning UTC, approximately 30 minutes): resumed the page-reuse continuation, fixed the runtime regression scenario, verified the focused project and page-store tests, and updated the module and execution documentation.

#### Implementation Details

- `runtime/program_analysis/source_provider.cppm` adds `source_body_revision`, which pages persisted instruction metadata and computes the same maximum event sequence as a full function-input read without decoding Low P-code. This prevents reuse after any function or instruction-row update while allowing unrelated generated-source-map changes.
- `runtime/program_analysis/graph_page_store.cppm` copies immutable page references between generations in bounded batches and validates source coverage, destination fencing, idempotent exact retries, and conflicting rows. It does not hydrate page bytes or DFG graph data during reuse.
- `runtime/project/project_session.cppm` qualifies generation IDs with the local graph policy fingerprint, compares exact current body revision and canonical body locator/revision, and reuses the prior section-page directory only when all those checks pass. Missing old pages fall back to a normal graph build; conflicting or corrupt state fails the task.
- `runtime/program_analysis/tests/graph_page_store_tests.cppm` covers multi-page bounded reuse, retries, page reads and conflicting destination references. `runtime/project/tests/project_tests.cppm` changes generated-source mapping for one function while leaving function and instruction rows unchanged, verifies its body revision remains stable, republishes the generation, and checks the successor's durable section-page references match the source generation.
- Updated `runtime/program_analysis/README.md` and its test README to document exact revision gating and the new regression coverage.

#### Problems and Resolutions

- The first integration assertion expected `SpanCaptureScope` to capture spans from the durable task worker. The task queue persists only traceparent across restartable work, so it does not propagate the process-local test capture buffer; the empty capture was an invalid test assumption. The integration test now verifies the persisted page-reference result directly, while the store unit test verifies the bounded copy operation.
- An earlier test version changed source mappings for every function and exceeded the fixture's metadata/string limits. The test now changes only one selected function's mapping.
- The first successful metadata-mutation test sometimes coalesced with the automatic successor run already enqueued for that revision. Requiring `EnqueueResult.new_run` was therefore racy and unnecessary; the test now follows the returned stable task ID and validates publication for the new source revision.
- A transient `std::length_error` occurred while constructing the span filter from an ambiguous braced initializer. This path was removed when the test stopped relying on worker-local span capture.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration --snapshot-mode=VERIFY`: passed; CTest reports the selected project executable passed in 8.95 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --gtest_filter='ProgramAnalysisDfgGraphPageStore.*:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration' --snapshot-mode=VERIFY`: passed; the selected CTest target passed in 14.32 seconds.
- The combined command was run after the focused integration run; Ninja had no new build work. Optional stress tests remained disabled. No files were staged or committed.
- Failed attempts were retained: the span-capture assertion failed after a 14.79-second CTest run; the strict `new_run` assertion failed after 6.25 seconds; both assumptions were removed and the subsequent focused and combined checks passed.

#### Performance and Process Reflection

- The continuation took approximately 30 minutes wall-clock (estimate). It included four native test-wrapper attempts: one failed worker-span assertion (28.6 seconds end-to-end), one failed `new_run` assertion (19.3 seconds), one focused pass (21.8 seconds), and one combined pass (16.5 seconds). The passing CTest bodies took 8.95 and 14.32 seconds, respectively. Earlier debugging isolated the initializer-list exception and the overly broad all-functions fixture mutation; exact elapsed times for those pre-continuation runs were not retained.
- The new reuse gate reads instruction rows in bounded pages and does not decode P-code. Reuse copies at most 128 SQL page references per batch and no page objects. The integration test observes immutable object IDs/lengths in the durable index; it does not infer worker span propagation from a local test scope.
- No frontend files changed in this slice. There were no parallel-agent or worktree conflicts.

#### Final Outcome

- Exact function-body revision calculation and bounded DFG section-page reuse are implemented and the selected project integration plus page-store tests pass in VERIFY mode.
- This closes only the unchanged-local-DFG reuse slice. User-seeded TagOverlay persistence, whole-build P2 memory certification, generation reader pins/pack-aware GC, the full crash/fault matrix, source-manifest completeness, and P11/P12 scale certification remain open; the integration goal remains active.
#### Follow-up validation

- Ran the complete `project` test target in VERIFY mode after the page-reuse regression changes: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY`. It passed (1/1 CTest executable; test executable 55.95 seconds, total CTest 56.26 seconds). Optional scale/stress tests remained disabled.
### Addendum - Restore direct callees before cold interprocedural traversal

#### Task Statement

Continue the runtime integration by fixing the regression in `ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen`. A transparent traversal started from a reopened durable DFG generation must be able to resolve the selected direct call target and reach its callee through the exact callsite, without loading the entire program graph inventory. Add a persistent indexed lookup and focused coverage for the lookup and restoration telemetry.

#### Execution Timeline

- 2026-11-15 11:47-12:16 UTC (approximate): completed Global DFG and Class Recovery ordinary-suite checks, ran the full RPC suite and isolated its cold-reopen failure, added generation-local address lookup and bounded direct-callee restoration, then ran focused catalog and RPC checks.

#### Implementation Details

- `runtime/program_analysis/analysis_catalog.cppm` now stores parsed canonical function entry-space/offset columns and creates `idx_program_analysis_dfg_function_entry_v1` over `(generation_id, entry_space, entry_offset, availability)`. The new bounded `dfg_generation_functions_at_entry` API performs exact built-member lookup without paging through the generation inventory.
- `runtime/project/project_session.cppm` and `runtime/api/project_facade.cppm` expose that exact lookup to the runtime RPC adapter.
- `runtime/rpc/service/task_queue.cppm` cold-restores only direct callees reachable from a new traversal origin. The work is bounded to 128 graphs, 256 unique target-entry lookups, and call depth 8; it does not run again on cursor continuations. Telemetry reports discovered call boundaries, SQL entry lookups, restored graphs, remaining work, truncation, and emits a warning if the prewarm bounds are reached.
- `runtime/program_analysis/tests/analysis_catalog_tests.cppm` verifies multiple exact functions at one address, excludes external declarations from body-backed results, and asserts with `EXPLAIN QUERY PLAN` that SQLite uses the new entry index.
- `runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm` now requires the cold-reopen traversal to cross the selected callsite into its callee and checks the prewarm span and restored-graph count.
- Updated `runtime/program_analysis/README.md`, `runtime/rpc/README.md`, and `runtime/rpc/API.md` to describe direct-call restoration bounds and the development-stage SQLite format change. Older development projects must be recreated; no migration path is added.

#### Problems and Resolutions

- The complete RPC suite initially exposed one real regression: 5/6 CTest entries passed, while the main RPC shard failed because after reopen only the selected root body was installed in the new Global DFG service. Its process-local entry-address call index therefore could not identify the callee from a direct target address. Exact call-target lookup against the generation's durable membership table and bounded callee restoration fixed the path.
- The first standalone reproduction failed in 5.86 seconds with an empty transition list and `unmodeled_dependency_relation`; after the fix, the same test passed in 5.64 seconds, and the strengthened version passed in 5.67 seconds.
- The first catalog test compile failed in 13 seconds because the test dereferenced the shared SQLite connection incorrectly (`connection->query_text_rows` instead of `(*connection)->query_text_rows`). Corrected the access and the test then passed.
- CMake emitted pre-existing module-location disagreement warnings for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during dyndep discovery, but it continued and linked the targets. The source changes compiled successfully.

#### Validation

- Full Global DFG suite: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat global_dfg --test --snapshot-mode=VERIFY` — passed 1/1 CTest in 2.61 seconds.
- Full ordinary Class Recovery suite: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat class_recovery --test --snapshot-mode=VERIFY` — passed 3/3 CTest in 227.30 seconds. Optional stress tests remained disabled.
- First full RPC suite: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY` — after rebuilding, 5/6 CTest entries passed; shard 1 failed on the cold-reopen traversal. Total CTest time was 399.60 seconds.
- Focused RPC build/run after the fix: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen` — passed all 7 registered CTest entries; the selected main RPC executable took 5.73 seconds. Direct invocation of `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen` passed 1/1 in 5.67 seconds, including the new prewarm-span assertions.
- Focused catalog check: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.DirectCallEntryLookupUsesGenerationLocalSqliteIndex` — passed its CTest executable; direct invocation passed the selected test in 0.20 seconds and confirmed the indexed query plan.
- The first project test build failed to compile after 13 seconds due to the connection access typo; after the fix the focused project wrapper passed in 10.17 seconds.
- The first RPC build attempt in this continuation encountered an executable/DLL lock held by this worktree's backend. Process inspection identified PID 11596 from this exact worktree; only that process was stopped. The retry built successfully and ran the full RPC suite described above. Snapshot mode was VERIFY throughout; stress tests were not enabled.
- Full RPC suite must still be rerun without `--gtest_filter` after this fix; the focused wrapper does not replace final full-suite validation.

#### Performance and Process Reflection

- This continuation took approximately 29 minutes wall-clock (estimate, from the first investigation command to this report update). Work included roughly 10-12 minutes of code/investigation, about 2 minutes of incremental native builds, 6 minutes 40 seconds for the full RPC run that found the failure, and about 2 minutes for focused rebuilds and tests; earlier full Global DFG and Class Recovery validations accounted for about 3 minutes 50 seconds. Several RPC CTest tests were asynchronous shards; waits were limited to the minimum required to collect the final result.
- Commands run: full Global DFG once; full Class Recovery once; full RPC once before the fix; filtered RPC wrapper twice after edits; exact RPC gtest directly three times (one failure, then two passes); focused project wrapper twice (one compile failure, then one pass); exact catalog gtest directly once; one focused `git diff --check` validation. The expensive full RPC run was not repeated immediately because the focused regression and address-index tests first needed to prove the correction.
- The fix adds a SQLite indexed lookup per unique direct target address (capped at 256) and restores at most 128 local bodies at call depth 8; the Global DFG body cache remains byte bounded. The lookup avoids an O(project-functions) runtime inventory scan. It does not yet cover indirect-call target expansion, and the cap is observable through spans/logs while the underlying query retains unresolved call frontiers.
- No frontend files changed, no agents/worktree conflicts occurred, and no work was staged or committed.

#### Final Outcome

- Cold post-reopen direct-call traversal now restores and reaches its selected callee through the exact callsite, and both the runtime integration assertion and SQLite query-plan test pass.
- Full RPC suite rerun remains outstanding. Indirect call-target restoration, expansion beyond the direct-call caps, strict P2 whole-build memory enforcement/certification, durable reader pins and pack-aware GC, failure-injection coverage, and large-scale latency/memory validation remain open; the integration goal remains active.
### Addendum - Close out RPC and projection revision regressions

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan in the designated backend worktree. Diagnose and fix the failures found in the full RPC suite, preserve stable identity across test-only display-name changes, make SQLite entity queries tolerate the commit-before-reducer publication window without unbounded work, add regression coverage and documentation, and validate the affected suites under snapshot VERIFY mode. Do not stage or commit changes; optional stress tests remain disabled in ordinary full-suite runs.

#### Execution Timeline

- 2026-11-15 (approximately 13:10–13:30 UTC): resumed the full RPC validation, isolated the remaining failures, updated test identity resolution and projection checkpoint handling, then reran focused and full suites.
- The first full RPC run completed with 2/6 CTest entries failing after 417.36 seconds.
- Isolated shard reruns and the filtered CTest run exposed a test-helper name assumption, a transient projection revision mismatch, and one environment-only compiler failure from invoking CTest outside the MSVC developer prompt.
- The full RPC rerun passed 6/6 entries in 397.23 seconds; the full project suite passed 1/1 in 55.26 seconds.

#### Implementation Details

- Updated [runtime/rpc/tests/integration/backend_service_integration_tests.cppm](../runtime/rpc/tests/integration/backend_service_integration_tests.cppm) so fixture global lookup first uses the exact spelling, then falls back to the exact PE export address. Several tests intentionally rename fixture globals while retaining their stable address-backed identity; later tests must not require the original display spelling.
- Updated [runtime/projections/software_model_projection.cppm](../runtime/projections/software_model_projection.cppm) so an indexed entity query that races a just-committed SQLite checkpoint retries against the current durable checkpoint up to three times. This reuses the existing durable-checkpoint strategy from pinned_snapshot() and keeps each attempt metadata-only and bounded.
- Added SoftwareModelEntityQuery.PinsTheCommittedCheckpointWhenTheReducerRevisionLags in [runtime/project/tests/software_model_reference_tests.cppm](../runtime/project/tests/software_model_reference_tests.cppm). It commits a function event to the authoritative event log and SQLite projection without applying it to the reducer, verifies the function can be read through the indexed page, and checks the retry span.
- Updated [runtime/projections/README.md](../runtime/projections/README.md) and [runtime/project/tests/README.md](../runtime/project/tests/README.md) with the retry behavior and regression-test scope.

#### Problems and Resolutions

- The initial full RPC run found NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes could not find engine_state after another scenario changed the symbol’s displayed name. The query still returned the correct exported symbol at its exact address. Address-based fallback fixes the brittle test helper while preserving name-first matching.
- A repeated ScopedEntityNamesAreNormalizedAtCreationWithNamespacePriority run observed SQLite checkpoint 343 while the reducer snapshot was at revision 342. The row-query helper previously returned this transient revision mismatch instead of using the durable checkpoint path. A bounded retry now pins the committed SQLite snapshot; a focused test covers this window.
- A manual ctest invocation outside build.bat failed a generated-header test because the process lacked MSVC's standard include environment (<cstddef> was not found). This was an environment setup error, not a source failure. The affected RPC tests were rerun through build.bat, which establishes the Visual Studio developer environment, and passed.
- The new projection test first failed to compile because its telemetry namespace alias was missing; it was added. Its first fixture version omitted the authoritative event log, so the indexed reader had no persisted event rows. The fixture now appends the event to AppendOnlyLog and persists the resulting batch. A later assertion used the wrong span-capture name; correcting it made the assertion observe the retry span.
- Existing CMake module-location disagreement warnings and two [[nodiscard]] warnings remained non-fatal.

#### Validation

- Initial full RPC run, $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY: failed 2/6 CTest entries in 417.36 seconds. The first visible failure was the global-name lookup; the other shard surfaced a projection revision mismatch.
- Standalone namespace test: recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes passed in 5.94 seconds.
- Standalone RPC shard 1 passed in 316.65 seconds. A direct shard 2 invocation outside build.bat failed in 209.71 seconds: it showed the name/revision issues and the generated-header compiler environment failure described above.
- Focused RPC tests through build.bat, with filters for namespace rename, scoped-name normalization, and structure method grouping: passed 7/7 registered RPC/SDK CTest entries; selected CTest work took 21.73 seconds after a roughly 90-second incremental build.
- Focused project regression, $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=SoftwareModelEntityQuery.PinsTheCommittedCheckpointWhenTheReducerRevisionLags: passed 1/1 CTest; CTest time was 0.24 seconds after a 16.8-second wrapper/build/test invocation.
- Full RPC rerun with the exact command above: passed 6/6 CTest entries in 397.23 seconds. The four RPC shards took 397.10, 354.15, 365.86, and 342.67 seconds respectively; the SDK runtime test took 0.10 seconds.
- Full project suite, $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY: passed 1/1 CTest in 55.26 seconds.
- git diff --check passed for the changed projection, tests, and documentation.
- Earlier in this execution continuation, the complete Global DFG suite passed 1/1 in 2.61 seconds and ordinary Class Recovery passed 3/3 in 227.30 seconds. Optional stress tests were not enabled.

#### Performance and Process Reflection

- This continuation took approximately 20 minutes wall-clock, estimated from the first resumed investigation through the final full project result.
- Test/build durations and counts: full RPC ran twice (one failing run at 417.36 seconds; one passing run at 397.23 seconds); shard 1 ran once in isolation and passed (316.65 seconds); shard 2 ran once in isolation and failed (209.71 seconds, including the environment-only compiler issue); focused RPC CTest ran once and passed (21.73 seconds); the projection regression ran four times (three failed attempts due to test setup/assertion issues, then a pass; the final CTest body was 0.24 seconds); full project ran once and passed in 55.26 seconds. The runtime rebuild after the projection change recompiled 80 targets and took approximately 90 seconds.
- The full RPC suite was repeated only after the focused fixes passed. Direct CTest was not used for final validation because it does not establish the Visual Studio compiler environment required by one integration test.
- No frontend files changed. No agent or worktree conflicts occurred. Nothing was staged or committed by this continuation.

#### Final Outcome

- The full RPC suite and full project suite now pass under snapshot VERIFY. Runtime entity reads can recover from the SQLite-committed/reducer-lag window using a bounded indexed checkpoint retry.
- The broader integration plan remains active. Production certification still lacks the P2 whole-build memory/residency proof, full generation reader pinning and pack-aware GC/failure matrix, indirect-call cold-restore coverage, mandatory P11/P12 scale gates, and representative 200k-function/RPC latency measurements. No claim of completing those remaining plan gates is made.


### Addendum - Restore persisted PSM CALLIND facts during cold DFG traversal

#### Task Statement

Continue the Global DFG and Program Semantic Model runtime integration in the designated backend worktree. When a value-flow traversal starts from a reopened DFG generation, use the matching published PSM dispatch index to resolve exact CALLIND boundaries and restore only the bounded reachable target graphs. Keep the query target overlay immutable, generation scoped, and pinned to the current Global DFG target revision. Add an indexed exact-operation lookup, telemetry, documentation, and focused validation. Keep stress tests opt-in and do not stage or commit.

#### Execution Timeline

- 2026-11-15 (approximately 14:00-15:16 UTC): added the durable operation-qualified dispatch lookup, wired it into first-page value-flow prewarm, validated catalog and RPC integration, explored a positive real-fixture CALLIND regression, removed the unsuitable experiment, and reran the stable DFG/PSM RPC regressions.

#### Implementation Details

- [runtime/program_analysis/analysis_catalog.cppm](../runtime/program_analysis/analysis_catalog.cppm) persists each PSM dispatch row's graph-local Low P-code operation ID and adds a unique SQLite lookup index on (psm_generation_id, function_key, operation_local_id). The exact lookup returns a fact only after the generation query index is sealed.
- [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) writes operation IDs into dispatch rows and exposes exact lookup plus the current DFG target snapshot version. The latter uses one bounded inventory page to read the snapshot revision.
- [runtime/api/project_facade.cppm](../runtime/api/project_facade.cppm) exposes those bounded project operations to the RPC adapter.
- [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) checks matching active DFG/PSM bundle identities on the first value-flow page. It scans only the bounded reachable graph set, looks up PSM facts by exact graph-local operation ID, validates stable callsite identity, restores candidate entries through indexed DFG generation membership, and passes an immutable query-local overlay into canonical Global DFG traversal. Existing graph, depth, entry, call-boundary, and per-call candidate caps preserve residual uncertainty. Cursor pages retain the original overlay.
- [runtime/program_analysis/tests/analysis_catalog_tests.cppm](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) checks that unsealed dispatch rows remain hidden, exact operation lookup returns the matching fact, absent operation IDs return no row, and EXPLAIN QUERY PLAN selects the new composite index.
- Updated the Program Analysis and RPC package documentation with exact CALLIND lookup behavior and the development schema reset requirement. Older development project databases using the prior dispatch table shape must be recreated; no compatibility migration is included under the repository's development-data policy.

#### Problems and Resolutions

- The first RPC compilation failed because JsonValue is not bool-convertible. Presence checks were changed to .find(...); the RPC service then compiled and the focused cold-reopen DFG traversal and real PSM build/query integration passed.
- A proposed positive runtime CALLIND fixture test did not find durable PSM dispatch rows for the selected existing virtual/callback fixture functions. The larger fixture represented one selected call as a tail transfer; other CALLIND operations had no persisted PSM target fact. A separate relocation-backed function-pointer fixture was explored, but its PSM build also emitted no dispatch row for that boundary. This experiment was removed instead of encoding an unsupported fixture assumption. Positive end-to-end PSM-to-runtime CALLIND traversal remains an open coverage item; catalog exact lookup, Global DFG query overlays, and the bounded runtime integration compile path are separately covered.
- Registering and then removing experimental test/fixture CMake changes forced two broad RPC module rebuilds because CMake regenerated the dyndep graph. The builds completed; pre-existing module-location disagreement diagnostics for analyzer_pdb_universal and analyzer_demangler_microsoft remained non-fatal.

#### Validation

- Focused catalog wrapper: $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.FencedStagingRecoveryAtomicPublicationAndKeysetPages passed 1/1; selected test body took 0.34 seconds after an approximately 27-second wrapper/build run. This covered sealing, exact dispatch lookup, and the SQL plan.
- Focused RPC cold-reopen DFG traversal: $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen passed all 7 registered CTest entries; main RPC test took 6.12 seconds.
- Focused real PSM build and RPC index queries: $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput passed all 7 CTest entries; selected RPC test took 15.72 seconds.
- Final paired RPC regression run after removing the unsuitable CALLIND experiment: $env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput:BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen passed 7/7 CTest entries in 20.62 seconds. The complete RPC test executable ran both selected scenarios in 7.74 seconds; shard 1 took 20.00 seconds.
- The experimental positive-dispatch checks failed three times before removal: one selected function contained only a tail boundary, and two fixture paths produced no durable PSM dispatch row. These were failed fixture assumptions, not compile failures. The final RPC tests passed as described above.
- Focused git diff --check passed for edited runtime/catalog/test/documentation paths. Snapshot mode stayed VERIFY; scale/stress tests remained disabled. No files were staged or committed by this continuation.

#### Performance and Process Reflection

- This continuation took approximately 76 minutes wall-clock, estimated from 14:00 UTC to the final validation at 15:16 UTC. Work included roughly 20 minutes of inspection and editing, approximately 9 minutes of broad RPC module rebuild time across repeated CMake graph regenerations, several minutes of failed fixture experiments, and 21 seconds for the final selected RPC CTest run. The catalog wrapper ran once; the focused cold traversal and PSM build each ran once before the paired final run. Three experimental fixture attempts failed at runtime before their unproven setup was removed.
- The broad RPC rebuild was triggered twice by CMake regeneration after experimental test/fixture target edits. This could have been avoided by proving the positive CALLIND fixture behavior before registering the target and changing fixture selection. The paired regression was run only after reverting the experiment. No frontend work, agent conflicts, or cross-worktree edits occurred.
- The exact CALLIND catalog query adds one indexed point read per indirect call encountered in the bounded prewarm set; this replaces per-function dispatch paging. It retains no process-wide target facts. Memory growth stays bounded by existing graph/candidate caps and the request-local overlay. Whole-build PSM residency, generation reader pins, and pack-aware object GC were not changed in this continuation.

#### Final Outcome

- Cold DFG traversal can recover durable PSM dispatch facts using exact operation identity and pass verified facts to the Global DFG query overlay without mutating process-wide target state. Exact SQL lookup, query-plan selection, direct-callee cold restoration, and ordinary PSM RPC publication/query regressions pass.
- A positive image-derived PSM CALLIND runtime test is now covered by the addendum below. The plan's P2 memory/residency proof, generation pinning and pack-aware GC/failure recovery, mandatory P11/P12 scale validation, and representative 200k-function latency/RSS checks remain open. The overall integration goal remains active.


### Addendum - Prove persisted image-derived CALLIND restoration end to end

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan in the designated backend worktree. Add a positive runtime integration case where PSM resolves a real Low P-code `CALLIND` from an immutable image relocation, persists the exact callsite fact, and a later traversal after project reopen follows that indirect call into its callee. Keep the PSM wire format canonical, require exact callsite identity and evidence, and verify traversal telemetry. Do not stage or commit changes.

#### Execution Timeline

- 2026-11-15 17:10–17:44 UTC (approximate): diagnosed the cold CALLIND restore path, corrected PSM identity encoding, tightened its integration assertions, ran the filtered RPC test twice, and updated this report.

#### Implementation Details

- Updated [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) so `local_id_json` constructs safe `uint64_t` values as JSON scalar numbers. Brace-initializing `nlohmann::json` selected the initializer-list overload and emitted a one-element array; parenthesized construction emits the intended scalar. Larger identities remain canonical decimal strings.
- Updated [runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) with a dedicated executable fixture whose callback pointer is loaded from a read-only relocated image slot, spilled through local memory, then called with `CALLIND`. The test checks the persisted fact's exact callsite and candidate, a complete eight-byte read-only absolute relocation, memory-store-to-load and target-to-call provenance edges, and RCX as the traversal seed. It closes and reopens the project, issues bounded value-flow pages, proves traversal crosses the exact callsite into the resolved callee, and checks PSM-prewarm and Global DFG value-flow spans.
- Removed temporary verbose operations, memory-access and frontier dumps from the test's failure path. Diagnostics now identify the caller, indirect operation and dispatch-row count without serializing whole graph sections.

#### Problems and Resolutions

- The first positive CALLIND run produced the correct durable candidate, but cold DFG traversal rejected `callsite.localId`. The persisted payload showed a one-element JSON array. Root cause was the PSM projection's `Json{local_id}` initializer-list overload, not the traversal parser. The producer now emits scalar numbers (or decimal strings above JavaScript's exact integer range), and the test rejects the malformed array shape.
- Earlier failed CALLIND fixture attempts are superseded by this final dedicated fixture: the real relocation-backed pointer table now yields a PSM dispatch row and survives project reopen. The earlier addendum's statement that no positive runtime test existed no longer applies.
- CMake printed its existing analyzer BMI-location disagreement diagnostics during dependency regeneration, but Ninja completed the build and tests. The edited test also reports a non-blocking `[[nodiscard]]` warning in a separate assertion path.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcResolvesPersistedCallindAfterReopen`: passed 7/7 registered CTest entries; selected backend test passed in 8.81 seconds. The build recompiled the project/RPC dependency chain and took approximately 3 minutes before CTest.
- Repeated the same filtered command after reducing diagnostics and adding strict evidence checks: passed 7/7 registered CTest entries; selected backend test passed in 11.65 seconds. Incremental build plus CTest took approximately 32 seconds.
- Snapshot mode was `VERIFY`; optional scale/stress tests remained disabled. No frontend files changed. Changes remain unstaged and uncommitted.

#### Performance and Process Reflection

- This continuation took approximately 34 minutes wall-clock, including a roughly 3-minute dependency rebuild, two filtered RPC test runs, focused code inspection and report maintenance. The first test command was run once and passed; the cleaned/tightened test command was run once and passed. The full RPC suite was not rerun because this change is isolated to PSM dispatch JSON scalar encoding and one dedicated integration test; both runs exercised the RPC CTest registration wrapper with the selected backend case enabled.
- The first test version accumulated excessive raw diagnostics while locating the fixture's CALLIND boundary. Once the durable row shape was known, this was replaced with bounded semantic assertions and concise failure context. There were no worktree or parallel-agent conflicts.

#### Final Outcome

- A real relocation-backed PSM `CALLIND` fact now survives persistence and project reopen, and runtime value-flow traversal follows its exact target into the callee. The scalar JSON encoding bug that blocked prewarm has a source-level fix and regression coverage.
- This does not close the plan's whole-build P2 memory/residency gate, generation pinning and pack-aware GC/failure matrix, mandatory P11/P12 completeness/scale validation, or representative 200k-function latency/RSS gates. The overall integration goal remains active.


### Addendum - Preserve bounded call-graph prewarm coverage in traversal pages

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan. Ensure that if runtime stops restoring reachable caller/callee graphs at its graph, depth, call-boundary, or target-entry budget, the value-flow response exposes that incomplete coverage as a structured frontier and preserves it through every cursor page. Keep bounded results visibly partial, document the RPC contract, and add regression coverage for cursor persistence. Do not stage or commit changes.

#### Execution Timeline

- 2026-11-15 17:44–18:15 UTC (approximate): audited bounded prewarm reporting, added a query-preparation frontier contract and regression, updated RPC/DFG documentation, and validated Global DFG plus RPC paths.

#### Implementation Details

- Added `GlobalDfgValueFlowPageRequest::query_preparation_incomplete_reason` in [core/contracts/global_dfg.cppm](../core/contracts/global_dfg.cppm). The canonical DFG page service validates it as a bounded lowercase token, only accepts it on an origin request, and records it as an unknown frontier at the traversal origin. Because the frontier is attached to the normal result checkpoint, all continuation pages remain incomplete and page the same retained frontier.
- Updated [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) to pass `call_target_expansion_limit` when bounded reachable-graph prewarm reaches any configured cap. RPC no longer relies solely on the prewarm span/log to convey partial graph coverage.
- Added [GlobalDfgValueFlowPage.PreservesQueryPreparationFrontierAcrossContinuation](../services/global_dfg/tests/global_dfg_tests.cppm), which forces a small output/work page, consumes every cursor page, and verifies the stable incomplete reason and exactly one explicit origin frontier persist throughout.
- Updated [services/global_dfg/README.md](../services/global_dfg/README.md), [runtime/rpc/API.md](../runtime/rpc/API.md), [runtime/rpc/README.md](../runtime/rpc/README.md), and [runtime/program_analysis/README.md](../runtime/program_analysis/README.md) to describe the limit and its user-visible frontier.

#### Problems and Resolutions

- Before this change, the runtime prewarm span and warning log reported truncation, but the RPC relied on the lower-level resolver to independently infer it. A capped prewarm is now explicit input to the canonical traversal, which marks the result partial and retains a frontier through the service-owned cursor state.
- Changing the shared Global DFG C++ module contract triggered a broad dyndep rebuild of dependent core, runtime, decompiler, Class Recovery and RPC modules. The build completed without source failures. Existing `[[nodiscard]]` warnings and CMake analyzer BMI location diagnostics remained non-blocking.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat global_dfg --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgValueFlowPage.PreservesQueryPreparationFrontierAcrossContinuation`: passed 1/1 CTest entry; selected test body took 0.14 seconds, CTest 0.65 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcResolvesPersistedCallindAfterReopen:BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen`: passed 7/7 registered RPC/SDK CTest entries; the RPC test executable took 14.57 seconds and the selected shard 21.10 seconds.
- `git diff --check` completed without whitespace errors; Git emitted line-ending normalization notices for CRLF-configured files. Snapshot mode stayed `VERIFY`; optional stress tests remained disabled.
- The full Global DFG target and focused real CALLIND cold-reopen RPC path were run. The full RPC suite, PSM/Class Recovery suites, frontend suites, and scale lanes were not run in this continuation.

#### Performance and Process Reflection

- This continuation took approximately 31 minutes wall-clock. The focused Global DFG rebuild/test took about 2.5 minutes. The RPC rebuild/test took about 8.5 minutes and rebuilt approximately 380 Ninja actions after the shared contract change; CTest itself took 22.37 seconds. Each focused test command was run once. These long builds were a direct consequence of a shared C++ module interface change; the next edit should use the now-current module graph for incremental validation.
- The previous response-level inference was an avoidable semantic gap. Putting coverage state in the service request/result checkpoint gives one source of truth and removes the need for clients to reconstruct whether call-target expansion was truncated. No agents, frontend work or worktree conflicts were involved.

#### Final Outcome

- Bounded call-graph restoration now yields an explicit `call_target_expansion_limit` frontier that is retained across all value-flow cursor pages. The DFG unit regression and filtered runtime RPC traversal pass.
- Generation reader pins and pack-aware garbage collection, total P2 memory closure, broader fault/restart coverage, frontend acceptance, P11/P12 semantic completeness, and 200k-function resource/latency gates remain open. The integration goal remains active.


### Addendum - Expire abandoned Global DFG traversal cursors

#### Task Statement

Continue implementation of the Global DFG and Program Semantic Model runtime integration plan. Add a bounded idle lifetime to the process-local Global DFG slice and transparent value-flow continuation caches, release memory when clients abandon a traversal, and return a typed expired-cursor error if they later resume it. Add focused tests for both traversal APIs and document the default behavior.

#### Execution Timeline

- 2026-11-15 18:25-18:38 UTC (approximately): inspected the remaining cursor lifecycle requirements, added timeout accounting and tests, built the Global DFG target, ran the new test directly, and updated documentation.

#### Implementation Details

- Added `GlobalDfgServiceOptions::cursor_idle_timeout`, defaulting to five minutes, in [core/contracts/global_dfg.cppm](../core/contracts/global_dfg.cppm).
- Both cursor session records in [services/global_dfg/src/global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now record their last accepted-page time. A cache-locked, bounded sweep expires idle sessions during cursor lookups and before new-session admission, debits their retained-byte accounting, and emits a low-cardinality debug log with expired-session and released-byte counts. The normal continuation path still returns `resource_unavailable` with the existing expired-cursor diagnostic.
- Added `GlobalDfgTraversalPage.IdleTimeoutReleasesAbandonedWorklists` in [services/global_dfg/tests/global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm). It creates both cursor kinds, leaves them idle past a deliberately short test timeout, and verifies that both resume attempts are rejected as expired.
- Updated [services/global_dfg/README.md](../services/global_dfg/README.md) with the default timeout and eviction behavior.

#### Problems and Resolutions

- The existing count/byte LRU bounds retained cursor memory only when later queries caused cache pressure. An abandoned session could therefore remain resident indefinitely in an otherwise idle service. The new monotonic idle-time check frees that state independently of new-session pressure; the cache remains additionally bounded by its existing count and byte limits.
- The shared Core contract change caused the expected dependent Global DFG C++ module and aggregate test executable rebuild. No compile errors or test failures occurred.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat global_dfg --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgTraversalPage.IdleTimeoutReleasesAbandonedWorklists`: build succeeded and the registered `global_dfg_tests` CTest entry passed. The build recompiled the affected Core and Global DFG dependency graph; its test phase reported 1/1 CTest entries passed in 25.19 seconds.
- `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_filter=GlobalDfgTraversalPage.IdleTimeoutReleasesAbandonedWorklists`: passed exactly 1 GoogleTest case in 30 ms.
- `git diff --check -- core/contracts/global_dfg.cppm services/global_dfg/src/global_dfg_service.cppm services/global_dfg/tests/global_dfg_tests.cppm services/global_dfg/README.md`: passed; Git printed only its existing LF-to-CRLF normalization notices for three edited files.
- Snapshot mode was `VERIFY`. Optional stress tests remained disabled. No frontend files changed.

#### Performance and Process Reflection

- This continuation took approximately 13 minutes wall-clock. Inspection and implementation took roughly 5 minutes; the affected native build plus CTest occupied about 3.5 minutes; the direct focused GoogleTest run took 0.5 seconds. The focused build/test command and direct test command were each run once. The direct test was used to distinguish the selected GoogleTest case from the CTest executable wrapper. No full service, frontend, stress, or scale suite was run because this change only alters bounded cursor retention.
- No agents, worktree conflicts, or duplicated implementation occurred. The only extra validation was the direct binary invocation, which confirmed exactly one test ran after the CTest wrapper completed.

#### Final Outcome

- Slice and transparent value-flow continuation state now has a five-minute default idle timeout, with explicit test coverage for both caches and accurate byte-charge release.
- This closes the cursor idle-expiry slice only. Persistent generation reader pins, safe ObjectStore reclamation, the P2 whole-build memory proof, broader crash/fault coverage, frontend acceptance, P11/P12 semantic completeness, and representative 200k-function resource/latency gates remain open. The integration goal stays active.


### Addendum - Pin analysis bundles for resumable DFG value-flow cursors

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan in the designated backend worktree. Ensure a multi-page DFG value-flow traversal remains attached to the exact immutable DFG/PSM bundle it started with. Persist a bounded reader lease in SQLite, renew it on cursor continuation, release it on explicit release or terminal completion, reject owner/bundle mismatches, and expire abandoned leases. Add catalog and RPC regression coverage, document the cursor contract, and do not claim generation garbage collection until pack-aware reclamation exists.

#### Execution Timeline

- 2026-11-15 approximately 18:35-19:20 UTC: implemented the SQLite bundle-pin lifecycle, added runtime facade forwarding and RPC cursor identity fields, strengthened ownership checks, reviewed ObjectStore deletion safety, ran focused project and RPC validation, and updated this report. Start time is approximate because the subtask did not receive its own timestamped report.

#### Implementation Details

- Added `ProgramAnalysisBundleReadPin` plus indexed SQLite reader-pin rows in [runtime/program_analysis/analysis_catalog.cppm](../runtime/program_analysis/analysis_catalog.cppm). Pin creation uses `BEGIN IMMEDIATE` so the selected active manifest and inserted lease are atomic. Pins carry the exact bundle manifest/publication revision, a bounded owner token, and a five-minute default expiry; continuations renew live leases without reviving expired ones. Pin admission removes at most 64 expired rows. A bundle+expiry index supports future collector reachability checks, and a second expiry index supports bounded cleanup.
- Forwarded pin, renewal, capability-validation, and release operations through [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) and [runtime/api/project_facade.cppm](../runtime/api/project_facade.cppm). The read-only capability check verifies an extant pin's owner and bundle before a separate process-local DFG cursor is released; missing rows remain idempotently releasable after expiry/reclamation.
- Updated [runtime/rpc/service/task_queue.cppm](../runtime/rpc/service/task_queue.cppm) so the first value-flow page pins the selected active bundle before reading its graph, and CALLIND prewarm uses that pinned bundle's PSM generation. Opaque cursors now carry `bundlePinId`, `bundlePinOwner`, and `bundleId`; each continuation renews and validates the pin, terminal pages and failed requests release it, and explicit release validates the capability, drops the Global DFG worklist, then releases the durable pin. A renewed pin is transferred into RAII cleanup before validating echoed cursor metadata, preventing malformed cursors from leaking a five-minute renewal.
- Added catalog coverage in [runtime/program_analysis/tests/analysis_catalog_tests.cppm](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) for owner and bundle mismatch rejection, renewal, expiry, idempotent release, retaining the original bundle identity after a newer DFG publication, and `EXPLAIN QUERY PLAN` confirmation that live-pin lookup uses the bundle/expiry index. Extended [runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) to check that the exact same pin identity survives cursor continuation and explicit/repeated release.
- Updated [runtime/rpc/API.md](../runtime/rpc/API.md), [runtime/rpc/README.md](../runtime/rpc/README.md), [runtime/program_analysis/README.md](../runtime/program_analysis/README.md), and [runtime/program_analysis/tests/README.md](../runtime/program_analysis/tests/README.md). Documentation explicitly states that ObjectStore garbage collection is still absent; pins currently provide lifecycle metadata and a future collector query, but no old bundle/object pack is deleted.

#### Problems and Resolutions

- The first project-test build failed because the new test expected `bundle_id` on `ActiveDfgGeneration`. Bundle identity belongs to `ActiveAnalysisBundle`; the test now reads the active bundle and uses that canonical identity. The corrected focused test passes.
- Initial RPC dependency regeneration printed CMake module-location disagreements for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Ninja continued and the build/test command completed successfully. The next incremental RPC build did not reproduce these diagnostics.
- Review found that releasing the SQLite pin before asking Global DFG to release its cursor could discard a worklist on a malformed cursor. The release path now first validates the cursor's persisted owner/bundle capability, releases the DFG worklist, and only then removes the durable pin. Continuation error cleanup also releases any pin renewed during validation.
- The catalog test publishes a replacement DFG while the original reader pin remains live. Renewal must still return the original immutable bundle. This checks the isolation property expected by future generation reclamation.

#### Validation

- Initial `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.BundleReaderPinsRenewReleaseAndExpire` failed to compile because of the incorrect `ActiveDfgGeneration::bundle_id` test assumption. The failed build took approximately 2 minutes, including dependency rebuild.
- Re-ran the same project command after correcting the test: build and CTest passed. CTest reports 1/1 registered project entry passed. Direct `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.BundleReaderPinsRenewReleaseAndExpire` ran exactly one GoogleTest case and passed in 0.32 seconds.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='3'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen` passed 7/7 registered RPC and patch-SDK CTest entries. The initial dependency build took approximately 4 minutes; the CTest phase took 6.56 seconds. Direct `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen` ran exactly one test and passed in 3.99 seconds.
- After adding owner/bundle capability validation and the old-bundle-after-publication assertion, re-ran the project command; it passed 1/1 CTest entry. The direct catalog test ran exactly one case and passed in 0.23 seconds.
- Re-ran the RPC command after the final validation-order change; it passed 7/7 CTest entries. The direct RPC test ran exactly one case and passed in 4.08 seconds. This incremental rebuild took approximately 2 minutes.
- After adding the SQLite mutex protection and index-plan assertion, reran the project command; it passed 1/1 CTest entry. The direct catalog test ran exactly one case and passed in 0.23 seconds. Reran the RPC command against the rebuilt project/catalog library; 7/7 CTest entries passed, and the direct RPC case ran exactly one test and passed in 4.11 seconds. The final RPC incremental module rebuild took approximately 2.5 minutes.
- Inspected the ObjectStore format and public API. It supports immutable publication, bounded reads, existence checks and verification, but has no per-pack reclamation or complete cross-subsystem reference/in-flight-write registry. Physical GC was deliberately not added because deleting on a catalog-only unreferenced result could race a concurrent object publisher or remove bytes shared by another live reference.
- `git diff --check -- runtime/program_analysis/analysis_catalog.cppm runtime/project/project_session.cppm runtime/api/project_facade.cppm runtime/rpc/service/task_queue.cppm runtime/program_analysis/tests/analysis_catalog_tests.cppm runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm runtime/rpc/API.md runtime/rpc/README.md runtime/program_analysis/tests/README.md runtime/program_analysis/README.md` passed with no whitespace diagnostics. Snapshot mode remained `VERIFY`; optional stress tests remained disabled.

#### Performance and Process Reflection

- This continuation took approximately 45 minutes wall-clock, estimated from command intervals and active work; the exact subtask start was not captured independently. Inspection and editing accounted for roughly 13 minutes, and builds plus direct test runs for roughly 19 minutes. The project build ran four times (one compile failure, three passes); the RPC build ran three times and passed all three times; the direct catalog and direct RPC cases each ran three times and passed. Focused checks were appropriate because the code change affects only the analysis catalog, project facade, and DFG value-flow RPC cursor lifecycle. CMake's analyzer BMI disagreement in the first RPC regeneration was non-fatal and did not require a clean build. No agent, worktree, or staging conflicts occurred.
- The persistent cost is one indexed pin insert at traversal start, one indexed expiry update per continuation, and one indexed owner/bundle read plus delete on explicit release. The added pin rows are reclaimed in bounded batches on subsequent pin admissions. No project-wide scans or graph hydration were added. Pin rows do not yet lower disk use because ObjectStore packs cannot currently be reclaimed.

#### Final Outcome

- Multi-page value-flow RPC cursors now retain and renew an exact SQLite-backed bundle pin, and both the catalog lifecycle and real reopened-project traversal/release flow have focused passing tests.
- The Global DFG process-local cursor still expires independently at its existing idle timeout. Generation GC remains unimplemented, as do pin integration for durable graph-section and PSM keyset cursors, per-pack ObjectStore reclamation, a crash/fault matrix for publication and cleanup, the whole-build P2 memory proof, scale/resource certification, and the remaining frontend/integration acceptance gates. The overall integration goal remains active.


### Addendum - Verify PSM-only rebuild reuses the sealed DFG generation

#### Task Statement

Continue the Global DFG and Program Semantic Model runtime integration in the paired backend worktree. Add a real RPC integration scenario that first publishes a DFG-only generation and then requests PSM, verifying that the PSM build reuses the unchanged sealed DFG identity and publishes a coherent bundle. Keep snapshot validation in `VERIFY`, leave opt-in stress tests disabled, and do not stage or commit.

#### Execution Timeline

- 2026-11-15 19:28-19:31 UTC: inspected the PSM-only worker branch, added the DFG-only-then-PSM scenario to the existing RPC integration test, ran the filtered CTest command, corrected a background-span capture assumption, and reran the test successfully.

#### Implementation Details

- Updated [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm). The existing end-to-end PSM RPC test now first submits a DFG-only build and waits for its durable task to complete. It records the published DFG generation ID, then submits the PSM product request and verifies that the resulting PSM references that exact generation. This distinguishes the PSM-only refresh route from the combined initial DFG+PSM build route.
- The PSM test continues checking bundle coherence, persisted indexed reads, provenance navigation, typed relations, proofs, explanations, dispatch and tag queries against the published products.

#### Problems and Resolutions

- The first test iteration also tried to capture `program_analysis.task.build_dfg_step` with a caller-thread `SpanCaptureScope`. The PSM task runs on a background worker, so that scope does not capture the worker span; the assertion failed even though the generation-identity assertions had passed. Removed the invalid capture assertion and kept the generation identity as the direct behavioral oracle. The span remains instrumented in the worker code; this test no longer claims that a thread-local capture proves it was emitted.
- CMake printed existing analyzer-module BMI location disagreement diagnostics during Ninja dependency regeneration. The compiler and linker continued, and the selected test passed after correction. One pre-existing `[[nodiscard]]` warning remains in the same integration test file outside this addition.

#### Validation

- First run: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput` built successfully but failed the invalid background-span-capture assertion; CTest reported 6/7 registered entries passing and the selected GoogleTest body failed after about 15.7 seconds.
- Corrected rerun of the same command: passed 7/7 registered RPC/patch-SDK CTest entries. The selected RPC integration case passed; the CTest phase took 16.55 seconds. `build.bat` reported successful completion. Stress/scale tests were disabled and snapshot mode stayed `VERIFY`.
- `git diff --check -- runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm tasks/2026-11-13_21-30-59_implement_dfg_psm_runtime_integration.md`: passed without whitespace diagnostics.

#### Performance and Process Reflection

- This slice took about 3 minutes wall-clock. The filtered build/test command ran twice: the first run was useful because it exposed an invalid telemetry-capture assumption; the corrected run passed. Compilation was incremental and serial, avoiding the known parallel MSVC module-output race. No frontend, staging, commit, agent delegation, or worktree conflict occurred.

#### Final Outcome

- The RPC integration suite now exercises a PSM build over a previously published DFG-only product and asserts exact DFG generation reuse plus PSM/bundle coherence. This closes a missing focused test for that existing worker branch; it does not establish target-overlay-only rebuild behavior or close the remaining source, memory, GC, fault/restart, frontend, P11/P12, and representative-scale gates. The overall integration goal remains active.

### Addendum - Pin all paged DFG and PSM RPC reads to one published bundle

#### Task Statement

Continue the runtime integration in the designated backend/frontend worktrees. Extend durable analysis-bundle reader leases from transparent value-flow cursors to every paginated Global DFG and PSM RPC read. A first page must bind to the exact active bundle, continuation pages must present and renew the same lease, completed pages must release it, and single-record reads must pin the selected bundle for the request duration. Reject malformed, foreign-owner, expired, or generation-mismatched pins. Keep frontend pagination and TypeScript/Python contracts aligned, document the lifecycle, and validate backend and frontend behavior.

#### Execution Timeline

- 2026-11-15 approximately 19:58 UTC: resumed the integration goal and identified paginated DFG/PSM reads as an unpinned reader path that could invalidate future bundle collection safety.
- 2026-11-15 20:00-20:06 UTC: audited all DFG/PSM page routes and added the shared RPC lease helper, generation matching, short-lived single-record leases, release on terminal/error paths, and telemetry/log attributes.
- 2026-11-15 20:06-20:09 UTC: updated TS validators and both viewers so page continuations carry the bundle pin; extended backend and frontend tests.
- 2026-11-15 20:09-20:14 UTC: regenerated Python contract artifacts, reran focused backend/frontend checks, corrected the expected-throw test's nodiscard warning, removed generated trailing whitespace, and launched the integrated analysis profile.

#### Implementation Details

- [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm) now applies one bundle reader lease to paginated DFG and PSM reads. First pages bind the active bundle; continuations validate the owner and product generation before renewal; terminal pages release; bounded single-record queries release at request end. The five-minute lease expiry bounds abandoned cursors.
- [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) verifies token stability, terminal release, foreign-owner rejection, and DFG/PSM lease spans.
- [`re-vscode/contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts) and [`re-vscode/contracts/src/programAnalysisValidation.ts`](../../re-vscode/contracts/src/programAnalysisValidation.ts) define and validate the optional reader-pin wire contract. [`re-vscode/webview/src/components/GlobalDfgViewer.tsx`](../../re-vscode/webview/src/components/GlobalDfgViewer.tsx) and [`re-vscode/webview/src/components/ProgramSemanticsViewer.tsx`](../../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx) echo pins on continuation requests.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), [`runtime/rpc/README.md`](../runtime/rpc/README.md), and [`re-vscode/contracts/README.md`](../../re-vscode/contracts/README.md) document the capability lifecycle. The documentation explicitly states that generation and physical ObjectStore collection are not implemented yet.
- [`runtime/rpc/python/tools/generate_contract.py`](../runtime/rpc/python/tools/generate_contract.py) trims generated empty behavior labels so regenerated Python API docs do not contain trailing whitespace.

#### Problems and Resolutions

- The first C++ build exposed a `JsonValue` equality assertion unsupported by the JSON value type; the assertions now compare canonical JSON or typed strings.
- A later compiler pass reported one discarded `[[nodiscard]]` result in an existing expected-error assertion in the touched integration test. Wrapped the RPC call in a lambda with an explicit `(void)` cast and rebuilt.
- `git diff --check` initially found one trailing space in generated API documentation. Updated the Python generator to trim the complete rendered label (including its prefix), regenerated the file, and confirmed the focused whitespace check passes.
- CMake continues to print non-fatal MSVC module BMI location disagreement diagnostics for two analyzer modules during Ninja dependency regeneration. Compilation, linking, and the RPC test command completed successfully.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration:BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: successful build and 7/7 registered CTest entries passed (about 17 seconds for CTest); optional stress tests remained disabled.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration:BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`: exactly 2/2 selected GoogleTests passed (about 19 seconds).
- `pnpm typecheck`: passed contracts, webview, and extension TypeScript checks.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1 tests/GlobalDfgViewer.test.tsx tests/ProgramSemanticsViewer.test.tsx tests/programAnalysisValidation.test.ts`: 3 files and 13 tests passed (about 4.7 seconds).
- `pnpm --filter @recode/contracts python:export`, `python tools/generate_contract.py`, `python tools/generate_contract.py --check`, and `pnpm --filter @recode/contracts python:check`: all passed; 154 RPC methods and 711 DTO definitions are current.
- Scoped `git diff --check` for the touched backend Runtime/RPC and generator files, and full `git diff --check` for the frontend worktree: passed. Git emitted only the repository's LF/CRLF normalization notices.
- `pnpm run dev:extension:analysis`: completed frontend and backend builds, prepared the extension package, launched the real backend, and started the ready-mode VS Code Extension Development Host. The native rebuild had 454 steps and took approximately two minutes; the output included a non-blocking Vite large-chunk advisory.

#### Performance and Process Reflection

- This continuation took approximately 16 minutes wall-clock. About 5 minutes went to implementation and contract/test updates; focused C++ build/CTest took about 20 seconds, exact direct RPC tests about 19 seconds, frontend typecheck plus selected Vitest tests about 19 seconds, and Python generation/checks under 5 seconds. The required integrated extension launch spent about two minutes rebuilding the backend; the rest was inspection and waiting for that synchronous build.
- The focused backend command was run twice: one successful build/test after the first correction, then again after the final test cleanup. The selected binary tests were run once after the last compile. Frontend typecheck/tests and Python contract checks each completed once for the final state. Scale/stress suites were not run because this slice changes only reader-lifetime behavior.
- No agent delegation, worktree conflicts, rebases, or duplicated edits occurred. Serial MSVC module compilation was retained because the repo's module build has shown analyzer BMI path disagreements under regenerated dependency graphs.

#### Final Outcome

- Every paginated DFG/PSM read now maintains a durable lease over one exact published bundle, and UI continuation calls preserve that identity. Relevant RPC, frontend, contract, generation, and formatting checks pass.
- This closes the page-reader pin slice only. Actual generation/ObjectStore reclamation, pack-aware reachability, whole-build P2 memory certification, source-manifest completeness, fault/restart matrix, remaining P11/P12 semantic and scale gates, and release-scale RPC latency/resource evidence remain open. The overall integration goal stays active.

### Addendum - Bound active analysis-bundle reader leases

#### Task Statement

Continue the Global DFG/PSM runtime integration. Ensure durable DFG/PSM bundle reader leases have a concrete project-wide admission bound so abandoned or excessive page cursors cannot grow the SQLite lease table without limit. Use indexed bounded pruning/probing, return a typed capacity error, expose observability, document the limit, and add focused tests for rejection and the query plan.

#### Execution Timeline

- 2026-11-15 20:14 UTC: resumed after page-reader leases were integrated and identified that active pin rows had a TTL but no maximum concurrent cardinality.
- 2026-11-15 20:15-20:20 UTC: added a 4,096-active-pin per-project cap. Expired pins continue to be reclaimed in bounded batches; capacity admission seeks the indexed expiry order with `LIMIT 1 OFFSET 4095`, never counting the entire table.
- 2026-11-15 20:20-20:27 UTC: added catalog coverage for capacity rejection, the expiry-index query plan and telemetry. The first build exposed a test assertion using the wrong telemetry field; corrected `result` to `outcome`.
- 2026-11-15 20:27-20:29 UTC: diagnosed and stopped a long-running test-fixture CTE whose integer/text comparison was unbounded; added an explicit integer cast and reran the focused project suite successfully.
- 2026-11-15 20:29-20:31 UTC: verified both the existing pin lifecycle test and the new capacity test directly, updated module/API documentation, and ran whitespace checks.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) exports `maximum_active_analysis_bundle_reader_pins = 4096`. `pin_active_analysis_bundle` prunes at most 64 expired leases, then probes for a 4,096th live lease using the existing `(expires_at_unix_ms,pin_id)` index. At capacity it rolls back and returns `resource_unavailable`; the span records the admission limit and capacity outcome, and catalog failure logging emits the diagnostic.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) seeds the bounded fixture cardinality and verifies rejection, telemetry, and the exact SQLite index plan. The CTE explicitly casts its bound to INTEGER because the project SQLite wrapper binds request parameters as text.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md), [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), and [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) now state the cap, bounded expired-row pruning, and outstanding physical generation/ObjectStore collection boundary.

#### Problems and Resolutions

- The initial focused build failed because the new test read nonexistent `CapturedSpanRecord::result`; the actual field is `outcome`. Corrected the test.
- A one-off direct `cmake --build` invocation failed because it ran outside the Visual Studio Developer environment and could not find MSVC's `cstddef`. Switched back to the repository's `build.bat` entry point.
- The first version of the capacity fixture used `value < ?` with a text-bound SQLite parameter. SQLite's storage-class comparison made the recursive CTE unbounded and consumed CPU. Stopped the CTest process, changed the predicate to `value < CAST(? AS INTEGER)`, and reran. The production capacity query itself remained indexed and bounded.
- The integrated extension launch from the preceding addendum remains the latest frontend launch; this cap-only slice did not modify frontend sources.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.ReaderPinAdmissionIsBoundedAndUsesExpiryIndex`: final run passed 1/1 registered CTest entry; build completed in about 11 seconds and CTest in under one second.
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.ReaderPinAdmissionIsBoundedAndUsesExpiryIndex`: exactly 1/1 GoogleTest case passed (about 1.5 seconds on the first direct run).
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.BundleReaderPinsRenewReleaseAndExpire:ProgramAnalysisCatalog.ReaderPinAdmissionIsBoundedAndUsesExpiryIndex`: exactly 2/2 pin lifecycle/capacity tests passed (about 0.43 seconds).
- Scoped `git diff --check` for the backend catalog/tests/docs and full frontend `git diff --check`: passed.
- Failed/aborted attempts were recorded: one initial project build failed on the test member name; direct `cmake --build` failed due missing MSVC environment; the first CTest attempt was terminated after the unbounded fixture CTE was identified. These were not product-code failures.

#### Performance and Process Reflection

- This continuation took about 16.5 minutes wall-clock. The new service logic and tests took roughly 4 minutes; the first reconfigured project build/test took several minutes and failed at test compilation; the final incremental build/test took about 11 seconds; direct selected tests took about 1.5 seconds and then 0.43 seconds together. Investigation of the CTE accounting issue and the stop/retry cost about 4 minutes. No full project suite was run because the added behavior is isolated to reader-pin admission; the registered CTest executable was explicitly filtered and the exact GoogleTest cases were run directly.
- The project build command ran twice: the first reached the new test compile and found the wrong telemetry member; the second exposed the unbounded fixture at runtime and was stopped; the corrected third run passed. A direct CMake build was tried once, failed immediately due environment setup, and was not repeated. The final direct test command ran twice: once for the new case and once for both lifecycle cases.
- No agents, worktree conflicts, rebases, or duplicated edits occurred. Serial MSVC module builds remain necessary for stable dependency-module output in this worktree.

#### Final Outcome

- The durable reader-pin table now has a documented 4,096-live-row per-project ceiling, bounded expiry cleanup, an indexed constant-capacity probe and typed backpressure. The new capacity and existing lease lifecycle checks pass.
- This closes lease admission only. It does not reclaim retired bundles or ObjectStore packs. Safe generation retention/GC, whole-build P2 memory certification, source-manifest completeness, remaining fault/restart scenarios, P11/P12 semantic/scale gates, and release-scale latency evidence remain open; the integration goal stays active.

### Addendum - Release duplicate Global DFG cache ownership during PSM handoff

#### Task Statement

Continue implementing the runtime Global DFG/Program Semantic Model integration. Advance the P2 residency work with a safe reduction of duplicate whole-program handoff residency: when Class Recovery copies an exact leased graph into its compact projection, allow the Global DFG directory to drop its own LRU reference while the lease retains the body. Preserve normal cache behavior for other consumers, expose the release outcome through telemetry, and add Global DFG and end-to-end PSM tests. Do not claim this bounded improvement closes the whole-build memory gate.

#### Execution Timeline

- 2026-11-15 20:32-20:38 UTC (approximate): audited the P2 gate, graph cache ownership, lease APIs, and handoff's staged graph lifetime. Confirmed a cache reference can be dropped safely without invalidating a lease or other shared owners.
- 2026-11-15 20:38-20:44 UTC (approximate): added an opt-in lease policy, exact-revision LRU release, and a lease-level outcome accessor; enabled it for Class Recovery graph handoff and aggregated the count into handoff span/log telemetry.
- 2026-11-15 20:44-20:47 UTC (approximate): added Global DFG cache ownership and Class Recovery end-to-end residency tests; documented the cache effect and the remaining P2 limitation.
- 2026-11-15 20:47-20:50 UTC (approximate): built and ran focused Global DFG tests, rebuilt Class Recovery, corrected a test-scope compile error, reran both exact tests, and ran whitespace checks.

#### Implementation Details

- [`core/contracts/global_dfg.cppm`](../core/contracts/global_dfg.cppm) adds `GlobalDfgGraphLeasePolicy::release_cached_body_after_acquire` and reports through `GlobalDfgLocalGraphLease::cached_body_reference_released()` whether the exact revision's LRU owner was removed.
- [`services/global_dfg/src/global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) removes only the directory's matching strong cache reference under the existing catalog/cache synchronization. The leased handle and any independent external owners keep the immutable body alive. Default leases retain their previous cache behavior.
- [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) opts into this behavior for whole-program projection handoff and reports successful releases in its aggregate span and structured log, including cancellation progress.
- [`services/global_dfg/tests/global_dfg_tests.cppm`](../services/global_dfg/tests/global_dfg_tests.cppm) verifies an unshared graph can be acquired under a lease after dropping the build result, remains valid while leased, and is absent from the directory resident-byte total after the release.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) verifies the whole-program builder requests and completes the cache-reference release and includes it in handoff aggregate telemetry.
- [`services/global_dfg/README.md`](../services/global_dfg/README.md), [`services/global_dfg/tests/README.md`](../services/global_dfg/tests/README.md), and [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md) explain the lifetime policy and explicitly state that later PSM queries may repopulate the LRU; the change is not a total-process memory bound.

#### Problems and Resolutions

- The first final Class Recovery test rebuild found that a broad test-text patch had moved an assertion outside the scope of its existing graph variable. The assertion was restored inside the existing projection-budget test's graph scope. No production source failure occurred.
- MSVC's module dependency graph rebuilt the Class Recovery test executable's module units after the test edit. The repository `build.bat` flow completed successfully on retry.
- The optimization only releases the Global DFG directory's cache owner. It cannot reclaim a body still owned by a concurrent lease/build result, and subsequent PSM resolver queries can reload and recache bodies. It therefore reduces a bounded source-cache/projection overlap, but P2 remains open pending total-process dense-scale measurement and a broader residency redesign.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat global_dfg --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgInventory.ProjectionLeaseCanReleaseDirectoryCacheReference`: passed the registered Global DFG CTest target; final incremental build took about 33 seconds, CTest about 0.11 seconds.
- `build\services\global_dfg\tests\global_dfg_tests.exe --gtest_filter=GlobalDfgInventory.ProjectionLeaseCanReleaseDirectoryCacheReference`: exactly 1/1 selected GoogleTest passed (about 6 ms).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.GraphHandoffReleasesDuplicateGlobalDfgCacheOwnership`: final build succeeded, including 2/2 registered Class Recovery CTest entries, in about 2 minutes of incremental module compilation and under 1 second of CTest.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.GraphHandoffReleasesDuplicateGlobalDfgCacheOwnership`: exactly 1/1 selected GoogleTest passed (about 13 ms).
- `git diff --check` scoped to changed contracts, service, tests, and documentation passed; Git emitted only LF/CRLF normalization notices.
- One intermediate Class Recovery build failed on the test-scope error noted above; it is recorded here, then the corrected build and exact test passed. No scale/stress test or full service suite was run for this bounded ownership policy.

#### Performance and Process Reflection

- This continuation took approximately 18 minutes wall-clock (20:32-20:50 UTC, estimates). Investigation/design took about 6 minutes; production/test edits and documentation took about 6 minutes; module rebuild waits took roughly 5 minutes; focused test runtime was below one second total. The final class build recompiled 23 dependent module/test steps because C++ module interfaces force broad dependency rebuilding.
- The Global DFG filtered build was run twice: an initial full dependency build plus test (~90 seconds), then a final test-only incremental build (~33 seconds) after tightening the test's graph-owner lifetime. The Class Recovery filtered build was run three times: one passed build before the final test lifetime edit (~4.4 minutes), one failed quickly on the assertion scope, and one corrected build passed (~1.8 minutes). Each exact GoogleTest binary filter was run once after the final build. The full PSM or project suite and optional scale lane were not run.
- No agent delegation, worktree conflicts, rebases, or duplicated production changes occurred. The failed intermediate test patch cost one rebuild cycle; using a narrower contextual patch would have avoided it.

#### Final Outcome

- Whole-program Class Recovery handoff can now release Global DFG's own LRU reference after acquiring an exact graph lease. Focused Global DFG and Class Recovery tests pass, and the successful-release count is available in aggregate observability even when per-graph spans are suppressed.
- This is a bounded reduction to P2, not P2 closure. The whole-program `FunctionWork` graph projection corpus and later query-driven graph cache residency remain. Dense scaling/RSS proof, broader memory redesign, generation/ObjectStore GC, source-manifest and fault/restart gates, remaining P11/P12 semantic/scale acceptance, and release-scale RPC validation remain open. The overall integration goal stays active.

### Addendum - Resolve constant-derived absolute STORE targets exactly

#### Task Statement

Continue the runtime Global DFG/Program Semantic Model integration. Fix the concrete issue found while checking the latest Class Recovery dispatch snapshots: when Low P-code computes a known absolute memory address into a temporary before `STORE`, memory resolution must retain the exact store-to-load route instead of widening it to an arbitrary may-alias edge. Keep the inference limited to proven constant-only address expressions, add a Global DFG regression, validate the dependent Class Recovery reports and suites in VERIFY mode after updating only semantically changed snapshots, and continue recording the still-open integration gates.

#### Execution Timeline

- 2026-11-15 20:50-21:08 UTC (approximate): inspected the prior handoff/cache residency changes and investigated six Class Recovery VERIFY snapshot failures. Traced the secondary `CALLIND` target loss to an exact `STORE` whose address had been computed into unique space from constants.
- 2026-11-15 21:08-21:18 UTC (approximate): changed absolute-address matching to evaluate only the store address's constant-only SSA cone and added a regression covering `INT_ADD(const, const) -> unique -> STORE -> absolute LOAD`.
- 2026-11-15 21:18-21:37 UTC (approximate): ran the selected snapshots in the global REWRITE mode, then reran the six selected tests in VERIFY. REWRITE passed; VERIFY initially triggered a CMake configuration rebuild when switching snapshot mode, so the redundant configure/build was stopped and the already-built test executable was used for the exact VERIFY cases.
- 2026-11-15 21:37-21:55 UTC (approximate): an unfiltered direct test-binary invocation was stopped after recognizing it bypassed CTest's opt-in stress exclusion. Ran the normal Class Recovery CTest wrapper, Mermaid validation, and complete Global DFG CTest target instead; all passed.

#### Implementation Details

- [`services/global_dfg/src/global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) now resolves a computed STORE address as exact for an absolute query only when `evaluate_constant_value_locked` proves the value and it equals the requested address. The evaluator is already bounded to constant values, COPYs, non-overflowing integer add/subtract, and equal-valued PHIs; dynamic or unsupported expressions remain unresolved and conservative.
- [`services/global_dfg/tests/global_dfg_tests.cppm`](../services/global_dfg/tests/global_dfg_tests.cppm) adds `GlobalDfgMemory.ConstantDerivedAbsoluteStoreAddressResolvesExactLoad`, which asserts that a constant-derived address returns one `must` constant alternative with no unresolved remainder.
- Six dependent Class Recovery report snapshots were regenerated through the shared snapshot REWRITE mode after reviewing their semantic diffs. The changes are explained by narrower exact aliasing and explicit unresolved-input frontiers for genuinely unknown call targets; the corresponding VERIFY run passes.
- Investigation confirmed this is separate from the P2 residency issue. It repairs a concrete memory-query precision defect and improves evidence consumed by PSM, but it does not bound whole-build `FunctionWork` or total process RSS.

#### Problems and Resolutions

- The first Class Recovery VERIFY run after the earlier ownership work had six report mismatches, including a missing secondary virtual dispatch route. The resolver treated a unique-space address computed from two constants as non-exact, so it only emitted may/unknown memory alternatives. The constant-only address evaluation restores the exact store relation without treating dynamic addresses as exact.
- Switching the repository-wide snapshot mode caused CMake to reconfigure and schedule a broad module rebuild. For the immediate exact VERIFY rerun, the already-built test executable was used after the REWRITE pass; the full registered CTest targets were then run with VERIFY mode.
- A direct unfiltered test executable run was stopped because direct invocation bypasses CTest's default exclusion of opt-in scale/stress cases. No product failure was inferred from that attempt; the correctly scoped full CTest target passed.
- The first broad diff inspection was noisy because the worktree contains many existing modifications and generated reports from the overall task. Validation and implementation ownership were kept to the Global DFG resolver/test and the six snapshot mismatches; no unrelated changes were staged or reset.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='REWRITE'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter='ClassRecoveryDispatchIntegration.TracksVbptrTableSelectionAcrossConstructionPhases:ClassRecoveryStaticDispatchIntegration.ExternalObjectDispatchShapeRemainsUnknown:ClassRecoveryStaticDispatchIntegration.ResolvesCallindThroughLocallyStoredVptr:ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget:ClassRecoveryPoolLifetimeIntegration.KeepsReusedPoolSlotVptrViewsInSeparateLifetimeEpochs:ClassRecoveryControlTransferIntegration.BranchindSwitchEdgesStaySeparateFromCallindDispatch'`: passed; the command regenerated the semantically changed selected snapshots after the first VERIFY run exposed six mismatches. Mode switching caused a broad module rebuild taking about 4-5 minutes.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter='ClassRecoveryDispatchIntegration.TracksVbptrTableSelectionAcrossConstructionPhases:ClassRecoveryStaticDispatchIntegration.ExternalObjectDispatchShapeRemainsUnknown:ClassRecoveryStaticDispatchIntegration.ResolvesCallindThroughLocallyStoredVptr:ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget:ClassRecoveryPoolLifetimeIntegration.KeepsReusedPoolSlotVptrViewsInSeparateLifetimeEpochs:ClassRecoveryControlTransferIntegration.BranchindSwitchEdgesStaySeparateFromCallindDispatch' --gtest_color=no` with `RECODE_TEST_SNAPSHOT_MODE=VERIFY`: all six selected cases passed in 1.32 seconds.
- `ctest --test-dir build --output-on-failure -R '^class_recovery_tests$'` with `RECODE_TEST_SNAPSHOT_MODE=VERIFY`: passed the normal Class Recovery corpus (324 tests; opt-in stress cases remain excluded by the CTest wrapper) in 194.36 seconds.
- `ctest --test-dir build --output-on-failure -R '^class_recovery_mermaid_validation$'`: passed in 22.96 seconds.
- `ctest --test-dir build --output-on-failure -R '^global_dfg_tests$'` with `RECODE_TEST_SNAPSHOT_MODE=VERIFY`: passed the full registered Global DFG target, including the new memory regression, in 1.99 seconds.
- `git diff --check` on the changed resolver and test files: no whitespace errors; Git printed only the repository's LF/CRLF normalization notice.
- Failed or stopped attempts: the initial Class Recovery VERIFY run had six expected snapshot mismatches before REWRITE; one redundant CMake build triggered by a snapshot-mode environment change was stopped; one direct unfiltered binary run was stopped to avoid accidentally running opt-in stress tests outside CTest. The final correctly scoped VERIFY CTest runs passed.

#### Performance and Process Reflection

- This continuation took approximately 65 minutes wall-clock (about 20:50-21:55 UTC; estimates based on the previous addendum and command durations). Investigation and semantic diff review took about 18 minutes; code/test editing about 10 minutes; snapshot-mode rebuild and rewrite about 10 minutes; final full Class Recovery validation took 194 seconds, Mermaid validation 23 seconds, Global DFG validation 2 seconds, and selected VERIFY tests 1.32 seconds. The remaining time covered command setup, inspecting the large snapshot diff, and updating task documentation. The normal CTest wrapper was used for the full Class Recovery target to preserve optional-stress exclusion.
- The Class Recovery full test target ran twice in this continuation: the first VERIFY pass identified six snapshot-only differences (about 239 seconds including the registered Mermaid check), and the final VERIFY pass passed (194 seconds). REWRITE ran once for the six named cases and rebuilt dependent modules. Mermaid validation ran once separately; the full Global DFG target ran once. A direct all-tests invocation was stopped once after discovering that it bypassed the CTest stress filter. Snapshot-mode switching induced one unnecessary configure/rebuild attempt, which was stopped rather than polled or allowed to duplicate the full build.
- No agent delegation, worktree conflicts, rebases, or duplicated implementation edits occurred. Future snapshot rewrites should be preceded by a compact semantic diff review, and full suite invocations should always use CTest when stress tests are opt-in.

#### Final Outcome

- Constant-derived absolute STORE addresses now resolve to exact matching loads when and only when the SSA address expression is statically proven. The new Global DFG regression, all 324 normal Class Recovery tests, Mermaid validation, and the full Global DFG test target pass in VERIFY mode.
- This closes the observed resolver precision bug and its dependent report regressions. It does not close P2's whole-build memory bound, retired bundle/ObjectStore GC, remaining fault/restart and source-manifest completeness gates, P11/P12 semantic and scale acceptance, or representative 200k-function RSS/latency validation. The runtime integration goal remains active.

### Addendum - Sample the PSM memory envelope at cooperative checkpoints

#### Task Statement

Continue closing the plan's P2 whole-build residency risks. Runtime already samples process-private growth periodically and routes the observed limit through Class Recovery's cancellation callback. Make the callback synchronously sample at its existing safe cancellation checkpoints so a build does not have to wait for the 100 ms sampler timer to notice a budget crossing. Add focused coverage, update module documentation, and keep the limitation explicit: this is cooperative sampled containment, not allocator-level enforcement or P2 closure.

#### Execution Timeline

- 2026-11-15 21:55-21:59 UTC (approximate): audited the current P2 memory gate, runtime sampler, 512 MiB detached projection policy, and the documented 6 GiB process-growth envelope. Confirmed the Class Recovery callback only read the sampler's last background observation.
- 2026-11-15 21:59-22:02 UTC (approximate): changed the cancellation callback to take a synchronous process sample at each safe checkpoint and added a sample-count accessor/test for immediate sampling.
- 2026-11-15 22:02-22:04 UTC (approximate): updated Runtime Program Analysis and test README documentation to distinguish checkpoint sampling from a hard memory cap.
- 2026-11-15 22:04-22:09 UTC (measured command duration ~4m20s): built the project test target. The source change caused a broad 255-step C++ module dependency rebuild; compilation completed successfully.
- 2026-11-15 22:09-22:10 UTC: ran the exact two selected tests directly and then the normal project test wrapper. Both selected tests and the full Runtime Project suite passed.

#### Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) now checks an external task stop first, then calls `ProcessMemorySpanSampler::sample_now()` before asking whether the growth envelope was crossed. Class Recovery can therefore stop at its next regular cancellation checkpoint based on a fresh measurement.
- [`runtime/program_analysis/process_memory_sampler.cppm`](../runtime/program_analysis/process_memory_sampler.cppm) exposes a read-only successful-sample count for diagnostics/tests and documents that `sample_now()` is for safe checkpoints as well as publication boundaries.
- [`runtime/program_analysis/tests/process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) adds a host-gated regression that checks a synchronous sample advances the count without waiting for the periodic sampling interval. The test skips only when the host has no process-memory counters.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) describe the new checkpoint behavior and retain the warning that a long single allocation or work interval can still overshoot.

#### Problems and Resolutions

- The current memory budget is a process-private growth envelope sampled every 100 ms, while the algorithm polls cancellation at its own safe points. Previously, those safe points read only the latest timer sample. The callback now samples synchronously before returning, reducing detection delay to the next analyzer checkpoint.
- C++ module dependency rebuilding was much broader than the changed Runtime Project module: the focused `build.bat project` command rebuilt 255 steps, including transitive service/analyzer BMI dependencies. This was expected from the build graph; no compilation failure occurred.
- The sampler remains cooperative. A single allocation or non-polling code segment can cross the threshold before the next checkpoint; unrelated process growth is included, and hosts without sample support do not enforce the policy. No hard-cap claim is made.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisProcessMemorySampler.SynchronousCheckpointSampleAdvancesTheCounter:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration'`: passed 1/1 registered CTest executable after a successful 255-step build; CTest took 14.60 seconds.
- `build\runtime\project\tests\recode_project_tests.exe --gtest_filter='ProgramAnalysisProcessMemorySampler.SynchronousCheckpointSampleAdvancesTheCounter:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration' --gtest_color=no`: 2/2 selected GoogleTest cases passed in 14.163 seconds (the durable DFG task took 14.163 seconds; the sampler test took less than 1 ms).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY`: passed the complete registered Runtime Project test executable in 55.76 seconds; opt-in scale/stress tests remained disabled by the wrapper.
- `git diff --check` for the changed runtime sampler, project session, tests and README files: passed with only the worktree's LF/CRLF normalization notice.
- No command failed. The full class-recovery, global-DFG and Mermaid suites recorded in the preceding addendum remain the latest validation for those service layers.

#### Performance and Process Reflection

- This increment took approximately 15 minutes wall-clock (about 21:55-22:10 UTC). Investigation and integration-point review took about 4 minutes; editing and docs about 4 minutes; the build took 4 minutes 20 seconds; selected tests took 14 seconds; full Runtime Project CTest took 55.76 seconds; report and final diff checks took the remaining few minutes.
- The project build command ran once and compiled 255 steps. The exact filtered CTest wrapper ran once, followed by the selected executable filter once and the complete project CTest wrapper once. The full project run was retained because the changed callback is wired into the durable analysis task, and it completed in under one minute after the build.
- No agents, worktree conflicts, rebases, or duplicated edits occurred. A future code organization that isolates task cancellation policy from the large project-session module could reduce the current broad BMI rebuild cost.

#### Final Outcome

- PSM task cancellation now takes a fresh process-memory sample at each Class Recovery cancellation checkpoint; the new sampler test, durable DFG task test, and full Runtime Project suite pass.
- This reduces sampled-budget detection lag but is not a hard allocator budget. The build still retains corpus-proportional detached semantic facts, and P2 still requires a total memory accounting/streaming or spillable working set plus measured resource gates. Physical generation/ObjectStore GC, remaining fault/restart gates, P11/P12 and release-scale validation also remain open; the integration goal stays active.

### Addendum - Revalidate the PSM build through backend RPC

#### Task Statement

After changing Runtime PSM memory checks, rebuild and execute the end-to-end backend RPC scenario that creates a DFG generation and then builds/publishes its PSM product. Validate under snapshot VERIFY and preserve the repository's stress-test exclusion. This is a focused integration check of the task queue, project runtime, PSM catalog, snapshot/query projection and RPC response path.

#### Execution Timeline

- 2026-11-15 22:10-22:23 UTC (approximate): ran the filtered RPC build/test command. The changed project-session module caused a 474-step broad module rebuild; CTest then ran the selected suite and its registered SDK/debugger companions.
- 2026-11-15 22:23-22:24 UTC: directly reran the exact PSM RPC GoogleTest case to confirm that the selected test was actually executed, not only that the CTest executable exited successfully.

#### Implementation Details

- No production code changed in this validation-only increment. It verifies the updated synchronous memory-check callback in the real `build DFG -> build PSM -> publish PSM -> query/report` backend task route.
- The filtered scenario is [`runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm), `BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`.

#### Problems and Resolutions

- During CMake dyndep regeneration, the build printed the known disagreement between by-name and synthesized BMI paths for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. Ninja continued and completed linking; no compiler error resulted.
- Build output also contained existing C4251/D9025 warnings and a C4834 warning in `backend_service_search_tests.cppm`; none was introduced by the sampler changes and none failed the build.
- The CTest wrapper launched seven registered RPC/SDK entries, including companion shards. The direct GoogleTest run below independently confirms the intended PSM build/publication case passed exactly once.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput'`: build succeeded after 474 dependency steps; all 7/7 registered CTest entries passed in 19.44 seconds. The PSM integration CTest body took 19.29 seconds.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput' --gtest_color=no`: exactly 1/1 selected GoogleTest passed in 15.945 seconds (test body 13.886 seconds).
- The complete Runtime Project suite passed in the preceding addendum (1/1 CTest target, 55.76 seconds); full Class Recovery and Global DFG suites also passed in the preceding resolver addendum.
- No code changes were made during this validation-only increment; `git diff --check` was already run for the affected sampler/project/test/docs files in the preceding addendum.

#### Performance and Process Reflection

- This validation increment took approximately 14 minutes wall-clock (about 22:10-22:24 UTC). The RPC build and dependency regeneration took about 13 minutes; the CTest run took 19.44 seconds and direct GoogleTest took 15.945 seconds. Most of the cost was unrelated module BMI regeneration after a central project-session dependency changed.
- The filtered RPC command ran once. The direct exact GoogleTest case ran once for test-count evidence. The test wrapper was used for registered validation and optional stress tests remained disabled.
- No agent, worktree, rebase, or parallel-edit conflicts occurred. Broad dependency regeneration cost was measured rather than hidden; isolating the cancellation policy from `project_session.cppm` could reduce future rebuilds.

#### Final Outcome

- The PSM task build/publication path passed through the backend RPC integration fixture after synchronous memory sampling was added; all 7 associated CTest registrations and the exact 1-test case passed.
- This validates the changed runtime path, not the full integration plan. P2 whole-build memory closure, pack-aware physical GC, broader fault/restart coverage, P11/P12 and release-scale latency/RSS evidence remain open.

### Addendum - Re-run the sparse 200,000-function PSM scale gate

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan. Re-run the exact opt-in 200,000-function Class Recovery scale case under snapshot VERIFY to obtain current memory and timing evidence after the recent graph-handoff and memory-accounting work. Enable only this stress test through `build.bat`; preserve default stress exclusion and verify system memory and disk headroom before starting. Treat this sparse synthetic case as a measurement, not as proof of the 10-million-operation density tier or end-to-end Runtime scale.

#### Execution Timeline

- 2026-11-15 22:29 UTC: checked goal state, plan gates, and remaining P2/GC/tag-overlay work; checked free physical memory, system commit headroom, and C: free space before considering a high-memory test.
- 2026-11-15 22:31 UTC (approximate): started only `ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts` with `--include-stress-tests` and snapshot VERIFY. The build reconfigured the existing CMake tree for the opt-in mode and rebuilt 205 dependency steps.
- 2026-11-15 22:34-22:38 UTC (approximate): CTest executed the selected stress case. Intermediate process observations showed about 2.2-2.5 GiB private bytes while the test constructed the fixture; system and disk headroom remained above the test's observed needs.
- 2026-11-15 22:39 UTC (approximate): CTest passed both registered Class Recovery entries (the selected main test executable and loader-identity companion). Read the generated, non-golden performance artifact for exact phase counters and timings.
- 2026-11-15 22:40 UTC: confirmed the stress run did not modify tracked report snapshots and prepared this result addendum.

#### Implementation Details

- No production code changed in this measurement-only increment. The exercised test is [`services/class-recovery/tests/class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm), and the generated machine-dependent result is [`build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md).
- The fixture inventories 200,000 functions and 400,000 Low P-code operations; the semantic model contains 999,999 occurrences, 399,999 relations, 199,999 contexts, and 199,999 implicit entry ports. Its two-operation-per-function construction is a sparse fan-in case.
- This run observed 2,411,192,320 bytes of private-memory growth during Global DFG graph publication and 1,098,813,440 bytes of additional private-memory high-water growth during semantic-model construction. Absolute phase peaks were 2,414,030,848 and 3,504,054,272 private bytes respectively; semantic-build peak working set was 3,407,011,840 bytes. The report estimates 866,466,144 bytes of detached projection payload under its conservative per-function-profile assumption and records 712,866,681 encoded bytes in the body store.
- The measured semantic build completed in the test's sampled window of 4,807 observations at a 25 ms interval; the entire selected main CTest took 223.79 seconds. Earlier historical sparse 200k runs in the design document recorded higher absolute private peaks, so this result is evidence for the current run, not a controlled before/after performance claim.

#### Problems and Resolutions

- Enabling the optional stress lane triggered a broader CMake regeneration and rebuilt 205 module/test steps before execution. The build completed successfully; this was setup cost rather than a source failure.
- The opt-in test was run only after checking approximately 15.22 GiB free physical memory, 18.68 GiB available commit, and 25.12 GiB free disk. During execution the process remained below roughly 2.5 GiB private memory in sampled shell observations, and the test completed without resource exhaustion.
- The stress command ran only the exact 200k case. The wrapper also ran its registered loader-identity companion. It did not run the disabled 100k dense-type case, million-LOAD tier, or 10-million-operation tier.
- No tracked generated report snapshots changed. The ignored performance artifact is retained under `build/` for this local measurement and is not a stable project-data contract.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter='ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts'`: build succeeded after 205 steps; 2/2 registered CTest entries passed. The exact stress test took 223.79 seconds; total CTest time was 224.17 seconds.
- The generated performance artifact reports 200,000 graph-body records, 400,000 operations, and the phase memory values summarized above. Intermediate live shell observations reported minimum sampled headroom of about 11.95 GiB free physical memory, 15.49 GiB available commit, and 24.64 GiB free disk.
- `git diff --check -- tasks/2026-11-13_21-30-59_implement_dfg_psm_runtime_integration.md`: passed. A scoped `git status` check confirmed no tracked stress report snapshot was changed.
- The test was not run directly outside CTest; `build.bat` retained the repository's registered stress filtering and selected only the requested GoogleTest name.

#### Performance and Process Reflection

- This continuation took approximately 11 minutes wall-clock (about 22:29-22:40 UTC). Plan/status review and preflight took about 4 minutes; the stress-enabled dependency rebuild took about 3 minutes; the exact CTest scenario took 224.17 seconds; performance-artifact inspection and report update took about 2 minutes.
- The `build.bat` command ran once, performed one broad opt-in configure/build, and passed. One CTest run executed two registered entries, with the main stress scenario passing in 223.79 seconds. Memory/disk preflight and two lightweight during-run resource observations ran once each. No full project, frontend, or dense-stress suite was repeated.
- The initial repository/module regeneration is expensive when flipping the stress option; a separate configured build directory for optional stress runs could reduce that cost and avoid toggling the regular build cache. No agent delegation, worktree conflicts, rebases, or duplicated implementation occurred.

#### Final Outcome

- The sparse 200,000-function Class Recovery gate passes after the latest service changes and produces fresh memory telemetry. The most relevant current result is approximately 3.50 GiB absolute private-memory peak during PSM construction for this 400,000-operation synthetic fan-in case.
- This result does not close P2: the stage still has corpus-proportional detached work, and the measurement does not enforce a hard allocator budget. It also does not close the dense 10-million-operation tier, Runtime reopen/GC/concurrent-query scale gates, ObjectStore pack-aware collection, source-manifest completeness, the full crash/restart matrix, or release-scale RPC latency. The overall integration goal remains active.

### Addendum - Align the Runtime PSM projection admission with the sparse 200k gate

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model runtime integration plan. The Runtime PSM task used a 512 MiB estimated detached-graph projection cap, while the fresh sparse 200,000-function fixture measured an 866,466,144-byte projection payload. Raise the Runtime cap enough to admit that known planning-scale workload, retain the separate sampled process-growth safeguard, expose the effective task limits in telemetry, and verify that the 200k model remains complete under the Runtime-equivalent cap. Re-run the focused Runtime task and backend RPC paths. Do not characterize these cooperative limits as a hard allocator bound or as closing P2.

#### Execution Timeline

- 2026-11-15 22:40-22:44 UTC (approximate): compared the fresh sparse 200k performance artifact against Runtime's current 512 MiB `ClassRecoveryBuildPolicy` cap and confirmed the service would truncate this workload at the graph-handoff stage.
- 2026-11-15 22:44-22:47 UTC: introduced a named 1.5 GiB Runtime graph-projection policy, retained the separate 6 GiB sampled process-growth limit, added PSM task limit attributes, and updated the sparse 200k stress fixture to use the Runtime-equivalent cap.
- 2026-11-15 22:47-22:50 UTC: added a focused runtime policy test and updated the Program Analysis module/test documentation. A first multi-file patch did not match the current test README text and applied no changes; the files were reread and the patch was reapplied against the actual wording.
- 2026-11-15 22:50-22:54 UTC (approximate): rebuilt and ran the exact 200k stress test with the new 1.5 GiB cap; it passed, and the generated performance artifact was inspected.
- 2026-11-15 22:54-22:56 UTC (approximate): rebuilt the Runtime Project target and ran the new policy test, synchronous sampler regression, and durable project PSM task test; all passed.
- 2026-11-15 22:56-22:58 UTC (approximate): rebuilt the RPC target and ran the DFG-to-PSM publication integration test through CTest, then directly confirmed exactly one selected GoogleTest case passed.
- 2026-11-15 22:58 UTC: ran scoped whitespace checks and prepared this addendum.
- 2026-11-15 22:59-23:04 UTC (approximate): tried asserting the durable worker's build-limit span with the in-memory capture scope; the task published successfully, but the assertion exposed that the test-local scope does not cross the persistent queue's dispatcher-thread boundary. Removed that assertion, extracted a synchronous span-attribute helper, and added direct attribute coverage; the Runtime Project policy/sampler/task regression passed in 14.16 seconds.
- 2026-11-15 23:05-23:11 UTC (approximate): the corrected RPC build/test was already running in the worktree. A redundant retry briefly collided on an object file and failed before tests; process inspection found the original Ninja build, which completed its remaining 84 steps and passed 7/7 CTest registrations in 16.94 seconds. Updated the Project Runtime README so its reader-pin status agrees with the implemented RPC behavior, then reran scoped whitespace validation.
- 2026-11-15 23:16-23:34 UTC (approximate): ran the complete ordinary RPC CTest set with stress tests disabled. Five registrations passed, while one shared-fixture shard exposed an order-dependent `types/get` page assumption. Confirmed the test passes by itself, changed it to query the known type ID through the bounded `typeIds` mode, then rebuilt and passed the exact filtered regression across all seven CTest registrations.
- 2026-11-15 23:35-23:48 UTC (approximate): the next complete RPC run exposed a second shared-project test dependency: `GeneratedCallInstructionMapsToCallExpression` found no instructions after earlier tests had refreshed the shared project. A clean-project fixture rule was added for that concrete machine-code assertion; the two-case order regression passed across seven registrations.
- 2026-11-15 23:48-23:57 UTC (approximate): repeated the full unfiltered RPC CTest suite with both test fixes; all 6 registrations passed, including all four integration shards, in 496.47 seconds. Stress tests remained disabled.

#### Implementation Details

- [`runtime/program_analysis/process_memory_sampler.cppm`](../runtime/program_analysis/process_memory_sampler.cppm) now defines `runtime_psm_maximum_graph_projection_bytes` as 1,536 MiB. Its comment records the measured sparse fixture estimate and clarifies that the separate 6 GiB process-private growth envelope remains the cooperative process-level safeguard.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) uses that named cap instead of the previous 512 MiB literal and attaches maximum functions, graph-projection bytes, occurrences, and work items to the PSM build span. This makes the admission policy visible for an individual runtime build without changing the PSM solver.
- [`runtime/program_analysis/tests/process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) asserts that the named projection cap exceeds the measured 866,466,144-byte sparse fixture estimate and remains below the independent 6 GiB growth envelope.
- [`services/class-recovery/tests/class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) sets the 200k inventory case's `maximum_estimated_graph_projection_bytes` to the Runtime-equivalent 1.5 GiB. The test therefore proves that this full sparse inventory fits the Runtime graph-handoff cap rather than relying on the service's larger default.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) document the cap, the measured sparse workload basis, and the remaining cooperative-accounting limitation.
- [`runtime/project/README.md`](../runtime/project/README.md) now describes durable reader pins on paginated DFG/PSM reads accurately; it no longer lists bundle pinning for those pages as an open gate. Physical pack-aware collection remains open.
- Current repeated 200k measurements: the conservative pre-intern projection estimate remains 866,466,144 bytes. The latest run's absolute private-memory peaks were 2,417,180,672 bytes during DFG publication and 3,497,140,224 bytes during PSM construction; semantic-build private growth above its phase baseline was 1,088,753,664 bytes, with a 3,410,272,256-byte working-set peak. These are sampled process counters for a sparse synthetic fixture, not allocator attribution.

#### Problems and Resolutions

- The prior 512 MiB Runtime cap was below the measured 866 MiB detached-projection estimate for the 200k sparse fixture. Because partial results are permitted, the build would otherwise have produced a declared partial PSM even though the corresponding full service workload fits under the 1.5 GiB cap. The Runtime configuration now admits it, and the exact scale test verifies a full model under the same cap.
- The expanded graph-projection allowance can retain up to 1 GiB more estimated detached payload than the former cap. The measured fixture consumed about 0.81 GiB, and its latest whole-process private peak during PSM construction was about 3.50 GiB, below the existing 6 GiB sampled-growth ceiling on the tested machine. Denser inputs can still reach a declared cap or the sampled process limit.
- The 6 GiB process-growth check is sampled and cooperative; it is not an allocator-enforced bound and does not prevent overshoot during one long allocation. `FunctionWork` remains corpus-proportional, so P2 is improved for a concrete admitted workload but remains open.
- A follow-up attempt to capture the asynchronous `program_analysis.task.build_psm_snapshot` worker span using the test-only in-memory `SpanCaptureScope` failed (CTest binary: 15.35 seconds; selected case body: 13.195 seconds). The durable queue restores its persisted W3C `traceparent` on the dispatcher thread; the in-memory test scope is thread-local and is not serialized through that queue, so it cannot observe the worker span. This was a test-harness context propagation mismatch, not a failed PSM task: the durable task had completed and published its generation before the capture assertion failed. The async capture assertion was removed and replaced by a synchronous unit test of the same span-attribute helper, plus the existing end-to-end durable task/RPC publication tests.
- A redundant RPC retry overlapped the still-running original post-revert build and failed after approximately 12 seconds with MSVC `C1083: Cannot open compiler generated file ... Permission denied` while both builds targeted the same object tree. The original build was allowed to finish; it compiled all 84 queued steps and its 7/7 CTest registrations passed. The overlapping retry was not treated as a product failure and no build process was forcefully terminated.
- The first full ordinary RPC run exposed one test-only order dependency: `DataTypeFamiliesCrudAndImpact` searched only the first 64-row default `types/get` page for a newly created type. Earlier PDB scenarios in the same shared test fixture can fill that page. The product correctly provides an indexed `typeIds` lookup; the test now uses that selected-ID form for the renamed summary while preserving its separate first-page batching assertions. The unmodified failing case passed when run alone, confirming the page-order dependency; the changed exact test passed.
- The RPC dependency regeneration printed the existing CMake dyndep disagreement for the by-name and synthesized BMI paths of `analyzer_pdb_universal` and `analyzer_demangler_microsoft`, plus existing compiler warnings. Ninja continued, linked the backend/tests, and the selected suites passed.
- The initial documentation patch failed to match one README paragraph and changed no files. After inspecting the exact text, the patch was reapplied successfully. One earlier checklist `rg` command also treated a leading hyphen in its pattern as an option; it was rerun with `--` and returned the intended unchecked items.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='2'; .\build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter='ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts'`: build succeeded; 2/2 registered CTest entries passed. The exact 200k stress case took 219.96 seconds and asserted the full inventory/model under the new 1.5 GiB projection cap.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisProcessMemoryBudget.RuntimeProjectionBudgetCoversSparseTwoHundredThousandFixtureEstimate:ProgramAnalysisProcessMemorySampler.SynchronousCheckpointSampleAdvancesTheCounter:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration'`: build succeeded; the registered Runtime Project test executable passed in CTest (16.28 seconds).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput'`: 359 dependency/build steps succeeded; all 7 registered CTest entries passed in 15.39 seconds, with the main RPC test taking 15.30 seconds.
- `build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput' --gtest_color=no`: exactly 1/1 selected GoogleTest passed; test body 12.973 seconds, total 15.068 seconds.
- After removing the unsupported asynchronous span capture assertion, `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput'` completed the outstanding 84-step RPC target build and passed all 7 CTest registrations in 16.94 seconds. The selected DFG-to-PSM RPC case passed in the main registration; the other registrations were empty shards/adjacent RPC checks.
- The first full ordinary RPC command (`.\build.bat rpc --test --snapshot-mode=VERIFY`, no filter, stress tests disabled) ran all 6 CTest registrations for 468.04 seconds and failed only `BackendServiceIntegrationTest.DataTypeFamiliesCrudAndImpact` in shard 2; the shard ran 63 cases, with 61 passed, 1 skipped, and 1 failed. `build/Testing/Temporary/LastTest.log` records the exception from `find_type_summary`: the `type.rpc.struct` summary was outside the default 64-row page.
- Before changing the type-summary test, its exact filtered case passed standalone through the RPC wrapper (7/7 registrations, total 8.03 seconds). After changing it to use the documented bounded `typeIds` lookup, that exact filtered case again passed all 7 registrations (total 7.87 seconds).
- The second full ordinary RPC run lasted 420.65 seconds and failed only `BackendServiceIntegrationTest.GeneratedCallInstructionMapsToCallExpression` in the main shard. Its diagnostic showed an empty `instructions/get` range for `mutual_beta` after shared-project scenarios had run; the exact filtered test passed standalone. The fixture now gives this concrete CALL/listing assertion a fresh project root. The order pair `FunctionSourceRefreshOnlyQueuesDurableWork:GeneratedCallInstructionMapsToCallExpression` then passed all 7 registrations (11.52 seconds).
- The third full ordinary RPC run (`.\build.bat rpc --test --snapshot-mode=VERIFY`, no filter, stress tests disabled) passed 6/6 CTest registrations in 496.47 seconds: main shard 393.48 seconds, shard 3 371.65 seconds, shard 2 457.31 seconds, shard 1 495.73 seconds, with patch SDK runtime passing as well. The changed type and listing tests therefore passed in their normal complete-suite execution.
- The full Runtime Project test command (`.\build.bat project --test --snapshot-mode=VERIFY`, no filter) passed its sole registered CTest target in 55.45 seconds. Stress tests were disabled by default.
- The attempted overlapping retry of the same RPC command failed before tests with MSVC `C1083` object-file access denied, after about 12 seconds. Process inspection showed an already-running `cmake --build ... recode_runtime_rpc_tests` in this worktree. Waiting for that build (rather than interrupting it) resulted in the successful 84-step build and 7/7 validation above.
- The Runtime Project policy/sampler/durable-task command was rerun after extracting the telemetry helper and passed 1/1 registered target in 14.16 seconds. The synchronous helper regression checks the four effective PSM build-limit span attributes; async durable span capture is not claimed by the in-memory test.
- `git diff --check` over the changed runtime policy, task, test, and README files: passed; Git reported only the known LF-to-CRLF normalization notice.
- Default stress exclusion remains intact: ordinary project/RPC wrappers were invoked without `--include-stress-tests`; only the exact sparse 200k test used that explicit option.

#### Performance and Process Reflection

- The initial cap/policy increment took about 18 minutes wall-clock (approximately 22:40-22:58 UTC); the telemetry follow-up and verification continued through approximately 23:57 UTC. Inspection/policy analysis and test triage took about 8 minutes; code, tests, and documentation took about 6 minutes; the sparse 200k fixture took 220 seconds; the Runtime Project full suite took 55.45 seconds; and the RPC validation included a 359-step build, a later 84-step build, a 25-step module rebuild, 15-second focused runs, two failed full-suite runs (468.04 and 420.65 seconds), and a final passing full suite (496.47 seconds). A redundant overlapping retry consumed about 12 seconds before failing on a shared object-file write. Most wall-clock time in this continuation was spent awaiting four complete RPC shards per full run.
- The stress-enabled `build.bat class_recovery` command ran once for the updated 200k scenario. The full Runtime Project suite ran once. The Runtime Project focused command ran twice for the same three selected cases (once before and once after extracting the span helper). The RPC full suite ran three times: the first and second runs each exposed a different test isolation assumption, and the third passed all six CTest registrations. Focused RPC commands also ran for the DFG→PSM test, the type-summary test, and the source-refresh/CALL listing pair; each passed. One RPC assertion-bearing telemetry test failed once before being replaced with synchronous attribute coverage, and one redundant overlapping build failed before tests due object-file contention. One memory-counter preflight was performed before the scale workload.
- A policy constant in `process_memory_sampler.cppm` and its use from `project_session.cppm` invalidate a broad Runtime dependency graph: the Runtime Project build rebuilt 95 steps, and the RPC build rebuilt 359 steps. This is the expected module dependency cost of central Runtime policy changes; a future small policy/configuration module could isolate compilation work.
- No agent, worktree, rebase, or duplicated implementation conflicts occurred; the one overlapping same-worktree build is documented above. No test-generated tracked reports were intentionally rewritten; the non-golden performance artifact under `build/` was refreshed with current machine-specific counters.

#### Final Outcome

- Runtime PSM now admits the complete sparse 200,000-function fixture under the same 1.5 GiB graph-projection cap, exposes its work limits through OTel, and retains the separate 6 GiB cooperative process-memory safeguard. The scale case, policy/sampler tests, durable project PSM task, and end-to-end backend RPC PSM publication test pass.
- All four effective build-limit attributes are verified on a synchronously captured PSM build span. A durable asynchronous worker span was not captured through the in-memory test scope because that scope is not carried by the persistent queue; this implementation detail is documented rather than represented as tested async propagation.
- Full ordinary Runtime Project (1/1 CTest target) and RPC (6/6 registrations, including all shards) suites now pass with snapshot VERIFY and default stress exclusion. The two RPC failures found in earlier full runs were test isolation assumptions; their focused order regressions and the final unfiltered suite pass.
- The cap change is based on one sparse 400,000-operation synthetic workload. It does not close whole-build P2 residency or prove the 10-million-operation density tier, 200k end-to-end Runtime persistence/reopen/GC/concurrent-read behavior, physical pack-aware collection, remaining crash/fault cases, or release-scale RPC latency. The integration goal remains active.

### Addendum - Revalidate Global DFG and Class Recovery after Runtime changes

#### Task Statement

Continue the Global DFG and Program Semantic Model Runtime integration. Rebuild and run the complete ordinary Global DFG and Class Recovery test targets under snapshot `VERIFY` after the Runtime policy, RPC isolation, and report-stability changes. Keep optional stress tests disabled for these ordinary suites, record exact registered-test results, and continue against the plan's remaining unchecked implementation and acceptance gates.

#### Execution Timeline

- 2026-11-15 23:58 UTC (approximate): inspected the latest CTest log and found it contained the RPC suite result rather than a reliable Global DFG result for the intended command; confirmed no build/test process remained.
- 2026-11-15 23:59-2026-11-16 00:00 UTC (approximate): reran `global_dfg` with snapshot `VERIFY`; build completed and its sole registered test passed.
- 2026-11-16 00:00-00:08 UTC (approximate): built and ran the ordinary `class_recovery` target with snapshot `VERIFY`; all three registered tests passed, including report Mermaid validation. The wrapper left optional stress tests disabled.
- 2026-11-16 00:09-00:12 UTC: ran the separately registered query-index spill and source-node test targets under snapshot `VERIFY`; both passed. The spill-target Ninja regeneration printed CMake module-location disagreement diagnostics but still built, linked, and passed its test.
- 2026-11-16 00:12 UTC: rechecked the outstanding plan checklist and ran scoped whitespace validation; major scale, persistence-GC, source-manifest, and whole-build-memory gates remain open.

#### Implementation Details

- No product code changed in this validation-only increment. The tested implementations and reports remain in [`services/global_dfg`](../services/global_dfg), [`services/class-recovery`](../services/class-recovery), and the integration plan [`todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md).
- The existing plan's remaining unchecked gates were reviewed rather than silently treated as complete. These include source manifest completeness, stable persistent graph anchors and repository/lease paths, paged PSM persistence/query, P2 bounded whole-build residency, durable task restart/publication/GC, bounded RPC query plans, frontend graph/PSM exploration, and P11/P12 scale/fault evidence.

#### Problems and Resolutions

- The previous tool output was truncated after a large command, and its latest `LastTest.log` was for the full RPC run. To avoid assuming that the intended Global DFG command had run, reran it with output redirected to a task-specific log and printed only its final summary.
- Both focused target wrappers reused the existing CMake configuration. No source or test failure occurred. Existing Git line-ending normalization notices appeared during `git diff --check`; no whitespace errors were reported.
- The isolated query-index spill build printed CMake dyndep module-location disagreements for existing Core/Observability module outputs. Ninja continued and the selected target passed. This is a build-system diagnostic worth tracking; it is not counted as a source/test failure, and no generated dependency files were manually edited.
- The passing ordinary suites do not close the plan's remaining system-level gates; the task and goal remain active.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat global_dfg --test --snapshot-mode=VERIFY`: build succeeded and CTest passed `global_dfg_tests` (1/1, 2.55 seconds). Stress tests were disabled. Full captured output: [`global_dfg_verify.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_global_dfg_verify.log).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=VERIFY`: build succeeded and CTest passed `class_recovery_tests`, `class_recovery_loader_identity_tests`, and `class_recovery_mermaid_validation` (3/3, 233.91 seconds). Stress tests were disabled. Full captured output: [`class_recovery_verify.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_class_recovery_verify.log).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery_spill --test --snapshot-mode=VERIFY`: build wrapper exited 0 in 9.13 seconds; `class_recovery_query_index_spill_tests` passed 1/1 (0.68-second CTest). Full output: [`class_recovery_spill.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_class_recovery_spill.log).
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery_source_node --test --snapshot-mode=VERIFY`: build wrapper exited 0 in 11.22 seconds; `class_recovery_source_node_tests` passed 1/1 (0.10-second CTest). Full output: [`class_recovery_source_node.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_class_recovery_source_node.log).
- `git diff --check` over the current implementation, test, report, and plan changes: no whitespace errors; Git printed only expected working-tree LF-to-CRLF normalization notices.

#### Performance and Process Reflection

- This validation continuation took about 9 minutes wall-clock (approximately 23:59-00:08 UTC). The Global DFG wrapper completed in about one minute including shell/build startup, with 2.55 seconds in CTest. The Class Recovery CTest phase took 233.91 seconds; the overall wrapper took about eight minutes including CMake regeneration, build, and CTest.
- Each ordinary test wrapper ran once in this increment. Global DFG used one registered CTest executable. The main Class Recovery wrapper used three registered entries, and the two additional ownership targets each used one. The spill target took 9.13 seconds end-to-end and source-node took 11.22 seconds. No opt-in stress workload, full-backend rerun, or frontend launch was repeated here; those are separately recorded above or remain open in the plan.
- The first Global DFG result was not trusted because the shared CTest log showed the preceding RPC suite; a single targeted rerun with a dedicated log resolved the ambiguity. No other retry, worktree conflict, rebase, or parallel build occurred.

#### Final Outcome

- Current ordinary Global DFG and all four separately owned ordinary Class Recovery test targets pass under snapshot `VERIFY`, with stress tests still opt-in and excluded by default.
- This is a validation milestone only. It does not complete the runtime integration plan. Persistent storage/GC, source-coherence coverage, P2 residency, durable recovery/fault cases, bounded query performance, frontend inspection, and the remaining release-scale P11/P12 tests still need implementation or evidence.

### Addendum - Run the opt-in Class Recovery scale cases

#### Task Statement

Continue implementing and validating the Global DFG and PSM Runtime integration plan. Run the remaining non-disabled Class Recovery scale cases that the ordinary backend test run intentionally excludes, using the repository's explicit `--include-stress-tests` switch, an exact GoogleTest filter, one CTest worker, and snapshot `VERIFY`. Reuse the separately passing sparse 200,000-function case as prior evidence; do not run disabled one-million-LOAD or 10-million-operation cases without their separate memory gates. Validate all reports produced by the selected scale cases.

#### Execution Timeline

- 2026-11-16 00:12 UTC: checked resource availability before stress execution: about 13 GiB free physical RAM and 21 GiB free disk; selected serial CTest execution.
- 2026-11-16 00:13-00:19 UTC: ran five explicitly filtered Class Recovery scale tests with stress inclusion enabled. The main test target passed in 363.81 seconds; the registered companion loader-identity target also passed.
- 2026-11-16 00:19-00:20 UTC: ran the standalone Mermaid validator against the full generated and checked-in Class Recovery, Global DFG, and simple-class-recovery report roots; it passed.

#### Implementation Details

- No production code changed in this validation increment. The cases are in [`services/class-recovery/tests/class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm); the scale reports are checked against the existing stable snapshots under [`services/class-recovery/tests/reports`](../services/class-recovery/tests/reports) and [`services/global_dfg/tests/reports`](../services/global_dfg/tests/reports).
- The exact selected cases cover a 10,000-function pointer relay, 100,000 caller sites feeding a shared handler, 10,000 virtual targets with residual handling, 5,000 callsites across three MAY targets, and fixed-point convergence/retraction in a 2,000-function recursive ring. The previously executed opt-in 200,000-function sparse case is recorded in the preceding addendum.

#### Problems and Resolutions

- The CTest wrapper suppresses passing GoogleTest output and the provided GTest filter narrows CTest to the selected executable, so its automatic Mermaid target did not run in this invocation. Ran `class_recovery_mermaid_validation` directly afterward; all current generated report diagrams passed.
- The 10-million-operation density and one-million-LOAD tests are disabled in the source and have larger explicit resource prerequisites. They were not selected by the exact filter and remain unvalidated on this machine; ordinary execution continues to exclude all opt-in stress cases by default.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter='ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer:ClassRecoveryScale.HundredThousandCallerSitesFeedSharedHandler:ClassRecoveryScale.TenThousandVirtualTargetsKeepBoundedCandidatesAndResidual:ClassRecoveryScale.FiveThousandCallsitesKeepThreeMayTargetsAndResidual:ClassRecoveryScale.TwoThousandMutuallyRecursiveFunctionsConvergeAndRetractFinalGroundedInput'`: build succeeded; the main stress test executable and loader-identity executable passed (2/2 CTest entries, 364.31 seconds total, of which the selected main test took 363.81 seconds). Snapshot mode was `VERIFY` and stress inclusion was explicit. Full output: [`class_recovery_stress.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_class_recovery_stress.log).
- `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure`: 1/1 passed in 22.09 seconds after stress reports were generated.
- A read-only resource sample during execution observed the test process at 0.23 GiB private memory and 0.24 GiB working set with about 12.34 GiB free physical memory and about 21 GiB free disk. This is an intermediate sample, not the test's peak-RSS measurement.

#### Performance and Process Reflection

- This continuation took about 8 minutes wall-clock (approximately 00:12-00:20 UTC). The stress-enabled build/configuration phase was under one minute; the five selected cases took 363.81 seconds; post-run Mermaid validation took 22.09 seconds. The exact filtered `build.bat` stress command ran once, the Mermaid command ran once, and one lightweight mid-run resource sample ran once.
- Stress cases ran serially at the CTest executable level (`CTEST_PARALLEL_LEVEL=1`), avoiding overlapping memory peaks. The suite generated report output once in `VERIFY`; no report rewrite was requested. No build/test retries, worktree conflicts, rebases, or parallel-agent work occurred.

#### Final Outcome

- The five remaining selected opt-in Class Recovery scale cases, all paired report goldens, the loader-identity companion, and Mermaid syntax validation pass. Together with the previously measured 200,000-function sparse test, this supplies additional scale evidence without changing default stress exclusion.
- The disabled 1M/10M lanes, P2 hard whole-build memory bound, runtime 200k persistence/reopen/GC/concurrent-query proof, full crash matrix, and representative real-binary P12 metrics remain open. The integration goal remains active.

### Addendum - Close the initial runtime source and storage audit

#### Task Statement

Continue the requested full plan execution. Complete the Phase 0 repository reality check against the implementation and tests: trace the actual Low P-code input path and freshness hooks, confirm Global DFG persistence/reload and traversal ownership, inspect the compact PSM codec and detached-build memory behavior, verify task-queue/ObjectStore/runtime RPC contracts, and preserve a baseline of the remaining gaps. Mark Phase 0 complete only where each audit question has direct repository evidence; do not treat inspection of a gap as implementation of that gap.

#### Execution Timeline

- 2026-11-16 00:20-00:25 UTC (approximate): reviewed the integration plan's Phase 0 and Phase 1 source requirements against the concrete provider, catalog, ObjectStore adapter, task handler, RPC contract, and PSM builder implementations.
- 2026-11-16 00:25 UTC: confirmed the plan's original audit findings remain accurately documented: source rows are revision checked, machine data is lazy and bounded, but the module/effect inventory is partial and there is no physical ObjectStore pack GC; whole-program PSM still retains corpus-proportional staged state under cooperative limits.

#### Implementation Details

- No production behavior changed. Direct evidence is in [`runtime/program_analysis/source_provider.cppm`](../runtime/program_analysis/source_provider.cppm), [`runtime/program_analysis/machine_data_provider.cppm`](../runtime/program_analysis/machine_data_provider.cppm), [`runtime/program_analysis/object_body_store.cppm`](../runtime/program_analysis/object_body_store.cppm), [`runtime/program_analysis/graph_repository.cppm`](../runtime/program_analysis/graph_repository.cppm), [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm), [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), [`runtime/rpc/API.md`](../runtime/rpc/API.md), and [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm).
- The project-derived real-executable test builds Low P-code through the ProjectSession-owned provider and canonical Global DFG service. The task protocol durably stages `build_dfg`, restores DFG bodies in bounded pages, and runs the PSM stage under writer fencing; active bundle freshness is compared to current project revision. Existing SQLite catalog tests verify bounded generation keyset pages and publication, and RPC tests verify cold graph restoration plus traversal delegation to the canonical Global DFG pager.
- The object store supports checked immutable writes and bounded range reads, while the exposed Runtime wrapper has no pack reclamation API. Reader pins currently provide reachability protection metadata, not deletion. The PSM builder owns a corpus-wide `FunctionWork` staging vector and shared compact arenas; Runtime caps estimated graph projection payload at 1.5 GiB and samples private growth against a cooperative 6 GiB envelope, but neither is allocator-enforced.
- The source inventory includes the primary PE mapping, bounded memory-region metadata, supported relocation rows, byte order, and architecture where available. It explicitly records incomplete imported/module/relocation coverage; no complete project-wide import/effect dependency manifest is evidenced. A per-source-change coalescer does exist in `ProjectSession`: it debounces committed events and replaces the requested DFG/PSM task with the newest project revision. That scheduler is implemented, but comprehensive input coverage and the remaining task/publication gates still require validation.
- The Global DFG body directory copies one revision's metadata under a short catalog read lock and releases it before disk restore; cache locking is used for resident/LRU/in-flight coordination. RPC section reads use the page store directly, and interprocedural resolution pins graph revisions. The paired frontend worktree preserves the existing High P-code view and includes bounded Global DFG and function-first PSM panels with field, relation/proof, context, frontier, tag, and dispatch readers. Its previous typecheck, focused/full tests, and ready-profile launch are recorded in [`../re-vscode/tasks/2026-11-14_02-06-00_program-analysis-ui-integration.md`](../../re-vscode/tasks/2026-11-14_02-06-00_program-analysis-ui-integration.md).
- Updated the integration plan's Phase 0 checklist only after this audit; no later implementation phase is marked complete by inspection alone.

#### Problems and Resolutions

- Phase 0 checkboxes had remained unchecked even though much of the audit and baseline had been written during the earlier implementation. Reconciled the checklist conservatively: marked the audit complete, while preserving subsequent implementation gates as open.
- During the audit, the isolated query-index spill build emitted CMake dyndep messages about conflicting module BMI locations. The target and test still passed; this is retained as a build-system diagnostic and should be resolved if it recurs in a clean build or causes a real dependency failure.
- The plan's initially suggested focused tree used an earlier PSM schema number. Actual code and tests are the source of truth for the current development format; this review does not introduce legacy schema support.

#### Validation

- Inspected the current implementation and documented direct file/test evidence; no source edits were made in this audit increment.
- Prior validation evidence referenced by the audit: real-project Low P-code construction and graph publication; `ProgramAnalysisCatalog.*`; `ProgramAnalysisObjectBodyStore.*`; cold restore and call traversal; writer-fence/PSM task/RPC tests; and the standalone service build/report suites. Exact current ordinary and stress commands/results remain in the validation entries above.
- The initial Phase 0 baseline and follow-on validation details are recorded earlier in this same execution report; no additional build or test command was necessary solely to re-read those sources.

#### Performance and Process Reflection

- This audit took approximately 5 minutes wall-clock. Most time was spent locating and reading the source-provider, project task, ObjectStore, catalog, API, and graph-handoff paths; no build was performed because the work was code-path reconciliation, not a change.
- One bounded `rg`/PowerShell source-inspection pass was used per subsystem; no retry, test rerun, worktree conflict, rebase, parallel-agent action, or generated artifact occurred.
- Keeping a file-to-plan evidence matrix in the original implementation report would have avoided rediscovering some of the audit facts. The new report section now makes each design limitation explicit.

#### Final Outcome

- Phase 0's repository audit is complete and grounded in the actual implementation. It confirms the runtime has a real Low P-code path, durable DFG/PSM catalog and query components, a durable staged task, and a source-change coalescer, while identifying explicit remaining limits: source-manifest coverage, whole-build P2 residency, physical generation reachability/pack GC, and release-scale validation.
- Phase 1 and later delivery phases are not certified complete by this audit. The top production blockers remain active; the goal remains open.

### Addendum - Add a bounded Global DFG object reclamation primitive

#### Task Statement

Continue implementing the Global DFG and Program Semantic Model Runtime integration plan in this backend worktree. Add a narrow ObjectStore primitive needed by the planned physical DFG object collector: it must remove only one exact Global DFG function-body or graph-page object after a catalog owner has established unreachability and excluded readers/writers; it must preserve other object namespaces, invalidate cached data for the deleted object, report useful telemetry, and have a focused regression test. This primitive is not itself the reachability collector and must not be represented as completing generation retention or GC.

#### Execution Timeline

- 2026-11-16 00:25-00:41 UTC (approximate): traced the ObjectStore layout and existing runtime cache/test behavior; implemented the API, test, and module documentation.
- The first focused validation build took about 111 seconds and failed while compiling the new test because it used a nonexistent captured-span `result` member.
- The second focused build/test took about 34 seconds and compiled, but the test asserted a non-normalized span outcome and a specific missing-file diagnostic code. Runtime evidence showed span outcomes are normalized to `other` for arbitrary result strings, and a missing physical pack is surfaced through the existing I/O diagnostic path.
- After correcting the test to assert stable structured attributes and a nonempty diagnostic, the focused build/test passed in 10.96 seconds. I then added explicit coverage for both permitted namespaces and reran the expanded test; it passed in 9.05 seconds.

#### Implementation Details

- [`runtime/storage/objects/object_store.cppm`](../runtime/storage/objects/object_store.cppm) now exposes `erase_reclaimed_analysis_object`. It accepts only `global-dfg-function-body` and `global-dfg-graph-page`, validates the full reference before deriving a path, serializes removal with object publication, removes one digest-addressed `.objpack` file, invalidates this store's full-object/parsed-file/segment cache entries, and emits a span plus a structured info log with namespace, removal result, and reclaimed bytes.
- The method documentation makes the safety boundary explicit: it does not infer reachability. The catalog caller must exclude active staging writers and pinned readers and recheck references before invoking it. This turns the ObjectStore's one-file-per-object layout into a deletable primitive without suggesting that the full collector exists.
- [`runtime/tests/object_store_runtime_tests.cppm`](../runtime/tests/object_store_runtime_tests.cppm) adds a regression covering exact physical deletion for both Global DFG namespaces, stale-cache invalidation, idempotent absent deletion, telemetry attributes, and rejection of the `project-memory` namespace.
- [`runtime/storage/objects/README.md`](../runtime/storage/objects/README.md) documents both the new low-level operation and its caller-owned exclusion precondition. It explicitly says Runtime does not yet invoke the primitive because catalog-level reachability GC is still pending.
- Corrected the earlier Phase 0 audit note: `ProjectSession` already contains a 75 ms per-source-event debounce/coalescer for revisions after DFG/PSM has been requested. The remaining source gap is a complete dependency manifest (especially imported/module and effect inputs), not absence of an event coalescer.

#### Problems and Resolutions

- The first test draft looked for `CapturedSpanRecord::result`; the actual field is `outcome`. After compilation, the telemetry implementation normalized arbitrary success strings, so exact operation-state assertions belong in explicit span attributes. The test now asserts the stable `pack_removed` attribute instead.
- `read_range` after physical deletion returns the store's existing I/O diagnostic for a missing pack. The test now verifies that the object is unreadable and has a diagnostic without imposing a new error-code contract on the read path.
- This primitive has no runtime collector caller yet. It is intentionally not safe to invoke merely because one logical row is deleted: generation roots, staged references, reader pins, and object re-registration races must be handled by the catalog-level collector before this API is used in production.

#### Validation

- Failed initial command (about 111 seconds): `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat runtime --test --snapshot-mode=VERIFY --gtest_filter='RuntimeInfrastructureTest.ImmutableObjectStoreReclaimsOnlyAnalysisOwnedPacksAndInvalidatesCaches'`. The modified Runtime library compiled; the new test failed compilation due to the wrong captured-span field name. Full output: [`object_gc_primitive.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_object_gc_primitive.log).
- Failed second command (about 34 seconds): the same focused command after fixing the field name. It exposed the two test-assumption issues described above. Full output: [`object_gc_primitive_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_object_gc_primitive_retry.log).
- Passing intermediate command (10.96 seconds): the same focused command after adjusting the assertions. CMake rebuilt the changed test module and executable; CTest ran one registered test with the exact GoogleTest filter and passed 1/1. Snapshot mode was `VERIFY`, and optional stress tests were disabled. Full output: [`object_gc_primitive_final.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_object_gc_primitive_final.log).
- Passing final expanded command (9.05 seconds): the same focused command after adding explicit graph-page namespace coverage. CTest ran the exact test and passed 1/1. Full output: [`object_gc_primitive_complete.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_object_gc_primitive_complete.log).
- No full `runtime` suite was run for this narrow change. `git diff --check` is still required before closing this increment.

#### Performance and Process Reflection

- This increment took approximately 17 minutes wall-clock, including about 2 minutes 45 seconds waiting for four focused build attempts and the remainder tracing ObjectStore cache ownership, test telemetry contracts, editing, and updating documentation/report evidence. Editing took roughly 5 minutes; source inspection and diagnosis took roughly 9 minutes. Estimates are based on the UTC timeline and command durations.
- The focused test command ran four times: first compile failure, second assertion failure, then a pass before and after adding the graph-page namespace check. The first build compiled the Runtime library and many test modules before reaching the test compile error; the final incremental build completed in 9.05 seconds. No broad suite was repeated, no test-generated report needed rewriting, and no disk-heavy artifact was created.
- Two avoidable test assumptions caused retries. Inspecting the capture DTO/outcome normalization before writing the assertions would have avoided them. There were no agent/worktree conflicts, rebases, or duplicate implementation edits.

#### Final Outcome

- The exact-object physical reclamation primitive, cache invalidation, namespace guard, telemetry, docs, and focused regression are implemented and the focused test passes.
- Catalog mark/sweep, generation retention, staged-object journal/recovery, reader-versus-GC exclusion, restart cleanup, and disk-failure handling are still unimplemented. The API remains unused by Runtime until those protections are added. The overall integration goal remains active.

### Addendum - Add a Bounded, Observable Bundle-GC Candidate Index

#### Task Statement

Continue the Global DFG and Program Semantic Model Runtime integration by advancing the retention/GC stage safely. Record bundle publication order durably, expose bounded candidate pages that preserve the configured recent history and exclude active, pinned, or staging products, and verify the query uses indexed paths. Keep candidate selection advisory: do not physically reclaim catalog rows or ObjectStore objects until an exclusive revalidation fence, reachability journal, and restart-safe collector exist.

#### Execution Timeline

- 2026-11-16 00:42 UTC (approximate): resumed from the ObjectStore primitive and reviewed the plan's GC requirements, bundle publication transaction, staging state, and reader-pin contract.
- 2026-11-16 00:45 UTC (approximate): added a durable publication-order table and a bounded keyset candidate query; first project build found an ambiguous integer literal in a telemetry attribute, corrected to explicit `std::int64_t`.
- 2026-11-16 00:49 UTC (approximate): the incremental project build completed; the original candidate-selection regression passed.
- 2026-11-16 00:52 UTC (approximate): extended the test to check the OTel count attribute and SQLite query plan. The first run failed because OTel normalizes arbitrary result strings to `other`; removed that brittle result assertion and retained stable typed-attribute assertions.
- 2026-11-16 00:55 UTC: reran the focused project test successfully and ran `git diff --check` on the touched implementation, test, documentation, and execution-report files.
- 2026-11-16 00:58 UTC (approximate): added a regression for an incomplete retention-order window; the selector now has explicit coverage that it fails closed rather than guessing history.
- 2026-11-16 01:00 UTC (approximate): reran the full ordinary Runtime Project suite after the final test edit; the target passed with stress tests disabled.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now assigns each immutable bundle an `AUTOINCREMENT` publication order within the same catalog transaction that activates it. The candidate API validates explicit bounds, defers during any DFG/PSM staging, keeps the newest configured bundle window, excludes the active bundle and unexpired reader pins, and returns a bounded keyset page. Historical rows lacking an order are not guessed or collected; the selector fails closed when its retention window is incomplete.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) covers keep-last behavior, live pins, keyset paging, staging deferral, the candidate-count span attribute, and the exact candidate query's SQLite plan (integer-primary-key publication range and the bundle/expiry reader-pin index).
- No destructive collector was added. Candidate results are a snapshot-like advisory list; a future collector must revalidate under a cross-connection-safe writer fence, account for shared graph/body objects and pins, journal tombstones, and recover interrupted file/metadata deletion.

#### Problems and Resolutions

- The first build failed because `Span::attribute` could not choose among overloads for a literal `0`; an explicit `std::int64_t{0}` removed the ambiguity.
- The first OTel assertion expected the internal result string `read`, but the test capture intentionally normalizes unconstrained result categories to `other`. The test now checks stable typed GC attributes and does not depend on result-string behavior.
- Query selection and deletion are deliberately separate. The current mutex is local to one `ProgramAnalysisCatalog` instance and cannot serve as a cross-connection GC barrier; deleting based only on a candidate page would be unsafe.

#### Validation

- Initial selector implementation: `.\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleGcCandidatesKeepRecentProductsAndDeferForPinsOrStaging'` passed 1/1 (full output: [`bundle_gc_candidates_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bundle_gc_candidates_retry.log)).
- First expanded test command failed only at the normalized `CapturedSpanRecord::outcome` assertion (full output: [`bundle_gc_candidates_final.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bundle_gc_candidates_final.log)); this failure was recorded and corrected.
- Final command: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleGcCandidatesKeepRecentProductsAndDeferForPinsOrStaging'` passed 1/1 CTest target / 1 GoogleTest in 9.1 seconds (full output: [`bundle_gc_candidates_retry2.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bundle_gc_candidates_retry2.log)). Optional stress tests were disabled. `git diff --check` passed for the touched files.
- Full ordinary project validation before the final incomplete-history assertion: the same `project --test --snapshot-mode=VERIFY` command passed the registered target (1/1) in 56.93 seconds (full output: [`project_suite.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_project_suite.log)).
- Final full ordinary project validation, after all implementation and test edits: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed the registered Runtime Project target (1/1) in 61.37 seconds; total command time was 61.37 seconds (full output: [`project_suite_final.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_project_suite_final.log)). Optional stress tests remained disabled.
- No full Global DFG, Class Recovery/PSM, or RPC suite was rerun for this narrow catalog increment.

#### Performance and Process Reflection

- This increment took approximately 20 minutes wall-clock from the first catalog inspection through the final full project suite. Roughly 7 minutes went to design/source inspection, 3 minutes to implementation and test updates, and 10 minutes to serial build/test waits and evidence logging; these are estimates from UTC milestones. The focused wrapper ran four times: one compile failure, an initial pass, one test-assumption failure, then a final pass. The final focused compile/link/CTest run took 9.1 seconds; the expanded test's failed run took about 55 seconds including incremental build work. The full ordinary project suite ran twice (56.93 seconds before and 61.37 seconds after the final incomplete-history assertion). The second full run was necessary to validate the latest test source; avoid rerunning the entire suite for documentation-only changes.
- One avoidable retry came from not checking result normalization before asserting the OTel outcome. There were no parallel-agent conflicts, rebases, or worktree changes. The query-plan assertion provides bounded-path evidence without introducing a benchmark or changing interactive open behavior.

#### Final Outcome

- Publication order and bounded candidate selection are implemented and covered by a focused test with pin/staging/retention, query-plan, and telemetry assertions.
- Physical GC remains open: no generation tombstone journal, cross-connection exclusion protocol, complete shared-object reachability, per-generation metadata reclamation, restart recovery, pack accounting/compaction, grace-period policy, or disk-failure tests exist yet. The candidate API must not be used as deletion authorization. The full ordinary project suite passes; DFG, PSM, RPC, frontend and release-scale gates were not rerun in this increment. The overall Runtime integration goal remains active.

### Addendum - Retain a Bounded Reader Grace Watermark for Future GC

#### Task Statement

Continue runtime lifecycle work by ensuring a released or expired analysis reader pin still protects its bundle during a conservative in-flight-read grace period. Keep this history compact, persistent, and transactionally updated on pin creation and renewal. Exclude recently read bundles from advisory GC candidates, expose the deferral in telemetry, and test reader release/renewal, indexed lookup, and expiry behavior. This change must not claim to implement or invoke physical generation cleanup.

#### Execution Timeline

- 2026-11-16 01:02 UTC (approximate): inspected reader-pin lifecycle and found release/expiry removes the only per-reader timestamp, while the snapshot store already provides its own cross-process journaled erasure.
- 2026-11-16 01:05 UTC (approximate): added a compact per-bundle maximum-expiry watermark, written in the same SQLite transaction as pin creation/renewal; candidate selection now applies a 15-minute grace after the maximum lease expiry.
- 2026-11-16 01:09 UTC (approximate): built the changed catalog and focused test. The first test run found only an assertion expecting a table name in SQLite's query-plan text; actual plan output showed the intended primary-key lookup as `SEARCH g USING PRIMARY KEY (bundle_id=?)`.
- 2026-11-16 01:10 UTC: corrected the query-plan assertion and reran the focused test successfully.
- 2026-11-16 01:12 UTC: ran the complete ordinary Runtime Project test target and `git diff --check`; both passed.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) adds `program_analysis_bundle_reader_grace_v1`, keyed by bundle ID with a single `last_expiry_at_unix_ms` value. Pin admission and renewal upsert the maximum expiry inside their existing `BEGIN IMMEDIATE` transactions. Release may delete the detailed pin row without deleting this compact watermark. Candidate selection retains live-pin exclusion and additionally excludes bundles whose watermark falls within the 15-minute GC grace window. A bounded page result and span attribute report whether recent reader activity deferred any otherwise-retired bundle.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) verifies a candidate remains excluded after pin renewal and release, recent-reader deferral is reported, an aged watermark makes it eligible again, and SQLite uses the expected primary-key probe. The same test retains keep-last, pin, staging, pagination, and telemetry coverage.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) now describes the grace watermark and distinguishes advisory selection from an implemented collector.

#### Problems and Resolutions

- SQLite's `EXPLAIN QUERY PLAN` prints aliases and access methods rather than the underlying table name; the test now asserts the observed primary-key lookup string and retains checks for the publication-order and reader-pin indexes.
- The new grace watermark does not by itself establish an exclusive GC barrier. It only records and checks the grace state; a collector must still revalidate active bundle, staging, references and pins inside a cross-connection-safe journal/tombstone protocol.

#### Validation

- First focused run: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleGcCandidatesKeepRecentProductsAndDeferForPinsOrStaging'` compiled the changed project modules, then failed one query-plan assertion. Full output: [`reader_grace.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_reader_grace.log).
- Focused retry with the assertion corrected passed 1/1 CTest target / 1 GoogleTest in 9.4 seconds. Full output: [`reader_grace_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_reader_grace_retry.log).
- Full ordinary validation after the final code/test edit: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed 1/1 registered target; the test executable reported 60.44 seconds and CTest 60.47 seconds. Stress tests were disabled. Full output: [`reader_grace_full.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_reader_grace_full.log).
- `git diff --check` passed for the modified catalog, catalog tests, README, and execution report. No Global DFG, Class Recovery, RPC, frontend, or release-scale suite was rerun in this increment.

#### Performance and Process Reflection

- This increment took approximately 11 minutes wall-clock. About 3 minutes went to source/plan inspection, 4 minutes to code/test/docs changes, and 4 minutes to serial build/test execution and evidence recording; estimates are from the UTC milestones. The focused test wrapper ran twice (one query-plan assertion failure, one pass); its full rebuild took about 69 seconds and its incremental retry 9.4 seconds. The ordinary Project suite ran once and took 60.47 seconds.
- One avoidable retry came from matching the SQL table name instead of the actual SQLite plan output. The full-suite run was justified because pin creation, renewal, and release share the catalog schema and transaction changes. No staging, commits, rebase, parallel worktree conflicts, or duplicate implementation occurred.

#### Final Outcome

- Reader grace is now persisted compactly and enforced by the advisory bundle-GC candidate query; the focused regression and complete ordinary Project suite pass.
- There is still no active retirement/tombstone journal or physical bundle collector. Shared-object reachability, generation metadata deletion, restart recovery, pack/snapshot cleanup orchestration, and injected disk-failure/concurrent-reader tests remain required. The overall runtime integration goal remains active.

### Addendum - Bound Historical Bundle-GC Candidate Scans

#### Task Statement

Keep candidate selection bounded even when old products are protected by pins or the reader grace period. One call must inspect a bounded publication-order slice, not scan arbitrary project history while filtering ineligible bundles. Return a stable continuation cursor when the slice has more history, including when the page contains no eligible candidates; expose scan counts and verify the query plan and continuation behavior with a large synthetic history.

#### Execution Timeline

- 2026-11-16 01:13 UTC (approximate): reviewed the candidate SQL after adding reader grace and found that `LIMIT` applied after anti-join filters could still scan unbounded historical rows when all old bundles were protected.
- 2026-11-16 01:16 UTC (approximate): changed the query to take a bounded publication-order CTE slice first, then return active/pin/grace flags for only those rows. Added scan counters and continuation behavior for empty filtered slices.
- 2026-11-16 01:20 UTC (approximate): expanded the regression with 520 synthetic protected bundle records. The first run failed because the fixture attempted to update a grace watermark for a bundle that had never been pinned; corrected the fixture to insert the absent row.
- 2026-11-16 01:21 UTC: the focused test passed after the fixture correction; the full ordinary Project suite passed after adding the final telemetry/cursor assertions.
- 2026-11-16 01:22 UTC: updated module documentation and ran scoped whitespace validation.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now caps one candidate scan at `min(limit * 4, 512)` publication rows. SQL first selects that ordered slice plus one lookahead row, then performs indexed active-bundle, reader-pin, and grace-watermark probes. The API returns at most `limit` eligible bundles. If more eligible bundles were omitted, the next cursor follows the last returned candidate; otherwise, when another scan slice exists, the cursor advances past the last inspected publication order. An empty candidate page may therefore set `has_more` and a cursor without skipping protected historical rows.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) now seeds 520 protected bundle rows and verifies the first `limit=1` call scans exactly four rows, returns no candidate, and advances the cursor to publication order 4; a second call scans the next four and advances to 8. It also checks the scan-count span attribute and candidate query plan, alongside the reader-grace and retention cases.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) documents the 512-row maximum and empty-page continuation semantics. Candidate results remain advisory and do not authorize deletion.

#### Problems and Resolutions

- The test initially attempted `UPDATE` on a second bundle that had never been pinned and therefore had no grace-watermark row. The fixture now inserts the missing row with an upsert, then checks exactly one affected row. Product behavior was correct; this was test setup only.
- The initial candidate API's filtered `LIMIT` did not bound rows examined when many old bundles were ineligible. Moving the limit into a pre-filter CTE gives a fixed maximum amount of history inspected per call and makes progress explicit to a background collector.

#### Validation

- Initial bounded-scan build/test command failed in the test fixture on the missing grace row (full output: [`bounded_gc_scan.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan.log)).
- Focused retry passed 1/1 CTest target / 1 GoogleTest in 8.7 seconds (full output: [`bounded_gc_scan_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan_retry.log)).
- Final full ordinary validation: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed 1/1 registered Runtime Project target in 53.21 seconds; optional stress tests were disabled (full output: [`bounded_gc_scan_full.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan_full.log)).
- `git diff --check` passed for the modified catalog, catalog tests, module README, and execution report. Other Global DFG, PSM, RPC, frontend, and release-scale suites were not rerun.

#### Performance and Process Reflection

- This increment took about 9 minutes wall-clock. Approximately 3 minutes went to SQL/resource-boundary analysis, 3 minutes to catalog/test/documentation edits, and 3 minutes to serial build and test execution; estimates are from UTC milestones. The focused command ran twice (one fixture assertion failure, one pass); the first build took about 70 seconds and the incremental retry 8.7 seconds. The full Project target ran once and took 53.21 seconds.
- The 520-row synthetic fixture provides direct evidence that returned scan work is capped independently of project history length. No benchmark or broad service suite was repeated; no commit, staging, rebase, or worktree conflict occurred.

#### Final Outcome

- Candidate enumeration now has a hard per-call scan bound, a continuation cursor that advances across protected rows, OTel scan counters, and regression coverage with hundreds of protected products. Focused and complete ordinary Project validation pass.
- This remains only the bounded mark-candidate read phase. Atomic retirement claims, generation/object reachability, snapshot and graph-page reclamation, cleanup journaling/recovery, cross-connection deletion exclusion, and crash/disk-failure tests are still missing. The overall runtime integration goal remains active.

### Addendum - Make Candidate History Scans Bounded and Resumable

#### Task Statement

Bound the amount of historical bundle metadata inspected by one garbage-collection candidate request, including the case where many old products remain pinned or inside reader grace. Preserve ordered candidate results, return a continuation cursor after an empty protected slice, expose scan counters, and test the access plan and paging behavior against a synthetic history much larger than the per-call scan limit.

#### Execution Timeline

- 2026-11-16 01:13 UTC (approximate): reviewed the grace-aware selector and identified that applying SQL `LIMIT` after filtering protected bundles could still inspect arbitrary history.
- 2026-11-16 01:16 UTC (approximate): implemented an ordered bounded scan CTE with active/pin/grace flags, maximum scan count, and cursor semantics for omitted candidates or further scan slices.
- 2026-11-16 01:20 UTC (approximate): added a 520-bundle synthetic case. The first run exposed test setup that updated a missing grace row; inserted that row explicitly and reran the focused regression successfully.
- 2026-11-16 01:21 UTC: ran the full ordinary Runtime Project suite on the final selector and telemetry assertions; it passed.
- 2026-11-16 01:22 UTC: updated module documentation and recorded focused/full validation.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now scans at most `min(limit * 4, 512)` publication-order rows per call. It selects the bounded ordered slice first, then annotates each row with indexed active-bundle, live-pin, and reader-grace results. It returns at most the caller's candidate limit. If another eligible candidate was omitted, the exclusive cursor follows the last returned candidate; if there are more publication rows beyond the scanned slice, the cursor follows the last scanned row. Protected rows are therefore skipped incrementally, and an empty page can still carry a continuation cursor. Scan count, scan limit, `scan_has_more`, candidate count, and incomplete status are emitted as OTel attributes.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) seeds 520 grace-protected historical bundle rows. With candidate limit 1, the first empty page scans four records and returns cursor 4; the second empty page scans four more and returns cursor 8. It also checks the indexed CTE access plan and scan-count attribute.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) documents the 512-row maximum scan and empty-page continuation contract.

#### Problems and Resolutions

- The first large-history test run failed because its fixture updated a grace record that did not exist for a never-pinned bundle. The fixture now updates the previously pinned bundle's watermark and explicitly inserts the second bundle's watermark. No product-code correction was needed for this failure.
- The previous filtered query could do unbounded work on an all-protected history. Moving the row limit into the CTE makes per-call row examination a hard bound rather than assuming returned-result limits bound SQL work.

#### Validation

- Initial bounded-scan focused command compiled successfully but failed the fixture's expected affected-row count (full output: [`bounded_gc_scan.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan.log)).
- Corrected focused command passed 1/1 registered CTest target / 1 GoogleTest in 8.7 seconds (full output: [`bounded_gc_scan_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan_retry.log)).
- Final full ordinary project command: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed 1/1 registered CTest target in 53.21 seconds; optional stress tests were disabled (full output: [`bounded_gc_scan_full.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bounded_gc_scan_full.log)).
- Scoped `git diff --check` passed for the touched implementation, test, module README, and report. Other Global DFG, Class Recovery/PSM, RPC, frontend, and release-scale suites were not rerun.

#### Performance and Process Reflection

- This increment took approximately 9 minutes wall-clock. About 3 minutes went to analyzing SQL work bounds, 3 minutes to implementation/test/docs, and 3 minutes to serial build and evidence capture; estimates are from UTC milestones. The focused test ran twice: one fixture assertion failure with a roughly 70-second dependency rebuild, then an 8.7-second passing incremental run. The full ordinary Project target ran once and took 53.21 seconds.
- The synthetic case demonstrates bounded progress independent of historical bundle count. No benchmark or unrelated suite was repeated. No staging, commit, rebase, agent delegation, or worktree conflict occurred.

#### Final Outcome

- Candidate scan work is now bounded, cursor-resumable even through empty protected pages, observable, and covered by a larger synthetic history. Focused and ordinary Project validation pass.
- This is still advisory candidate selection. Atomic retirement/journal claims, product reachability, generation and snapshot cleanup, physical pack deletion orchestration, restart recovery, cross-connection exclusion, and fault injection remain open. The overall integration goal remains active.

### Addendum - Durable Bundle-Retirement Handoff

#### Task Statement

Add the next safe lifecycle step after bounded GC candidate discovery: atomically revalidate a candidate against current retention, active products, DFG/PSM staging, active reader pins, and the reader-grace watermark; detach an eligible bundle from bundle lookup; persist a recovery record; and page pending records with a bounded keyset query. This increment must remain explicit that journaled detachment is not physical payload reclamation.

#### Execution Timeline

- 2026-11-16 01:23 UTC (approximate): re-read the runtime integration GC gate and traced active bundle/product roots, reader-pin admission, DFG/PSM catalog state, and existing snapshot/ObjectStore erase APIs. Confirmed candidate enumeration had no atomic claim or restart-readable handoff.
- 2026-11-16 01:29 UTC (approximate): added the catalog retirement record and transactional candidate revalidation. The first test build compiled the catalog module but failed to compile the test because it called a nonexistent `dfg_generation` accessor.
- 2026-11-16 01:32 UTC (approximate): changed the product-retention assertion to inspect the documented SQLite generation row, then the focused retirement test passed. Added additional active-product and staging-protection cases, plus a fresh SQLite/catalog reopen check.
- 2026-11-16 01:38-01:42 UTC (approximate): reran the focused test and complete ordinary Project CTest target on the final fixture, updated the Runtime module documentation, and captured this report addendum.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) adds `AnalysisBundleRetirement` and its bounded keyset page. `retire_analysis_bundle_candidate` takes `BEGIN IMMEDIATE`, returns an existing journal row idempotently, otherwise verifies the candidate's exact published manifest, current keep-last cutoff, absence of any DFG/PSM staging writer, inactive bundle/product pointers, live-pin absence, and elapsed reader grace. In the same transaction it inserts `program_analysis_bundle_retirement_v1` and removes only that bundle's catalog and publication-order rows. The DFG/PSM generation rows and immutable files are deliberately retained.
- `pending_analysis_bundle_retirements` returns a bounded durable page; its ordering key is the journal's SQLite integer primary key. Bundle activation refuses to republish a bundle while its retirement journal is pending, avoiding a retired-ID reuse race with a future collector.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) verifies recent-reader grace rejection, staging rejection, active-DFG-product rejection, successful detach after those protections clear, preservation of the active bundle and underlying DFG metadata, idempotent retry after closing and reopening both catalog and SQLite connection, bounded pending-journal lookup, and its primary-key query plan. Span capture asserts that this transition did not delete payloads.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) now documents the durable handoff and states that no worker yet processes journal rows or reclaims PSM snapshots, DFG bodies, or graph-page packs.

#### Problems and Resolutions

- The first test build failed because an assumed `ProgramAnalysisCatalog::dfg_generation` accessor does not exist. The implementation module itself compiled. The test now checks the persisted generation row through the same test-owned SQLite connection; no product API was added merely for the assertion.
- The catalog's old candidate page is advisory and can become stale between selection and mutation. The new operation repeats every eligibility check while holding SQLite's write transaction and compares all manifest fields against the selected candidate before committing.
- This handoff does not resolve product-level shared reachability or physical-file deletion. It therefore cannot be wired to `ObjectStore::erase_reclaimed_analysis_object` yet; doing so based only on bundle detachment could delete a body or page still referenced by another generation.

#### Validation

- First focused command, `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent'`, failed during test compilation because of the nonexistent catalog accessor. The serial rebuild took approximately 72 seconds. The corrected assertion uses an indexed test query.
- The corrected focused command passed 1/1 registered Runtime Project CTest target and the selected GoogleTest. The final focused run after adding staging and active-product rejection checks also passed; the test case took about 0.32 seconds and the full incremental wrapper about 10.1 seconds.
- Final full ordinary Project validation: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed 1/1 registered CTest target in 55.43 seconds; optional stress tests remained disabled. Full output: [`bundle_retirement_final.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_bundle_retirement_final.log).
- `git diff --check` produced no diagnostics for tracked changes. A trailing-whitespace scan of the newly added source/test areas found no new trailing whitespace; several unrelated pre-existing lines elsewhere in the large catalog module already contain trailing spaces. Global DFG, Class Recovery/PSM, RPC, frontend, and release-scale suites were not rerun in this increment.

#### Performance and Process Reflection

- This increment took approximately 20 minutes wall-clock (about 01:22-01:42 UTC; the start and investigation split are estimates from the work log and command durations). Approximately 7 minutes were spent tracing product roots and catalog lifecycle, 6 minutes implementing/reviewing the journal and test, 3.5 minutes in serial compile/test commands, and the remainder in validation and report updates.
- The focused wrapper ran three times: one compile failure after roughly 72 seconds, a corrected pass after roughly 65.5 seconds of dependency rebuild plus test, and a final pass after test-only coverage additions in 10.1 seconds. The complete ordinary Project suite ran twice: an initial pass in 50.76 seconds before the last test assertions, then the final pass in 55.43 seconds. Re-running the complete suite was intentional so the report matches the final test fixture.
- No agent delegation, staging, commit, rebase, or worktree conflict occurred. The failed compile was one avoidable assumption about a test API; checking the catalog's public methods before writing the assertion would have saved one serial rebuild.

#### Final Outcome

- Candidate selection now has a transactional, idempotent retirement handoff and bounded restart-readable journal paging, with tests for the reader/staging/active-product fences and a catalog reopen.
- The integration goal remains active. There is still no journal consumer or journal completion path, no deletion of PSM/DFG generation metadata, no complete body/page/snapshot shared-reachability calculation, no ObjectStore/snapshot cleanup orchestration, no cross-process generation exclusion barrier, and no crash/disk-full cleanup test matrix. These are required before runtime may reclaim bytes; this increment does not claim GC is complete.

### Addendum - Reclaim Unshared PSM Snapshots Behind a Catalog Fence

#### Task Statement

Continue the runtime lifecycle implementation by adding one real, restart-safe artifact cleanup phase after a bundle has been detached. Reclaim an old PSM snapshot only after rechecking staging writers, active products, bundle roots, reader pins, reader grace, and content-addressed snapshot sharing. Protect the immutable PSM generation from later reactivation, make retries idempotent, instrument the phase, and test both deletion and safe retention when another generation shares the snapshot. Preserve the explicit boundary that DFG page/body reclamation and background scheduling are still separate work.

#### Execution Timeline

- 2026-11-16 01:42 UTC (approximate): continued from the durable bundle-retirement handoff and inspected ObjectStore and snapshot-store deletion guarantees. Graph page writes are protected by staged DFG generations; PSM snapshots already have a cross-process, journaled, idempotent erasure API.
- 2026-11-16 01:50 UTC (approximate): implemented catalog-side snapshot reachability revalidation under `BEGIN IMMEDIATE`, a PSM product retirement fence, and journal phase states for absent, shared, and reclaimed snapshots.
- 2026-11-16 01:58 UTC (approximate): added a reopen integration test that publishes and erases a real snapshot through `FileSemanticSnapshotStore`, then verifies the late-activation fence. The first focused wrapper completed its initial compile and passed.
- 2026-11-16 02:02-02:10 UTC (approximate): expanded the scenario to exercise deduplicated snapshot ownership and active/staging deferrals. Three test-fixture issues appeared in sequence: a callback retained the closed catalog, a failed synthetic publisher left the expected staging fence active, and one assertion compared `Result<void>` to an integer. The fixture now uses the reopened catalog, clears the failed writer state, and checks `Result<void>` only for success.
- 2026-11-16 02:11 UTC (approximate): the focused retirement/reclamation test passed with all branches, and the full ordinary Runtime Project suite passed once before adding the final explicit active/staging GC deferral assertions.
- 2026-11-16 02:15 UTC: reran the focused test and then the full ordinary Runtime Project suite against the final code/test state; both passed. Updated this report and the runtime program-analysis README.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) adds `reclaim_retired_psm_snapshot`. It takes the catalog mutex and `BEGIN IMMEDIATE`, reloads the retirement row, and rechecks global DFG/PSM staging, the retired bundle's active/pin/grace roots, active DFG/PSM pointers, and any remaining bundle reference to that PSM generation. It also checks whether any other PSM generation uses the same snapshot locator. A shared locator is retained and the journal is advanced to `psm_snapshot_shared`. An unshared locator receives a durable PSM product fence, is erased by the injected snapshot-store callback while the write barrier is held, and advances to `psm_snapshot_reclaimed`. A PSM-less bundle advances to `psm_snapshot_absent`. Completed-phase retries do not call the eraser again. `activate_analysis_bundle` rejects a generation whose snapshot reclamation fence exists, including a late PSM publication that would otherwise reattach the retired product.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) now exercises real snapshot-store publication, catalog close/reopen, recent reader grace and staging deferral at bundle detach, staging and active-PSM deferral at physical snapshot cleanup, unshared snapshot deletion, stable product-fence persistence, idempotent retry, late PSM reactivation rejection, and retention of a second content-addressed snapshot shared by another generation.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) describes the implemented PSM snapshot phase and states that it is not a complete collector. PSM/DFG catalog rows, DFG body objects, and graph-page objects remain retained; there is no background task that discovers/retire bundles or drives later GC phases. The retirement table's state constraint changed; an older development project must be recreated before using this cleanup operation, consistent with the repository's development-data policy.

#### Problems and Resolutions

- The first shared-snapshot extension called a fixture lambda that captured the original catalog object after the test had deliberately closed it to validate reopen. Replaced that call with an explicit publication through the reopened catalog.
- The next run correctly found no candidate because the deliberately failed late-publication attempt left its independent PSM staging lease in place. The fixture now releases that test-only failed writer before asking the retention selector for the next candidate; product GC's refusal while staging is active remains tested directly.
- A compile retry attempted to compare `Result<void>` with an affected-row count. The assertion now checks only that the SQL cleanup command succeeded.
- Product cleanup is intentionally restricted to one PSM snapshot phase. The product-level shared check is conservative, but normalized PSM rows and DFG dependencies remain as metadata roots; DFG page/body deletion must not be added until its own reference and tombstone protocol is complete. No automatic queue task invokes this method yet.

#### Validation

- Initial focused wrapper after the snapshot delete/idempotency case passed after a 65.7-second serial rebuild/test command; a direct GoogleTest invocation also reported 1/1 selected test passed.
- Failed focused attempt after adding the late-activation/shared case: test fixture SEH caused by the closed-catalog capture; 9.9 seconds.
- Failed focused retry: expected candidate was absent because staging correctly deferred selection; 10.2 seconds.
- Failed compile retry: invalid assertion on `Result<void>`; 4.9 seconds.
- Corrected focused wrapper passed after the fixture fixes; 9.8 seconds. The test binary reported the selected test passed.
- Final focused wrapper after adding direct active-PSM and staging barriers passed; 9.7 seconds.
- Final complete ordinary Runtime Project validation: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed the registered `recode_project_tests` target in 60.57 seconds; optional stress tests were disabled. Log: [`snapshot_gc_final.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_snapshot_gc_final.log).
- One earlier full Project run before the last two deferral assertions also passed in 58.91 seconds. `git diff --check` passed for the implementation, test, README, and report. Global DFG, standalone PSM/Class Recovery, RPC, frontend, and release-scale suites were not rerun in this increment.

#### Performance and Process Reflection

- This increment spanned approximately 34 minutes wall-clock (01:42-02:16 UTC). Estimates: 9 minutes investigating the safety boundary and SQL ownership, 14 minutes implementation/test-fixture work, 4 minutes in serial compile/test waits, 3 minutes documentation/report work, and 4 minutes command and review overhead. The focused wrapper ran six times: three passed, three failed during fixture or assertion development; observed durations were 65.7 seconds, 9.9 seconds, 10.2 seconds, 4.9 seconds, 9.8 seconds, and 9.7 seconds. One direct selected-test invocation before the final fixture additions and another after them each took under one second and passed. The ordinary full Project suite ran twice, in 58.91 and 60.57 seconds; the second run was required after the final test assertions. The failed test retries were avoidable with earlier review of fixture ownership, `Result<void>` semantics, and staging lifetime.
- Disk space was checked before the initial compile; approximately 47.5 GB was free. No stress workload, broad service suite, or large artifact generation ran. No staging, commit, agent delegation, rebase, or worktree conflict occurred.

#### Final Outcome

- One safe PSM snapshot deletion phase now exists with cross-process store deletion, SQLite writer exclusion, active/staging/root/pin/grace checks, content-addressed sharing checks, a durable product fence, idempotent recovery behavior, spans/logs, and focused plus full Runtime Project coverage.
- This does not complete plan Phase 5 GC: the method is not scheduled by a durable background task; no automatic candidate discovery/retirement is invoked; DFG graph-page tombstones, body-object ownership, normalized PSM/DFG metadata reclamation, complete journal completion, disk-full/crash fault injection, and service/frontend/release validation remain open. The overall integration goal remains active.

### Addendum - Schedule and Exercise the Bounded Analysis-GC Worker

#### Task Statement

Connect the existing safe bundle-retirement and PSM-snapshot cleanup phases to a persistent resumable project task. Project open may perform bounded indexed probes and enqueue work, but it must not perform cleanup synchronously. The worker must resume from durable journal/cursor state, process bounded units, defer protected or transient failures, expose spans/logs, and stop at the implemented PSM snapshot boundary. Add runtime integration coverage that proves the task is scheduled and advances detached DFG-only retirement rows. Correct the catalog query-plan assertion to match the index used by the new pending-retirement predicate.

#### Execution Timeline

- 2026-11-16 02:16 UTC (approximate): resumed the implementation after PSM snapshot reclamation; inspected the runtime task queue, project-open lifecycle, catalog journal query, and existing ProjectSession integration coverage.
- 2026-11-16 02:20 UTC (approximate): wired a durable `reclaim_program_analysis` task, bounded open-time probes, post-publication scheduling, resumable retirement/publication cursors, retry delays for protected/transient states, and GC spans/logs.
- 2026-11-16 02:25 UTC (approximate): the first focused catalog test failed because its plan assertion still expected the old rowid lookup after pending rows were filtered by journal state. SQLite reported the intended `idx_program_analysis_retirement_state_v1` seek.
- 2026-11-16 02:27 UTC: updated the query-plan expectation; the focused catalog retirement/snapshot-reclamation test passed.
- 2026-11-16 02:29-02:33 UTC (approximate): updated Runtime module lifecycle docs and extended the durable DFG project test to force a third bundle, wait for the GC task, and validate journal completion. The focused project test passed.

#### Implementation Details

- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) now probes one pending retirement and one bounded candidate slice during open, enqueues a persistent deduplicated cleanup task when work exists, and schedules another pass after terminal DFG/PSM publication. `reclaim_program_analysis` validates its durable claim and payload, restores one retirement row or scans one candidate page, revalidates and detaches candidates through the catalog, and advances PSM snapshot cleanup. Its queue payload stores only validated SQLite-safe cursors. Retryable conflicts, I/O failures, staging, and reader grace yield with bounded delays. Each step emits an OpenTelemetry span and relevant structured logs. The task currently terminates after PSM snapshot cleanup; it does not reclaim DFG body/page objects or normalized generation rows.
- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now selects only `catalog_detached` journal rows by the state-plus-retirement index. Catalog comments now distinguish the live PSM snapshot worker from future DFG object/page cleanup.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) now asserts that SQLite uses `idx_program_analysis_retirement_state_v1` for pending-row paging.
- [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) extends `DurableProgramSemanticsTaskPublishesPagedDfgGeneration`: after publishing a third bundle it waits for the separate `reclaim_program_analysis` task to complete with `psm_snapshot_gc_pass_complete`, then checks that the retirement journal has no `catalog_detached` DFG-only rows and that at least one row reached `psm_snapshot_absent`.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`runtime/project/README.md`](../runtime/project/README.md) now document bounded open probes, automatic worker scheduling, the PSM-snapshot-only cleanup boundary, and the need to recreate older development projects whose retirement-state CHECK predates the new phases.

#### Problems and Resolutions

- The first catalog test after changing the retirement query correctly failed its stale `INTEGER PRIMARY KEY` expectation. The actual query plan used `idx_program_analysis_retirement_state_v1 (state=? AND retirement_id>?)`; the test now asserts that index, preserving the intended bounded seek validation.
- The ProjectSession handler previously had no end-to-end task test. The existing durable DFG runtime integration test already exercises successive immutable generations, so it now publishes a third bundle and verifies the separate collector task and durable journal state without adding a synthetic test-only execution path.
- No physical DFG cleanup was added. Bundle detachment and PSM snapshot deletion have distinct safety checks; DFG ObjectStore pack reachability, tombstone/recovery, and metadata cleanup remain required before those bytes can be reclaimed.

#### Validation

- Failed focused run: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent'` failed only the stale plan assertion; observed duration 2.68 seconds. Log: [`gc_worker_focus.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_gc_worker_focus.log).
- Corrected focused catalog run with the same command passed 1/1 registered CTest target and the selected test in 9.76 seconds. Log: [`gc_worker_focus_retry.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_gc_worker_focus_retry.log).
- Runtime worker integration run: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration'` passed 1/1 registered CTest target; the selected test took 17.48 seconds and CTest took 17.52 seconds. Log: [`gc_task_project_focus.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_gc_task_project_focus.log).
- Complete ordinary Project validation passed after the worker/test change: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed 1/1 CTest target in 53.33 seconds. Log: [`gc_worker_project_full.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_gc_worker_project_full.log).
- Global DFG validation passed: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat global_dfg --test --snapshot-mode=VERIFY` passed 1/1 CTest target in 2.65 seconds. Log: [`global_dfg_current.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_global_dfg_current.log).
- Class Recovery/PSM validation passed: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=VERIFY` passed all 3 registered CTest targets (including loader-identity and Mermaid report validation) in 232.68 seconds. Optional stress tests remained disabled. Log: [`class_recovery_current.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_class_recovery_current.log).
- Program-analysis RPC validation passed: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpc*'` passed all 7 registered CTest targets in 20.63 seconds, including the RPC shards carrying the filtered cases. The RPC target required a broad serial module rebuild before test execution. Log: [`rpc_focus.log`](2026-11-13_21-30-59_implement_dfg_psm_runtime_integration_rpc_focus.log).
- `git diff --check` passed for the modified runtime implementation, tests, READMEs, and task report. Frontend, crash/disk-full fault, and release-scale suites remain unverified by this increment.

#### Performance and Process Reflection

- This increment took approximately 58 minutes wall-clock (about 01:55-02:53 UTC; boundaries are estimates from tool milestones). Approximately 9 minutes went to lifecycle/catalog review, 12 minutes to implementation/test/docs, 29 minutes to serial build and validation waits, and 8 minutes to report/diff review. Focused validation ran three times: the catalog test failed its stale query-plan expectation in 2.68 seconds, the corrected catalog test passed in 9.76 seconds, and the end-to-end project task test passed in 17.52 seconds. The complete Project suite passed in 53.33 seconds; Global DFG passed in 2.65 seconds; Class Recovery/PSM passed in 232.68 seconds; filtered program-analysis RPC validation passed in 20.63 seconds after a broad module rebuild. All suites used serial compilation (`CMAKE_BUILD_PARALLEL_LEVEL=1`); optional stress tests were intentionally excluded from ordinary validation.
- No agent delegation, staging, commit, rebase, or worktree conflict occurred. The failed test was a stale expected query plan, not an implementation failure. Adding task execution coverage to the already-existing durable generation test avoided creating redundant project setup.

#### Final Outcome

- A durable resumable task now discovers and retires eligible bundles and completes the safe PSM-snapshot phase; project open performs bounded probes only. The catalog plan assertion and focused end-to-end scheduling test pass.
- This is not complete Phase 5 GC. DFG object/page reclamation, normalized generation cleanup, complete journal closure beyond PSM, robust crash/concurrent-writer/disk-full testing, broader Global DFG/PSM/RPC/frontend validation, and large-program acceptance remain open. The overall integration goal remains active.

### Addendum - Separate Durable Fences from Physical Cleanup

#### Task Statement

Harden runtime analysis-artifact garbage collection so process failure cannot remove a physical DFG or PSM artifact while SQLite rolls back the metadata that protects it. Persist the retirement fence and cleanup journal before invoking physical deletion, make cleanup restart-readable and retryable, keep worker batches bounded, document the protocol, and validate the focused lifecycle suites plus the related RPC integration.

#### Execution Timeline

- 2026-11-16 03:45 UTC (approximate): began a second review of the cleanup ordering after identifying that a durable fence and external file deletion were being performed in one SQLite transaction.
- 2026-11-16 03:55 UTC (approximate): split physical snapshot and DFG object cleanup into a durable fence/journal phase followed by a later erase phase. Added retry behavior and a persisted PSM cleanup phase state.
- 2026-11-16 04:05 UTC (approximate): added failure-injection and catalog-reopen assertions; corrected the retirement-state count and a multiline SQL fixture literal after compiler failures.
- 2026-11-16 04:10-04:20 UTC (approximate): focused catalog checks passed, followed by the Global DFG and Project test suites.
- 2026-11-16 04:20-04:40 UTC (approximate): reran the complete Class Recovery/PSM suite. The ordinary tests passed and the suite proceeded into the report Mermaid validation stage.
- 2026-11-16 04:46 UTC (approximate): the complete Class Recovery/PSM CTest suite passed 3/3, including Mermaid report validation.
- 2026-11-16 04:47-04:50 UTC (approximate): the RPC build initially hit a file lock held by the ready-profile backend that this task had launched. Stopped that task-owned backend process, rebuilt the RPC tests, and passed all 7 registered RPC CTest targets.

#### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now persists the PSM snapshot cleanup state and the DFG cleanup fence/journal phase before calling external erasure code. A later bounded catalog step rechecks roots under `BEGIN IMMEDIATE` before erasing PSM snapshot content or DFG page/body references. A restart can observe the fence and resume cleanup without losing the protection record. Worker execution yields between incomplete phases and does not advance into PSM index deletion until the snapshot phase is complete.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) injects a physical-erasure error after the durable fence, verifies that the fence and DFG page reference remain visible after opening a second catalog connection, and retries successfully. The PSM path is tested through its committed cleanup phase as well.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`runtime/project/README.md`](../runtime/project/README.md) explain the two-phase ordering, bounded batch limits, and current cleanup boundaries. The persisted retirement state CHECK constraint changed; old development projects need recreation, consistent with the repository's development-data policy.

#### Problems and Resolutions

- The first compile failed because the list of recognized retirement states still declared the prior state count. Updated the count to include `psm_snapshot_cleanup`.
- The next compile failed because a SQL fixture string had been split across source lines. Rewrote it as a valid concatenated string literal; the focused catalog test then passed.
- The first RPC build could not refresh `recode-backend.exe` and `abseil_dll.dll` because the task-owned analysis-profile backend still held them open. Identified the exact process path, stopped that process, and reran the build and tests successfully. This was an environment/process lock, not a code failure.
- A full frontend Vitest run in this task history completed all 479 assertions across 45 files but the worker runner then reported an internal `Timeout calling "onTaskUpdate"`. Focused changed-area frontend tests and typecheck passed; this runner-level failure remains recorded rather than being reported as a clean full-suite result.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed the full Project suite after the fence change: 1/1 CTest target, 60.79 seconds. The build/test command was run once for this final state.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat global_dfg --test --snapshot-mode=VERIFY` passed: 1/1 CTest target, 3.04 seconds. Run once for this final state.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=VERIFY` passed all 3 CTest targets in 606.67 seconds, including `class_recovery_mermaid_validation` (357.55 seconds) and the PSM/class-recovery tests (249.05 seconds). This validated all generated class-recovery and Global DFG report diagrams in the configured report directories. Run once for this final state; optional stress tests stayed disabled.
- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat rpc --test --snapshot-mode=VERIFY --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpc*'` passed all 7 registered CTest targets in 40.67 seconds after a broad module rebuild (about 4 minutes wall-clock, estimated). The first attempt failed before compilation due to the task-owned backend file lock; the retry passed.
- Frontend checks from this integration work: `pnpm typecheck` passed in 18.7 seconds; the focused Global DFG/PSM webview tests passed 13 tests in 3.89 seconds; backend-client tests passed 30/30 in 3.47 seconds. Full `pnpm --filter @recode/webview test` ran 45 files and all 479 assertions passed in 360.94 seconds, then exited with the Vitest worker internal timeout described above. `pnpm run dev:extension:analysis` successfully built and launched the ready-profile Extension Development Host before the final test lock was cleared.
- `git diff --check` had passed before the final report append; rerun it after this update to catch formatting errors. The worktree contains broad in-progress implementation changes from this goal; no files were staged or committed in this increment.

#### Performance and Process Reflection

- This hardening and final validation continuation took approximately 65 minutes wall-clock (03:45-04:50 UTC by current task milestones; estimate). Approximately 10 minutes went to failure-order review and edits, 10 minutes to test/fixture corrections, 15 minutes to the Project and focused suites, 10 minutes to frontend validation context, and 20 minutes to the two long report/RPC validation waits. The complete Class Recovery suite was run once and took 606.67 seconds; its Mermaid validator dominated at 357.55 seconds. The RPC suite was run twice: the first attempt stopped immediately on a file lock; the retry rebuilt modules and took an estimated four minutes end-to-end, with 40.67 seconds of CTest execution. No repeated full build was performed after the successful final RPC run.
- The main avoidable delay was keeping the integrated-profile backend alive while attempting a build into the same output directory. For future runs, finish the profile-launch acceptance check, stop that task-owned backend before build validation, and then run the final test build. The long Mermaid pass is valuable acceptance coverage but should be reserved for a final/report milestone rather than iterative edits.
- No delegation, rebase, commit, or worktree conflict occurred. The optional scale/stress tests remained disabled as designed.

#### Final Outcome

- Physical PSM snapshot and DFG cleanup now follow a durable-fence-then-delete sequence, so a failed erase can be retried without rolling back the protection record. The associated Project, Global DFG, Class Recovery/PSM (including Mermaid), and filtered RPC suites pass in the current state.
- The overall runtime-integration plan remains in progress. This increment does not complete durable DFG object/page garbage collection, orphan reconciliation and crash/disk-full/concurrent-writer fault coverage, representative 200k-function/10M-instruction/500k-reference resource validation, or all per-RPC large-project latency/query-plan acceptance evidence. The full frontend test command also retains the Vitest worker internal timeout noted above.

### Addendum - Exercise Failure After Physical Deletion

#### Task Statement

Extend catalog retirement coverage to simulate the exact crash window where a PSM snapshot or DFG page pack has already been physically deleted but the SQLite transaction that removes its reference fails. Reopen the catalog, confirm the durable product fence and retryable journal phase survived, and complete cleanup idempotently.

#### Execution Timeline

- 2026-11-16 04:50 UTC (approximate): reviewed the two-phase cleanup test and found its injected eraser failures happened before physical deletion.
- 2026-11-16 04:54 UTC (approximate): changed the PSM case to delete a real snapshot before returning an injected catalog error; then strengthened the DFG case to delete a real `.objpack`, check the persisted cleanup phase/fence through another connection, and retry with the actual ObjectStore API.
- 2026-11-16 04:56 UTC (approximate): the focused lifecycle test passed after the real `.objpack` change. Updated the runtime program-analysis test README to describe this recovery boundary.
- 2026-11-16 05:01 UTC: the complete ordinary Project test target passed after the final ObjectStore test change.

#### Implementation Details

- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) now removes the actual PSM snapshot, returns an injected I/O failure, checks that the snapshot is absent while the PSM journal remains in `psm_snapshot_cleanup`, and confirms the product fence through an independently opened catalog connection. The retry uses the snapshot store's idempotent erase operation.
- The DFG test writes a real `.objpack` through `ObjectStore`, deletes it through `erase_reclaimed_analysis_object`, and then fails before SQLite removes the page reference. A second catalog connection confirms that the `dfg_cleanup` journal state and DFG retirement fence remain durable. Retry calls the real ObjectStore eraser again, observes that the pack is already absent, and removes the stale page reference.
- [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) now records the post-delete/pre-reference-delete recovery case.

#### Problems and Resolutions

- The previous test only injected an eraser error before any physical deletion, so it did not prove the new two-phase guarantee. Replaced that test behavior with post-delete failures and verified state through a separate SQLite connection. No implementation defect appeared in the focused run.
- This is deterministic failure injection, not an OS-level process termination or a disk-full simulation; those broader fault tests remain open.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter='ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent'` passed 1/1 registered CTest target on the final real-ObjectStore fixture. The CTest target took 0.71 seconds and the complete build/test command took 14.3 seconds. The earlier callback-model version of the test also passed once in 15.7 seconds before being strengthened to delete an actual ObjectStore pack.
- After that focused run, `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --test --snapshot-mode=VERIFY` passed the complete Project test target in 67.42 seconds with no rebuild required.
- `git diff --check` passed after this change with exit code 0.

#### Performance and Process Reflection

- This focused test improvement took approximately 12 minutes wall-clock from review to validation (04:50-05:02 UTC; approximate). About 3 minutes went to code/test inspection, 4 minutes to implementation and README/report updates, and 2 minutes to the focused and full Project test runs; remaining time was interaction/tool overhead. The focused lifecycle test ran twice (15.7 seconds for the initial callback model, then 14.3 seconds for the final real-ObjectStore version); the complete Project target ran once after the final change and took 67.42 seconds. No production source code changed in this test-only increment.
- No delegation, staging, commit, or worktree conflict occurred. A future improvement is to add a true subprocess crash/fault harness for catalog commit and disk-full boundaries rather than treating callback failure as a full crash substitute.

#### Final Outcome

- The durable retirement fence and retry journal are now tested after the external artifact has already disappeared, which covers the failure window that motivated the two-phase ordering.
- The focused lifecycle case and complete ordinary Project target both pass after the final fixture change. Actual process-kill/disk-full behavior, cross-process writer stress, orphan reconciliation, and release-scale resource measurements remain unverified; the overall integration goal remains active.

### Addendum - Run the 200,000-Function PSM Scale Gate

#### Task Statement

Run the existing opt-in 200,000-function PSM inventory stress case under its intended explicit stress-test flag. Capture its pass/fail result, measured duration, generated semantic counts, process-wide memory samples and body-spool disk use, then compare those results with the runtime admission envelope and state which scale gates remain open.

#### Execution Timeline

- 2026-11-16 05:08 UTC (approximate): inspected the opt-in CTest registration and confirmed the scale test is excluded from ordinary suites unless `--include-stress-tests` is supplied.
- 2026-11-16 05:09 UTC: checked available disk and memory headroom, then launched the precise 200k-function test with VERIFY snapshot mode and serial build/test execution.
- 2026-11-16 05:13 UTC: the scale test passed; reviewed its semantic report and phase-level performance artifact and recorded the whole-process peak and generated body-store size.
- 2026-11-16 05:18 UTC (approximate): inspected the denser 200k / 10-million-operation test's built-in resource preflight. The host had 4.2 GiB commit headroom against its 24 GiB floor, so the test was deliberately left unstarted; the 20 GiB temporary-disk floor was available.
- 2026-11-16 05:20 UTC: corrected the ObjectStore module README, which still said runtime never invoked DFG pack reclamation despite the catalog-managed GC implementation.
- 2026-11-16 05:24 UTC: ran the exact disabled density test directly to verify its resource guard; it skipped in 1 ms at startup before creating any fixture data.
- 2026-11-16 05:26 UTC: removed two additional stale GC-status statements from the Program Analysis and Project module READMEs; they now distinguish implemented bounded pack reclamation from the still-open orphan and crash-recovery work.
- 2026-11-16 05:28 UTC: inspected the existing 10k representative-density performance artifact to compare a dense measured baseline with the newly run sparse 200k case.

#### Implementation Details

- No production code changed in this increment. It validates the existing opt-in fixture [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm), which publishes 200,000 low-P-code function graphs in bounded batches, builds the whole-program PSM, checks the 199,999-way call fan-in and context relations, and emits sampled report and performance artifacts. It also updates the [`ObjectStore`](../runtime/storage/objects/README.md), [`Program Analysis`](../runtime/program_analysis/README.md), and [`Project`](../runtime/project/README.md) module documentation to distinguish active catalog-managed DFG pack reclamation from still-missing orphan reconciliation and crash-recovery work.
- The run generated [`TwoHundredThousandFunctionInventoryKeepsPerCallContexts.md`](../build/test-reports/class_recovery/semantic_model/TwoHundredThousandFunctionInventoryKeepsPerCallContexts.md) and [`TwoHundredThousandFunctionInventory.performance.md`](../build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md). The reports are build artifacts, not stable snapshots.

#### Problems and Resolutions

- The stress fixture's ordinary stdout is hidden by CTest for passing tests. Its dedicated performance artifact contains phase-level process counters, so no expensive second invocation was needed to recover exact memory data.
- The measured synthetic sparse fan-in fits the current 6 GiB sampled process-growth envelope and 1.5 GiB detached graph-projection admission cap. It does not certify dense 10-million-instruction workloads, Runtime reopen/GC behavior at this size, or the plan's P2 bound on every detached solver projection; those remain open scale gates.
- The separate 200,000-function representative-density test is intentionally `DISABLED_` and requires the explicit `--run-disabled` path in addition to stress inclusion. Its source preflight requires at least 24 GiB of available system commit and 20 GiB of free temporary-volume space. The current host reported about 4 GiB commit headroom and 25.3 GiB free temporary space, so its dense workload was rejected before allocating fixture data; bypassing its memory guard would risk exhausting system commit.
- The cross-cutting hypothesis-system audit found no project hypothesis entity, event family or RPC route in the current implementation. The remaining `SemanticEvidenceStrength::hypothesis` label describes one PSM evidence-strength category and is not the removed project hypothesis subsystem.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts"` passed both registered targets (2/2); the stress-containing CTest target took 234.42 seconds and CTest total was 234.85 seconds. The loader-identity target also passed in 0.04 seconds. The complete command exited successfully.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity` ran one test, which skipped in 1 ms before fixture allocation because the OS reported 3,657,334,784 available commit bytes against its 25,769,803,776-byte minimum. This is an expected resource skip, not a code-test failure.
- The semantic model covered 200,000 functions, 400,000 operations, 400,000 values, 999,999 occurrences, 199,999 implicit entry ports, 399,999 relations and 199,999 distinct call-input bindings. Coverage was complete, with no fields or frontiers in this call-only fixture.
- Its 25 ms phase sampler reported process private-byte peaks of 2,404,376,576 bytes during DFG publication, 3,504,033,792 bytes during semantic construction and 1,901,182,976 bytes during report generation. The semantic phase's private growth above its own baseline was 1,108,443,136 bytes and its working-set peak was 3,369,988,096 bytes. Body storage encoded 712,866,681 bytes and occupied 212,961,083 compressed spool bytes. The report's compact graph-projection estimate was 866,466,144 bytes. External process sampling during the command observed a private peak of approximately 3.3 GB; the test's phase sampler is the authoritative exact measurement.
- The prior [`TenThousandFunctionInventoryRepresentativeDensity.performance.md`](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) artifact measured the dense 10k baseline: 500,000 Low P-code operations, 1,030,000 semantic occurrences, 1,040,000 relations, and a PSM-build private peak of 1,117,831,168 bytes from a 93,868,032-byte baseline. This is measured evidence for the dense fixture only; it is not used as a linear 200k acceptance claim.
- Current preflight snapshot for the dense 10-million-operation test: free system commit 4.2 GiB / required 24 GiB; temporary-volume free space 25.3 GiB / required 20 GiB. This is an environmental resource gate, not a failing code test.
- `git diff --check` passed after the report and all three README updates. Targeted searches found no remaining stale statements that the runtime does not invoke analysis-object reclamation or that DFG objects remain wholly uncollected. No test rerun was needed for these documentation-only corrections.

#### Performance and Process Reflection

- This continuation took approximately 20 minutes wall-clock (05:08-05:28 UTC). The scale CTest run took 234.85 seconds total and the exact preflight skip took 1 ms; about 7 minutes went to finding and reviewing the scale tests and artifacts, 5 minutes to report and README corrections, with the remainder in command and context overhead. The sparse stress case ran once; no full suite or expensive test was repeated, and the dense 10-million-operation workload was skipped by its commit-headroom guard. No resource-pressure cancellation, build retry or worktree conflict occurred.
- A future scale run should pair this PSM fixture with a Runtime-backed 200k generation/reopen/GC fixture and a denser instruction/reference profile; the current synthetic caller fan-in isolates whole-program context scaling but is not representative of all three baseline dimensions.

#### Final Outcome

- The existing optional 200,000-function PSM stress case passes and records stable, independently inspectable scale and memory evidence. It exercises the function-count baseline and sparse interprocedural fan-in without affecting routine backend test time.
- The result does not complete P2 or P12: dense 10-million-instruction and 500,000-reference runs, the Runtime durable-store/reopen/GC scale path, process-kill/disk-full faults, and whole-build detached-memory certification remain. The overall integration goal remains active.

### Complete RPC target validation (2026-11-16)

#### Execution Timeline

- 2026-11-16 05:30 UTC (approximate): started the full RPC target in `VERIFY` snapshot mode with stress tests at their default disabled setting and serial build/test concurrency.
- 2026-11-16 05:40 UTC (approximate): module build completed and CTest began the four RPC integration shards plus both patch SDK test targets.
- 2026-11-16 06:03 UTC: all six registered targets completed successfully.

#### Validation

- Ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat rpc --test --snapshot-mode=VERIFY"` once. It exited with code 0; CTest reported `100% tests passed, 0 tests failed out of 6` and a total test time of 1,378.95 seconds. The four RPC shards took 337.35, 304.68, 353.08, and 382.59 seconds respectively; the two patch SDK targets passed earlier in the same run. Stress tests were not enabled.
- The RPC build completed and linked successfully. CMake printed non-fatal module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft` during module dependency scanning; Ninja continued to a successful link. Compilation also emitted the existing `C4834` ignored-`[[nodiscard]]` warning in `runtime/rpc/tests/integration/backend_service_search_tests.cppm:446`.

#### Problems and Resolutions

- No test failures occurred. The long runtime reflects the four serial RPC shards and their end-to-end backend fixtures; each shard remained CPU-active and finished within its 1,800-second timeout. Serial execution was retained to avoid multiplying backend fixture memory and port usage.
- A second RPC test run was observed in the separate `prefix-namespaces` worktree while this run was in progress. It did not cause failures or require changes; no files were shared between the builds.

#### Performance and Process Reflection

- This validation increment took approximately 34 minutes wall-clock (about 05:30-06:03 UTC): roughly 10 minutes for the RPC module rebuild and 23 minutes for CTest, plus command setup and report capture. The full RPC target ran once. No test was repeated after a failure because none occurred. Serial compilation was chosen to bound build memory; serial CTest was chosen to limit concurrent backend fixtures. The principal avoidable cost is rebuilding the module graph after changing the stress-test configuration; future runs should preserve the selected build configuration where possible and use the focused Program Analysis RPC filter during iteration, reserving this full target for milestone verification.

#### Final Outcome

- The complete ordinary RPC test selection passes in the current worktree, including all four RPC shards and both patch SDK targets. This closes the current RPC correctness check for the implemented APIs.
- Passing RPC tests do not close the plan's independent production-scale and crash-recovery gates; those remain as described in the earlier final outcome and must not be represented as completed.

### Stabilize and verify the complete Webview test runner (2026-11-16)

#### Task Statement

Resolve the remaining frontend validation issue in the Global DFG/PSM runtime integration: the Webview suite's 479 assertions passed under Vitest 3, but the process exited nonzero because of worker RPC timeouts. Preserve the assertions, make the standard Webview test command exit cleanly, validate the full suite, and launch the integrated `analysis` extension profile after frontend changes.

#### Execution Timeline

- 2026-11-16 06:08 UTC (approximate): reran the full Webview suite after backend RPC validation. All 479 assertions passed, but Vitest 3.2.7 reported `onTaskUpdate` and `snapshotSaved` worker RPC timeouts after completion.
- 2026-11-16 06:18 UTC (approximate): tried the compact `dot` reporter. This reduced output but did not solve the worker RPC error; one context-menu test also exceeded its five-second default under the loaded full-suite run.
- 2026-11-16 06:29-06:44 UTC (approximate): tested single-worker pool variants and an event-loop-yield workaround. The `threads` experiment was interrupted after several minutes without test output. The global cleanup-hook workaround caused hook timeouts and was reverted.
- 2026-11-16 06:42 UTC (approximate): confirmed upstream Vitest PR #8297 addresses this exact Birpc worker timeout by tying RPC timeout to the test timeout; the installed Vitest 3 line lacked that fix. Confirmed Vitest 4.1.12 supports this repository's Vite 7 and Node 24.
- 2026-11-16 06:46 UTC (approximate): upgraded Webview `vitest` and `@vitest/coverage-v8` to 4.1.12, replaced the removed `--minWorkers` option with equivalent serial `--no-file-parallelism`, and set a 15-second timeout on the one context-menu test that had flaked under full-suite load.
- 2026-11-16 06:49 UTC (approximate): the focused PSM and observability viewer files passed 17/17 tests under Vitest 4.1.12.
- 2026-11-16 06:53 UTC: the complete Webview suite passed 45/45 files and 479/479 tests.
- 2026-11-16 06:54-07:03 UTC (approximate): ran `pnpm run dev:extension:analysis`; frontend bundles and TypeScript built, the backend completed its serial 454-step build, and VS Code started the real ready-mode Extension Development Host using this worktree's backend.

#### Implementation Details

- [`re-vscode/webview/package.json`](../../re-vscode/webview/package.json) and [`re-vscode/pnpm-lock.yaml`](../../re-vscode/pnpm-lock.yaml) upgrade the Webview test runner and coverage plugin from Vitest 3 to 4.1.12. The serial test scripts now use `--maxWorkers=1 --no-file-parallelism`, because Vitest 4 no longer accepts the former `--minWorkers` flag.
- [`re-vscode/webview/tests/observabilityViewer.test.tsx`](../../re-vscode/webview/tests/observabilityViewer.test.tsx) gives the full-descendant context-menu case a 15-second test timeout. Its assertions and expected behavior are unchanged. The temporary global cleanup-hook experiment was fully reverted; [`setup.ts`](../../re-vscode/webview/tests/setup.ts) retains its original synchronous Testing Library cleanup.
- Upstream evidence: Vitest issue [#8164](https://github.com/vitest-dev/vitest/issues/8164) documents the fixed 60-second worker RPC timeout despite passing tests; merged PR [#8297](https://github.com/vitest-dev/vitest/pull/8297) implements the Birpc timeout fix. The full suite now runs on the fixed stable line.

#### Problems and Resolutions

- Vitest 3.2.7 reported internal `onTaskUpdate`/`snapshotSaved` timeouts even when its assertions passed. Switching reporters alone did not solve the failure. Upgrading to the stable Vitest line containing the upstream Birpc fix resolved it; the final full suite exits successfully.
- Vitest 4 rejects `--minWorkers`, so the first focused command using the old flag failed immediately with `Unknown option --minWorkers`. Updated both test scripts to `--no-file-parallelism --maxWorkers=1`, preserving serial execution.
- A temporary global `afterEach` event-loop yield caused hook timeouts in JSDOM and was removed completely. No such hook remains in the final tree.
- `pnpm peers check` reports two unrelated existing peer mismatches: `eslint-plugin-react@7.37.5` expects ESLint through 9.7 while the workspace has 10.10.0, and `@wdio/globals@9.29.1` expects `expect-webdriverio@^5.6.5` while the workspace has 6.1.0. These are outside the Webview Vitest update; the Vitest and coverage plugin peers match at 4.1.12.
- The production Webview build emitted its existing advisory that the main JavaScript chunk exceeds 500 kB after minification; the build completed successfully.

#### Validation

- Vitest 3.2.7 default run: `pnpm --filter @recode/webview test` ran 45 files and passed 479/479 assertions in 495.50 seconds, then exited 1 with two worker RPC timeouts.
- Vitest 3.2.7 `dot` run: 44 files passed and 478 assertions passed in 370.47 seconds; the remaining context-menu test hit its five-second timeout and Vitest reported an `onTaskUpdate` error. This was an exploratory failed run.
- The temporary global-yield experiment was also a failed exploratory run: 41/45 files and 472/479 tests passed in 242.26 seconds; its async cleanup hook timed out. The hook was reverted before final validation.
- Focused Vitest 4.1.12 validation: `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --no-file-parallelism tests/ProgramSemanticsViewer.test.tsx tests/observabilityViewer.test.tsx` passed 2 files / 17 tests in 51.36 seconds.
- Final full Webview validation: `pnpm --filter @recode/webview test` passed 45/45 files and 479/479 tests in 241.49 seconds with exit code 0 and no RPC errors.
- `pnpm --filter @recode/webview typecheck` passed after the dependency update in 12.55 seconds.
- Integrated frontend launch: `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; pnpm run dev:extension:analysis` completed successfully. The frontend contract, Webview, and extension builds passed; the backend RPC target compiled and linked; the ready-mode real VS Code Extension Development Host started with `C:\RE\wt\worker-20261113-new\re\build\recode-backend.exe`. The bundle-size advisory above was the only reported warning relevant to the frontend build.
- `git diff --check` passed for the modified frontend package, lockfile, and test file.

#### Performance and Process Reflection

- This frontend validation increment took approximately 56 minutes wall-clock (about 06:08-07:04 UTC). Approximately 30 minutes were spent in Webview test processes, about 9 minutes in the integrated serial backend rebuild, and the remainder in upstream issue/version investigation, configuration edits, failed experiments, and reporting. The Webview suite ran five times across Vitest 3 exploratory retries and the final Vitest 4 run; the final green run was executed once. The `threads` pool experiment was stopped after approximately four minutes without output. The full integrated frontend build was run once after the dependency change, as required for a frontend checkout change.
- The principal avoidable cost was trying reporter and global-hook workarounds before checking Vitest's upstream RPC fix. Future failures with this exact stack should first compare the installed Vitest line to the merged fix. No code was staged or committed, and no source-file merge conflict occurred.

#### Final Outcome

- The standard Webview suite now exits successfully with all 479 assertions passing, and the ready-mode integrated frontend session launched using this worktree's real backend.
- This closes the current frontend test-runner issue for the integration work. The broader Global DFG/PSM plan still has the production scale and recovery gates documented in the preceding addenda; this test-tool update does not change those gates.

### Source revision change at the DFG-to-PSM admission boundary (2026-11-16)

#### Task Statement

Add deterministic runtime integration coverage for a project revision changing after the combined DFG/PSM task has sealed its DFG generation but before PSM analysis starts. Verify that source-change coalescing and revision fencing publish a DFG+PSM bundle for one current revision and never mix the earlier DFG generation with the successor PSM.

#### Execution Timeline

- 2026-11-16 07:18 UTC: compared the remaining source-coherence plan gate with project and RPC integration tests; found PSM admission deferral coverage but no revision mutation at that exact durable-task boundary.
- 2026-11-16 07:20 UTC (approximate): added a project-runtime test that owns the process PSM admission lease, waits for `build_psm` to enter `retry_wait`, commits a type-model revision, and then releases the lease.
- 2026-11-16 07:20-07:25 UTC (approximate): built the focused Project target serially. The build recompiled the Global DFG, Class Recovery, Project Runtime and Project test module dependency chain (135 Ninja steps).
- 2026-11-16 07:25 UTC: the focused runtime integration test passed; reviewed `LastTest.log` to confirm GoogleTest ran exactly the named test.
- 2026-11-16 07:26 UTC: updated the Project test README and this execution report.

#### Implementation Details

- [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) adds `ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle`. It holds the process-wide PSM slot until the combined durable task reaches `build_psm`, changes project revision with an ordinary type-model write, then checks the final DFG, PSM, and active bundle all reference the new revision and one another consistently. It also verifies that the earlier DFG generation was not reused across the changed project epoch.
- [`runtime/project/tests/README.md`](../runtime/project/tests/README.md) now documents this revision-boundary coverage.
- No production behavior changed: this increment adds a missing integration acceptance gate around the existing task revision checks, source-change coalescer, process admission and atomic bundle publication.

#### Problems and Resolutions

- One exploratory PowerShell command piped `rg` into the Unix-only `head`, which is not installed in this environment. It failed in approximately 0.3 seconds; replacing `head` with PowerShell `Select-Object` produced the intended search result.
- The first patch insertion used an outdated neighboring-test name and was rejected without changing the file. The insertion point was re-read and the test was applied before building.
- The test's source change is a committed semantic type-model event rather than an instruction-byte/P-code mutation. It proves epoch fencing/coalescing at the PSM stage boundary; the independent function-body revision checks and their existing tests remain responsible for Low P-code edits.

#### Validation

- Ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle"` once. It exited 0; CTest reported 1/1 target passed in 16.27 seconds total (the test itself took 15.72 seconds). Opt-in stress tests remained disabled.
- After the focused pass, ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY"` once. The complete `recode_project_tests` target passed all 61 tests from 15 suites in 88.98 seconds; CTest total was 89.01 seconds. The focused test was therefore exercised again inside the full target.
- [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) confirms the filter selected exactly one GoogleTest case and that it passed.
- `git diff --check -- runtime/project/tests/project_tests.cppm runtime/project/tests/README.md tasks/2026-11-13_21-30-59_implement_dfg_psm_runtime_integration.md` passed after the edits.

#### Performance and Process Reflection

- This increment took approximately eleven minutes wall-clock (about 07:18-07:29 UTC). The focused Project build performed 135 serial Ninja steps; its selected integration case took 15.72 seconds. The complete Project target then reused the build and passed 61 tests in 88.98 seconds. The focused command ran once and the full target ran once. No unrelated target was repeated. The initial repository query typo and one stale patch context cost less than a minute combined; no build retry or worktree conflict occurred.
- Using the PSM admission lease made the otherwise timing-sensitive source-change scenario deterministic. The remaining limitation is explicit: this event tests project-epoch fencing rather than mutation during a Low P-code page read.

#### Final Outcome

- The runtime now has direct test evidence that a committed source revision change while PSM is waiting at its admission boundary cannot publish a mixed DFG/PSM bundle; the coalesced successor is published for the current revision.
- Full source-manifest closure, mutation during instruction decoding, process-kill/disk-full recovery, orphan reconciliation and production-scale P2/P12 memory/latency gates remain open. The integration goal remains active.

### Fence DFG reuse by the complete source profile and mapped machine data (2026-11-16)

#### Task Statement

Ensure durable Global DFG generations and local graph/page reuse are tied to every input that changes Low P-code interpretation: executable identity, architecture, resolved Sleigh language, compiler specification, algorithm and storage schema epochs, and the exact mapped machine-data/relocation manifest. Preserve that identity across resumable task pages, reject stale completed products, add focused unit coverage, document the contract, and validate the Project runtime.

#### Execution Timeline

- 2026-11-16 07:34 UTC (approximate): resumed review of a newly introduced source-identity fence after noticing the old local policy identity omitted resolved compiler and mapped machine data.
- 2026-11-16 07:36 UTC (approximate): corrected a test assertion to avoid dereferencing a temporary `Result`; added navigation and behavior notes to Program Analysis and Project documentation.
- 2026-11-16 07:37-07:41 UTC (approximate): ran focused VERIFY validation. CMake reconfigured the Project target, scanned and compiled the new module and runtime changes, linked the test executable, and ran six selected tests.
- 2026-11-16 07:42-07:45 UTC (approximate): ran the complete Project test target serially in VERIFY mode; all 65 cases passed.

#### Implementation Details

- [`runtime/program_analysis/source_identity.cppm`](../runtime/program_analysis/source_identity.cppm) provides length-framed, stable SHA-256 fingerprints for the source/ABI/algorithm profile and for the exact Global DFG machine-data manifest content identity. The profile includes the resolved compiler specification as well as body-codec and source-provider schemas.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) includes those fingerprints in new durable DFG generation IDs. The first task page captures the mapped-memory manifest while checking the project revision fence; continuation pages preserve the identity in their durable payload, parse and validate it, and avoid recapturing the full manifest. Incompatible old or changed-profile tasks restart from the DFG stage. Reuse of prior local graph bodies/pages and the completed-task fast path now requires a matching profile and source revision; cross-generation body reuse also requires the pinned machine-data fingerprint.
- [`runtime/program_analysis/tests/source_identity_tests.cppm`](../runtime/program_analysis/tests/source_identity_tests.cppm) verifies deterministic fingerprints, compiler-spec sensitivity, length-framing separation, distinct machine-data dependencies, and invalid-input rejection. It is registered in [`runtime/project/tests/CMakeLists.txt`](../runtime/project/tests/CMakeLists.txt).
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), [`runtime/project/README.md`](../runtime/project/README.md), and [`runtime/project/tests/README.md`](../runtime/project/tests/README.md) document the identity boundary and focused coverage.

#### Problems and Resolutions

- The prior local DFG reuse policy named the algorithm and Low P-code storage format but did not include the resolved compiler specification or the content identity of mapped machine data. A new DFG build could therefore be considered compatible based only on per-function body revisions even when ABI/effect defaults or bytes/relocations changed. Generation identity and task compatibility now include both inputs.
- The first form of one test compared through a dereferenced temporary `Result`; it was changed to retain and assert the intermediate value explicitly before comparison.
- The source revision fence remains the runtime guard against mapped memory changing between bounded task pages. The new machine-data fingerprint pins what the generation actually consumed; the Project integration test that mutates the project revision at the PSM boundary separately verifies that a stale DFG cannot be paired with a successor PSM.

#### Validation

- Ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY --gtest_filter=GlobalDfgSourceIdentity.*:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration:ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle"` once. Build succeeded and all 6 selected tests passed (42.83 seconds test time; CTest total 43.05 seconds).
- Ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY"` once. The complete Project target passed 65/65 tests from 16 suites (73.16 seconds GoogleTest time; CTest total 73.43 seconds). Opt-in stress/scale tests remained disabled by default.
- [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) records both runs; `git diff --check` passed for all touched runtime, test, and documentation files.
- Before building, C: had approximately 25.0 GB free. No additional test artifacts were created beyond the normal build/CTest outputs.

#### Performance and Process Reflection

- This validation increment took approximately eleven minutes wall-clock (estimated 07:34-07:45 UTC), including review, documentation/test cleanup, a serial CMake regeneration/build, and two validations. The focused run required a 98-step Ninja reconfiguration/build path and then 42.83 seconds of tests; the full Project run reused the build and took 73.43 seconds. Each test command ran once. There were no failed commands, code retries, parallel-worktree conflicts, or duplicate implementation attempts in this increment. CMake's initial dependency scan and serial compilation dominated elapsed time; the focused filter avoided paying for the full suite until the new code had compiled and passed.

#### Final Outcome

- Source identity for a durable DFG generation now covers the resolved ABI/compiler profile and the mapped machine-data manifest, while bounded task continuation keeps the pinned identity stable without rebuilding the manifest on every page. Focused and complete Project validation pass.
- Production-scale memory/latency certification, complete multi-module source coverage, mutation-in-the-middle-of-decode fault injection, and process-kill/disk-full/orphan recovery gates remain open; this increment does not claim the full integration plan is complete.

### Exercise DFG cleanup recovery after an actual process stop (2026-11-16)

#### Task Statement

Add a deterministic integration test for the cleanup crash window that terminates a separate process after it physically removes a DFG ObjectStore page pack but before the SQLite transaction can remove the catalog reference. Reopen the catalog and prove that the committed product fence and retryable metadata remain intact, then rerun cleanup to completion. Keep this process-crash case separate from ordinary in-process callback-failure tests.

#### Execution Timeline

- 2026-11-16 07:46 UTC (approximate): continued the lifecycle audit after identifying that existing cleanup tests simulated a callback error after physical deletion but did not stop a process.
- 2026-11-16 07:48-07:52 UTC (approximate): added a separate Project test module. Its parent process publishes and retires a small DFG generation, commits the DFG cleanup fence, and starts the same test executable as a hidden child with a precise test filter. The child deletes the actual `.objpack` and calls `TerminateProcess` from inside the still-active SQLite transaction.
- 2026-11-16 07:52-07:55 UTC (approximate): fixed fixture setup after the first runs exposed that the page table is initialized by `ObjectStoreDfgGraphPageStore::open`; also removed an unnecessary wide-to-narrow project-id conversion.
- 2026-11-16 07:55 UTC: the focused child-process recovery test passed.
- 2026-11-16 07:55-07:56 UTC: the complete Project test target passed all 66 tests from 17 suites.

#### Implementation Details

- [`runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm) adds `ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPhysicalDeleteLeavesFenceAndRetryableRow`. The child receives only the temporary database, ObjectStore directory, project id, and retirement id. The parent verifies the expected crash exit code, reopens SQLite and ObjectStore, confirms the pack is absent while its catalog row and durable retirement fence remain, then retries and completes cleanup.
- [`runtime/project/tests/CMakeLists.txt`](../runtime/project/tests/CMakeLists.txt) registers the new test module; the Project and Program Analysis test READMEs document its scope.
- On non-Windows targets the test is explicitly skipped because abrupt process termination currently uses the Windows process API available in the project build environment.

#### Problems and Resolutions

- The first focused run failed because the direct SQL page insert ran before `program_analysis_dfg_graph_page_v1` had been created. Opening the existing page-store capability in the fixture now initializes the same schema used by runtime writes.
- The initial child setup also converted a wide filesystem environment value to a narrow project identifier, producing a compiler narrowing warning. The project id is a fixed ASCII fixture identity, so the child now uses that exact constant and the environment carries only path/cursor values.
- The test intentionally validates a single exact DFG-object deletion boundary. It does not simulate disk-full, power loss, torn ObjectStore writes, or process death during SQLite's own commit syscall.

#### Validation

- First focused attempt: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalogCrashRecovery.*"` built successfully but failed in 0.30 seconds because the graph-page table had not been initialized in the fixture.
- Second focused attempt with the SQL error surfaced: same command, failed in 0.41 seconds with `no such table: program_analysis_dfg_graph_page_v1`; this confirmed the fixture setup issue.
- Third focused attempt after opening `ObjectStoreDfgGraphPageStore`: same command passed 1/1 CTest target in 0.39 seconds. The child terminated at the expected exit code after physical deletion.
- Final complete Project validation: `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; cmd.exe /c "build.bat project --test --snapshot-mode=VERIFY"` passed 66/66 GoogleTests from 17 suites; CTest total was 75.44 seconds. The test log confirms the child-process case passed. Stress/scale tests remained disabled by default.
- `git diff --check` passed for the new module, test registration, module documentation, source-identity changes, and execution report.

#### Performance and Process Reflection

- This increment took approximately eleven minutes wall-clock (estimated 07:46-07:57 UTC). Roughly six minutes went to implementation/fixture review, less than one minute to the focused compile/test commands, about 75 seconds to the final Project suite, and the remainder to diagnosing two fixture-only failures and recording evidence. The focused test ran three times (two failed fixture setup, one passed); the complete Project suite ran once after the final test change. Build artifacts were reused after the module compiled. There were no worktree conflicts, rebase, staging, commit, or agent delegation.

#### Final Outcome

- DFG physical cleanup now has a real process-termination test proving that a crash after pack deletion leaves enough durable catalog state for idempotent recovery. The full Project target passes with the new case.
- Disk-full, process-stop at additional publication/GC boundaries, orphan reconciliation, cross-process writer stress, whole-build memory certification, and production-scale latency/resource gates remain open. The overall integration goal remains active.

### Make projection-budget frontiers identify the rejected function (2026-11-16)

#### Task Statement

Make a partial Program Semantic Model explain which function body was excluded when the detached Global DFG projection budget stops handoff, including the candidate estimate, prior retained estimate, and configured byte limit. Add a regression assertion, document the diagnostic contract, and run the focused test in VERIFY mode.

#### Execution Timeline

- 2026-11-16 08:01 UTC (approximate): resumed the runtime integration goal and reviewed remaining plan gates, focusing on P2 whole-build residency and resource-frontier requirements.
- 2026-11-16 08:05 UTC (approximate): traced the graph handoff's projection-budget branch and found that the published frontier used a generic explanation even though telemetry already knew the exact rejected candidate and estimates.
- 2026-11-16 08:07 UTC (approximate): updated the frontier construction and extended the existing residency regression test.
- 2026-11-16 08:08 UTC (approximate): documented the new explanation fields in the Class Recovery README.
- 2026-11-16 08:10-08:16 UTC (approximate): rebuilt the dependent C++ Modules test target in VERIFY mode and ran the filtered CTest validation.

#### Implementation Details

- [`services/class-recovery/src/class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now stores the omitted function identity when the estimated detached projection exceeds the configured total cap. The partial model's `graph_projection_budget` frontier reports entity, address space, entry coordinate, candidate estimate, already retained estimate, and configured limit.
- [`services/class-recovery/tests/class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm) strengthens `ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` to assert the function anchor and all three byte facts are present.
- [`services/class-recovery/README.md`](../services/class-recovery/README.md) documents the stable diagnostic contract for this frontier.

#### Problems and Resolutions

- The builder already measured the candidate and retained payload sizes and recorded telemetry, but its persisted partial-model frontier omitted that detail and did not name the next function. This made a budget-limited model difficult to triage from its query API. The frontier now carries those details in its bounded explanation string; telemetry and budget behavior are unchanged.
- The frontier still does not provide a dedicated typed function-anchor field. The current PSM frontier contract has no such field, so this increment uses the stable entity/address-space/entry tuple in its explanation without changing the snapshot schema. P2 whole-build residency is not solved by this diagnostic improvement.

#### Validation

- `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; $env:CTEST_PARALLEL_LEVEL='1'; .\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` � passed; the build wrapper completed successfully, both registered CTest entries passed, and total CTest time was 0.98 seconds. The selected semantic test took 0.23 seconds; loader identity took 0.16 seconds. The initial C++ Modules dependency rebuild took approximately 5.5 minutes.
- [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) contains the final CTest results.
- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm` passed (exit 0; Git emitted only its existing LF-to-CRLF working-copy warning).
- No complete Global DFG, PSM/Class Recovery, RPC, or frontend suite was rerun for this localized diagnostics change. The broader validations remain those recorded earlier in this report.

#### Performance and Process Reflection

- This increment took approximately 15 minutes wall-clock (estimate based on the 08:01-08:16 UTC investigation and edit window plus a 5.5-minute serialized dependency rebuild). The test command ran once. Most time was spent understanding the compact graph-handoff path and compiling C++ Modules dependencies; actual filtered tests completed in under one second. There were no failed commands, retries, agent/worktree conflicts, or duplicated edits. A faster similar change would start with the known `ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy` fixture and inspect the frontier constructor directly, rather than searching the wider P2 implementation first.

#### Final Outcome

- Budget-limited partial models now explain exactly which function was excluded and quantify why. The targeted VERIFY validation passes.
- This closes a resource-diagnostic gap only. The P2 whole-program projection residency issue, full source inventory, orphan reconciliation, broader fault matrix, and representative production-scale measurements remain open; the overall integration goal stays active.

#### Validation correction (2026-11-16 08:17 UTC)

The build wrapper applied the GoogleTest filter to both registered Class Recovery executables. The main suite ran the selected test and passed, but the loader-identity executable matched zero tests in that wrapper run; the prior validation sentence incorrectly described it as a completed test. I then ran `$env:RECODE_TEST_SNAPSHOT_MODE='VERIFY'; ctest --test-dir build -R '^class_recovery_loader_identity_tests$' --output-on-failure` separately. It passed 1/1 in 0.32 seconds. The filtered semantic case and loader-identity case are therefore both validated, by two distinct runs. `LastTest.log` from the wrapper retains the zero-match warning for the first loader invocation.

### Journal and index DFG page objects for bounded orphan recovery (2026-11-16)

#### Task Statement

Make immutable DFG page-object publication recoverable when ObjectStore has atomically renamed a pack but SQLite has not yet registered its page references. Keep write/reconciliation work bounded, preserve packs shared by newer writers or generations, avoid project-open scans, instrument the lifecycle, and validate the page-store and complete Project test suites.

#### Execution Timeline

- 2026-11-16 08:17 UTC (approximate): resumed after the PSM budget-frontier diagnostic work and reviewed the pending page-object journal/reconciler implementation.
- 08:18-08:25 UTC (approximate): inspected the current page-store and catalog cleanup paths. Found that object-sharing checks by `object_id` could full-scan the graph-page table for each candidate.
- 08:25-08:33 UTC (approximate): reviewed and completed the reverse object-reference posting table with a bounded keyset backfill, transactional updates from normal writes and reuse, and an `EXPLAIN QUERY PLAN` regression assertion.
- 08:33-08:38 UTC (approximate): extended DFG retirement cleanup to consult the reverse posting when complete and conservatively include objects registered by active pending writers.
- 08:38-08:40 UTC: focused graph-page store tests passed 4/4.
- 08:40-08:41 UTC: focused catalog retirement test passed.
- 08:41-08:42 UTC: attempted an additional active-writer GC fixture; it correctly failed because catalog retirement refuses to run while any DFG writer is staging. Removed this invalid overlap fixture and kept the production guard plus pending-row reachability protection.
- 08:42 UTC: reran the catalog retirement fixture; it passed.
- 08:44-08:47 UTC: ran the full Project test executable in VERIFY mode; all 68 GoogleTests passed.

#### Implementation Details

- [`runtime/program_analysis/graph_page_store.cppm`](../runtime/program_analysis/graph_page_store.cppm) commits pending object rows before each bounded ObjectStore write batch (up to 64 pages and 8 MiB). It atomically publishes graph-page rows, reverse object postings, and removal of pending markers after successful object writes. A page pack left by a post-rename failure therefore remains discoverable for retry or safe cleanup.
- The reverse object-reference table is keyed by `(object_id, generation_id, function_key, section, graph_revision, page_index)`. Existing rows are indexed by a keyset cursor in batches capped at 1,024 rows from DFG background execution. Table creation on open does not traverse existing pages. New page writes and immutable page reuse maintain postings transactionally.
- The bounded orphan reconciler only considers pending rows from obsolete generation fences. It rechecks the fence, page reachability, and active pending writers under `BEGIN IMMEDIATE` before erasing an object. A crash after physical deletion leaves the journal marker for an idempotent retry.
- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) uses the reverse posting for indexed retirement-sharing checks once the backfill is complete and also checks current pending object writers before erasing a page pack. Retirement removes the reverse posting in the same transaction as the page reference.
- [`runtime/program_analysis/tests/graph_page_store_tests.cppm`](../runtime/program_analysis/tests/graph_page_store_tests.cppm) verifies reuse postings, an object-id-primary-key query plan, post-rename failure recovery, active-fence protection, and retention when a newer writer registered the same immutable pack.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) retains the existing retirement retry/crash-window assertions. A proposed test that attempted to run retirement concurrently with a staging writer was invalid because the catalog explicitly rejects retirement while any analysis writer is staging; that temporary fixture was removed.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), and the test README expose bounded reconciliation and lifecycle behavior. Telemetry records reconciled candidates, removed/retained objects, active writers, backfill readiness, and rows processed.

#### Problems and Resolutions

- The original reachability fallback could scan `program_analysis_dfg_graph_page_v1` by `object_id` once per orphan candidate, despite its primary key starting with generation and function. Added an indexed reverse posting and a query-plan assertion, so steady-state checks seek by object identity.
- The first focused Project rebuild failed because the new test referenced `ObjectStoreFaultPoint` without its namespace. Added the `objects` namespace alias; the retry compiled and passed.
- The optional active-writer retirement fixture failed with `Cannot reclaim DFG artifacts while an analysis writer is staging`. This was the expected global writer exclusion in `ProgramAnalysisCatalog`, not a runtime defect. Removed the fixture rather than weakening that invariant. The lower-level page-store tests still exercise a live pending marker and newer-writer reuse.
- The reverse-index backfill remains a bounded maintenance operation. Until the state says complete, catalog cleanup uses the existing conservative page-table fallback; normal new writes are indexed immediately.

#### Validation

- `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisDfgGraphPageStore.*` — passed 4/4 page-store tests. The initial C++ Modules dependency rebuild took about 61 seconds; CTest took 1.56 seconds.
- `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent` — first temporary overlap-fixture run failed in 0.61 seconds for the expected staging-writer guard; after removing that invalid fixture, the same focused command passed in 0.65 seconds.
- `build.bat project --test --snapshot-mode=VERIFY` — complete Project target passed all 68 GoogleTests from 17 suites; CTest total was 120.49 seconds (GoogleTest reported 120.142 seconds). Opt-in stress tests remained disabled by default.
- [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) records the final suite and the earlier failed exploratory fixture run.
- `git diff --check -- runtime/program_analysis/analysis_catalog.cppm runtime/program_analysis/graph_page_store.cppm runtime/program_analysis/tests/graph_page_store_tests.cppm runtime/project/project_session.cppm` — passed. No stress/scale run or full RPC/frontend suite was performed in this increment.

#### Performance and Process Reflection

- Wall-clock duration was approximately 30 minutes (08:17-08:47 UTC). About 20 minutes went to code-path review, SQL/index analysis, and transaction reasoning; approximately 3.5 minutes were spent in build/test processes, including the 120-second full suite; the remainder was documentation and result review. The focused graph-page command ran once, the catalog test ran twice (one intentionally invalid fixture, then pass), and the complete Project suite ran once. The lengthy full-suite command was run once because this touched ObjectStore/SQLite crash consistency and the full Project suite is the appropriate regression gate. No agent delegation, worktree conflict, rebase, staging, or commit occurred.
- A faster follow-up would add a direct test of the cross-process writer exclusion at the catalog boundary before attempting a concurrency scenario. The failed fixture exposed the existing invariant quickly, but that check should have preceded the edit.

#### Final Outcome

- DFG page-object writes now have a durable bounded pending journal, reverse reachability postings, keyset backfill, fenced reclamation, and expanded retirement sharing checks. Focused and full Project validation pass.
- This does not close the plan's broader process-scale memory/RSS budget, full source-manifest coverage, remaining crash/disk-full matrix, cross-process stress, or dense 200k-function/10M-operation acceptance gates. The integration goal remains active.

#### Bounded reverse-index backfill regression (2026-11-16 08:48-08:52 UTC)

Added `ProgramAnalysisDfgGraphPageStore.BackfillsReferenceIndexInBoundedKeysetBatches`. The fixture inserts 1,025 pre-indexed page rows, verifies one reconciliation call inserts exactly 1,024 rows and remains incomplete, then verifies the next call inserts the final row and marks the index complete. This directly exercises keyset cursor continuation across the configured cap.

Validation:

- `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisDfgGraphPageStore.BackfillsReferenceIndexInBoundedKeysetBatches` — passed; CTest 1/1 in 0.32 seconds.
- `build.bat project --test --snapshot-mode=VERIFY` — passed all 69 GoogleTests from 17 suites; CTest total 77.73 seconds (GoogleTest 77.506 seconds). Opt-in stress tests remained disabled.
- [`build/Testing/Temporary/LastTest.log`](../build/Testing/Temporary/LastTest.log) now records the 69-test passing run. It overwrote the earlier exploratory active-writer fixture failure; that failure remains documented above but is not in the current LastTest log.

This regression closes only bounded reverse-index backfill coverage. The process-scale P2/P12, disk-full and broader crash matrix, full multi-module source inventory, and all-plan completion gates remain open.

### Journal and index canonical DFG body objects (2026-11-16 09:00-09:21 UTC, approximate)

#### Task Statement

Close the ObjectStore-to-SQLite crash window for canonical DFG body writes. Generation-bound writes must journal their expected immutable object before publication, recovery must retain reachable/shared packs and reclaim only expired-fence orphans, all reachability lookups must remain indexed and bounded, existing references must be backfilled without project-open scans, and the DFG worker must not let retirement fall back to full-table object-sharing scans.

#### Execution Timeline

- 09:00-09:06 UTC (approximate): inspected body-store publication, generation fencing, ObjectStore post-rename injection, project task re-entry, and catalog retirement paths. Confirmed the body locator table had no reverse `object_id` posting and cleanup checked sharing by scanning that table.
- 09:06-09:12 UTC (approximate): added the body pending-object journal and fenced write lifecycle, including retention of the marker when ObjectStore reports an error but the pack exists.
- 09:12-09:16 UTC (approximate): added `(object_id, locator)` reverse postings and resumable 1,024-row locator-keyset backfill; integrated retirement sharing checks and task yields while either body/page object-reference index remains incomplete.
- 09:16-09:19 UTC (approximate): added injected post-rename failure, active fence, stale fence reclamation, reachable pack retention, backfill batch, and query-plan regression coverage; updated runtime module/test documentation.
- 09:19-09:21 UTC: ran the focused body-store suite successfully; full Project suite is now in progress.

#### Implementation Details

- [`runtime/program_analysis/object_body_store.cppm`](../runtime/program_analysis/object_body_store.cppm) now records each expected body object before an ObjectStore write made inside the durable DFG writer scope. Successful mapping publication commits the canonical locator, reverse object posting, and pending-marker deletion together. The reconciler backfills old postings with a persisted locator cursor, checks object reachability through the reverse primary key, preserves live pending objects, and reclaims only objects owned by stale generation fences.
- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now uses the body reverse posting during retired-generation cleanup and removes the posting atomically with the locator mapping. It defers body cleanup with a retryable conflict until the reverse index is complete.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) yields the durable DFG task before graph construction whenever either the page or body object-reference backfill is incomplete. This keeps catalog cleanup on indexed object-sharing checks and performs migration work in resumable bounded batches.
- [`runtime/program_analysis/tests/object_body_store_tests.cppm`](../runtime/program_analysis/tests/object_body_store_tests.cppm) tests the failure immediately after atomic rename, current-writer protection, expired-fence reclamation, retention when a later locator references the pack, 1,024-row keyset progress, and the reverse-index query plan.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md), and [`runtime/project/README.md`](../runtime/project/README.md) now distinguish implemented DFG body/page orphan recovery from remaining PSM snapshot orphan work.

#### Problems and Resolutions

- The first parallel build hit MSVC `C1060: compiler is out of heap space` while compiling the large `analysis_catalog_tests.cppm`. Retrying with `CMAKE_BUILD_PARALLEL_LEVEL=1` compiled the modified modules, but exposed a stale three-argument call after the project-session writer-fence method was introduced; an unfenced compatibility overload now preserves the existing one-function facade API while scheduled generation writes use the fence.
- The next compile caught moving a `const` RAII fence result into `std::optional`; the local result is now non-const so its move-only scope can be transferred safely.
- The first focused run passed the round-trip and post-rename recovery tests, then the backfill-only fixture failed because it invoked the production orphan query without creating the DFG generation catalog table. The fixture now opens `ProgramAnalysisCatalog`, matching the runtime schema; the focused retry passed all three cases.
- Direct one-function builds through the existing facade remain unfenced because they do not belong to a durable whole-program generation attempt. The scheduled whole-program DFG build path is fenced and covered here.

#### Validation

- `git diff --check -- runtime/program_analysis/object_body_store.cppm runtime/program_analysis/analysis_catalog.cppm runtime/program_analysis/tests/object_body_store_tests.cppm runtime/project/project_session.cppm runtime/program_analysis/README.md runtime/program_analysis/tests/README.md runtime/project/README.md` — passed before the final documentation additions; rerun after the full suite.
- `.\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisObjectBodyStore.*` — first run failed after 6.9 seconds at parallel MSVC `C1060`; one-job retry exposed the facade call mismatch in 4.3 seconds; following one-job retry compiled the modules but the backfill fixture failed after 1.7 seconds due to missing DFG catalog schema; final corrected one-job run passed all 3 filtered tests, CTest 1/1 in 1.18 seconds. Build plus dependency compilation took 11.8 seconds on the successful run.
- `.\build.bat project --test --snapshot-mode=VERIFY` — started after this entry was drafted; final result and duration will be appended below.
- Opt-in stress cases were not run; the project suite keeps them disabled by default. No RPC/frontend suites or 200k-function workload were run in this increment.

#### Performance and Process Reflection

- This increment took approximately 21 minutes wall-clock (09:00-09:21 UTC estimate). About 12 minutes went to SQL transaction/reachability reasoning and edit review, approximately 7 minutes to compilation and focused runs, and about 2 minutes to documentation. The focused test command ran four times: three runs exposed one build-resource issue, one API call mismatch, and one fixture schema omission before the fourth passed. The full project validation remains pending. The single-job retry avoided repeatable MSVC heap pressure. There were no agent/worktree conflicts, rebases, staging changes, or commits. A faster similar change would inspect all public facade call sites before changing a session method signature and add the fault fixture alongside the writer-fence API from the start.

#### Final Outcome

- Scheduled DFG body publication now has a bounded, reverse-indexed, generation-fenced orphan recovery path. Catalog retirement no longer needs an unindexed scan for body sharing.
- Completion still depends on the full Project suite result and all remaining plan gates: PSM snapshot orphan recovery, disk-full and wider process-kill matrix, cross-process stress, whole-build memory limits, complete manifest coverage, and representative large-binary latency/RSS validation.
Full-suite result (2026-11-16 09:22 UTC): `.\build.bat project --test --snapshot-mode=VERIFY` passed all 71 GoogleTests from 17 suites. CTest ran 1/1 executable in 80.98 seconds; the GoogleTest executable reported 80.732 seconds. Stress cases were disabled by default. The final `LastTest.log` records 71 passed. `git diff --check` passed for the implementation and README paths listed above before this final log append; rerun once the next implementation increment is complete.
## Bounded PSM Snapshot Orphan Sweep (2026-11-16 09:21-09:50 UTC, approximate)

### Execution Timeline

- 09:21-09:28: Reviewed the existing retirement cleanup path and confirmed it never visited snapshots left between snapshot-store publication and catalog publication.
- 09:28-09:50: Added quota-ledger keyset paging, catalog-serialized orphan reachability checks, durable task cursor support, startup scheduling, unit tests, and a project lifecycle integration test.

### Implementation Details

- [`services/class-recovery/src/semantic_snapshot_quota_ledger.cppm`](../services/class-recovery/src/semantic_snapshot_quota_ledger.cppm) now returns ordered bounded locator/state pages. The first-page empty key is bound as an actual SQLite empty string; SQLite treats a null pointer as SQL `NULL`, which previously broke the page predicate.
- [`services/class-recovery/src/semantic_snapshot_store.cppm`](../services/class-recovery/src/semantic_snapshot_store.cppm) exposes lock-protected snapshot locator pages and completes its existing quota recovery protocol before enumeration.
- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) adds `reclaim_unreferenced_psm_snapshot`: under `BEGIN IMMEDIATE`, it defers active DFG/PSM staging, retains any locator still referenced by a PSM generation, and only then calls the idempotent snapshot eraser. This keeps a concurrent writer from publishing a locator while GC deletes it.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) adds a durable exclusive locator cursor to cleanup task payloads and sweeps one quota-indexed locator per background step after retired bundle handling. Project open now schedules the background cleanup task for bounded orphan discovery; it does not enumerate snapshots inline.
- [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) covers staging deferral, reachable-locator retention, an injected erase error, and successful retry. [`services/class-recovery/tests/class_recovery_snapshot_store_tests.cppm`](../services/class-recovery/tests/class_recovery_snapshot_store_tests.cppm) covers one-row lexical keyset pages. [`runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm) covers project-open scheduling and deletion of an actual unreferenced snapshot through the worker.
- Updated runtime and Class Recovery READMEs to describe the new sweep and its remaining qualification limits.

### Problems and Resolutions

- The first focused snapshot-page run failed because `string_view{}` has a null `data()` pointer, and SQLite therefore bound SQL `NULL` instead of `''`. The quota-ledger binder now substitutes a non-null empty string pointer for zero-length values. The rerun passed.
- This sweep removes only committed snapshots already visible in the quota ledger. Unindexed filesystem artifacts from unsupported/manual writes remain a corruption/administrative recovery issue, not a runtime GC candidate.

### Validation

- `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoverySnapshotStore.SnapshotGenerationPagesAreOrderedAndBounded` — first run failed on the empty-cursor binder defect (about 27 seconds); after the fix, passed 2 registered CTest executables, with the selected test passing (about 41 seconds including compilation).
- `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.PsmOrphanSnapshotSweepRechecksStagingAndReachability:ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent` — passed 1/1 CTest executable (about 101 seconds including rebuild).
- `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProjectRuntimeTest.StartupGcRemovesUnreferencedPsmSnapshotThroughBoundedSweep` — passed 1/1 CTest executable (about 15 seconds including build).
- Direct `recode_project_tests.exe` runs verified both catalog GC tests (2/2, 1.258 seconds) and the worker integration test (1/1, 1.124 seconds).
- The backend commands above used `--snapshot-mode=VERIFY`; optional stress tests remained disabled.
- The previously recorded `git diff --check` result preceded these edits. It is not the final whitespace validation and must be rerun after the remaining implementation changes.

### Performance and Process Reflection

- The changed-scope design adds one indexed SQLite keyset page and one bounded catalog reachability transaction per snapshot. Runtime memory is limited to one locator/state row. It avoids a project-open walk and does not load snapshot payload bytes.
- The snapshot-store page currently takes the repository's exclusive cross-process lock to share its recovery protocol. This is background maintenance and serializes with snapshot publication/erase; lock wait and sweep throughput still need representative measurement.
- A failed test caught a real empty-string binding bug early. The repeated class recovery rebuild recompiled its aggregate test target because the service module BMI changed; the project rebuild also recompiled the large project-session module. Narrower dedicated runtime tests/targets would reduce future feedback time.

### Final Outcome

- Implemented a resumable bounded PSM snapshot orphan sweep and covered its catalog and worker paths. Full Project/Class Recovery suite reruns, broad plan-gate audit, frontend integrated-profile launch, and final performance/resource validation remain outstanding. 
## Progress Update - 2026-11-16 10:11 UTC

### Execution Timeline

- 2026-11-16 09:21-09:50 UTC (approx.): added bounded PSM snapshot orphan discovery and catalog-revalidated deletion; fixed empty keyset-cursor binding discovered by its focused test.
- 2026-11-16 09:50-10:05 UTC: reran full Project, Class Recovery, and Global DFG suites after the cleanup change; all passed.
- 2026-11-16 10:05-10:12 UTC: checked scale-test prerequisites and attempted the complete RPC suite. The build wrapper stopped before compilation because it could not replace a backend executable/DLL in use; available commit and disk space were also below the opt-in 200k gate's documented thresholds.

### Implementation Details

- The PSM snapshot cleanup worker now pages committed snapshot locators from the quota ledger, rechecks staging/reachability under the analysis catalog's write transaction, and erases only unreferenced snapshots. The sweep stores a durable keyset cursor in its task payload and does not initialize or scan the snapshot repository on project open.
- Tests cover ordered quota-ledger pages, startup probes, reachability and writer-staging deferral, erase failure/retry, and project-open background cleanup of an actual unreferenced snapshot. See services/class-recovery/src/semantic_snapshot_quota_ledger.cppm, services/class-recovery/src/semantic_snapshot_store.cppm, runtime/program_analysis/analysis_catalog.cppm, and runtime/project/project_session.cppm.

### Problems and Resolutions

- The first focused quota-page test exposed an empty std::string_view being bound as SQL NULL because its data pointer was null. The binder now supplies a non-null empty string; the focused test passed afterward.
- The first full Project suite found that scheduling a cleanup task for every project changed user-visible task counts. Scheduling now uses an O(1), non-migrating snapshot-index probe and only enqueues when prior catalog work or indexed snapshots exist. The focused regressions and complete Project suite then passed.
- The RPC build command failed before compiling or running tests: build.bat rpc --test --snapshot-mode=VERIFY returned Access is denied while refreshing build/recode-backend.exe and build/abseil_dll.dll. The running backend belongs to the main checkout, and this task did not stop it. The current build volume has about 1.36 GiB free and the other volume about 40 MiB; the documented dense 200k scale gate requires 24 GiB available commit and 20 GiB free temporary space. Neither the RPC suite nor the dense scale gate is claimed as passed in this update.

### Validation

- build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoverySnapshotStore.SnapshotGenerationPagesAreOrderedAndBounded: passed after the cursor fix.
- Focused Project catalog tests for PSM orphan revalidation and DFG body retirement: passed (both GoogleTests in the direct executable; the build wrapper also passed its registered target).
- build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProjectRuntimeTest.StartupGcRemovesUnreferencedPsmSnapshotThroughBoundedSweep: passed; the complete Project suite passed 1/1 CTest executable, 73 GoogleTests, in 75.94 seconds.
- build.bat class_recovery --test --snapshot-mode=VERIFY: passed 3/3 CTest targets, including standalone PSM, loader identity, and Mermaid validation, in 249.70 seconds.
- build.bat global_dfg --test --snapshot-mode=VERIFY: passed 1/1 CTest target in 2.03 seconds.
- build.bat rpc --test --snapshot-mode=VERIFY: blocked before build/test execution by the locked shared backend artifact; exit code 1. Existing RPC executable timestamp predates the latest source change, so it was not used to claim validation.
- The 200k opt-in scale test was not started: current available commit was approximately 1.7 GiB; free disk was below its documented 20 GiB minimum.

### Performance and Process Reflection

- This continuation covered approximately 50 minutes wall-clock from the cleanup work through this report update. The complete Project suite took 75.94 seconds, the complete Class Recovery suite 249.70 seconds, and Global DFG 2.03 seconds; focused build wrappers also incurred C++ module compile time. The RPC build stopped in under one second before compilation.
- The first focused quota-page run failed once due to the empty-cursor binding; after the localized fix it passed. The first full Project suite failed due to unconditional GC-task enqueueing; after making enqueue admission O(1) and conditional, focused regressions and the full suite passed. These two failures were code defects, not infrastructure failures.
- The RPC retry was not repeated because the shared artifact remains locked and the machine has insufficient free disk for a separate build. No process was stopped, no files were deleted to reclaim space, and no test was run from a stale RPC executable. No agent delegation, rebase, commit, or worktree conflict occurred.
- A similar run would be faster with the main-checkout backend stopped before rebuilding the paired worktree and at least 20 GiB of free temporary storage reserved before opting into scale tests.

### Final Outcome

- Bounded PSM snapshot orphan collection is implemented and covered by focused and full Project/Class Recovery/Global DFG validation.
- RPC validation, the full cross-boundary release matrix, strict whole-build memory certification, the P11/P12 semantic/scale gates, and some crash/disk-full/cross-process scenarios remain open. The overall integration goal is active and is not complete.
## Progress Update - 2026-11-16 11:06 UTC

### Execution Timeline

- 2026-11-16 10:12-11:06 UTC (approx.): prepared a Visual Studio developer environment, isolated and corrected one ABI-test environment failure, ran the RPC test shards and debugger target, rebuilt the current RPC test executable, then reran the four primary DFG/PSM RPC cases against current source.
- 2026-11-16 11:06 UTC: reviewed current plan gates and confirmed P2 whole-build memory, durable publication/fault recovery, bounded RPC cost evidence, and release-scale validation remain open.

### Implementation Details

- No product code changed during this validation interval. The previous source change remains the bounded PSM snapshot orphan sweep described above.
- The current RPC executable was rebuilt under the MSVC x64 developer environment after a normal-shell compile failed because the shell lacked the MSVC standard-library include environment. The rebuild completed successfully, though Ninja printed non-fatal CMake module-location/PDB disagreement diagnostics while continuing to the final link.

### Problems and Resolutions

- The first RPC CTest shard run had one generated-layout ABI test fail because MSVC ran outside a developer environment and could not locate `cstddef`. The test passed under `vcvarsall.bat x64`.
- The first RPC shard 2 attempt had transient failures in a GZF rename worker and a generated-source compile because concurrent system/resource state was unhealthy. Both exact tests passed when retried together, and the complete shard 2 passed on a later rerun.
- The ordinary-shell RPC test target build failed on missing MSVC standard headers. Retrying the same target inside the Visual Studio x64 environment built the current executable successfully.

### Validation

- `recode_runtime_rpc_tests_shard_1`: passed (238.41 seconds).
- `recode_runtime_rpc_tests_shard_2`: passed on full rerun (499.04 seconds); the two failures from the earlier run each passed in isolation together before the full rerun.
- `recode_runtime_rpc_tests_shard_3`: passed (245.38 seconds).
- `recode_runtime_rpc_debugger_test`: passed (8.06 seconds).
- Two RPC patch SDK targets passed in the initial CTest invocation. The base RPC shard had 62/63 tests pass in that initial invocation; its only failure was the developer-environment issue described above.
- After rebuilding the current-source RPC target under the MSVC environment, these four tests passed together (4/4, 41.237 seconds): `ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`, `ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen`, `ProgramAnalysisRpcResolvesPersistedCallindAfterReopen`, and `ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`.
- `git diff --check`: exit 0; output consisted of Git line-ending normalization warnings for working-tree files, with no whitespace-error diagnostics.
- Optional 200k dense scale validation remains unrun because available commit is below the plan's 24 GiB threshold; this is not counted as a pass.

### Performance and Process Reflection

- This interval took approximately 54 minutes wall-clock. The three full RPC shards consumed about 16.4 minutes, the current-source focused RPC tests 41 seconds, and the debugger target 8 seconds; rebuild and environment setup accounted for most remaining time. The first retry path cost roughly 8 minutes before a clean full shard rerun.
- Validation was run in the narrowest practical form after rebuilding: the four DFG/PSM RPC tests, because the larger shard results had already passed and only the current project-session change needed current-source confirmation. The complete shards used an executable built before the latest project-session cleanup change, so only the four current-source tests are evidence for that rebuild.
- The standard shell lacks MSVC headers; setting up `vcvarsall.bat x64` should precede native Windows C++ builds. No agent delegation, rebase, commit, cleanup, or worktree conflict occurred.

### Final Outcome

- The RPC suite shards and debugger suite passed after environment/resource retries, and the four core DFG/PSM RPC integration tests passed against the rebuilt current-source executable.
- The plan is still incomplete: whole-build PSM memory bounds, crash/disk-full/process-interruption publication proof, measured bounded-query cost at scale, and P11/P12 semantic and dense-scale release gates remain open.
## Progress Update - 2026-11-16 11:21 UTC

### Execution Timeline

- 2026-11-16 11:06-11:21 UTC: reran the complete base Runtime RPC CTest target against the rebuilt RPC executable, added a process-kill recovery test for DFG graph-page publication, documented its boundary, fixed one test compilation error, and reran the complete Project test target.

### Implementation Details

- Added `ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPagePackRenameLeavesRetryablePendingBatch` in [`runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm). The parent seeds a fenced staging generation and starts this same test in a child process. The child calls the production `ObjectStoreDfgGraphPageStore::write_function_pages` path and terminates from the ObjectStore `after_atomic_rename` fault hook. The parent observes the durable pre-write pending batch, proves no page reference was committed, reopens SQLite/ObjectStore, advances the writer fence, reconciles the batch, and verifies the single physically published orphan was removed.
- Updated the Runtime Program Analysis test and module documentation to distinguish DFG graph-page publication crash coverage from still-open PSM snapshot publication crash coverage.

### Problems and Resolutions

- The first test build failed because new environment-variable constants used narrow `string_view` with the existing Windows environment helper, which requires `wstring_view`. The constants were corrected; the next C++ module build and link succeeded.
- The crash test exercises the real object-store and graph-page store code in a child, not a mocked catalog transition. The remaining PSM snapshot publication crash window is separate and is still open.

### Validation

- Under the Visual Studio x64 environment, `cmake --build build --target recode_project_tests -- -j1`: passed after the environment-name fix (the first compile attempt failed as described above).
- `recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPagePackRenameLeavesRetryablePendingBatch`: passed, 1/1 test, 0.373 seconds.
- `ctest --test-dir build -R "^recode_project_tests$" --output-on-failure`: passed, 1/1 CTest target, 101.53 seconds.
- `ctest --test-dir build -R "^recode_runtime_rpc_tests$" --output-on-failure`: passed, 1/1 CTest target, 293.12 seconds. The command ran under the Visual Studio x64 environment.
- `git diff --check -- runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm`: passed with no whitespace diagnostics.
- The earlier complete Project, Class Recovery, and Global DFG suites and RPC shards remain recorded above. The dense 200k/10-million-operation opt-in scale lane was not run because the host has 32 GiB physical memory with about 14 GiB free at this check, below the fixture's 24 GiB available-commit preflight.

### Performance and Process Reflection

- This continuation interval was about 15 minutes wall-clock. The full RPC base target took 293.12 seconds; the focused child-process test took 0.373 seconds; the complete Project target took 101.53 seconds. The initial failed test compile took about 5 seconds and the corrected target build took about 11 seconds.
- The full RPC target was run before the Project-only test edit; the final Project target was rebuilt and run after that edit. Narrow focused execution first caught the compile issue quickly, then validated the crash boundary before the full Project suite.
- No production behavior changed in this interval. No source cleanup, commit, rebase, agent delegation, or worktree manipulation occurred. MSVC builds require the Visual Studio x64 developer environment in this shell.

### Final Outcome

- DFG graph-page publication now has actual process-termination coverage at the ObjectStore rename / SQLite-reference boundary, complementing existing injected-failure and retirement-crash tests.
- Whole-build PSM memory residency, process-kill at PSM snapshot publication, Runtime disk-full/cross-process fault coverage, measured large-scale RPC/GC costs, and the opt-in 200k/10M release gate remain unresolved. The integration goal remains active.
## Progress Update - 2026-11-16 11:26 UTC

### Execution Timeline

- 2026-11-16 11:21-11:26 UTC: added a second catalog failure-injection test for atomic last-good preservation, rebuilt the Project test executable, ran the focused case, and reran the complete Project CTest target.

### Implementation Details

- Added `ProgramAnalysisCatalog.ActiveGenerationPublicationFailureKeepsLastGoodAndRetryableStaging` in [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm). It publishes an initial DFG generation, stages a successor, injects a SQLite `BEFORE UPDATE` failure at the active-pointer swap, verifies the prior generation remains active and the successor remains staging, then removes the trigger and retries publication successfully.
- Updated [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) with both failure-recovery contracts.

### Problems and Resolutions

- Initial test implementation referenced a span helper and aggregate equality operator that did not exist. Replaced these with a local captured-string accessor and explicit coverage-field comparisons before compiling.
- No product-code defect was found: the publication transaction correctly rolls back the staged seal and active-pointer update when SQLite rejects the swap.

### Validation

- Under the Visual Studio x64 environment, `cmake --build build --target recode_project_tests -- -j1`: passed, 12.57 seconds.
- `recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.ActiveGenerationPublicationFailureKeepsLastGoodAndRetryableStaging`: passed, 1/1 test, 0.454 seconds.
- `ctest --test-dir build -R "^recode_project_tests$" --output-on-failure`: passed, 1/1 CTest target, 125.60 seconds after both new tests were present.

### Performance and Process Reflection

- This interval took about 5 minutes wall-clock. C++ module rebuild was 12.57 seconds, the focused test 0.454 seconds, and the complete Project target 125.60 seconds.
- The full Project suite was rerun because this edit changed a catalog test module and its aggregate executable. The focused test was used first to validate the injected failure boundary without waiting for the full suite.
- No production implementation changed; no repository cleanup, commit, rebase, delegation, or worktree operation occurred.

### Final Outcome

- DFG active-generation publication now has explicit SQLite-failure rollback and retry coverage, in addition to source-revision/fence validation tests. Existing last-good DFG data remains available when the replacement pointer transaction fails.
- The broader integration remains incomplete, particularly strict PSM whole-build memory residency, PSM snapshot process-kill coverage, Runtime disk-full/cross-process failure tests, and representative release-scale resource/latency evidence.
## Progress Update - 2026-11-16 11:36 UTC

### Execution Timeline

- 11:27 UTC: Inspected and confirmed the new PSM active-bundle publication rollback test was fully applied.
- 11:27-11:28 UTC: Rebuilt `recode_project_tests` under the Visual Studio x64 environment; incremental build completed in 18.69 seconds.
- 11:28 UTC: Ran the focused PSM publication failure test; it passed in 0.310 seconds.
- 11:29-11:31 UTC: Ran the full Project CTest target. One pre-existing project lifecycle test failed once after an immutable-object read error.
- 11:31-11:33 UTC: Re-ran the lifecycle test alone (passed, 25.67 seconds), then all 18 `ProjectRuntimeTest.*` cases (passed, 87.22 seconds).
- 11:34-11:36 UTC: Re-ran the complete Project CTest target; all tests passed in 93.48 seconds.

### Implementation Details

- Added `ProgramAnalysisCatalog.PsmBundlePublicationFailureKeepsLastGoodAndRetryableStaging` to [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm). It injects a SQLite failure on the active DFG/PSM bundle pointer update, checks that the prior PSM remains fresh and queryable, confirms the replacement stays staging, and retries successfully after removing the trigger.
- Updated [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) to document both DFG and PSM publication rollback coverage.

### Problems and Resolutions

- The first full Project run failed in `ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle` with `A referenced immutable object is missing or unreadable` at requested revision 103. No source change was made for that failure because the same test passed alone and all 18 `ProjectRuntimeTest.*` tests passed in sequence. A second full Project run passed. Treat the single occurrence as an unresolved intermittent failure rather than a confirmed code defect.

### Validation

- `cmake --build build --target recode_project_tests -- -j1` under the Visual Studio x64 environment: passed, 18.69 seconds.
- `recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.PsmBundlePublicationFailureKeepsLastGoodAndRetryableStaging`: passed, 1/1, 0.310 seconds.
- `ctest --test-dir build -R "^recode_project_tests$" --output-on-failure --timeout 600`: first run failed after 90.68 seconds due to the intermittent immutable-object error; second run passed, 1/1 target, 93.48 seconds.
- `recode_project_tests.exe --gtest_filter=ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle`: passed, 1/1, 25.67 seconds.
- `recode_project_tests.exe --gtest_filter=ProjectRuntimeTest.*`: passed, 18/18, 87.22 seconds.

### Performance and Process Reflection

- This interval took about 10 minutes wall-clock, including two long suite runs. The changed catalog module required one incremental build; the new failure boundary was checked focused-first, followed by the full Project target.
- The full Project target was run twice because the first run exposed a non-reproducible lifecycle failure. The intervening focused lifecycle and ProjectRuntime suite runs narrowed the issue before repeating the full target.
- No commit, rebase, worktree operation, or unrelated cleanup was performed.

### Final Outcome

- The PSM bundle-pointer failure path now has explicit last-good, staging, retry, and span-error coverage.
- The complete Project test target currently passes, with one intermittent immutable-object read failure observed once and not reproduced by focused, sequential ProjectRuntime, or full-suite reruns.
- Whole-plan integration is still in progress; strict PSM whole-build memory bounds, PSM snapshot process-kill coverage, Runtime disk-full/cross-process tests, and representative release-scale resource and latency evidence remain open.
## Progress Update - 2026-11-16 11:50 UTC

### Execution Timeline

- 11:39-11:40 UTC: Added a test-only after-rename callback to the file-backed semantic snapshot store and a child-process recovery test for the streamed PSM publication path.
- 11:40-11:41 UTC: Rebuilt the Project test target and ran the new child-process test. Its first run exposed a test-only directory-enumeration bug; the scan stopped at a regular file before reaching the generation directory.
- 11:41 UTC: Corrected the directory scan to skip ordinary files, rebuilt the Project test target, and reran the focused crash test successfully.
- 11:42-11:43 UTC: Rebuilt `class_recovery_tests` and ran all snapshot-store tests.
- 11:44-11:49 UTC: Ran the complete Project CTest target after the store, test, and documentation changes.

### Implementation Details

- Added a `RECODE_CLASS_RECOVERY_TESTING`-only hook to [`services/class-recovery/src/semantic_snapshot_store.cppm`](../services/class-recovery/src/semantic_snapshot_store.cppm). It fires after the real atomic snapshot-directory rename and before the quota-ledger commit in both buffered and streamed publication paths; production builds do not expose it.
- Added `ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPsmSnapshotRenameRecoversPublishedGeneration` to [`runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm). The child streams a snapshot and terminates at that boundary. The parent confirms the generation directory is visible, opens a fresh store, triggers journal recovery, verifies the indexed generation, and reloads the exact bytes.
- Updated the Class Recovery, Runtime Program Analysis, and Runtime Project test READMEs to describe the new seam and recovery test, and removed the PSM publication crash window from the documented open risks.

### Problems and Resolutions

- The first focused test run failed because the parent directory scan broke when it encountered a regular quota-ledger/lock file. This was a test bug, not a snapshot-store failure. The scan now continues over non-directories and counts only content-addressed generation directories.
- The source module emitted Git's normal LF-to-CRLF working-copy warning. `git diff --check` still passed; no whitespace errors were reported.

### Validation

- `cmake --build build --target recode_project_tests -- -j1` under the Visual Studio x64 environment: passed after the source and test changes; the first rebuild took about 60 seconds, and the focused correction rebuild took 6.60 seconds.
- `recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalogCrashRecovery.ChildTerminationAfterPsmSnapshotRenameRecoversPublishedGeneration`: passed, 1/1, 0.109 seconds.
- `cmake --build build --target class_recovery_tests -- -j1`: passed, 17.93 seconds.
- `class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotStore.*`: passed, 18 tests; one parent-controlled child worker was intentionally skipped, total 7.34 seconds.
- `ctest --test-dir build -R "^recode_project_tests$" --output-on-failure --timeout 600`: passed, 1/1 target, 76.19 seconds.
- `git diff --check` on the changed source, test, documentation, and execution-report paths: passed.

### Performance and Process Reflection

- This interval took about 14 minutes wall-clock. The source rebuild and focused test found one test-harness defect early; after fixing it, the standalone snapshot-store suite and complete Project target passed.
- The broader Project target was rerun because the durable snapshot store's test-only build interface and a process-level integration test changed. Unit-level snapshot-store tests ran first to reduce the chance of using the full suite as the first feedback loop.
- No worktree conflict, rebase, staging, commit, or cleanup occurred.

### Final Outcome

- PSM snapshot publication now has a real child-process crash test at the atomic-rename/quota-ledger boundary, with verified recovery and exact-byte reload.
- The PSM snapshot process-kill publication gap is closed for this publication path. Whole-build P2 memory bounds, Runtime disk-full/cross-process stress, P11/P12 scale coverage, and other open plan gates remain incomplete.
## Progress Update - 2026-11-16 12:08 UTC

### Execution Timeline

- 11:50-11:52 UTC: Corrected two mojibake loading labels in the Program Semantics inspector and ran focused frontend validation.
- 11:53-12:02 UTC: Launched the required `dev:extension:analysis` profile with serial MSVC compilation; the clean Ninja regeneration rebuilt 455 backend steps and started the isolated Extension Development Host.
- 12:02 UTC: Checked memory/disk preflight for the opt-in scale lane. Free physical memory was about 10.5 GiB, below the documented 24 GiB availability gate; free disk was about 36.6 GiB.
- 12:03-12:08 UTC: Ran the full stress-disabled `class_recovery_tests` target; it passed.

### Implementation Details

- Fixed two malformed ellipsis strings in [`re-vscode/webview/src/components/ProgramSemanticsViewer.tsx`](../re-vscode/webview/src/components/ProgramSemanticsViewer.tsx), so loading states render readable `…` labels.
- No other frontend feature behavior changed. The extension-host contracts and generation-pinned DFG/PSM navigation were already implemented and covered in the paired frontend execution report.

### Problems and Resolutions

- The first focused Vitest command used `--minWorkers=1`, which the installed Vitest 4 CLI does not support. Retried with the package's supported `--no-file-parallelism` option; the focused test then passed.
- The integrated profile launch regenerated the Ninja dependency graph and rebuilt nearly the full Release backend. Serial compilation completed successfully; there were no MSVC module-output conflicts.
- Scale preflight did not meet the 24 GiB free-commit/memory condition. The opt-in scale test was not run; ordinary stress-disabled tests remain available and were run.

### Validation

- `pnpm typecheck`: passed for contracts, Webview, and extension projects, 19.06 seconds.
- Initial `pnpm --filter @recode/webview exec vitest run ... --minWorkers=1`: failed before test discovery because Vitest rejected the unsupported flag.
- `pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --no-file-parallelism tests/ProgramSemanticsViewer.test.tsx`: passed, 1 file / 5 tests, 15.70 seconds.
- `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; pnpm run dev:extension:analysis`: passed; production Webview and extension builds succeeded, the real backend rebuilt, packaging completed, and the isolated ready-mode Extension Development Host launched. Vite emitted its existing >500 kB JavaScript chunk advisory.
- `ctest --test-dir build -R "^class_recovery_tests$" --output-on-failure --timeout 900`: passed, 1/1 target, 263.95 seconds; registered stress cases remained excluded by default.
- System preflight: about 10.5 GiB free physical memory and 36.6 GiB free C: disk; the optional scale lane requiring 24 GiB available commit was not run.

### Performance and Process Reflection

- This interval took about 19 minutes. The integrated profile rebuild took roughly nine minutes across the serial 455-step backend build; the Class Recovery test executable took 263.95 seconds; frontend typecheck and focused viewer validation together took about 35 seconds.
- The invalid Vitest flag cost under one second and was replaced immediately with the package-supported command. Full Class Recovery tests were run after the focused snapshot-store suite and integrated profile build; scale tests were deliberately skipped after the explicit memory preflight.
- No worktree conflicts, rebase, staging, commit, or cleanup occurred.

### Final Outcome

- The new PSM snapshot child-process crash recovery test, all non-stress Class Recovery tests, and the frontend loading-label correction are validated. The integrated analysis profile launches successfully.
- The plan is still incomplete: P2 strict whole-build memory bounds, Runtime disk-full/cross-process stress, P11 full semantic coverage, and P12 representative scale/resource certification remain open. This environment did not meet the scale-test memory precondition.
## Progress Update - 2026-11-16 12:22 UTC

### Execution Timeline

- 12:09-12:12 UTC: Audited the durable build task's product selection and verified that a PSM request reuses a matching active DFG generation after restart instead of rebuilding it.
- 12:13 UTC: Added a Runtime body-store regression for failure during an immutable-object staging write, checking journal cleanup, invisibility of the body locator, and exact-content retry.
- 12:14-12:17 UTC: Restored the test-enabled CMake configuration through `build.bat`; corrected test-fixture compilation and identity-validation issues found by the first two runs.
- 12:17 UTC: The focused staging-failure regression passed.
- 12:20-12:22 UTC: Ran the complete Runtime Project test target; all tests passed.

### Implementation Details

- Added `ProgramAnalysisObjectBodyStore.StagingWriteFailureClearsJournalAndRetryPublishesBody` in [`runtime/program_analysis/tests/object_body_store_tests.cppm`](../runtime/program_analysis/tests/object_body_store_tests.cppm). It injects an I/O failure after an object segment has been staged but before the content-addressed file is published. The test proves the pending journal row and body mapping remain absent, then retries the same bytes and verifies the resulting record.
- Updated [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) to describe this pre-publication failure/retry coverage.
- Confirmed the existing PSM-only refresh path in [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) and its RPC integration test: a matching active DFG generation is selected for restoration and reused, and the test checks that the PSM generation references the same unchanged DFG identity.

### Problems and Resolutions

- A direct `cmake --build build --target recode_project_tests -- -j1` attempt failed in 7.1 seconds because the current `build` cache had `BUILD_TESTING=0` after the ready-profile build. The project wrapper was used to restore its supported test-enabled configuration; no source failure was involved.
- The first test-enabled build found two test-code errors: a helper returning `void` was wrapped in `ASSERT_TRUE`, and integer literals made a revision overload ambiguous. Both were corrected; compilation then succeeded.
- The first focused execution failed because the fixture used a noncanonical locator, so input validation rejected it before reaching the injected storage failure. Replacing it with a 64-character locator made the test exercise the intended failure boundary; the focused run passed.
- This is a deterministic injected staging I/O failure, not a physical disk-full test. It validates the pre-publication cleanup/retry contract but does not close the plan's explicit disk-full or cross-process stress gates.

### Validation

- `git diff --check -- runtime/program_analysis/tests/object_body_store_tests.cppm runtime/program_analysis/tests/README.md`: passed.
- `cmake --build build --target recode_project_tests -- -j1`: failed because this production-oriented build cache had no test targets; 7.1 seconds.
- `& .\\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.StagingWriteFailureClearsJournalAndRetryPublishesBody`: first attempt failed to compile the new test; after compile fixes, a run reached GoogleTest and exposed the invalid test locator; after the fixture correction, passed (1 focused test, 0.46 seconds; wrapper elapsed 9.47 seconds).
- `& .\\build.bat project --test`: passed; 1/1 CTest target, all contained Project tests passed in 80.51 seconds. The wrapper reported stress tests disabled by default.

### Performance and Process Reflection

- This interval took about eight minutes wall-clock. Roughly two minutes were spent in test configuration/build retries; the final full Project suite took 80.51 seconds, and the focused test took under one second.
- One wrapper invocation rebuilt 491 steps while enabling tests after the production profile had disabled them. This setup cost was necessary to compile the changed C++ module and was not repeated after the test target existed.
- The focused run was used before the full Project suite. The first compile and test failures were retained here with their causes rather than treated as successful validation.
- No parallel agents, worktree conflict, rebase, staging, or commit occurred.

### Final Outcome

- The body-store's pre-publication staging failure now has explicit cleanup and exact retry coverage; the complete Project test target passes.
- The task remains active. This small failure-path gate does not close the documented P2 whole-build memory limit, physical disk-full behavior, cross-process contention/stress, P11 completeness, or P12 scale/resource certification.
#### Validation Addendum - 2026-11-16 12:25 UTC

- Strengthened the staging-failure assertion to require the ObjectStore `.staging` directory to contain no abandoned writer directory after the injected I/O failure.
- Rebuilt and reran the focused case with `& .\\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.StagingWriteFailureClearsJournalAndRetryPublishesBody`: passed, 1/1, 0.33 seconds; wrapper elapsed 11.81 seconds.
- The full Project suite passed before this final test-only assertion; the focused rerun validates the assertion against the final test source.
#### Observability Addendum - 2026-11-16 12:27 UTC

- The injected body-store staging failure now also captures and asserts the failed `program_analysis.dfg_body_store.write` span and its exact `recode.program_analysis.dfg_body.failure_stage=publish_object` attribute, ensuring the failure is diagnosable in telemetry.
- Focused validation after this addition: `& .\\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.StagingWriteFailureClearsJournalAndRetryPublishesBody` passed, 1/1, 0.45 seconds; wrapper elapsed 9.89 seconds.
## Progress Update - 2026-11-16 12:31 UTC

### Execution Timeline

- 12:27-12:29 UTC: Strengthened the DFG body-store failure regression to seed and publish an initial generation, stage a successor, inject a mid-write storage failure, and verify that the original active generation remains selected.
- 12:29 UTC: Added the successor membership and successful retry publication assertions; updated the test README.
- 12:29 UTC: The focused failure/retry/last-good case passed.
- 12:30-12:31 UTC: Reran the complete Project test target against the final version; it passed.

### Implementation Details

- The Runtime body-store regression now covers the full generation boundary, not just the individual object writer: a previous DFG is active before a successor body write fails; the active pointer remains on that previous generation, no failed body locator or pending-object row is visible, the temporary staging directory is removed, and the failed write span identifies `publish_object`. Retrying the exact successor bytes, adding its DFG membership, and publishing the successor then succeeds.
- Updated [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) to document the last-good and retry assertion.

### Problems and Resolutions

- No new implementation or validation failures occurred during this interval. The only remaining qualification on the test is that it injects a deterministic I/O failure after a complete segment has been staged; it is not a physical disk-full experiment.

### Validation

- `& .\\build.bat project --test --gtest_filter=ProgramAnalysisObjectBodyStore.StagingWriteFailureClearsJournalAndRetryPublishesBody`: passed, 1/1, 0.51 seconds; wrapper elapsed 10.35 seconds.
- `& .\\build.bat project --test`: passed after the final test change; 1/1 CTest target, full contained Project suite passed in 79.26 seconds. Opt-in stress tests remained disabled by default.

### Performance and Process Reflection

- This interval took about nine minutes wall-clock, including one focused rebuild/run and one full Project suite. The full suite was rerun because the regression's setup and publication assertions changed after the previous whole-target pass.
- The focused test completed in under one second; the incremental build/wrapper took about ten seconds. The full target took about 79 seconds.
- No parallel work, worktree conflict, rebase, staging, or commit occurred.

### Final Outcome

- Runtime DFG body publication now has a tested failure path that preserves the prior active generation and succeeds on exact retry; focused and full Project validation pass.
- The overall implementation goal remains active. Whole-build P2 memory guarantees, physical disk-full behavior, remaining Runtime cross-process contention coverage, P11 completeness, and P12 large-binary scale/resource certification are not yet closed.

## Progress Update - 2026-11-16 12:46 UTC

### Execution Timeline

- 12:39-12:41 UTC: Added a catalog regression that constrains SQLite `max_page_count` and forces `SQLITE_FULL` while writing the second field row of a multi-row PSM page.
- 12:41-12:43 UTC: The first focused run correctly reached the injected storage failure and rollback checks, then exposed an incorrect test expectation: the seal API separately counts field rows and field-anchor postings. Updated the fixture to expect both operation-anchor postings.
- 12:43 UTC: The focused SQLite-full/retry test passed.
- 12:44-12:46 UTC: Updated Runtime storage/test documentation to distinguish deterministic SQLite page-limit coverage from physical disk exhaustion and publication/retirement failures; the full Project suite passed.

### Implementation Details

- Added `ProgramAnalysisCatalog.SqliteFullRollsBackPsmPageAndPreservesLastGoodBundle` in [`runtime/program_analysis/tests/analysis_catalog_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_tests.cppm). It publishes a last-good PSM, stages a successor, limits the SQLite file to one page beyond its existing size, and writes a two-row field page whose second row needs overflow pages. It verifies SQLite rejects the second insert, the transaction rolls back the first insert and its anchor postings, the query index remains staged, the active last-good bundle stays readable, and restoring capacity permits exact retry, index sealing, and successor publication.
- Updated [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md), [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), and [`runtime/project/README.md`](../runtime/project/README.md) to describe the exercised boundary precisely and retain explicit remaining disk-full/GC limitations.

### Problems and Resolutions

- The first focused test run failed only after the intended `SQLITE_FULL` path had been handled correctly. The fixture passed `field_anchor_count=0`, although both field rows generated operation-anchor postings. The catalog correctly refused to seal mismatched row counts. Corrected the expected anchor count to two; the retry and publication then passed.
- `PRAGMA max_page_count` provides deterministic SQLite `SQLITE_FULL` coverage but does not simulate physical filesystem exhaustion, SQLite commit failure during active-pointer publication, or disk failure during GC/retirement. Those remain distinct fault boundaries.

### Validation

- `git diff --check -- runtime/program_analysis/tests/analysis_catalog_tests.cppm`: passed before the test run.
- `& .\\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.SqliteFullRollsBackPsmPageAndPreservesLastGoodBundle`: first run failed at the intentionally incorrect field-anchor seal count (wrapper 9.57 seconds; test 0.31 seconds); after correcting the fixture, passed (wrapper 9.31 seconds; test 0.31 seconds).
- `& .\\build.bat project --test`: passed; CTest 1/1, contained Project suite 78.93 seconds. Optional stress tests remained disabled by default.
- Scale tests were not run; the latest host memory preflight is still below the documented scale-test admission threshold.

### Performance and Process Reflection

- This interval took about seven minutes wall-clock. Approximately two minutes covered code and documentation changes; focused compile/test took about 19 seconds across the failed and passing attempts; the full Project suite took 78.93 seconds; remaining time was spent checking plan notes, API invariants, status, and documentation consistency.
- The full suite was run once after the final source/test/documentation edits. The filtered test was run twice because its first run exposed a fixture-count mistake after exercising the target failure path.
- No subagents, worktree conflicts, rebase, staging, commit, or generated-artifact cleanup were involved.

### Final Outcome

- Runtime now has deterministic coverage that a real SQLite `SQLITE_FULL` during PSM page staging rolls back the whole bounded page, preserves the last-good published bundle, and allows retry and successor publication.
- The integration plan remains active and incomplete. Physical disk exhaustion, publication/retirement `SQLITE_FULL`, cross-process stress, strict whole-build P2 memory guarantees, remaining P11 semantic coverage, and P12 scale/resource certification remain open.


## Progress Update - 2026-11-16 12:52 UTC

### Execution Timeline

- 12:46-12:49 UTC: Added a child-process fixture to the catalog crash-recovery test module. The child opens the same project SQLite file, takes over a staged PSM generation at fence 2, and initializes the successor query index.
- 12:49 UTC: The parent-process stale page write was rejected with a conflict, while the new owner resumed the generation and published it successfully.
- 12:49-12:51 UTC: Updated Runtime documentation to state that focused second-process fencing is covered while broad cross-process stress and other disk-full/publication boundaries remain open.
- 12:51-12:52 UTC: Ran the complete Project suite on the final code and documentation state; all tests passed.

### Implementation Details

- Added `ProgramAnalysisCatalogCrashRecovery.CrossProcessPsmWriterTakeoverFencesStalePageWriter` in [`runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm`](../runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm). The parent leaves its catalog connection open while a real second process claims a higher durable fence on the same SQLite database. The stale process-local catalog cannot write through the prior fence; the new writer can write and seal its page and publish the PSM generation.
- Clarified remaining coverage in [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md), [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md), and [`runtime/project/README.md`](../runtime/project/README.md). The documentation distinguishes this single cross-process takeover test from broad contention/stress coverage.

### Problems and Resolutions

- No code or test failures occurred in this interval. The test is Windows-specific because the existing isolated child-process harness uses Windows process APIs; on other platforms it is explicitly skipped.
- This test proves durable writer-fence takeover and stale-writer rejection across process boundaries. It does not measure prolonged concurrent read/write stress, process crash while catalog publication is committing, or multiprocess ObjectStore garbage collection.

### Validation

- `git diff --check -- runtime/program_analysis/tests/analysis_catalog_crash_tests.cppm runtime/program_analysis/tests/analysis_catalog_tests.cppm runtime/program_analysis/tests/README.md runtime/program_analysis/README.md runtime/project/README.md tasks/2026-11-13_21-30-59_implement_dfg_psm_runtime_integration.md`: passed.
- `& .\\build.bat project --test --gtest_filter=ProgramAnalysisCatalogCrashRecovery.CrossProcessPsmWriterTakeoverFencesStalePageWriter`: passed; one selected test, 0.38 seconds, wrapper 9.63 seconds.
- `& .\\build.bat project --test`: passed; CTest 1/1, full contained Project suite 85.14 seconds. Optional stress tests remained disabled by default.

### Performance and Process Reflection

- This interval took about six minutes wall-clock. The focused build/test took 9.63 seconds; the full Project suite took 85.14 seconds. The rest was used to add the process boundary fixture, update coverage notes, and inspect the final diff.
- The complete Project suite was run once after both new failure-path tests and all related documentation edits. The focused process test was used first to avoid waiting on the full suite if process invocation or SQLite locking failed.
- No subagents, worktree conflicts, rebase, staging, commit, or generated-artifact cleanup occurred.

### Final Outcome

- Two Runtime failure boundaries now have targeted recovery coverage: SQLite `SQLITE_FULL` during PSM page staging, and a real second-process PSM writer takeover that fences a stale writer.
- The integration plan remains active. Broad cross-process stress, physical filesystem exhaustion, catalog `SQLITE_FULL` during publication/retirement, strict whole-build P2 memory guarantees, remaining P11 semantic gates, and P12 scale/resource certification remain open.


## Progress Update - 2026-11-16 13:01 UTC

### Execution Timeline

- 12:52-12:55 UTC: Opted into Class Recovery stress-test registration and rebuilt its test target after CMake switched from the normal stress-disabled configuration. The build recompiled the aggregate Class Recovery test executable.
- 12:55 UTC: Ran the fixture catalog/oracle and representative-density policy checks through a narrow GoogleTest filter; both registered CTest targets passed.
- 12:56 UTC: Ran two synthetic cooperative headroom-cancellation tests; they verified cancellation before publication and while scanning nodes.
- 12:56-13:00 UTC: Restored the normal stress-disabled CMake configuration and ran the complete Runtime Project suite; it passed.

### Implementation Details

- No production source changed in this interval. The new validation focused on P11/P2 prerequisites already represented in the repository: full mandatory-case catalog coverage, fail-fast fixture-oracle validation, expected stress-density admission policy, and cooperative cancellation at two build checkpoints.
- Verified `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF` after the final standard Project run. The ordinary backend test configuration remains the default and was restored before ending this validation interval.

### Problems and Resolutions

- Opt-in validation toggled the build cache to stress-enabled mode. Switching back to the default Project mode caused CMake/Ninja to revisit 479 dependency-graph steps and reconfigure the Project test target. The rebuild and final test run succeeded; no source defect was involved.
- The host reported about 11.09 GiB free physical memory, below the documented 24 GiB precondition for high-memory scale tests. I therefore ran only filtered synthetic/fixed-fixture stress cases and did not run the 200k-function/high-memory tiers.

### Validation

- `& .\\build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryFixtureCoverageCatalog.*:ClassRecoveryFixtureOracle.*:ClassRecoveryScale.RepresentativeDensityProjectionBudgetMatchesScaleTier`: passed; CTest 2/2, 0.51 seconds of test time. Stress opt-in was explicit; the selected cases do not run large scale workloads.
- `& .\\build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryStress.SystemCommitHeadroomGuardCancelsBuildBeforePublishingAModel:ClassRecoveryStress.SystemCommitHeadroomGuardCancelsDuringNodeScan`: passed; CTest 2/2, 0.11 seconds of test time.
- `& .\\build.bat project --test`: passed in the restored default configuration; CTest 1/1, contained suite 89.05 seconds. Stress tests were disabled by default.
- `git diff --check` on the edited Runtime tests, docs, and execution report: passed.
- `build/CMakeCache.txt` reports `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF` after the final Project run.

### Performance and Process Reflection

- This interval took about nine minutes wall-clock. Roughly two minutes went to the stress-enabled Class Recovery rebuild, under one second to the filtered tests themselves, about 90 seconds to the final Project suite, and the remainder to CMake reconfiguration, memory preflight, checks, and documentation/report updates.
- The opt-in reconfiguration was intentionally used to prove the required stress registration remains opt-in while still executing selected safety cases. Rebuilding the large Class Recovery aggregate target was necessary because the configuration toggle changed its test registration; no code-only focused shortcut was available through the project wrapper.
- No subagents, worktree conflicts, rebase, staging, commit, or generated-artifact cleanup occurred.

### Final Outcome

- Fixture coverage metadata and typed-oracle prerequisites pass; cooperative memory-headroom cancellation returns a cancelled build without publishing a partial model at both early and mid-scan checkpoints.
- Production-scale P11/P12 remain incomplete: actual full S1/S2/S3/M/L scenario completion and report review, 200k representative stress workloads, strict whole-build P2 memory bounds, and real-program scale/resource certification still need closure. The current host did not meet the documented large-scale memory precondition.


## Progress Update - 2026-11-16 13:04 UTC

### Execution Timeline

- 13:00-13:03 UTC: Ran the focused full Global DFG test target after returning the build tree to stress-disabled mode. It rebuilt its standalone integration-test modules and passed.
- 13:03-13:04 UTC: Confirmed the CMake cache remains stress-disabled and checked the final edited files for whitespace/status issues.

### Implementation Details

- No production implementation changed. The Global DFG test target runs in Markdown snapshot verification mode; no report golden/snapshot mismatch was reported.
- The latest validation set now includes the full Runtime Project suite, Global DFG suite, focused fixture/oracle and cancellation stress cases, SQLite-full rollback/retry, and cross-process PSM writer fencing.

### Problems and Resolutions

- The Global DFG target recompiled its 13-step test target following the preceding configuration changes. It completed without source errors.

### Validation

- `& .\\build.bat global_dfg --test`: passed; CTest 1/1, `global_dfg_tests` 3.62 seconds. Stress tests remained disabled by default.
- `git diff --check` on edited tracked files and the task report: passed; reviewed untracked source/doc changes through their exact diff/status and test compilation.
- Confirmed `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF` in `build/CMakeCache.txt`.

### Performance and Process Reflection

- This interval took about four minutes wall-clock. The Global DFG test compile was the dominant cost (about 90 seconds); the test itself took 3.62 seconds. Remaining time covered reports/status checks and execution-report maintenance.
- This focused target was chosen after the full Project suite and Class Recovery checks; it validates the global service/report path without repeating the several-minute complete PSM suite, whose latest full run is already recorded earlier in this task report.
- No subagents, worktree conflicts, rebase, staging, commit, or generated-artifact cleanup occurred.

### Final Outcome

- Global DFG, Runtime Project, and selected PSM fixture/resource safety checks pass in the current worktree; optional stress remains disabled by default.
- The implementation goal is still active. Whole-build P2 residency, completion/review of all mandatory P11 scenarios, and P12 real-program/200k scale/resource certification remain unresolved and are not represented as complete.

## Progress Update - 2026-11-16 13:18 UTC
### Execution Timeline
- 13:04-13:08 UTC: Reviewed integration-plan obligations around persistence, resource budgets, RPC indexing, tag overlays, and acceptance tests. Confirmed that the published Runtime path already includes generation pins, durable GC, PSM query indexes, and computed tag assignments; user-seeded SemanticTagOverlay persistence remains a documented follow-up.
- 13:08 UTC: Attempted the supported full RPC wrapper. Its pre-build publication cleanup could not replace this worktree's backend binary because the user's VS Code-launched backend process was using it; left that process untouched.
- 13:08-13:17 UTC: Ran the already-built RPC CTest shards directly. Two shards passed; one CTest shard for each of two other partitions failed during generated-source compiler checks because direct CTest had no MSVC developer include environment.
- 13:17-13:18 UTC: Re-ran the two failing GoogleTests under VsDevCmd.bat -arch=x64; both passed, confirming the failure was caused by the launch environment rather than generated C++ behavior.
### Implementation Details
- No source implementation changed in this interval. The investigation clarified a remaining product boundary: programSemantics/tags pages assignments computed by the immutable PSM generation, while client-seeded SemanticTagOverlay is not independently persisted or exposed by Runtime. This remains an explicit limitation rather than being conflated with machine-derived tags.
- The RPC suite contains analysis-specific coverage for publishing a DFG-only generation and traversing value flow after project reopen; both cases passed in their shard output.
### Problems and Resolutions
- `& .\build.bat rpc --test` exited 1 in 0.36 seconds before building: recode-backend.exe and abseil_dll.dll were locked by process 47124, launched from the user's VS Code. The build wrapper's clear/publish behavior requires those files to be replaceable; no process was stopped and the user-owned backend was not modified.
- Direct `ctest --test-dir build -R "^recode_runtime_rpc_tests(_shard_[1-3])?$" --output-on-failure --parallel 3` ran without VsDevCmd.bat. Two tests that invoke cl.exe failed to locate the MSVC standard header cstddef. Both exact tests passed when rerun with the Developer Command Prompt environment. This is an environment/configuration failure in the attempted suite invocation, not a code failure; the two failed CTest shard statuses remain failures until the suite is rerun through its supported wrapper or an equivalent correctly initialized full-suite command.
### Validation
- Host preflight: C: had 33.32 GiB free; 11.23 GiB physical memory available; RECODE_ENABLE_STRESS_TESTS=OFF.
- `& .\build.bat rpc --test`: failed before compilation in 0.36 seconds because a user-owned backend process held the worktree binary/DLL.
- Direct RPC CTest shards: completed in 502.39 seconds; 2 of 4 registered CTest shard entries passed and 2 failed only at the compiler-environment-dependent tests. The analysis-specific RPC cases printed in the shard output passed.
- `cmd.exe /d /s /c 'call "%ProgramFiles%\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && C:\RE\wt\worker-20261113-new\re\build\runtime\rpc\tests\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.StructureMethodGroupingMovesTypeAndMethodsIntoSharedFiles:BackendServiceIntegrationTest.GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi'`: passed both previously failing tests; 23.33 seconds wall-clock.
### Performance and Process Reflection
- This interval took about 14 minutes wall-clock. The principal cost was the RPC CTest run (502.39 seconds); the focused environment-correct retry took 23.33 seconds. Investigation and process-lock diagnosis took roughly two minutes.
- A direct CTest invocation was not an appropriate first attempt for this Windows suite because two tests compile generated C++ through cl.exe. The correct next full-run method is the project wrapper with a separate build/publish directory, or CTest launched under VsDevCmd after ensuring it cannot overwrite the user-owned backend.
- No parallel agents, worktree conflicts, rebases, commits, or staging occurred. No temporary source or report artifacts were generated by the focused tests beyond their self-cleaned temporary project directories.
### Final Outcome
- The analysis-related RPC test cases passed, and both compiler-environment failures passed under the proper MSVC environment. No implementation defect was found in this validation interval.
- A complete RPC CTest success is not claimed: the suite-level CTest result is still 2 failed shard entries due to the initial environment. Whole-build P2 residency, all mandatory P11 scenario review, P12 scale/resource certification, and persistent user-seeded tag overlays remain outstanding.
## Progress Update - 2026-11-16 13:25 UTC
### Execution Timeline
- 13:18-13:22 UTC: Re-ran only the two failed RPC CTest partitions under the initialized MSVC Developer Command Prompt; both completed successfully.
- 13:22-13:25 UTC: Reconciled the shard outcomes and updated the execution record. No product source was modified while test processes were active.
### Implementation Details
- The initial direct CTest run passed the other two registered RPC partitions. Re-running partitions 0 and 3 with MSVC environment completed the four-partition RPC suite coverage without code changes.
### Problems and Resolutions
- The only failures were caused by the direct test launch omitting MSVC include paths. The exact previously failing tests passed both in isolation and in their full CTest shards once `VsDevCmd.bat -arch=x64` initialized the environment.
- The repository's `build.bat rpc --test` wrapper remains unable to run while the user-owned backend is using the same build directory. This did not prevent the test binaries from being run safely without replacing or terminating the backend process.
### Validation
- Under `VsDevCmd.bat -arch=x64`, `ctest --test-dir build -R "^recode_runtime_rpc_tests(_shard_3)?$" --output-on-failure --parallel 2`: passed, 2/2 registered shard tests; 223.95 seconds wall-clock.
- Combined with the initial direct CTest result (shards 1 and 2 passed), and the focused compiler-environment retry, all RPC shard content is now covered by passing runs. The direct CTest invocation itself remains recorded as failed; do not represent that original invocation as a successful suite run.
### Performance and Process Reflection
- This update followed a 14-minute RPC validation interval. The two environment-correct shards took 223.95 seconds; parallel execution avoided repeating the two shards already known to pass.
- No source rebuild was needed for the corrected rerun; invoking the already-built test runner under the proper compiler environment was safe while the user's backend remained open.
### Final Outcome
- RPC integration test coverage now passes when executed with the MSVC environment required by generated-source compile tests.
- No change to the implementation goal status: P2 whole-build memory, all P11 mandatory scenario review, P12 scale/resource evidence, and user-seeded TagOverlay persistence remain open.
## Progress Update - 2026-11-16 13:46 UTC
### Execution Timeline
- 13:25-13:31 UTC: Inspected the remaining P2 admission path and found that the runtime's 6 GiB private-growth ceiling was static and did not account for host physical-memory headroom.
- 13:31-13:36 UTC: Added host available-physical-memory sampling, a 4 GiB reserve, an adaptive per-sample private-growth limit, and telemetry for minimum headroom/effective limit. Added a pre-writer-claim task yield and stage retry when the memory budget is exceeded.
- 13:36-13:39 UTC: Added deterministic budget and sampler assertions and updated module documentation. Initial builds exposed two compile errors in helper visibility and a test input that did not cross its 2 MiB reserve; each was corrected.
- 13:39-13:43 UTC: Extended sampled-budget handling to yield/retry during the PSM stage and immediately before snapshot/bundle publication, unless an explicit task stop was requested. Then ran the full Runtime Project suite.
- 13:43-13:46 UTC: Added an explicit span attribute indicating whether host-headroom samples were available, reran the focused sampler/budget tests, and checked whitespace/status.
### Implementation Details
- [`runtime/program_analysis/process_memory_sampler.cppm`](../runtime/program_analysis/process_memory_sampler.cppm) now captures `GlobalMemoryStatusEx().ullAvailPhys` alongside process working set/private commit. A configured 6 GiB growth limit is reduced to `min(configuredLimit, availablePhysical - 4 GiB)` on each sample. If available physical memory reaches the reserve, or observed process growth exceeds the adaptive ceiling, the build budget becomes exceeded and remains sticky. Telemetry distinguishes host-headroom availability from process-memory counter availability and reports the lowest observed physical headroom and effective ceiling.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) checks the initial sample before `begin_psm_build`, so low-headroom work yields before acquiring the durable PSM writer fence. If the limit is exceeded during model construction, indexing, or prepublication checks, the task releases the process-wide lease and durably yields the PSM stage for a ten-second retry. The existing task payload preserves the restartable stage, `begin_psm_build` accepts a newer fence on retry, the PSM query index resets incomplete staged rows, and the active last-good bundle is not swapped. Explicit stop requests still terminate instead of being requeued.
- [`runtime/program_analysis/tests/process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) covers adaptive headroom reduction, reserve crossing, sticky cancellation, host-counter availability telemetry, and the configured runtime reserve.
- Updated [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`runtime/program_analysis/tests/README.md`](../runtime/program_analysis/tests/README.md) to describe the behavior and its cooperative limitations.
### Problems and Resolutions
- First focused build (3.89 seconds) failed because `record_maximum` had been moved to the budget class while the sampler still used its own high-water helper. Restored a sampler-local helper.
- Second focused build (12.77 seconds) failed because project-session telemetry needed a public sampler accessor for minimum physical headroom. Added the accessor.
- The next focused build completed, but one of six tests failed because the fixture supplied 4 MiB-1 with a configured reserve of 2 MiB; the value correctly remained above reserve. Changed the test sample to 2 MiB-1, which exercises the intended boundary.
- Host memory measurements remain cooperative: an allocation can overshoot between samples/checkpoints, and unrelated backend/system activity affects available memory. This change improves admission and retry behavior but does not replace allocator-level accounting or spillable whole-build solver tables.
### Validation
- `& .\\build.bat project --test --gtest_filter=ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*`: initial compile failures above; corrected focused run passed 6 tests (CTest 1/1, test time 0.12 seconds).
- `& .\\build.bat project --test`: passed after the task-yield/retry lifecycle change; CTest 1/1, full Project suite 86.35 seconds. Stress tests remained disabled.
- Repeated the focused command after adding host-headroom availability telemetry; passed CTest 1/1, focused suite 0.15 seconds.
- `git diff --check -- runtime/program_analysis/process_memory_sampler.cppm runtime/program_analysis/tests/process_memory_sampler_tests.cppm runtime/program_analysis/README.md runtime/program_analysis/tests/README.md runtime/project/project_session.cppm`: passed.
- The runtime RPC PSM integration shard was not rebuilt in this interval because the worktree backend executable is still held by the user's VS Code process. The full Project suite includes `SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle`, which exercised a real PSM build/publication using the changed ProjectSession module and passed. The same-host low-memory branch is covered deterministically at the budget-policy level, not by forcing actual system memory pressure.
### Performance and Process Reflection
- This interval took approximately 21 minutes wall-clock. About 4.5 minutes were spent in build/test waits; roughly 16.5 minutes covered code changes, code inspection, resolving compile/test issues, and documentation/report updates.
- The focused suite was run four times: two early compiler-failing attempts, one compiled run with a single incorrect test threshold, and two passing focused runs after the fixes/telemetry addition. The complete Project suite ran once, after the behavioral change and before the final telemetry-only availability attribute/test assertion; the final focused suite passed after that small telemetry addition.
- The full Project suite was appropriate because `project_session.cppm` task yielding and PSM publication lifecycle changed. The short filtered suite gave faster feedback for counter policy and span attributes. Optional stress and scale tests were not run because they are unrelated to this bounded behavior and host headroom remains below the documented large-scale preflight.
- No agents, commits, staging, rebases, worktree conflicts, or generated deliverables were involved. The user's running backend was left untouched.
### Final Outcome
- PSM build admission now adapts to current host physical-memory headroom, defers before taking a writer fence when below reserve, and retries the restartable PSM stage after a sampled budget breach while preserving the active bundle.
- This is a concrete P2 safety improvement, not closure: detached solver/function projections remain corpus-proportional, counters are sampled rather than allocator-enforced, P11 completeness and P12 scale evidence remain open, and user-seeded TagOverlay persistence remains unimplemented.
## Progress Update - 2026-11-16 14:41 UTC

### Execution Timeline

- 14:20-14:32 UTC (approx.): connected persisted PSM field evidence to exact source occurrences by adding compact function-identity ordinals and local DFG node IDs to the field index and its query results.
- 14:32-14:36 UTC (approx.): updated ProjectSession to materialize the bounded function identity dictionary and RPC responses to emit operation/content references; regenerated the Python RPC schema and DTOs.
- 14:36-14:41 UTC: validated the affected catalog and production RPC compilation, then continued the paired Webview work to make exact occurrence navigation resolve off-page rows and reject stale snapshots.

### Implementation Details

- [`runtime/program_analysis/analysis_catalog.cppm`](../runtime/program_analysis/analysis_catalog.cppm) now stores compact V2 field evidence rows and reverse-anchor postings. A per-generation dictionary maps dense function ordinals to stable keys; field evidence references operation function/local IDs and optional content function/kind/local IDs. Completion validates dictionary, row, and anchor-posting counts before sealing the query index.
- [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) writes the identity dictionary in bounded batches and projects exact source occurrences. [`runtime/rpc/service/task_queue.cppm`](../runtime/rpc/service/task_queue.cppm) returns `operationReference` and nullable `contentReference` from PSM field queries.
- Catalog, API, and generated Python contract documentation were synchronized. Catalog and RPC tests now assert that PSM references resolve to the correct local graph node identity.

### Problems and Resolutions

- RPC integration-test source was updated after the last production-library build, so those exact test changes have not yet been compiled or run. The running backend executable is user-owned and remains open; do not replace or terminate it to make a test link succeed.
- The source references are persisted as compact dictionary ordinals and local IDs rather than repeated full function-key strings, preserving the memory/storage objective while still returning stable identities at query time.

### Validation

- `& .\build.bat project --test --gtest_filter=ProgramAnalysisCatalog.*`: passed; CTest project target completed in about 52.4 seconds, with the catalog test suite taking 2.94 seconds.
- `& .\build.bat rpc_compile`: passed; compiled and linked the production RPC library in about 71 seconds.
- Paired frontend validation is recorded in [`re-vscode/tasks/2026-11-14_02-06-00_program-analysis-ui-integration.md`](../../re-vscode/tasks/2026-11-14_02-06-00_program-analysis-ui-integration.md). The RPC integration test executable has not yet been rebuilt after the latest reference assertions.

### Performance and Process Reflection

- The PSM identity-index implementation and focused backend validation took approximately 20 minutes, mostly code inspection/editing and reviewing the persisted query path; the two backend validation commands consumed about 2 minutes combined.
- One contract generator invocation initially used the frontend working directory and failed to locate its backend script; rerunning it from the backend root succeeded. No repository state was lost.
- The worktree was already broadly modified before this update. No staging, commit, rebase, or agent delegation occurred, and the user's running backend was left untouched.

### Final Outcome

- PSM field evidence now has a durable, queryable route back to exact Global DFG operation/value occurrences, with bounded identity projection and generated RPC contracts.
- This increment does not close the integration plan. RPC integration-test compilation, end-to-end real-project validation, durable storage lifecycle/GC review, and the outstanding memory/scale acceptance gates remain open.
## Validation Addendum - 2026-11-16 14:46 UTC

- Clarification to the previous progress update: the latest RPC integration test source has now been compiled successfully as an individual object. Extracted its exact CMake/Ninja compile command and ran it under `VsDevCmd.bat -arch=x64`; `backend_service_program_analysis_tests.cppm.obj` compiled in 9.91 seconds.
- Attempting the Ninja object target itself triggered a broad 213-step dependency refresh and stopped at the expected `LNK1168` while replacing the user-owned, running `recode-backend.exe`. The RPC production library had already linked successfully. The user's process was not terminated or replaced.
- A direct test-executable link retry was not successful because extracting the link command omitted Ninja's per-edge working directory; MSVC could not find the relative response file. No test executable was modified by this failed link attempt.
- Therefore the test source is compile-validated, but the changed RPC integration test has not been linked into or executed by the test runner. This remains an explicit validation gap until the backend executable is no longer locked or the user permits a separate build directory.
## Validation Addendum - 2026-11-16 14:57 UTC

### Execution Timeline

- 14:54-14:56 UTC (approx.): ran the opt-in 10,000-function representative-density semantic-model stress case, then restored the CMake stress option to its default-disabled state.

### Validation

- `& .\build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`: passed. CTest's `class_recovery_tests` took 132.59 seconds and `class_recovery_loader_identity_tests` took 0.24 seconds; total CTest duration was 132.97 seconds. The test asserted a 10,000-function, 500,000-operation inventory with 20,000 memory accesses and emitted the performance and paired analysis reports under `build/test-reports/class_recovery/`.
- The generated performance report records a 1,141,493,760-byte peak working-set increase for the semantic-build phase (peak private-memory increase: 1,020,870,656 bytes). The detached graph-projection estimate was 175,568,890 bytes. These are observations for this 10k fixture, not a 200k scale guarantee; the report explicitly leaves representative 200k density open.
- `cmake -S . -B build -DRECODE_ENABLE_STRESS_TESTS=OFF`: passed in 5.98 seconds. `build/CMakeCache.txt` now confirms `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF`; ordinary CTest discovery lists six standard DFG/PSM test targets and excludes stress-only registrations.
- The 200k representative-density run was not attempted: the 10k result already shows corpus-sized semantic build memory, and available host memory was materially below the plan's estimated dense-run demand. P2/P12 therefore remain unclosed.

### Performance and Process Reflection

- The opt-in workload took about 2 minutes 13 seconds end to end; CMake reconfiguration to restore the default took about 6 seconds. No retry was needed. The test was selected to gather bounded P2 evidence without attempting an unsafe 200k allocation.
- The user's running backend remained untouched. No commit or staging was performed.

### Final Outcome

- The 10k representative-density case passes and stress registration is disabled again by default. Its measured memory high-water confirms that whole-build memory and 200k scale certification remain material open gates.
## Focused Suite Validation Addendum - 2026-11-16 15:05 UTC

### Execution Timeline

- 14:57-15:05 UTC: ran the exact six registered Global DFG / Program Semantic Model CTest targets serially and inspected the wider test inventory after an initial unfiltered command exposed an incomplete build tree.

### Problems and Resolutions

- The first unfiltered `ctest --test-dir build --output-on-failure --parallel 1` was broader than intended (77 registered targets). `recode_app_smoke` failed because its configured executable/input path was unavailable, and several unrelated test executables were absent from this existing build tree. It also started unrelated suites, so the run was interrupted after confirming the missing-artifact pattern. This is a stale/incomplete build-tree validation issue, not evidence that all 77 tests passed.
- The focused CTest filter was then narrowed to the six registered DFG/PSM suites required for this service. All six passed. The changed RPC test object still cannot be linked into the test executable while that target's explicit dependency attempts to replace the user's running `recode-backend.exe`.

### Validation

- `ctest --test-dir build --output-on-failure --parallel 1 -R '^(global_dfg_tests|class_recovery_tests|class_recovery_query_index_spill_tests|class_recovery_source_node_tests|class_recovery_loader_identity_tests|class_recovery_mermaid_validation)$'`: passed 6/6 in 240.20 seconds. Durations: Global DFG 1.54 seconds; main class-recovery suite 195.29 seconds; query-index spill 0.52 seconds; source-node 0.13 seconds; loader identity 0.30 seconds; Mermaid validation 42.34 seconds.
- The interrupted unfiltered CTest invocation ran for about 30 seconds before cancellation. It reported the missing backend EOF smoke executable path and missing executables in unrelated targets; `core_domain_tests`, patch SDK tests, observability tests, runtime tests, and Global DFG passed before cancellation.
- The production RPC library remains build-validated from the earlier `rpc_compile` run. The latest `backend_service_program_analysis_tests.cppm` object compiled separately, but the RPC integration test executable is older than that object and must be relinked/run once the backend executable is not locked.

### Performance and Process Reflection

- Exact DFG/PSM validation took 240.20 seconds and was run once. Sequential execution avoided additional peak memory while the PSM suite was CPU/memory intensive. The accidental broad CTest command consumed approximately 30 seconds before cancellation; the cause was a mistaken assumption that a prior regex-filtered `ctest -N` output represented all registered tests.
- No source changes or process termination occurred during this validation. The user's backend remained running.

### Final Outcome

- All six focused Global DFG and PSM service test targets pass. Full repository CTest remains unverified because this build directory lacks several unrelated test artifacts; the updated RPC integration source remains compile-only until the test target can safely relink.
## Runtime Lifecycle Validation Addendum - 2026-11-16 15:11 UTC

### Execution Timeline

- 15:05-15:11 UTC: rebuilt the Project runtime test target and ran the three focused durable-analysis lifecycle scenarios.

### Validation

- `& .\build.bat project --test --gtest_filter='ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration:ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle:ProjectRuntimeTest.StartupGcRemovesUnreferencedPsmSnapshotThroughBoundedSweep'`: passed. The `recode_project_tests` CTest target ran in 35.71 seconds; stress tests remained disabled. The run rebuilt the updated project-session module and project test executable without touching the running backend binary.
- This validates durable DFG publication/page reads/reopen, source-change coalescing into one coherent latest bundle, and bounded startup cleanup of unreferenced PSM snapshots. It does not replace the pending RPC test executable relink/run or the 200k density/resource gate.

### Performance and Process Reflection

- The focused Project test command took about 40 seconds including incremental compilation and one CTest target. No retries were required.

### Final Outcome

- Runtime lifecycle tests for the active Global DFG/PSM bundle pass against the rebuilt Project target.
## Isolated RPC Validation and Build Publication Safety Addendum - 2026-11-16 15:50 UTC

### Execution Timeline

- 15:23-15:50 UTC (approximately): isolated the RPC build from the shared backend publication, configured a dedicated `build-psm-validation` directory, generated missing C++ module BMI artifacts, rebuilt the RPC integration executable, and ran both CTest and a strict direct GoogleTest selection. This validation subphase took about 27 minutes wall-clock including setup and diagnosis.
- The first isolated build command ran for approximately 115 seconds before exposing that `build.bat rpc` unconditionally deleted the shared publication directory even when `RECODE_BUILD_DIR` pointed elsewhere.
- The successful build/test invocation spent approximately 7 minutes compiling the dedicated target graph and 116.82 seconds in its CTest selection. The subsequent direct strict GoogleTest run took 55.51 seconds.

### Implementation Details

- Updated [build.bat](../build.bat) so a custom `RECODE_BUILD_DIR` is treated as an isolated build output: RPC cleanup and publication no longer delete/copy files in the shared `<source-root>/build` directory. The internal short-path (`RECODE_BUILD_SHORT_PATH`) workflow preserves its existing behavior and still publishes the built backend. This allowed validation without replacing or stopping the user's active backend.
- The custom build directory is `build-psm-validation`, uses `RelWithDebInfo`, `RECODE_ENABLE_STRESS_TESTS=OFF`, and snapshot mode `VERIFY`. The resulting tree occupied 6.71 GiB at the end of validation; free space was 24.68 GiB.
- No runtime or RPC product code changed during this addendum. The validation compiled [backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) into the current RPC test executable.

### Problems and Resolutions

- The first isolated build still tried to delete the shared backend because `:clear_published_backend` ignored the custom build directory. The shared binary was locked by the running process, so the build failed safely before changing it. The build script now detects normalized build/publication paths and leaves the shared publication untouched for ordinary custom builds.
- The first custom build then failed while compiling `snapshot_targets.cppm`: CMake had not materialized the synthetic BMI for the transitively imported observability module. The canonical telemetry IFC existed, but its synthetic target BMI did not. Building that exact BMI without the Visual Studio developer environment failed because the standalone Ninja process lacked the MSVC standard-library include environment (`cstdint` was not found). Re-running the BMI target through `VsDevCmd.bat` succeeded; a subsequent build completed the dependent module graph and RPC target.
- A direct Ninja invocation using `--parallel 2` failed because this installed Ninja accepts `-j 2`, not the CMake spelling. This was a command-line/tooling mismatch and did not modify source or build outputs.
- The CTest command reported 7/7 registered entries passing, but the shared unsharded RPC test entry had no tests matching the filter; the four selected Program Analysis tests were assigned to shard entries. To avoid treating empty selection as proof, the test executable was also run directly with `--gtest_fail_if_no_test_selected`; all four intended cases executed and passed.
- The strict direct run emitted one bounded OpenTelemetry SDK internal error summary during the first RPC case. The SDK handler intentionally omits exporter-provided message details. Test assertions, including captured program-analysis spans and expected attributes, still passed; the diagnostic's underlying exporter/processor cause remains to be identified if telemetry-export health is part of the acceptance gate.
- The backend process in this worktree remained alive, as did another backend in a sibling worktree. Neither was stopped or replaced.

### Validation

- `RECODE_BUILD_DIR=<worktree>/build-psm-validation; CMAKE_BUILD_PARALLEL_LEVEL=2; CTEST_PARALLEL_LEVEL=1; .\\build.bat rpc --test --gtest_filter='BackendServiceIntegrationTest.ProgramAnalysisRpc*'`: passed the isolated RPC build and CTest command. CTest reported 7/7 registered entries passed in 116.82 seconds. `LastTest.log` confirms these four real cases passed across test shards:
  - `ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration`
  - `ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen`
  - `ProgramAnalysisRpcResolvesPersistedCallindAfterReopen`
  - `ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput`
- `build-psm-validation\\runtime\\rpc\\tests\\recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc* --gtest_fail_if_no_test_selected`: passed all 4/4 cases in 55.51 seconds (GoogleTest reported 55.513 seconds). This is the strict confirmation that the filter selected and executed the complete Program Analysis RPC set.
- Verified `build-psm-validation/CMakeCache.txt`: `RECODE_ENABLE_STRESS_TESTS:BOOL=OFF`; `RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY`.
- Verified the shared `build/recode-backend.exe` still exists with its pre-existing timestamp and the worktree backend process (PID 47124) remained running after the build.
- `git diff --check -- build.bat`: passed.
- A standalone broad CTest run remains unverified for the reasons described in the earlier addendum. The exact Global DFG/PSM six-suite run and Project lifecycle run recorded in previous addenda remain passing.

### Performance and Process Reflection

- Validation-phase wall time was approximately 27 minutes. The successful dedicated build graph took about 7 minutes to compile after vcpkg cache restoration; test execution took 116.82 seconds through CTest plus 55.51 seconds for the strict direct run. The CTest command was run once and the strict four-case GoogleTest binary was run once.
- One initial build attempt (about 115 seconds) exposed the publication bug; diagnosing C++ module bootstrap and correcting the invocation consumed several additional minutes. The only failed validations were the publication collision, the first missing synthetic BMI, a missing MSVC environment on standalone Ninja, and the unsupported Ninja `--parallel` spelling. Each was resolved or classified; no test failure remains in the selected RPC cases.
- The build used two concurrent compile jobs to limit peak RAM. Peak process memory was not measured for this fresh full-target build, so this run is not evidence for the plan's 200k-function whole-build memory gate. The dedicated build directory is retained because later integration gates may reuse its compiled artifacts; it consumes 6.71 GiB and leaves 24.68 GiB free on C:.
- No agent/worktree conflict occurred. The longer-than-ideal validation was caused by requiring a safe separate CMake tree and a first-time C++ module BMI bootstrap. A future run can reuse `build-psm-validation` and should be substantially shorter.

### Final Outcome

- The new durable DFG/PSM RPC integration cases all pass in an executable built from the current worktree, including reopen/traversal, persisted indirect-call resolution, and DFG-to-PSM publication/query coverage.
- `build.bat` now supports safe RPC validation in an alternate build directory without overwriting the active shared backend.
- The plan's P2 whole-build memory gate, P11 semantic completeness, P12 representative 200k scale gate, RPC cold-query/performance certification, and full backend/frontend release gates remain open; this addendum does not claim the overall integration plan is complete.
### Telemetry Diagnostic Follow-up - 2026-11-16 15:52 UTC

- Ran one controlled test with `RECODE_DISABLE_TELEMETRY=1` to determine whether the earlier SDK internal error could simply be suppressed without affecting instrumentation validation. The command failed its assertion at `backend_service_program_analysis_tests.cppm:78`: the captured `rpc.program_analysis.bundle_read_pin` span was absent. This is expected when providers are disabled and confirms the integration test requires telemetry enabled to validate span capture.
- The diagnostic run took 11.10 seconds and executed one test; it made no source or persistent data changes. Do not count it as a product-code regression. It is recorded because the project requires failed validations to remain visible.
- Default-enabled telemetry still passes all four Program Analysis RPC tests. The bounded SDK error summary's detailed cause remains unknown because `SdkInternalLogHandler` intentionally discards SDK message and attributes. No claim is made that this is only an exporter connectivity issue.

## Full-Suite Failure Triage and RPC Recheck Addendum - 2026-11-16 16:50 UTC

### Execution Timeline

- 16:36-16:50 UTC: inspected the full CTest failure from the retry, traced it to the ad-hoc CTest process environment, and reran the affected test through the repository's Visual Studio-aware build wrapper.

### Problems and Resolutions

- The first full CTest attempt had one real RPC test failure: `ListingChangeTypePersistsAndDecoratesMappedHeaderData` exceeded its generated-source readiness wait under the heavily contended full-suite run. The callsite's wait was raised from 60 to 180 seconds, and the exact test had already passed directly in 11.238 seconds.
- `ctest --rerun-failed` was then started directly from PowerShell, outside `VsDevCmd`. That rerun failed a different test, `GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`, because its child `cl.exe` could not find the standard header `cstddef` (`C1083`). This is an environment setup failure: the test invokes MSVC directly and requires Visual Studio's include environment. Running the same filtered test through `build.bat`, which initializes `VsDevCmd`, passed. No product code change was needed for this second result.
- Two direct attempts to spell nested `cmd.exe`/PowerShell quotes for `VsDevCmd.bat` were rejected or exited before launching the test. They changed no files; using the normal `build.bat` entry point avoided fragile shell escaping.

### Validation

- `RECODE_BUILD_DIR=<worktree>/build-psm-validation; CMAKE_BUILD_PARALLEL_LEVEL=2; CTEST_PARALLEL_LEVEL=1; .\\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi`: passed. The custom build remained isolated and did not modify the shared backend publication. CTest reported all 7 registered RPC/patch entries passed; the selected ABI test ran in the RPC shard and passed.
- The focused rerun completed in 8.26 seconds total. It reused the current isolated build, stress tests remained disabled, and snapshot mode remained `VERIFY`.
- The previous full CTest result is still 76/77 before the timeout adjustment. A full all-tests rerun after the adjustment is pending; the direct out-of-environment `--rerun-failed` result must not be counted as a product regression.

### Performance and Process Reflection

- This triage took about 14 minutes wall-clock, mostly due to reading the long CTest log and reproducing the environment-sensitive test. The successful focused validation ran once. The full CTest suite has been run once and the failed RPC shard has been rerun once outside the required MSVC environment.
- The shell-quoting detour cost a few minutes and was avoidable; project tests that launch native compiler tools should be invoked through `build.bat` so their toolchain environment matches CI and the normal developer flow.
- No source/worktree conflict occurred. The full suite is not yet green after the one-line timeout change, and P2/P11/P12 plus release-scale gates remain open.

### Final Outcome

- The second apparent RPC failure is resolved as an invalid test-launch environment, and the focused repository-wrapper RPC check passes.
- One full-suite contention failure was addressed by increasing only its asynchronous indexing wait; a complete all-tests run after that change is still needed before saying all current backend tests pass.

## Program-Analysis RPC Test Isolation Addendum - 2026-11-17

### Execution Timeline

- This validation subphase covered the RPC-suite cross-test state issue and isolated rebuild. The final low-parallel build plus CTest run took approximately 11 minutes 26 seconds, measured from the accumulated command wait intervals. Earlier failed toolchain attempts added approximately five minutes.
- The first filtered RPC wrapper attempt exited in 0.24 seconds after it tried to clean the worktree publication directory while a backend executable was in use. The direct CMake build without Visual Studio initialization then failed in about 30 seconds because Windows.h was not on the include path.
- A Visual Studio initialized parallel build reached the RPC module but failed after about four minutes when MSVC could not find the synthetic recode.core BMI. Re-running through the repository wrapper with two build jobs generated the BMI dependency chain successfully.

### Implementation Details

- Registered each of the four Program Analysis RPC integration cases as its own serial CTest process in runtime/rpc/tests/CMakeLists.txt. The test fixture shares a suite-scoped BackendService and changes projects between cases, so separate processes prevent state from an earlier reopen or publication from affecting later assertions.
- Added the four CTest names to the RPC filters in build.bat, so the focused RPC mode selects the new isolated entries.
- The test build used build-psm-validation, RECODE_ENABLE_STRESS_TESTS=OFF, snapshot mode VERIFY, and a temporary publication sandbox. It did not publish a new backend over the worktree build.

### Problems and Resolutions

- The first wrapper invocation manually set its internal short-path flag without changing the publication root. It attempted to delete files under build; the active backend locked the executable and DLLs. The unlocked generated recode-debugger-worker.exe was removed by that cleanup. It was restored from the successful isolated build, and SHA-256 of the restored file matches its source exactly. build/recode-backend.exe retained its 2026-11-16 timestamp. No process was killed by this task.
- A direct Ninja build outside VsDevCmd lacked the Windows SDK include environment. A subsequent four-job build under VsDevCmd exposed a C++ module BMI ordering failure (recode.core unavailable to runtime/rpc/service/analysis.cppm). The two-job wrapper build completed the same dependency graph and compiled the failing module successfully.
- The focused CTest run now exercises the four exact cases separately. This avoids the combined-process ordering failure reproduced earlier.

### Validation

- build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*, with RECODE_BUILD_DIR=build-psm-validation, CMAKE_BUILD_PARALLEL_LEVEL=2, CTEST_PARALLEL_LEVEL=1, and an isolated publication root: passed. Build and CTest completed successfully; 14/14 selected RPC and patch CTest entries passed in 43.23 seconds of CTest time.
- The isolated CTest log reports these exact cases as separate entries:
  - ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration - 9.37 seconds.
  - ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen - 6.53 seconds.
  - ProgramAnalysisRpcResolvesPersistedCallindAfterReopen - 9.03 seconds.
  - ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput - 17.09 seconds.
- build-psm-validation/CMakeCache.txt confirms stress tests are disabled and snapshot mode is VERIFY.
- git diff --check -- runtime/rpc/tests/CMakeLists.txt build.bat passed.
- The full plan remains open: representative dense scale/P2 memory, the remaining P11/P12 semantic and runtime gates, and the complete backend/frontend acceptance run still require evidence.

### Performance and Process Reflection

- The final isolated build and CTest command ran once and passed. The first four-job build ran once and failed on a module BMI ordering issue; a no-VS direct CMake attempt and an unsafe publication attempt also failed before tests. These failures and their durations are recorded above.
- This subphase took approximately 16 minutes wall-clock including the failed attempts and diagnostics. Most time was spent compiling the fresh isolated dependency graph. No source-edit time was required beyond updating the RPC CTest filter.
- Two compile jobs avoided the observed module ordering failure and bounded build RAM. The retained validation tree contains about 7.21 GB of files; C: had about 30.9 GB available after the build.
- No worktree conflict or duplicated agent work occurred. The initial shell/environment detour was avoidable: custom builds must preserve the source-root publication guard, and MSVC/C++ module builds must run through the initialized Visual Studio environment.

### Final Outcome

- Program Analysis RPC lifecycle tests now run in independent CTest processes and all pass in the focused RPC build.
- The accidental removal of the generated debugger worker was repaired from the isolated build and verified by matching hashes.
- This closes the RPC test-isolation issue only. It does not close the remaining full-plan memory, scale, cross-process, corruption/GC, or full-suite gates.


## Full Backend Suite Validation Addendum - 2026-11-17

### Execution Timeline

- The isolated complete backend build and serial CTest suite finished on 2026-11-17. CTest itself took 1,613.87 seconds (26 minutes 53.87 seconds); the combined compile and test command took approximately 31 minutes, estimated from the command wait interval.
- The command was run once for this milestone. CTest ran with one registered test executable at a time to avoid the previously observed RPC resource contention.

### Implementation Details

- No product code changed during this validation milestone. The build used the isolated output tree build-psm-validation and a temporary publication root so it would not replace or clean the active worktree build.
- Configuration was RECODE_ENABLE_STRESS_TESTS=OFF and RECODE_TEST_SNAPSHOT_MODE=VERIFY. This keeps long stress cases opt-in and checks the checked-in snapshots without rewriting them.

### Problems and Resolutions

- The earlier Program Analysis RPC addendum said that a full backend run was still outstanding. This run closes that specific validation gap: the full registered backend CTest suite passed. The wider integration plan still has separate scale, memory, semantic coverage, and frontend acceptance items that this run does not establish.
- Disk was constrained during validation: the isolated build tree contained 9,670 files and 19,049,044,792 bytes (about 17.74 GiB), leaving approximately 11,823,665,152 bytes (about 11.0 GiB) free on C:. The 200,000-function / 10-million-instruction dense scale gate was therefore not attempted; its documented temporary-space preflight exceeds the available space. Stress tests remained disabled.

### Validation

- Command: build.bat all --test, with RECODE_SOURCE_ROOT set to the isolated temporary publication root, RECODE_BUILD_DIR set to build-psm-validation, RECODE_BUILD_SHORT_PATH=1, CMAKE_BUILD_PARALLEL_LEVEL=2, and CTEST_PARALLEL_LEVEL=1. Result: build succeeded and CTest passed 84/84 test executables, 0 failed, in 1,613.87 seconds.
- Selected timings from CTest: global_dfg_tests 4.19 seconds; class_recovery_tests 211.91 seconds; class_recovery_query_index_spill_tests 0.53 seconds; class_recovery_source_node_tests 0.12 seconds; class_recovery_loader_identity_tests 0.31 seconds; class_recovery_mermaid_validation 41.33 seconds; recode_project_tests 82.49 seconds; four Program Analysis RPC tests 8.98, 6.62, 8.87, and 16.33 seconds; architecture_end_to_end_tests 70.33 seconds; debugger tests 8.04 seconds.
- build-psm-validation/CMakeCache.txt confirms RECODE_ENABLE_STRESS_TESTS:BOOL=OFF and RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY.
- The prior statement that full backend/frontend acceptance remains outstanding is now narrowed: full backend CTest is green; frontend focused verification and the remaining plan gates are tracked separately.

### Performance and Process Reflection

- The full backend test suite was run once, serially. It passed; no test retry was needed. Build compilation used two jobs and took approximately four minutes; the combined command duration is an estimate because the shell wrapper reports the build and CTest output as one execution.
- CTest time was 1,613.87 seconds. The main duration contributors included class_recovery_tests (211.91 seconds), four RPC integration tests (about 50.80 seconds combined), project tests (82.49 seconds), and Mermaid report validation (41.33 seconds).
- The dense stress-scale gate was intentionally skipped due to the measured free-space preflight; running it would risk exhausting disk. No parallel agents or worktree conflicts were involved in this milestone.

### Final Outcome

- The complete registered backend suite passes with stress tests opt-in and disabled by default, under snapshot VERIFY mode.
- This does not by itself prove the complete integration plan: dense baseline memory behavior, all P11/P12 acceptance gates, frontend visualization verification, and remaining durability/performance evidence still need to be closed or explicitly documented as limitations.


## Frontend DFG/PSM Validation Addendum - 2026-11-17

### Execution Timeline

- The focused DFG/PSM viewer tests and Webview typecheck ran in parallel after building the shared contracts; both completed within 20 seconds.
- The complete Webview unit suite took 235.20 seconds inside Vitest (approximately 4 minutes wall-clock).
- The Webview production build took 6.17 seconds wall-clock.

### Implementation Details

- No frontend source was changed during this validation subphase. The existing Global DFG explorer and Program Semantics inspector were checked through their targeted test files, the full Webview unit suite, typechecking, and a production bundle.
- The paired multi-repository workspace was verified against its template and setup_multi_workspace.bat reported that both frontend and workspace are already initialized.

### Problems and Resolutions

- The complete Webview test command emitted no interim output while sequential test files ran; process inspection showed the Vitest process remained active. It completed successfully with no retries.
- The production build succeeded but Vite reported a 1,083.19 kB minified main JavaScript chunk over its 500 kB advisory threshold. This is a bundle-size warning, not a build failure; no baseline comparison was collected in this task.

### Validation

- pnpm build:contracts: passed.
- pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --no-file-parallelism tests/GlobalDfgViewer.test.tsx tests/ProgramSemanticsViewer.test.tsx: passed, 2 files / 15 tests, 16.40 seconds Vitest time.
- pnpm --filter @recode/webview typecheck: passed.
- pnpm --filter @recode/webview test: passed, 45 files / 485 tests, 235.20 seconds Vitest time.
- pnpm --filter @recode/webview build: passed; 2,392 modules transformed and production assets emitted.
- The frontend working tree had no source modifications. No extension development profile was launched because this validation subphase did not edit the frontend; consequently this is not a claim that a VS Code integrated session was manually exercised.

### Performance and Process Reflection

- The relevant frontend tests were run twice: once for the two DFG/PSM viewer test files, then as part of the complete serial Webview unit suite. Typecheck and production build each ran once.
- The complete serial suite used the repository's configured single worker. It took about four minutes, with 151.69 seconds reported in test bodies; this was a bounded regression check and passed.
- The first workspace inspection attempted src/, which does not exist in this repository layout; webview/src and webview/tests are the actual module paths. The corrected search found both viewers and their tests.
- No frontend edits, worktree conflicts, agent overlap, or project profile launches occurred in this subphase.

### Final Outcome

- The DFG and PSM views pass their focused tests, all Webview unit tests, TypeScript checking, and a production build.
- The build's existing main-chunk size warning is recorded for follow-up measurement; it was not part of the functional failure gates. Visual interaction beyond automated component tests was not manually checked.


## Report Correction - Frontend Worktree Audit - 2026-11-17

- The sentence in the preceding addendum claiming that the frontend working tree had no source modifications was inaccurate. The earlier status query filtered the nonexistent repository-root src/ directory. The paired frontend worktree contains the ongoing integration's uncommitted contracts, extension routing, GlobalDfgViewer, ProgramSemanticsViewer, and related tests. This validation subphase did not edit those source files.
- The paired frontend execution report records a successful dev:extension:analysis profile launch on 2026-11-14. The latest frontend source navigation work is dated 2026-11-16; this subphase validated that current source with the complete Webview suite, TypeScript checks, and production build, but did not relaunch the profile.
- git diff --check exited successfully for the unstaged working changes (Git printed line-ending normalization warnings). git diff --cached --check reported trailing whitespace already present in staged lines 3-7 of the integration plan. The staged index was left untouched.


## Extension-Host Boundary Validation Addendum - 2026-11-17

### Execution Timeline

- After correcting the frontend path audit, the full repository TypeScript check completed in 28.81 seconds.
- The extension-host suite completed in 52.18 seconds; its observability unit suite then completed in 0.97 seconds.

### Implementation Details

- No frontend source changes were made during this validation. This pass checked the existing shared RPC contracts and validation, extension-host routing, and the latest Webview components together.

### Problems and Resolutions

- The extension test command produced verbose output and exceeded the 30-second initial wait, then completed successfully without retry. No test failure or code issue occurred.

### Validation

- pnpm typecheck: passed contracts, Webview, and extension TypeScript checks.
- pnpm --filter recode-vscode test: passed 269 extension-host tests and 21 observability tests; the extension-host command reported 52.18 seconds and observability 0.97 seconds.
- Combined with the preceding addendum, the paired frontend now passes all 485 Webview unit tests, typechecks all three TypeScript projects, and builds the Webview production bundle.

### Performance and Process Reflection

- The full typecheck ran once. Extension-host tests ran once and required one bounded wait after the initial 30-second command window. No retry was needed.
- No UI automation was used. The analysis profile had a prior successful launch recorded in the paired frontend report; this subphase did not change frontend source.

### Final Outcome

- The frontend contracts, extension-host boundary, DFG/PSM viewer tests, and Webview production compilation are all green in the current paired worktree.


## Validation Tooling Notes - 2026-11-17

- One initial frontend file inventory used repository-root src/ and failed because this checkout keeps sources under webview/src and extension/src. The corrected search found the DFG/PSM components and tests.
- An auxiliary RPC build-registration inspection used runtime/rpc/CMakeLists.txt, which does not exist; the relevant registration is in the test-specific CMake file already recorded in the earlier RPC addendum.
- A broad PowerShell search used wildcard path arguments that PowerShell passed as literal invalid paths. The narrowed searches against existing directories completed; these were inspection-command errors, not code or test failures.
- An initial attempt to append this report constructed JavaScript with an unescaped Markdown backtick and stopped before invoking a shell command. The append was retried with ASCII base64 transport and succeeded.
- git diff --cached --check returned exit code 1 because of staged trailing spaces in the already staged integration-plan file. The staged index was not changed. git diff --check for the working tree itself returned 0.
- The analysis-profile launch was not repeated: it rebuilds through the paired backend selection, can target the main checkout when no paired build directory exists, and the machine had nearly zero available physical memory. A successful earlier profile launch is recorded in the paired frontend report; current UI source compiled and passed the current unit/type/build checks.


## Analysis Extension Profile Follow-up - 2026-11-17

### Execution Timeline

- After the paired backend executable and process ownership were confirmed, the analysis profile was run from the worker worktree with CMAKE_BUILD_PARALLEL_LEVEL=1. The complete command took approximately 8 minutes 51 seconds, estimated by summing its bounded wait intervals.
- The build compiled the paired RPC backend through its 455-step graph, packaged the extension, prepared the ready-mode fixture, and launched the isolated VS Code Extension Development Host.

### Implementation Details

- Command: CMAKE_BUILD_PARALLEL_LEVEL=1 pnpm run dev:extension:analysis from the paired frontend worktree.
- The profile selected C:\RE\wt\worker-20261113-new\re\build\recode-backend.exe; active backend processes in other checkouts were left untouched. It prepared a temporary ready workspace for the existing test_analyzers_integration fixture.
- The profile printed Started VS Code Extension Development Host for the paired frontend checkout (ready) and exited successfully. No computer-use or UI automation was used.
- The earlier note in this report saying the profile would not be repeated is superseded by this successful isolated launch.

### Problems and Resolutions

- The initial post-launch artifact inspection mistyped the temporary workspace prefix (recode-real-ready instead of re-real-ready), so that read-only query found no path. The corrected path exists and contains the prepared .recode project marker and ready-mode files. No workspace data was changed by the failed query.

### Validation

- pnpm run dev:extension:analysis: passed, including frontend compilation, native RPC backend build, extension packaging, and ready-mode host launch.
- Vite repeated its advisory that the minified main Webview chunk exceeds 500 kB; the production build still succeeded.
- The paired backend build directory contains 7,682 files totaling 11,057,956,441 bytes. C: had 11,642,621,952 bytes (10.84 GiB) free after launch/build.

### Performance and Process Reflection

- The integrated build/launch ran once. Serial worker configuration avoided the module-ordering failure observed in an earlier parallel attempt. The large initial paired build took about 8 minutes 51 seconds; this cost was paid once for a coherent source state and launch.
- One incorrect temporary-path inspection took under one second and was corrected immediately. No active backend process was stopped or replaced.

### Final Outcome

- The current paired DFG/PSM Webview and extension-host changes have been compiled and launched in an isolated ready-mode Extension Development Host.
- This completes the frontend profile-launch check; the independent P2 dense-memory, production-scale, and remaining durability/latency acceptance gates remain open as documented elsewhere in this report.


## Shared Graph Canvas Completion - 2026-11-17

### Execution Timeline

- 2026-11-17 02:13-02:26 UTC (approx.): audited the remaining Phase 7 viewer requirement, moved both High P-code and Global DFG traversal onto the same typed SVG canvas, added tests for camera behavior and traversal arrow direction, and launched the paired analysis profile.
- Focused validation first exposed duplicate node identity wrappers and a Global DFG label regression. The canvas now gives its generic wrapper a separate identity attribute, while the High P-code semantic node keeps the original data-node-id contract. Global DFG keeps full visible labels and uses SVG text sizing to fit them.

### Implementation Details

- The paired frontend now has a graph-agnostic GraphCanvas with a typed node/edge adapter, a shared view model, stable selection, controlled or local camera state, cursor-centered zoom, and background panning. See [GraphCanvas.tsx](../../re-vscode/webview/src/components/GraphCanvas.tsx) and [graphCanvas.ts](../../re-vscode/webview/src/lib/graphCanvas.ts).
- [DfgViewer.tsx](../../re-vscode/webview/src/components/DfgViewer.tsx) adapts the native High P-code layout while retaining node dragging, edge rerouting, selection, filtering, expansion, and the established SVG test identities. [GlobalDfgViewer.tsx](../../re-vscode/webview/src/components/GlobalDfgViewer.tsx) adapts traversal nodes/edges, keeps keyboard retracing, and reverses displayed edge direction for backward traversals.
- Added component and camera tests in [GraphCanvas.test.tsx](../../re-vscode/webview/tests/GraphCanvas.test.tsx) and [graphCanvas.test.ts](../../re-vscode/webview/tests/graphCanvas.test.ts). Extended Global DFG integration coverage to assert that backward arrows point from destination to producer and forward arrows point from producer to consumer. Updated the Webview README and marked the three Phase 7 items complete in the integration plan.
- The lint pass also caught assignments to three React refs during GlobalDfgViewer render. They now update in an effect, preserving cleanup behavior without mutating refs while rendering.

### Problems and Resolutions

- The first typecheck caught a missing JSX close after replacing the Global DFG SVG. Added the missing conditional close; the next typecheck passed.
- The first focused test run failed 14 assertions because the generic canvas duplicated data-node-id and displaced existing High P-code selectors. Replaced that generic attribute with data-graph-canvas-node-id, preserving local node attributes and restoring the prior drag target. The same run found the full Global DFG label had been shortened; the renderer now preserves the full label.
- A later lint check reported render-time ref writes in GraphCanvas and GlobalDfgViewer, plus one import-order issue. Moved ref synchronization into a layout/passive effect and ordered imports. Final targeted lint passed.
- One intermediate Global DFG test run found a stale fullLabel reference after the label change. Replaced it with the adapter's current label. The final focused suite passed.
- An append-only report update was used because the existing long execution report contains a pre-existing invalid UTF-8 byte that prevents normal patch decoding; the report's existing bytes were preserved. The first encoding helper attempt assumed TextEncoder was available in the orchestration isolate; that helper failed before running a shell command and was replaced by an ASCII-only Base64 encoder.

### Validation

- pnpm typecheck: passed for contracts, Webview, and extension (13.33 seconds on the final run).
- pnpm exec eslint webview/src/components/GraphCanvas.tsx webview/src/components/DfgViewer.tsx webview/src/components/GlobalDfgViewer.tsx webview/src/lib/graphCanvas.ts webview/tests/GraphCanvas.test.tsx webview/tests/graphCanvas.test.ts webview/tests/GlobalDfgViewer.test.tsx: passed (9.05 seconds).
- pnpm --filter @recode/webview exec vitest run --coverage=false --pool=forks --maxWorkers=1 --no-file-parallelism tests/GraphCanvas.test.tsx tests/graphCanvas.test.ts tests/GlobalDfgViewer.test.tsx tests/ui.test.tsx: passed, 4 files / 50 tests, 40.67 seconds. This covers all High P-code UI interaction tests, Global DFG traversal UI tests, the new shared-canvas tests, and forward/backward route orientation.
- pnpm --filter @recode/webview build: passed, 2,394 modules transformed. Vite retained the existing advisory that the main chunk is about 1.09 MB after minification.
- CMAKE_BUILD_PARALLEL_LEVEL=1 pnpm run dev:extension:analysis: passed in 16.08 seconds. It reused the unchanged paired native backend build, rebuilt/package-compiled the frontend and extension, and launched a ready-mode Extension Development Host for this worktree.
- git diff --check: passed. No files were staged or committed.
- Previous milestones remain valid: the registered backend CTest suite passed 84/84 and the full prior Webview suite passed 485/485 before this localized shared-canvas refactor. The current focused suite reran every affected High P-code and Global DFG viewer test.

### Performance and Process Reflection

- This continuation took approximately 13 minutes wall-clock (estimated from the first focused test at about 02:15 UTC through the profile launch before 02:26 UTC). Investigation and code editing took about 6 minutes; focused test executions took about 2 minutes cumulatively including two failed intermediate runs; typecheck/lint/build took about 30 seconds; the integrated profile reused the backend and took 16.08 seconds. The rest was inspection, diagnosis, formatting, and report updates.
- The focused viewer suite ran five times while fixing failures; only the final 50-test pass is acceptance evidence. Typecheck ran four times (one parse failure, then three passes); the final root typecheck passed. Targeted ESLint ran twice (one report of actionable errors, then passed). Production build and integrated profile each ran once after the final source state.
- Parallel testing/typechecking/linting avoided serial idle time and completed within one bounded tool session. No worktree conflict, rebase, agent overlap, stage operation, or commit occurred.

### Final Outcome

- Phase 7's shared-canvas, Global DFG traversal, and PSM inspector checkboxes are now reflected as complete in the integration plan; High P-code tests, viewer tests, typecheck, lint, production build, and analysis-profile launch are green.
- Overall integration is still incomplete. The plan's P2 whole-build memory gate, remaining P11/P12 semantic and 200k-scale validation, SQL latency certification, physical disk-full behavior, additional publication-boundary crash tests, and persistent user-seeded semantic-tag overlays remain open. Available host memory fell to about 3.42 GiB after the profile launch; the previously estimated dense-run requirement is around 24 GiB commit, so this host cannot safely provide the requested dense-scale evidence now.


## Final Webview Regression Gate - 2026-11-17

### Execution Timeline

- 2026-11-17 02:26-02:34 UTC: ran the complete current Webview test suite after the shared-canvas and traversal-direction changes.

### Implementation Details

- No production code changed after the shared-canvas completion addendum. This run validates that the new adapter/camera tests coexist with the entire frontend suite.

### Problems and Resolutions

- Vitest produced no per-file output while running in serial mode; it completed normally without retries or failures.

### Validation

- Command: pnpm --filter @recode/webview test.
- Result: 47 test files and 489 tests passed; Vitest duration 260.35 seconds. This supersedes the previous 485-test whole-Webview result for the current frontend source.
- The focused High P-code/Global DFG suite remains 4 files / 50 tests passing. Full root typecheck, targeted ESLint, production build, and analysis-profile launch passed in the immediately preceding source state.

### Performance and Process Reflection

- The full current Webview suite ran once and took 260.35 seconds (160.86 seconds of test execution, with remaining time in setup/import/environment and transform). Including this final regression gate, the shared-canvas continuation took about 21 minutes wall-clock from first investigation through full-suite completion; the earlier 13-minute estimate ended at the profile launch and is superseded for total elapsed time.
- No retry, fixture setup, build output regeneration, worktree conflict, staging, or commit was needed for this run.

### Final Outcome

- Phase 7 frontend validation now includes all 489 current Webview tests.
- The overall integration remains active: P2 whole-build memory, remaining P11/P12 semantic and 200k-scale evidence, SQL latency certification, physical disk-full behavior, additional publication-boundary crash cases, and persistent user-seeded semantic-tag overlays remain open.

## PSM Query-Index Memory Cancellation Follow-up — 2026-11-17

### Execution Timeline

- 2026-11-17 02:34–02:53 UTC (approximately): inspected the remaining P2 memory gate, the runtime process-memory sampler, Class Recovery cancellation checkpoints, and PSM query-index materialization.
- Added sampled-memory cancellation checks to the staged PSM query-index writer at the start of materialization, every bounded 256-row batch across its large table families, nested node-view/proof work, and immediately before sealing.
- Rebuilt and ran the focused project test after the edit and again after a final line-wrap adjustment.

### Implementation Details

- In [runtime/project/project_session.cppm](../runtime/project/project_session.cppm), a shared cooperative predicate now combines task cancellation with the existing process-memory budget state. The PSM index callback consults it before opening its staging index, while projecting function identities, groups, node views, relations, contexts, semantic proofs, frontiers, fields, dispatch evidence, and tags.
- If the sampled memory budget is exceeded, the callback returns a typed cancellation result before the index can be sealed. The existing task handler distinguishes this from user cancellation: it releases the process build slot and yields the durable PSM stage for retry, preserving the previously published bundle. Ordinary stop requests still cancel the task.
- Updated [runtime/program_analysis/README.md](../runtime/program_analysis/README.md) and the P2 notes in [the integration plan](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md). P2 remains open: detached semantic work is still corpus-proportional, the memory guard is sampled/cooperative, and dense whole-process evidence is absent.

### Problems and Resolutions

- A direct CMake build of recode_project_tests failed because the build directory has BUILD_TESTING=0 and therefore has no such target. The test-enabled build directory was selected instead.
- A direct CMake build against that directory then failed before project compilation because MSVC was launched without its Developer Command Prompt environment and could not find the standard header algorithm. Re-running through the repository build.bat initialized MSVC correctly; this was an environment invocation issue, not a source failure.
- The current host had about 3.33 GiB free physical memory, below the configured 4 GiB PSM reserve. The long PSM publication lifecycle test was not run because the admission gate would defer the attempt on this host; no user processes were stopped to manufacture headroom.

### Validation

- Direct CMake target discovery: failed as expected for the non-test build directory, in under one second.
- Direct CMake build of the project test target: failed during dependency scanning because the MSVC standard include environment was absent, in under one second.
- Command run twice: CMAKE_BUILD_PARALLEL_LEVEL=1 with RECODE_BUILD_DIR=build-psm-validation, then build.bat project --gtest_filter=ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration --test. Both builds succeeded; the filtered registered test passed once per run (19.13 seconds and 18.89 seconds respectively). The final run compiled the changed project session and linked recode_project_tests.
- Command run twice against the rebuilt executable: recode_project_tests.exe --gtest_filter=ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.* --gtest_fail_if_no_test_selected. Both runs passed all 6 tests (approximately 35–36 ms), including threshold, host-reserve, sampling, and runtime projection-budget cases.
- git diff --check passed for the edited project-session source, module README, and plan. Git emitted only its expected LF-to-CRLF notice for the plan file.
- Full backend CTest, the PSM lifecycle test, 200k dense-scale test, and P12 memory/latency audit were not run in this continuation.

### Performance and Process Reflection

- Total wall time was approximately 19 minutes, estimated from the first inspection around 02:34 UTC through final validation around 02:53 UTC. Investigation and code review took about 10 minutes, editing and documentation about 4 minutes, and two incremental project builds consumed about 2 minutes 15 seconds wall time including tool setup; focused test execution consumed under 40 seconds. The remainder was targeted inspection and report updates.
- The relevant project-session target was rebuilt twice because the source changed after the first successful compile. Both runs were single-job and focused; no full build was repeated. The process-memory unit suite ran twice to verify the final executable state.
- Two initial build commands failed for configuration/environment reasons described above and were not retried in the same configuration. No files were staged or committed, and no worktree conflict or duplicated parallel work occurred.

### Final Outcome

- The PSM query-index materialization stage now cooperates with the existing sampled memory admission gate and will not seal its index after a detected breach.
- This is a targeted P2 improvement, not P2 completion. Corpus-wide detached state, allocator-level enforcement, dense-scale memory bounds, and the remaining integration-plan phases still require implementation and validation.
## Prepublication Cancellation Regression Test — 2026-11-17

### Execution Timeline

- 2026-11-17 02:53–03:03 UTC (approximately): added deterministic coverage for the cancellation contract at the PSM snapshot publication boundary, compiled the affected Class Recovery test module, and ran the exact test directly.

### Implementation Details

- Added ClassRecoverySnapshotPublication.CancelledPrepublicationObserverDoesNotPublishSnapshot to [class_recovery_snapshot_codec_tests.cppm](../services/class-recovery/tests/class_recovery_snapshot_codec_tests.cppm). It returns a cancellation error from the prepublication observer, then verifies the snapshot store has no visible generation and the streaming snapshot writer did not run.
- Updated [the Class Recovery test README](../services/class-recovery/tests/README.md) to document the new contract test.

### Problems and Resolutions

- None. The new test compiled and passed on its first run.

### Validation

- build.bat class_recovery --gtest_filter=ClassRecoverySnapshotPublication.CancelledPrepublicationObserverDoesNotPublishSnapshot --test passed. It built the changed test module and ran the selected case through CTest.
- Direct verification command: build-psm-validation/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotPublication.CancelledPrepublicationObserverDoesNotPublishSnapshot --gtest_fail_if_no_test_selected. Result: 1/1 passed in 12 ms.
- git diff --check passed for the added test and README.

### Performance and Process Reflection

- This follow-up added about 10 minutes to the active turn after the earlier P2 changes; editing took roughly 4 minutes, and the focused build plus test completed in under 10 seconds. The direct confirmation ran in under one second.
- No broad suite was rerun because this test exercises one callback cancellation boundary; the existing project-session target and memory-sampler tests were already rebuilt and passed immediately before this follow-up.

### Final Outcome

- Cancellation in the runtime's prepublication index observer now has a deterministic service-level test proving that it cannot publish the PSM snapshot.
- The total active-turn wall time is now approximately 29 minutes from the first inspection. P2 and the overall integration plan remain incomplete.
- Additional final verification: ClassRecoverySnapshotPublication.* ran both the normal build-and-publish round trip and the cancellation case directly; 2/2 passed in 82 ms.
- Documentation synchronization after the focused test: the high-level [Project Runtime README](../runtime/project/README.md) now describes the sampled-memory checkpoint and its cooperative limitation. A subsequent git diff --check passed for all edited C++ sources, READMEs, and the plan.
## Canonical DFG Schema Identity Follow-up — 2026-11-17

### Execution Timeline

- 2026-11-17 03:09-03:23 UTC (approximately): resumed the active runtime-integration goal, reviewed the remaining plan gates and current durable source identity, and identified a duplicated graph-body schema epoch.
- Added one canonical GlobalDfgLocalGraph schema constant and bound the runtime profile fingerprint default to it.
- Added focused dependency coverage and updated the integration plan without marking Phase 1 complete.

### Implementation Details

- [core/contracts/global_dfg.cppm](../core/contracts/global_dfg.cppm) now exports global_dfg_local_graph_schema_version; GlobalDfgLocalGraph::schema_version uses that constant.
- [runtime/program_analysis/source_identity.cppm](../runtime/program_analysis/source_identity.cppm) now imports the Global DFG contract and uses its schema epoch as the DFG source-profile default. This prevents the persisted-body compatibility fence from silently drifting away from the graph contract.
- [runtime/program_analysis/tests/source_identity_tests.cppm](../runtime/program_analysis/tests/source_identity_tests.cppm) now verifies that artifact format, architecture hint, Sleigh language, compiler specification, artifact digest, algorithm epoch, graph-body schema, and source-provider schema each change the fingerprint.
- [todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) records the narrow progress while keeping the rest of Phase 1 unchecked.

### Problems and Resolutions

- No source or test failure occurred. Changing a widely imported C++ module contract triggered a broad single-worker dependency rebuild; the build completed successfully. Existing analyzer C4251 warnings appeared during that rebuild and were unrelated to the edited modules.
- The repo's existing report contains a historical invalid UTF-8 byte, so this addendum was appended through .NET File.AppendAllText with UTF-8 encoding rather than rewriting the report.

### Validation

- Command run once: $env:RECODE_BUILD_DIR='C:\RE\wt\worker-20261113-new\re\build-psm-validation'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --gtest_filter=GlobalDfgSourceIdentity.* --test. Result: successful build; CTest target passed. The dependency rebuild took approximately 7 minutes 8 seconds; the focused CTest invocation reported 0.40 seconds total.
- Command run once after the build: build-psm-validation/runtime/project/tests/recode_project_tests.exe --gtest_filter=GlobalDfgSourceIdentity.* --gtest_fail_if_no_test_selected. Result: 5/5 tests passed in approximately 1 ms.
- git diff --check -- core/contracts/global_dfg.cppm runtime/program_analysis/source_identity.cppm runtime/program_analysis/tests/source_identity_tests.cppm todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md passed. Git printed only its expected LF-to-CRLF notice for the plan file.
- Full backend/frontend suites and release-scale stress gates were not run in this continuation.

### Performance and Process Reflection

- This continuation took approximately 14 minutes wall-clock. Investigation and source review took about 5 minutes; edits and plan updates took about 2 minutes; the broad one-worker dependency rebuild took about 7 minutes 8 seconds; focused test execution and final diff checks took under 1 second.
- The rebuild was run once because the canonical schema contract change invalidated dependents. Single-worker compilation avoided increasing peak build memory. One filtered CTest run and one direct test run were used; no retries, worktree conflicts, or duplicate work occurred.
- A more local identity implementation could have reduced rebuild cost, but would have retained the duplicated schema-version drift risk.

### Final Outcome

- Graph-body reuse now shares the canonical Global DFG schema epoch with the graph contract, and tests fence every declared source-profile dependency.
- This is a narrow Phase 1 improvement only. Complete source-manifest pinning/freshness behavior, P2 whole-build memory, P11/P12 scale evidence, persistence and RPC acceptance gates remain open. No files were staged or committed.
## PSM Publication SQLITE_FULL Fault Case — 2026-11-17

### Execution Timeline

- 2026-11-17 03:23-03:27 UTC: inspected existing catalog publication-failure coverage and added a deterministic SQLite page-limit case at the active PSM bundle swap boundary.
- Rebuilt the affected project-test module and ran the new case through CTest and directly.

### Implementation Details

- [runtime/program_analysis/tests/analysis_catalog_tests.cppm](../runtime/program_analysis/tests/analysis_catalog_tests.cppm) now adds SqliteFullDuringPsmBundlePublicationPreservesLastGoodAndAllowsRetry. A trigger inserts an 8 MiB zeroblob during active-bundle replacement while SQLite is limited to one additional page, forcing SQLITE_FULL inside the publication transaction.
- The regression verifies the catalog reports the bundle-publication stage, the partially inserted PSM generation row rolls back, the last-good active PSM/bundle remain readable, and the exact fenced generation publishes successfully after capacity is restored.
- [runtime/program_analysis/tests/README.md](../runtime/program_analysis/tests/README.md) and [the runtime integration plan](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) now document this coverage. Phase 5 remains open because actual filesystem exhaustion and other retirement/crash combinations are not certified.

### Problems and Resolutions

- No implementation or test failure occurred. The page-ceiling injection produced the intended SQLite full error on the first run.
- The test writes only a bounded 8 MiB temporary BLOB in a disposable test database; the database is removed by the existing fixture owner.

### Validation

- Command run once: $env:RECODE_BUILD_DIR='C:\RE\wt\worker-20261113-new\re\build-psm-validation'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --gtest_filter=ProgramAnalysisCatalog.SqliteFullDuringPsmBundlePublicationPreservesLastGoodAndAllowsRetry --test. Result: incremental build succeeded; CTest passed. Total command time 10.55 seconds; CTest reported 0.38 seconds.
- Command run once: build-psm-validation/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.SqliteFullDuringPsmBundlePublicationPreservesLastGoodAndAllowsRetry --gtest_fail_if_no_test_selected. Result: 1/1 passed in 291 ms.
- git diff --check passed for the new test, test README, plan, and execution report. Git printed only the existing line-ending notice for the plan.

### Performance and Process Reflection

- This follow-up took about 4 minutes wall-clock. Inspection and implementation took around 3 minutes; the focused incremental build and test took 10.55 seconds; direct test and diff checks took under one second.
- The project target was rebuilt once after the preceding full dependency rebuild. The exact test was run once through CTest and once directly to confirm the filter selected one test. No retry, worktree conflict, or staging/commit occurred.

### Final Outcome

- Catalog publication now has deterministic coverage for SQLITE_FULL during the atomic PSM bundle swap, including last-good preservation and retry.
- Physical filesystem ENOSPC, SQLFULL during retirement/reclamation, the remaining Phase 5 fault matrix, and the broader runtime plan remain open.
### Final focused regression after catalog fault-injection addition

- 2026-11-17 03:27 UTC: ran build-psm-validation/runtime/project/tests/recode_project_tests.exe --gtest_filter='ProgramAnalysisCatalog.*:GlobalDfgSourceIdentity.*' --gtest_fail_if_no_test_selected.
- Result: all 16 tests passed (11 catalog tests and 5 source-identity tests) in 3.85 seconds.
- This remains a focused suite; it does not replace the full backend, frontend, stress, or release-scale gates.
### Phase 6 implementation status reconciliation — 2026-11-17 03:39 UTC

#### Task Statement
Reconcile the runtime integration plan's RPC/backend milestone with the implementation and test evidence already present in this worktree, and keep the documented remaining performance acceptance gate explicit.

#### Execution Timeline
- 2026-11-17 03:34-03:39 UTC: inspected the plan's Phase 6 checklist, RPC API contract, catalog query-plan tests, PSM/DFG RPC integration tests, and project lifecycle tests.
- 2026-11-17 03:39 UTC: marked the three Phase 6 implementation bullets complete and added an evidence note that leaves the latency gate open.
- Ran `git diff --check -- todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`; it passed with only the repository's existing LF-to-CRLF notice.

#### Implementation Details
- Updated [the runtime integration plan](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) to reflect the existing typed, bounded RPC surface and its test coverage.
- The evidence references `runtime/rpc/API.md`, `runtime/program_analysis/tests/analysis_catalog_tests.cppm`, `runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm`, and `runtime/project/tests/project_tests.cppm`. These cover generation-bound keyset reads, bounded transparent traversal, PSM proof/relation/query projections, indexed SQL query plans, reopen, status, PSM-only reuse, and source-change coalescing.
- Kept Phase 6's final gate open because representative cold/warm latency percentiles and large-binary deadline behavior have not been measured.

#### Problems and Resolutions
- The plan still labeled implementation work complete in source and integration tests as pending. Reconciled those checklist items while preserving unvalidated latency and scale requirements as open gates.
- No code, test, generated artifact, or product behavior changed in this follow-up.

#### Validation
- `git diff --check -- todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` — passed; Git emitted only the configured line-ending notice.
- Source/test evidence inspection only. No tests were run because this follow-up changed milestone tracking text only.

#### Performance and Process Reflection
- About 6 minutes wall-clock, almost entirely source/test evidence inspection; the plan edit and diff check took under a minute.
- No build, test run, retry, worktree conflict, staging, or commit occurred.
- An earlier combined search produced truncated output; it was replaced with narrow queries against the specific API and test files.

#### Final Outcome
- Phase 6's implementation sub-items now match current code and focused test coverage.
- Phase 6 latency certification, P2 whole-build memory, P11/P12 scale gates, and other unchecked plan phases remain open. The overall integration goal remains active.
### P2 stage-attributed memory sampling — 2026-11-17 03:46 UTC

#### Task Statement
Improve diagnosis of the open P2 whole-program PSM memory risk by attributing sampled private-memory growth to bounded build phases, while preserving the existing cooperative admission policy and explicitly avoiding any claim that sampled measurements are a hard allocation cap.

#### Execution Timeline
- 2026-11-17 03:39-03:42 UTC: added stable sampler phase categories and wired boundaries around source-manifest capture, semantic build/snapshot, query-index materialization, and bundle publication.
- 2026-11-17 03:42 UTC: the first test patch did not apply because its context differed from the file; inspected the focused test block and reapplied the change successfully.
- 2026-11-17 03:43-03:44 UTC: built the project target and ran the focused CTest case. The command took about 56 seconds total across the initial 30-second wait and completion.
- 2026-11-17 03:44 UTC: ran all six `ProgramAnalysisProcessMemoryBudget.*` and `ProgramAnalysisProcessMemorySampler.*` tests directly; all passed. `git diff --check` passed for the changed implementation/docs.

#### Implementation Details
- [process_memory_sampler.cppm](../runtime/program_analysis/process_memory_sampler.cppm) now tracks per-stage sampled private-growth peaks in a fixed-size array and publishes bounded attributes for admission, source manifest, semantic build/snapshot, query index, and bundle publication. Stage transitions take synchronous samples on both sides.
- [project_session.cppm](../runtime/project/project_session.cppm) marks the query-index callback separately and returns attribution to the outer build/snapshot phase before compact snapshot streaming resumes.
- [process_memory_sampler_tests.cppm](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm), the program-analysis README, test README, and integration plan document and assert the phase metrics.
- This is observability for the P2 investigation. It does not bound detached solver allocations, remove corpus-proportional state, or turn sampling into allocator enforcement.

#### Problems and Resolutions
- An initial patch used an incorrect expected test context and was rejected without changing files. A narrow source read located the correct insertion point; the test was then updated.
- No compiler or test failures occurred. The full PSM lifecycle suite was not run in this follow-up; host memory available at the time was about 1.7 GiB, below the runtime's configured 4 GiB reserve, so a real PSM build would intentionally yield for headroom rather than validate publication.

#### Validation
- Once: `$env:RECODE_BUILD_DIR='C:\RE\wt\worker-20261113-new\re\build-psm-validation'; $env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat project --gtest_filter=ProgramAnalysisProcessMemorySampler.RecordsProcessWidePsmStageCountersOnTheOwningSpan --test` — build succeeded; CTest passed 1/1.
- Once: `build-psm-validation\runtime\project\tests\recode_project_tests.exe --gtest_filter='ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*' --gtest_fail_if_no_test_selected` — 6/6 passed in 34 ms.
- `git diff --check` passed for sampler, project-session wiring, docs, and plan. Git emitted only the plan's LF-to-CRLF notice.
- The project-session and sampler modules were compiled; no full PSM task, full Global DFG/PSM suite, or optional stress suite was run in this follow-up.

#### Performance and Process Reflection
- About 7 minutes wall-clock including inspection, implementation, the focused incremental build, and direct regression execution. The build/test command took about 56 seconds; direct tests took 34 ms; documentation/diff checks were under one second.
- One focused build was run, with one CTest selection; six related unit tests were run directly once. No retry, parallel-worktree conflict, staging, or commit occurred.
- The failed patch-context attempt cost under a minute and was corrected by reading the exact source block before retrying.
- No further build was run after documentation-only updates.

#### Final Outcome
- The PSM build span now identifies which coarse phase had the largest sampled private-growth observation. Existing admission, cancellation, task-yield, and publication semantics are unchanged.
- P2 remains open pending measured dense whole-program runs and a bounded/spillable solver working set. The overall runtime-integration goal remains active.
#### Validation correction — 2026-11-17 03:50 UTC
- Added a deterministic `ProcessPsmMemoryStagePeaks` high-water unit test after reviewing that the original sampler-only test asserted attribute presence but not monotonic max behavior. The final sampler filter is therefore 7 tests, not the earlier 6-test count.
- Whole-file clang-format reordered the Windows headers to put `psapi.h` before `windows.h`; a subsequent build failed at `psapi.h` with Windows SDK macro/type errors (about 3 seconds). Restored the required dependency order and protected those include directives with a narrow clang-format-off region. The focused build then succeeded and all 7 memory-budget/sampler tests passed.
- A whole-file formatting dry-run against the already-existing `project_session.cppm` also reported pre-existing formatting violations across that large module. Only the changed runtime region was formatted and checked; the two new sampler files pass full clang-format checks.
- Final validation commands: `clang-format --dry-run --Werror runtime/program_analysis/process_memory_sampler.cppm runtime/program_analysis/tests/process_memory_sampler_tests.cppm`; `clang-format --dry-run --Werror --lines=7397:7397 --lines=7503:7503 --lines=7588:7588 --lines=8761:8771 runtime/project/project_session.cppm`; focused `build.bat project` for the two memory test suites; and the direct test binary filter `ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*`. Results: formatting checks passed for changed code, build succeeded, and 7/7 tests passed.
### P2 internal stage attribution continuation — 2026-11-17 04:02 UTC

#### Task Statement
Extend the P2 memory investigation so sampled whole-process private-memory peaks identify the internal Class Recovery phase that owned each observation. Keep callbacks diagnostic-only, non-throwing from the solver's perspective, and do not present sampled attribution as an allocation cap.

#### Execution Timeline
- 2026-11-17 03:52-03:56 UTC: added stable stage notifications in Class Recovery and mapped them to the runtime process-memory sampler.
- 2026-11-17 03:56-03:58 UTC: expanded the sampler's fixed-size stage set and extended the existing residency regression to capture stage callbacks.
- 2026-11-17 03:58-04:00 UTC: formatting checks found wrapped-array and test-block style issues; formatted only those touched ranges. A broad format range through the existing global-memory-transfer implementation also reported existing formatting violations in that large block; left the unrelated body untouched and verified the callback/helper ranges separately.
- 2026-11-17 04:00-04:02 UTC: ran focused prebuilt test binaries and `git diff --check`. A source rebuild was skipped because C: had only about 0.20 GiB free. A cleanup attempt for generated `.ilk` files under the task's validation build directory was rejected by the command policy before execution.

#### Implementation Details
- Added `ClassRecoveryBuildPolicy::on_stage` as an optional best-effort observer. `notify_build_stage` catches observer exceptions, so telemetry callbacks cannot alter semantic results or publication decisions.
- `ProgramSemanticAnalyzer::build` now reports the inventory, graph handoff, global-memory transfer, current-memory state/type transfer, interprocedural memory/type transfer, use-observation, and graph-projection-release phases. Snapshot streaming reports snapshot encoding.
- Runtime maps those events to `ProcessPsmMemoryStage`; phase transitions take immediate samples on both sides. The fixed-size sampler additionally separates admission, source manifest, query-index creation, snapshot encoding, and bundle publication.
- The residency test captures the stage callback; the runtime README and integration plan describe the diagnostic boundary and keep P2 open. See [class_recovery.cppm](../core/contracts/class_recovery.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [process_memory_sampler.cppm](../runtime/program_analysis/process_memory_sampler.cppm), [project_session.cppm](../runtime/project/project_session.cppm), and [RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md).

#### Problems and Resolutions
- The first formatting check found the expanded stage-name initializer and new test loop needed wrapping. Applied range-only formatting; sampler source/tests, the contract field, project-session mapping, test block, and the modified service callback helper ranges now pass clang-format checks.
- A format check spanning the global-memory-transfer implementation reported many violations throughout that large existing block, not just the one stage notification. Avoided a mass reformat; the broader region remains an existing style limitation.
- The source was not rebuilt after adding `on_stage`: available C: space is about 0.20 GiB. The validation build has large generated intermediate/link files, but automatic command review rejected the attempted targeted `.ilk` cleanup without a more specific reason. No cleanup or build ran as a result; this is an environment/tooling limitation, not a test failure.

#### Validation
- Passed: `clang-format --dry-run --Werror runtime/program_analysis/process_memory_sampler.cppm`.
- Passed: `clang-format --dry-run --Werror runtime/program_analysis/tests/process_memory_sampler_tests.cppm`.
- Passed: range-only clang-format checks for `core/contracts/class_recovery.cppm`, `runtime/project/project_session.cppm`, the modified Class Recovery callback helpers, and the changed residency-test block. The broader range across the existing global-memory-transfer body reports pre-existing formatting violations and was not reformatted.
- Passed: `git diff --check` on the affected implementation, test, README, and integration-plan files; Git emitted line-ending notices only.
- Ran the already-built `recode_project_tests.exe` filter `ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*`: 7/7 passed in 40 ms. This binary predates the `ClassRecoveryBuildPolicy::on_stage` source edit, so it validates the sampler behavior from the previous checkpoint, not the new callback wiring.
- Ran the already-built `class_recovery_tests.exe` filter `ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy`: 1/1 passed in 14 ms. This binary also predates the new callback assertion and does not validate the just-edited source.
- No rebuild or source-current test run was possible with the available disk headroom. No full suite or optional stress suite was run.

#### Performance and Process Reflection
- This continuation took about 10 minutes wall-clock. Source inspection and editing took about 4 minutes; formatting, resource checks, and report updates took about 3 minutes; direct tests took under 1 second. No build was run.
- Six format checks were run initially; sampler/test formatting issues were corrected and the final focused checks passed. One broad service-format check was intentionally narrowed after it exposed unrelated violations across the existing large transfer block.
- Two prebuilt focused test filters were each run once and passed. Their binaries predate this continuation's callback edits, so their coverage is limited as documented above.
- The validation build cleanup command was rejected before executing and took under one second. No parallel worktree conflict, staging, or commit occurred.
- A similar resource investigation should check free disk before opening a build, then use an explicitly approved generated-output cleanup or a build volume with adequate headroom before source-current validation.

#### Final Outcome
- Internal PSM build phases now have stable callbacks and runtime memory attribution, with deterministic callback coverage in source tests. This improves diagnosis but does not provide allocator-level accounting or close P2's corpus-proportional residency issue.
- The current callback changes still need a successful source rebuild and focused test run. P2, large-scale gates, and overall integration acceptance remain open.
### Source-current P2 callback validation — 2026-11-17 04:26 UTC

#### Execution Timeline
- 2026-11-17 04:03 UTC: a direct `cmake -S . -B build-psm-validation -DRECODE_DISABLE_PDB=ON` reconfigure failed after about 6.5 seconds because it ran outside the MSVC developer environment and the compiler probe could not link `kernel32.lib`. This was a command-environment error; it did not indicate a source failure.
- 2026-11-17 04:05-04:13 UTC (estimated from command-session durations): used the repository's `build.bat` wrapper for `class_recovery`; it initialized Visual Studio, restored CMake configuration, compiled the changed contract/service/test modules, and passed the selected CTest run.
- 2026-11-17 04:14-04:23 UTC (estimated): used `build.bat project` to compile the runtime sampler and `project_session.cppm` mapping; the selected CTest target passed.
- 2026-11-17 04:23-04:26 UTC: directly ran the current Class Recovery residency suite and sampler/budget tests, rechecked formatting and `git diff --check`.

#### Implementation Details
- The source-current Class Recovery build compiled the new `ClassRecoveryBuildPolicy::on_stage` callback and its stage assertions. The runtime project build compiled the PSM stage-to-sampler mapping in `project_session.cppm`.
- No source changes were required to recover the build. The supported build wrapper fixed the failed direct configure by invoking CMake after `VsDevCmd` established the MSVC link environment.

#### Problems and Resolutions
- Direct CMake configuration selected a compiler but lacked the Windows SDK `LIB` environment, producing LNK1104 for `kernel32.lib`. Switched to the documented repository wrapper instead of modifying build state or source to compensate.
- The cleanup attempt for validation-build `.ilk` intermediates remained rejected and was unnecessary: incremental compilation succeeded in place, and free disk remained about 0.33 GiB afterward.

#### Validation
- Once: `cmake -S . -B build-psm-validation -DRECODE_DISABLE_PDB=ON` — failed in 6.5 seconds at CMake's compiler-link probe with `LNK1104 kernel32.lib`; not a code compile failure.
- Once: with `RECODE_BUILD_DIR=...\build-psm-validation`, `CMAKE_BUILD_PARALLEL_LEVEL=1`, `RECODE_DISABLE_PDB=1`, ran `build.bat class_recovery --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy`. Build succeeded; CTest passed 2/2 targets (`class_recovery_tests` and loader-identity tests) in 0.61 seconds.
- Once: current `class_recovery_tests.exe --gtest_filter='ClassRecoveryResidencyTest.*' --gtest_fail_if_no_test_selected` — 9/9 passed in 48 ms, including stage-callback assertions.
- Once: with the same build environment, ran `build.bat project --test --gtest_filter='ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*'`. Build succeeded; CTest passed 1/1 target.
- Once: current `recode_project_tests.exe --gtest_filter='ProgramAnalysisProcessMemoryBudget.*:ProgramAnalysisProcessMemorySampler.*' --gtest_fail_if_no_test_selected` — 7/7 passed in 35 ms.
- Focused clang-format checks and `git diff --check` passed. The only Git output was line-ending notices on existing mixed-line-ending files.
- The wrapper configured the build with stress tests disabled. No stress or full repository test suite was run.

#### Performance and Process Reflection
- This continuation took about 24 minutes wall-clock. The two serialized target builds took approximately 7.1 minutes and 4.1 minutes respectively; the initial failed configure took 6.5 seconds; direct test execution totaled under 0.2 seconds. Most remaining time was C++ module compilation and waiting for one-job builds.
- The failed direct configure was a tooling/setup retry. It was corrected by inspecting and using `build.bat`, which owns the Visual Studio initialization and cache checks; no second raw CMake configure was attempted.
- Focused filters were used because the code change touched one service observer and runtime sampling boundaries. The broad dependency rebuild was required after the shared core contract changed. Optional stress runs stayed disabled.
- No parallel build, worktree conflict, staging, or commit occurred. Disk free space was checked before and after; it remained about 0.33 GiB after the successful incremental builds.

#### Final Outcome
- The new stage observer and runtime mapping are now source-current, compiled, and covered by 9 Class Recovery residency tests plus 7 runtime sampling/budget tests.
- The implementation remains diagnostic rather than allocator-enforced. P2 whole-build residency, complete Global DFG/PSM validation, latency percentiles, and large-scale gates remain open; overall integration is not complete.### Opt-in classification for 10k inventory scale case — 2026-11-17 04:54 UTC

#### Task Statement
Keep the 10,000-function representative-density test out of ordinary backend test runs. Make it run only through the existing explicit stress-test switch, document the opt-in command, and validate the actual registered CTest path without executing the expensive case.

#### Execution Timeline
- 04:43 UTC: added the 10k density test to the Class Recovery `STRESS_EXCLUSIONS` list and documented its explicit command.
- 04:47 UTC: confirmed the first generated CTest file was stale; the wrapper reused its cache and did not regenerate the registration from the changed test CMake file.
- 04:49-04:52 UTC: ran a focused `build.bat class_recovery --test` command to force CMake regeneration. This unexpectedly scheduled 80 dependency/build steps. At 38/80, free C: space fell from about 239 MiB to 18 MiB; stopped the build to preserve disk. The interrupted build did not reach the selected test.
- 04:52 UTC: verified the regenerated CTest registration now includes the new opt-in exclusion; free disk recovered to about 445 MiB after the process stopped.
- 04:53 UTC: ran the registered CTest target with the exact 10k test filter; the wrapper excluded it and CTest passed in 0.34 seconds without running test bodies.

#### Implementation Details
- [services/class-recovery/tests/CMakeLists.txt](../services/class-recovery/tests/CMakeLists.txt) now registers `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` as an opt-in stress case, consistent with the other large scale cases.
- [services/class-recovery/tests/README.md](../services/class-recovery/tests/README.md) documents the `--include-stress-tests` command. The test's source comment now states the opt-in policy.
- The actual generated `build-psm-validation/services/class-recovery/tests/CTestTestfile.cmake` registration was checked after reconfiguration and contains the exclusion. No product/runtime behavior changed.

#### Problems and Resolutions
- The first ordinary target build reported that the CMake cache was reusable and did not refresh the generated test registration. This was diagnosed by comparing source/generated timestamps and inspecting the generated CTest command.
- A subsequent selected build/test did regenerate the CTest file, but also triggered a broad 80-step dependency build. It was interrupted when free disk approached 18 MiB; this was a resource-safety stop, not a code or test failure. Temporary build activity released after process termination.
- The 10k test itself was never run in this continuation. It remains opt-in because the earlier attempt demonstrated high runtime and large temporary disk/pagefile pressure.

#### Validation
- Passed once: `ctest --test-dir build-psm-validation -R '^class_recovery_tests$' --output-on-failure` with `GTEST_FILTER=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`. CTest reported 1/1 registered target passed in 0.34 seconds; the GoogleTest wrapper selected zero cases due to the generated exclusion.
- Passed once: a direct invocation of `scripts/run_gtest_with_optional_stress.cmake` with stress disabled and the exact test excluded; GoogleTest reported 0 tests and exit code 0.
- Interrupted once: `build.bat class_recovery --test --gtest_filter=ClassRecoveryResidencyTest.ProjectionPayloadBudgetStopsBeforeDetachedGraphCopy`, after CMake regeneration and 38/80 build steps, because C: dropped to ~18 MiB. This is not counted as a test failure.
- The source edit is only test registration, comment, and documentation; source-current recompilation was not completed due to the resource stop. No full suite, stress suite, or commit was run.

#### Performance and Process Reflection
- This continuation took about 15 minutes wall-clock including investigation, registration changes, build diagnosis, and report update. Source inspection/editing took about 4 minutes; build work took about 1 minute before the disk stop; the CTest filter took 0.34 seconds; other checks were under 2 seconds each.
- One ordinary wrapper build was run once and reported no work; one focused wrapper build/test was run once and stopped at 38/80 steps; the registered filter and direct wrapper filter were each run once. The second build was broader than expected because regeneration caused dependency work, so it was stopped early rather than waiting or risking disk exhaustion.
- No parallel agent/worktree conflicts, staging, or commit occurred. A more efficient follow-up would use a clean, larger build volume or force CMake regeneration without triggering all dependency compilation, then build only affected targets and run the final selected test.

#### Final Outcome
- The expensive 10k Class Recovery scale case is excluded from ordinary CTest runs and remains available via `--include-stress-tests`.
- The actual generated test registration and default exclusion behavior are verified. The broad source rebuild was interrupted for disk safety; the overall DFG/PSM integration goal and its remaining plan gates remain active.### ABI/effect source identity and current DFG/PSM validation — 2026-11-17 05:15 UTC

#### Task Statement
Strengthen the runtime Global DFG source identity so reuse is fenced by the exact resolved ABI and call-effect inputs, not merely a compiler-spec label. Use the same captured ABI profile to configure the resolver and generation fingerprint. Add deterministic unit coverage, retain explicit machine-data identity, and run the current focused and standard DFG/PSM runtime suites.

#### Execution Timeline
- 04:57-05:02 UTC: added a canonical ABI/effect profile digest and wired project source-profile capture into DFG generation identity and resolver construction.
- 05:02 UTC: the first project build failed while compiling the new test because it used the ABI profile type without importing `recode.core.abi_calling_convention`; added that direct module import.
- 05:03-05:07 UTC: rebuilt the runtime project target and test binary. The source-current build completed successfully.
- 05:07 UTC: ran the 6 source-identity tests and 6 DFG machine-data/project-lifecycle tests.
- 05:08-05:10 UTC: ran the full default Class Recovery aggregate, Global DFG aggregate, and Runtime Project aggregate through the regenerated CTest configuration; all passed.
- 05:11-05:15 UTC: reviewed the changed identity code, docs, and generated CTest exclusion; updated this execution report.

#### Implementation Details
- [runtime/program_analysis/source_identity.cppm](../runtime/program_analysis/source_identity.cppm) now hashes the exact ABI calling-convention profile: argument and return register slots, register spaces/ranges, preserved registers, shadow space, stack argument offset/alignment, and variadic float mirroring. Profile rows are canonically ordered before hashing. An unavailable profile has its own explicit digest.
- [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) captures one runtime source profile and uses its ABI profile for both Global DFG service construction and the generation fingerprint. The service cache is keyed by the effect-profile fingerprint as well as the machine-data epoch; a resolver with an obsolete ABI profile is replaced rather than serving newly fingerprinted graphs.
- [runtime/program_analysis/tests/source_identity_tests.cppm](../runtime/program_analysis/tests/source_identity_tests.cppm) adds ABI-register/stack mapping mutation cases, resolved-to-unresolved transition coverage, and an explicit required-effect-identity check.
- [runtime/program_analysis/README.md](../runtime/program_analysis/README.md) and the integration plan document the added source dependency. Phase 1 remains open because a complete source manifest/freshness and stable-anchor gate is not yet demonstrated.
- The Class Recovery 10k density case is excluded in the current generated [CTest registration](../build-psm-validation/services/class-recovery/tests/CTestTestfile.cmake) and documented as opt-in; the ordinary Class Recovery target therefore no longer executes it.

#### Problems and Resolutions
- The first source-current build exposed a missing module import in the new unit test (MSVC syntax/type errors at `make_effect_profile`). Added the direct ABI module import; the next source-current build compiled and linked successfully.
- An attempted changed-range `clang-format` validation on the very large `project_session.cppm` exhausted the formatter process and crashed with LLVM `out of memory`. The changed helper was formatted using the same repository style on an isolated in-memory snippet; full-file/changed-range formatter validation remains unverified. The focused source-identity module and test files pass `clang-format --dry-run --Werror`.
- Earlier in this continuation, CMake regeneration unexpectedly scheduled a broad build that was stopped at 38/80 steps when free disk reached about 18 MiB. After that stop, disk headroom recovered; the later source-current project build completed with roughly 6 GiB free. This was an environmental resource stop, not a test failure.

#### Validation
- Passed: `build.bat project --test --gtest_filter=GlobalDfgSourceIdentity.*` with `RECODE_BUILD_DIR=...\build-psm-validation`, `CMAKE_BUILD_PARALLEL_LEVEL=1`, `RECODE_DISABLE_PDB=1`. Build succeeded; CTest passed 1/1 target.
- Passed: direct `recode_project_tests.exe --gtest_filter=GlobalDfgSourceIdentity.* --gtest_fail_if_no_test_selected` — 6/6 tests.
- Passed: direct current `recode_project_tests.exe --gtest_filter='ProjectGlobalDfgMachineDataProvider.*:ProjectRuntimeTest.DurableProgramSemanticsTaskPublishesPagedDfgGeneration' --gtest_fail_if_no_test_selected` — 6/6 tests, including durable paged DFG publication (19.459 s) and all five machine-data provider tests.
- Passed: `ctest --test-dir build-psm-validation -R '^class_recovery_tests$' --output-on-failure` — 1/1 aggregate target, 64.63 s. The regenerated wrapper excludes every registered opt-in scale case, including the 10k inventory case.
- Passed: `ctest --test-dir build-psm-validation -R '^global_dfg_tests$' --output-on-failure` — 1/1 aggregate target, 2.63 s.
- Passed: `ctest --test-dir build-psm-validation -R '^recode_project_tests$' --output-on-failure` — 1/1 aggregate target, 75.92 s.
- Passed: ordinary CTest runner with the exact 10k test filter selected — 1/1 wrapper target passed in 0.34 s while the stress exclusion correctly selected zero GoogleTests.
- Passed: `clang-format --dry-run --Werror runtime/program_analysis/source_identity.cppm runtime/program_analysis/tests/source_identity_tests.cppm` and focused `git diff --check`. Git emitted existing line-ending normalization notices only.
- Failed once then corrected: the first project build stopped at the missing ABI module import; the retry passed. Formatter validation of the large project-session module failed due formatter memory exhaustion, not source formatting diagnostics.

#### Performance and Process Reflection
- This continuation took about 21 minutes wall-clock. Source inspection/editing and docs took about 8 minutes; the failed build took about 1.3 minutes; the successful incremental build took about 2.5 minutes; the full Class Recovery/Global DFG/Runtime Project aggregates took about 2.4 minutes combined; the focused lifecycle tests took about 20 seconds. Tool waits accounted for most remaining time.
- Ran two project build/test attempts (one compile failure, one success), six source-identity tests once, six DFG/machine-data integration tests once, and each default aggregate once. No stress suite, full repository suite, P12 200k run, staging, or commit was performed.
- No agent/worktree conflicts or duplicated edits occurred. The formatter memory failure and first build error were each diagnosed from their exact error and corrected/narrowed; CMake was reconfigured once and the generated default exclusion was verified by the actual CTest wrapper.

#### Final Outcome
- Runtime graph reuse now explicitly depends on exact resolved default ABI/call-effect semantics and machine-data identity, and current default Class Recovery, Global DFG, and Runtime Project aggregate targets pass.
- The full integration plan is still active: P2 whole-build memory is not proven bounded, durable PSM/random-page equivalence and performance certification remain incomplete, P11/P12 scale gates remain open, and frontend/runtime RPC acceptance still needs the remaining planned validation. No overall completion is claimed.
### RPC program-analysis endpoint validation — 2026-11-17 05:29 UTC

#### Execution Timeline
- 05:15-05:28 UTC: built the RPC backend and integration-test target after project/source changes invalidated a broad set of generated module dependencies (531 Ninja steps, serial build).
- 05:28-05:29 UTC: ran the filtered CTest registrations for the DFG/PSM RPC path and its registered wrappers.

#### Implementation Details
- No product code changed in this checkpoint. The already-implemented RPC surface and integration fixtures were validated from current source in `runtime/rpc`.
- The exercised program-analysis tests cover durable DFG-only publication/status, post-reopen transparent value-flow, persisted CALLIND resolution, and PSM construction/publication from its DFG input.

#### Problems and Resolutions
- The selected RPC build rebuilt most RPC test modules rather than only the new program-analysis test because the build tree had broad stale dependencies. It completed without source errors. One existing `C4834` warning in `backend_service_search_tests.cppm` is outside the changed program-analysis path and did not fail the build.

#### Validation
- Passed: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*` with `RECODE_BUILD_DIR=...\\build-psm-validation`, `CMAKE_BUILD_PARALLEL_LEVEL=1`, and `RECODE_DISABLE_PDB=1`.
- CTest completed 14/14 selected/associated registrations successfully in 42.86 seconds. The selected tests include DFG publication, value-flow after project reopen, persisted CALLIND target resolution, and PSM-after-DFG publication. No stress tests were enabled.

#### Performance and Process Reflection
- This validation checkpoint took about 14 minutes wall-clock, almost entirely due to a serial 531-step C++ module rebuild; selected CTest execution took 42.86 seconds. The wrapper was run once and passed. Serialism was retained to control memory and avoid another disk-space excursion. No agents or parallel worktrees were involved.

#### Final Outcome
- The focused backend RPC DFG/PSM flows compile and pass their registered CTest suite. This closes the current RPC source/build check only; it does not close the integration plan's unresolved whole-build residency, full fixture, crash/fencing/GC, scale, and frontend acceptance gates.
### ABI fingerprint preservation-range regression — 2026-11-17 05:36 UTC

#### Task Statement
Verify that changing the runtime ABI effect profile's callee-preserved register ranges changes the Global DFG source identity, so graph reuse cannot ignore a machine call-effect change.

#### Execution Timeline
- 05:30 UTC: reviewed the profile fingerprint against the shared ABI validator and found that preserved ranges are included in the preimage; added explicit regression coverage for that dependency.
- 05:31 UTC: the first experimental test reversed the preserved-range vector and correctly failed because the shared ABI contract requires canonical unique ordering. Corrected the fixture to use two valid profiles differing in one preserved storage range.
- 05:32-05:35 UTC: rebuilt the project test target and reran the focused source-identity filter.

#### Implementation Details
- Added `EffectFingerprintIncludesCalleePreservedRanges` in [source_identity_tests.cppm](../runtime/program_analysis/tests/source_identity_tests.cppm). It proves a changed preserved register offset produces a different effect-profile digest.
- No runtime hashing change was needed: the fingerprint already includes every preserved range, and the ABI validator intentionally rejects noncanonical ordering. Updated the integration plan's Phase 1 progress note to record the test and avoid treating rejected inputs as equivalent profiles.

#### Problems and Resolutions
- The initial ordering test was invalid under `validate_abi_calling_convention_profile` and failed before hashing. Kept the product contract intact and replaced it with valid-profile mutation coverage.

#### Validation
- Passed: `build.bat project --test --gtest_filter=GlobalDfgSourceIdentity.*` — 1/1 CTest target, 7/7 GoogleTests.
- Passed: `clang-format --dry-run --Werror runtime/program_analysis/source_identity.cppm runtime/program_analysis/tests/source_identity_tests.cppm` and focused `git diff --check`.
- Failed then corrected: first experimental source-identity run selected an ABI profile violating the existing sorted-range invariant; it was a test-fixture failure, not a runtime regression.

#### Performance and Process Reflection
- This checkpoint took about 7 minutes wall-clock; test editing/review took about 3 minutes and the two focused build attempts took about 2 minutes combined, with the remainder in tool/build waits. The targeted command was run twice (first invalid fixture, then passing correction); stress and broad suites were not rerun because no runtime implementation changed.

#### Final Outcome
- Preserved-register machine effects now have explicit source-identity regression coverage. Phase 1 remains incomplete pending whole-source revision/freshness and stable-anchor acceptance gates.
### Opt-in 10k PSM inventory scale run — 2026-11-17 05:48 UTC

#### Task Statement
Run one representative opt-in PSM inventory scale case to exercise dense whole-program input beyond the default suite, while preserving the rule that scale tests remain excluded from ordinary backend test runs.

#### Execution Timeline
- 05:36-05:40 UTC: switched the existing build tree to the explicit stress-enabled CMake mode; regeneration rebuilt the class-recovery test target's module dependencies.
- 05:40-05:43 UTC: ran the selected 10,000-function PSM inventory case; it completed successfully.
- 05:43-05:48 UTC: restored stress mode to OFF with the official build wrapper and reran the same filter to verify default exclusion.

#### Implementation Details
- No production code changed. The selected existing case is `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`.
- Stress remained opt-in: the run used `--include-stress-tests`, then the build tree was returned to default mode and the same CTest wrapper selected zero GoogleTests.

#### Problems and Resolutions
- Switching the CMake stress option forced a wide dependency scan and reconfiguration. The actual selected build comprised 49 compile/link steps; the build and test completed with more than 4.8 GiB disk free after compilation. No resource stop was needed.
- The 200k inventory case was not run: current free physical memory was about 6.8 GiB at selection time, while prior measured PSM growth was about 14.85 GiB. Running that case in this environment would risk exhausting memory and is not claimed as validated here.

#### Validation
- Passed: `build.bat class_recovery --test --include-stress-tests --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` — 2/2 registered CTest entries passed; the selected class-recovery target took 138.22 s and the loader-identity target took 0.05 s.
- During the running test process, an observed working-set sample was approximately 0.93 GiB. This is a point-in-time observation, not a measured peak RSS.
- Passed default exclusion check: `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` — 2/2 CTest wrappers passed in 0.26 s with stress disabled; the selected test body was excluded by the generated CTest wrapper.
- The final generated CTest registration uses `RECODE_GTEST_ENABLE_STRESS_TESTS=OFF`; stress exclusions remain in the test registration.

#### Performance and Process Reflection
- This checkpoint took about 12 minutes wall-clock: roughly 7 minutes for CMake regeneration/serial test-target compilation, 2.3 minutes for the selected test, and under 1 minute to restore the default mode and verify exclusion; the balance was tool wait/inspection. The stress-enabled wrapper ran once and passed; the default-filter wrapper ran once and passed. The broad compile caused by the mode toggle is an avoidable cost for future repeated stress investigations; a separate opt-in build directory would isolate it, with corresponding disk cost.

#### Final Outcome
- The 10k whole-inventory case passes when explicitly enabled and remains excluded in the default suite. The 200k/P12 resource gate remains open; no full scale certification is claimed.
### RPC PSM query-latency guard — 2026-11-17 06:07 UTC

#### Task Statement
Instrument the persisted PSM RPC integration path with request-span latency checks against the documented backend targets: each request below the 3-second hard deadline and mean selected query latency below 1 second. Keep the large-binary latency gate separate from small-fixture evidence.

#### Execution Timeline
- 05:48-05:58 UTC: edited the existing PSM RPC fixture to collect request-level span durations and aggregate them across page families.
- 05:48-06:00 UTC: the official RPC wrapper performed a broad 411-step dependency/build pass and compiled the modified integration module successfully.
- 06:00-06:07 UTC: CTest ran the common RPC shards successfully, then the PSM publication/query test remained in durable `retry_wait`; observed 42 retries with the PSM stage selected. Read-only inspection of the test-owned temporary runtime DB showed no task error. Host memory counters reported 1.55 GiB available, below runtime's 4 GiB minimum available-memory reserve. Stopped the run rather than bypassing production admission or waiting through its long deadline.

#### Implementation Details
- [backend_service_program_analysis_tests.cppm](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) now records `rpc.program_semantics.*` span durations for function-group, node-view, explanation, context, field-evidence, group, frontier, dispatch, and tag page calls. The test asserts each captured RPC span is at most 3,000 ms, samples at least seven request spans, and asserts their arithmetic mean is below 1,000 ms.
- The integration plan now distinguishes the compiled guard from a passed latency result. Direct `BackendService::handle` spans exclude network transport and this small fixture does not certify large-binary P50/P95/P99.

#### Problems and Resolutions
- The PSM task's retry was resource admission, not a failed query assertion: the current host had about 1.55 GiB free, below `runtime_psm_minimum_available_physical_reserve_bytes` (4 GiB). The test was interrupted; its latency guards are compiled but not executed. Do not lower the production reserve just to make this environment pass.
- The interrupted test left its unique temporary project tree at `C:\Users\Fleynaro\AppData\Local\Temp\rrpc-34472-291254506966700` (277 files, about 20.4 MB). Two cleanup commands were rejected by the command runner's safety policy, so the disposable test tree remains; no project data was targeted. This limitation is recorded rather than bypassing the safety review.
- CMake emitted module-location disagreement diagnostics during module dependency scanning and an existing `C4834` warning in `backend_service_search_tests.cppm`; neither stopped compilation. The focused executable linked.

#### Validation
- Passed compile/format checks: `clang-format --dry-run --Werror runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm` and focused `git diff --check`.
- Passed as part of the RPC invocation: common RPC executable and three shards, 5/5 registrations.
- Incomplete/interrupted: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*`. The PSM target had not completed when stopped; this is not recorded as an assertion failure or pass. Its writer task was `retry_wait` at `build_psm`, attempt 42; host available memory was 1,551 MiB versus the 4,096 MiB reserve.
- Existing prior validation before this edit had passed all four focused program-analysis RPC registrations (DFG publication, value-flow after reopen, CALLIND after reopen, and PSM publication), 14/14 associated CTest entries. That earlier result does not validate the newly added latency assertions.

#### Performance and Process Reflection
- This checkpoint took about 19 minutes wall-clock. Source/test edits and review took about 5 minutes; serial RPC dependency/build work took roughly 11 minutes; waiting for the resource-deferred PSM test took about 6 minutes. The RPC wrapper was run once; the PSM test did not reach its assertions. Compilation/CTest wrappers ran serially to limit memory pressure. The test-owned temp tree adds about 20 MB because safe recursive cleanup was blocked. Future runs should be scheduled with at least 4 GiB physical headroom and the unique temporary test directory should be cleaned by the test fixture's normal teardown.

#### Final Outcome
- Request-level latency assertions are implemented and compile. Their runtime result, as well as cold/warm percentiles on a representative large project, remains open due to the host resource gate. The current RPC test interruption is environmental and does not establish a product failure.
### P2 bounded-memory audit and current resource gate — 2026-11-17 06:14 UTC

#### Task Statement
Continue implementation of the Global DFG / Program Semantic Model runtime integration plan. Verify the open P2 whole-program memory gate against the actual runtime build path and identify a concrete next implementation boundary without weakening production admission safeguards.

#### Execution Timeline
- 06:08-06:14 UTC: reviewed the pending plan gates, current host memory/disk headroom, runtime PSM build callback, Class Recovery work representation, and sampler admission path.
- 06:14 UTC: recorded the audit finding in the integration plan; no production source was changed in this checkpoint.

#### Implementation Details
- Updated [RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) with the verified P2 boundary: runtime writes derived SQLite query rows in batches, but the callback still receives a whole `ProgramSemanticModel`; bounded projection batches therefore do not bound solver/model residency.
- Confirmed that the 1.5 GiB `maximum_estimated_graph_projection_bytes` applies to detached graph projections only. It is not a bound over all occurrences, proofs, contexts, worklist state, or the final model.
- Recorded existing 10k measurements (1,117,851,648 sampled private-growth bytes and 582,443,064 bytes of fixed-table spill) and the 200k fixture's preflight skip below its 24 GiB available-commit requirement. Neither is a 200k acceptance result.

#### Problems and Resolutions
- The PSM RPC latency test cannot reach its query assertions while host available memory is 2.36 GiB and the runtime requires a 4 GiB reserve. The durable task correctly yields in `retry_wait`; I did not lower the production reserve or interfere with unrelated processes.
- C: currently has about 0.39 GiB free. The existing task build directory occupies about 1.19 GB and is retained for possible incremental validation; no generated build or project data was deleted.
- P2 remains a real implementation gap. The next implementation needs a spillable/typed streaming model or index writer path, with exact semantic-oracle equivalence; merely adding more batched SQLite projection writes would not address it.

#### Validation
- `Get-CimInstance Win32_OperatingSystem | Select-Object ...; Get-PSDrive C | Select-Object ...`: observed 2.36 GiB available physical memory, 31.91 GiB total visible memory, and 0.39 GiB free on C:.
- `Get-ChildItem build-psm-validation -Force | Measure-Object -Property Length -Sum`: observed 1,194,612,193 bytes in the task build tree.
- Reviewed `runtime/project/project_session.cppm` around PSM build setup and `before_snapshot_publication`, `runtime/program_analysis/process_memory_sampler.cppm`, `services/class-recovery/src/class_recovery_service.cppm` `FunctionWork` and inventory construction, and the Phase 3/4 acceptance text. The code path confirms that query projection output is batched while its model input remains whole-build resident.
- No build/test was attempted in this checkpoint because current disk and memory headroom are inadequate for the previously selected PSM RPC path. The earlier PSM RPC run remains interrupted at resource admission, not counted as pass/fail.

#### Performance and Process Reflection
- This audit took about 6 minutes wall-clock. Repository/source inspection took approximately 5 minutes; plan editing and the final checks took about 1 minute. No test/build command was run; the PSM latency test was not repeated because the reserve condition is still false and C: free space is below 0.4 GiB.
- The review used targeted `rg` and bounded `Get-Content` ranges. Some exploratory multi-query output was truncated, so follow-up inspection was narrowed to the actual runtime callback and `FunctionWork` definitions. No agents, rebases, worktree conflicts, or duplicated edits occurred.

#### Final Outcome
- The plan now states precisely why batched query-index persistence does not close P2 and records the latest scale/resource evidence without presenting guarded skips as passes.
- The integration goal remains active. Streaming/spillable PSM working state, complete lifecycle/scale gates, and the RPC latency result remain outstanding.
### PSM integration-test headroom preflight — 2026-11-17 06:18 UTC

#### Task Statement
Keep the focused PSM publication/query integration cases bounded on hosts where runtime policy will defer a PSM build below the 4 GiB available-memory reserve. Preserve full assertions on eligible hosts, and do not weaken production admission.

#### Execution Timeline
- 06:14-06:17 UTC: identified two PSM-completion tests that could poll durable `retry_wait` for up to 8 and 5 minutes respectively after the test's artificial process-admission hold is released.
- 06:17 UTC: added a preflight to each integration case and documented its explicit skip behavior.
- 06:18 UTC: ran formatting and whitespace checks.

#### Implementation Details
- [`backend_service_program_analysis_tests.cppm`](../runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm) now checks a process memory sample before creating the DFG/PSM RPC task. It uses GoogleTest's explicit skip when host available memory is nonzero and at or below the same 4 GiB production reserve.
- [`project_tests.cppm`](../runtime/project/tests/project_tests.cppm) applies the same preflight to `SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle`, which otherwise waits for complete PSM publication after releasing its deterministic admission hold.
- Updated the project and RPC test READMEs to state the skip condition and clarify that a skip is not latency or scale evidence. Production thresholds and retry semantics were not changed.

#### Problems and Resolutions
- The host has not crossed the 4 GiB reserve during this continuation, so running either complete PSM integration path would predictably wait on admission rather than reach its publication/query assertions. The tests now exit before scheduling that work and state the observed/required memory in GoogleTest output.
- Validation build was deferred because C: has about 0.39 GiB free and the existing C++ module build tree already occupies about 1.19 GB. Rebuilding the changed module targets under this disk constraint would risk exhausting the volume. The source change is therefore not yet compiled; this is recorded as incomplete validation.

#### Validation
- Passed: `clang-format -i --lines=1:22 --lines=900:915 runtime/rpc/tests/integration/backend_service_program_analysis_tests.cppm` and corresponding dry-run check.
- Passed: `clang-format -i --lines=1:28 --lines=1690:1710 runtime/project/tests/project_tests.cppm` and corresponding dry-run check.
- Passed: `git diff --check` for both test modules, both READMEs, the integration plan, and this execution report.
- Not run: C++ build or GoogleTest execution for these edits; insufficient free disk is the current constraint. The previous RPC run remains an interrupted resource wait, not a latency-test result.

#### Performance and Process Reflection
- This checkpoint took about 4 minutes wall-clock. Test-path inspection/editing and README updates took about 3 minutes; formatting and diff checks took under 1 second. No build/test was attempted to avoid a predictable disk-exhaustion risk. There were no agents, rebases, worktree conflicts, or duplicated changes.

#### Final Outcome
- Resource-ineligible hosts now get a bounded, explicit skip for the two tests that require a complete runtime PSM publication; eligible hosts retain the full assertions. This prevents long retry polling without falsifying a pass or changing runtime policy.
- These edits still require source-current compilation and tests. The PSM RPC latency measurements, P2, and large-scale plan gates remain open.
### Focused integration regression and isolated RPC test mode — 2026-11-17 06:56 UTC

#### Task Statement
Continue the Global DFG / Program Semantic Model runtime integration in the `worker-20261113-new` worktree. Validate the persisted DFG/PSM RPC path and its PSM query latency assertions, run the relevant project and service regression suites, preserve the active backend executable, and keep the integration plan and execution report accurate about closed and open acceptance gates.

#### Execution Timeline
- 06:39-06:42 UTC (approx.): checked available memory and the active backend process. The process had about 3.27 GiB available physical memory at first; the PSM run later had enough headroom to execute rather than skip.
- 06:40-06:43 UTC (approx.): built and ran the focused PSM RPC case. The target used the new `rpc_tests` mode to avoid relinking the active backend. The build required a broad C++ module dependency rescan and completed without compile errors.
- 06:43-06:44 UTC: ran all four Program Analysis RPC cases through CTest; all selected scenarios passed.
- 06:44-06:45 UTC: ran the project source-change/coalescing test through CTest and directly confirmed that GoogleTest executed the case rather than skipping it.
- 06:46-06:47 UTC: built and passed the Global DFG suite.
- 06:47-06:55 UTC (approx.): built and ran the default Class Recovery suite and its loader-identity and Mermaid report validation registrations; all passed.
- 06:56 UTC: updated the integration plan with the new latency-validation result and remaining-scale caveat.

#### Implementation Details
- Added the `rpc_tests` build mode to [`build.bat`](../build.bat). It builds/runs the RPC test target without linking the backend executable as a target dependency, while the ordinary `rpc` mode remains the full backend-plus-tests mode. Added a CMake option in [`runtime/rpc/tests/CMakeLists.txt`](../runtime/rpc/tests/CMakeLists.txt) to make that dependency conditional, defaulting to ON outside the focused mode.
- Documented when the isolated mode is appropriate and its existing-backend requirement in [`README.md`](../README.md), [`runtime/rpc/README.md`](../runtime/rpc/README.md), and [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md).
- Updated [`RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) to distinguish the earlier memory-deferred attempt from the later successful small-fixture run.

#### Problems and Resolutions
- The normal RPC wrapper tried to refresh `recode-backend.exe` while the worktree backend process was active. No process was stopped. The isolated `rpc_tests` mode removed the target dependency for this validation path; the backend process remained available to any process-launch tests that require it.
- An earlier PSM test attempt had been deferred by the production 4 GiB memory reserve. During this validation the PSM RPC case executed normally and passed. The project PSM/coalescing case also executed and passed; neither used a resource skip.
- The 200k-function stress/scale gate and whole-build P2 residency are still open. These focused fixtures do not certify large-program memory or latency behavior.
- The build emitted the existing C4834 `[[nodiscard]]` warning in `backend_service_search_tests.cppm:446`; it did not affect compilation or the selected tests.

#### Validation
- Passed: `build.bat rpc_tests --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*`; 12/12 registered CTest entries returned success, with four selected Program Analysis scenarios actually executed: PSM (16.03 s), CALLIND (9.50 s), DFG publication (8.64 s), and value-flow (6.68 s). The focused PSM test also passed directly in 15.94 s and executed its latency assertions.
- Passed: `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProjectRuntimeTest.SourceChangeWhilePsmWaitsPublishesOneCoherentLatestBundle`; 1/1 CTest passed (18.85 s). Direct GoogleTest execution passed the selected case in 15.42 s.
- Passed: `build.bat global_dfg --test --snapshot-mode=VERIFY`; 1/1 CTest passed (2.41 s).
- Passed: `build.bat class_recovery --test --snapshot-mode=VERIFY`; 3/3 CTest passed: main suite (69.17 s), loader identity (0.39 s), and Mermaid report validation (44.20 s). Stress cases remain opt-in and were not run.
- Passed: `git diff --check` on the touched build, documentation, test, plan, and report paths. It reported only existing LF-to-CRLF working-copy notices, not whitespace errors.
- Current focused tests establish correctness and latency assertions on checked-in fixtures only. No 200k test, representative real-project latency distribution, full backend suite, or frontend suite was run in this checkpoint.

#### Performance and Process Reflection
- This continuation took about 17 minutes wall-clock from 06:39 to 06:56 UTC. Approximately 4 minutes were spent inspecting and editing build/docs/plan files; about 8 minutes were spent building C++ module targets and waiting for compilation; approximately 4 minutes were test execution and output review; the remainder was orchestration and report maintenance. Timings are estimates from tool sessions, except test durations reported by CTest/GoogleTest.
- The RPC target build was run once and took roughly 3 minutes because the CMake option and accumulated source changes triggered a broad dependency rescan. The four Program Analysis tests were run once together, plus the PSM case once directly to confirm it was not skipped. The project test ran once through CTest and once directly for skip verification. Global DFG and Class Recovery suites each ran once.
- The added `rpc_tests` mode avoids a backend executable lock collision and enables focused validation, but its first configure/build may still rescan many C++ modules. Future isolated build directories would avoid this cost at the expense of several gigabytes of duplicate build output.
- No agents, frontend edits, rebases, or worktree conflicts occurred. No long stress test was attempted because the remaining P2/200k gate requires separate memory/scale planning rather than extrapolation from the small fixture.

#### Final Outcome
- Focused Global DFG, Class Recovery, project coalescing, and all four persisted Program Analysis RPC scenarios pass. PSM RPC latency assertions pass on the fixture.
- The active backend was preserved, and an isolated RPC test mode is documented for future validation while a backend is running.
- The integration plan remains incomplete: P2 whole-build residency, coherent source freshness/stable-anchor proofs, remaining crash/GC/retirement gates, P11/P12 stress/scale gates, representative latency distributions, and automatic rebuild policy still require work and validation.
### Full project regression and updated 200k preflight — 2026-11-17 07:02 UTC

#### Task Statement
Continue the runtime integration plan by validating the complete project/runtime-project test executable, checking service regression results and refreshing the resource evidence for the still-open P2 and 200k scale gates.

#### Execution Timeline
- 06:56-06:58 UTC: reviewed remaining plan gates and selected the full project test executable because it owns program-analysis catalog, object/page-store, source-identity, sampler, and admission tests.
- 06:58-07:00 UTC: ran `build.bat project --test --snapshot-mode=VERIFY` with no GoogleTest filter; the registered project test executable completed successfully.
- 07:00-07:02 UTC: refreshed plan resource notes and checked the touched paths for whitespace errors and unexpected untracked outputs.

#### Implementation Details
- Added the complete-project-suite result and current 200k preflight observation to [`RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md). The plan continues to distinguish successful ordinary regression tests from the unrun opt-in scale tier.
- No production source changed in this checkpoint. The earlier checkpoint's build-mode and documentation updates remain the only new implementation changes in this continuation.

#### Problems and Resolutions
- The full project executable takes about 103 seconds, but completed within its registered timeout and passed. No code or environmental failure occurred.
- The dense 200k tier remains unavailable on this machine: its preflight requires 24 GiB available system commit and 20 GiB temporary disk, while the latest sample showed about 6.59 GiB available physical RAM and about 5 GiB free on the task volume. I did not bypass either preflight or reduce the test's resource requirement.
- P2's whole-build detached/model residency remains a design and measurement gap; passing the project suite does not close it.

#### Validation
- Passed: `build.bat project --test --snapshot-mode=VERIFY`; 1/1 CTest target passed in 102.83 seconds, with no filter so the complete registered GoogleTest executable ran.
- Prior same-turn service gates passed: `build.bat global_dfg --test --snapshot-mode=VERIFY` (1/1, 2.41 seconds), `build.bat class_recovery --test --snapshot-mode=VERIFY` (3/3, 113.40 seconds, including Mermaid report validation), and all four Program Analysis RPC scenarios.
- Passed: focused `git diff --check`; only a line-ending normalization notice remained for the Markdown plan. No unexpected untracked files were found.
- Not run: optional 10k/200k stress tiers, full `all --test` backend, frontend test/launch, real-program P50/P95/P99, and 200k resource certification.

#### Performance and Process Reflection
- This continuation took about 6 minutes wall-clock. Plan/source review and status checks took approximately 2 minutes; the complete project-suite command took about 103 seconds; remaining time was test-output review and report maintenance. The exact suite duration comes from CTest; other values are estimates from command sessions.
- The full project suite was run once, rather than repeating the earlier single coalescing test. That broader run added storage/catalog coverage at the cost of about 100 seconds and was justified as the relevant subsystem acceptance check.
- No parallel agents, frontend edits, rebases, process termination, or worktree conflicts occurred. Stress validation was intentionally skipped because its documented resource preflight cannot pass with the current task-volume capacity.

#### Final Outcome
- The full project/runtime-project test executable passes along with the previously verified Global DFG, Class Recovery, and four Program Analysis RPC scenarios.
- The integration plan now records current host limitations and does not count resource-gated stress tests as passed. P2, P11/P12, source-manifest completeness, and remaining production lifecycle gates remain open.
### Validation-build cleanup review — 2026-11-17 07:09 UTC

#### Task Statement
Apply the repository's disk-space cleanup rule to the task-owned `build-psm-validation` build tree after its validation outputs were no longer needed, while preserving source and user configuration.

#### Execution Timeline
- 07:06-07:09 UTC: verified the resolved target was exactly the workspace's `build-psm-validation` directory, confirmed no running process used it, and confirmed its `.env` bytes exactly matched the preserved workspace `.env`.
- 07:07 UTC: attempted `ninja -C build-psm-validation -t clean`; Ninja reported that it removed zero files.
- 07:08 UTC: a subsequent recursive PowerShell removal of that verified task build directory was rejected by the automatic safety review. No files were removed.

#### Implementation Details
- No product source changed. The follow-up was a cleanup operation only.
- The directory contains 5,250 files totaling 11,246,056,673 bytes (about 10.5 GiB), including CMake/Ninja output, vcpkg-installed dependencies, linker `.ilk` files, and generated reports. Root `.env` remains intact; the build-tree copy was byte-equal before cleanup was attempted.

#### Problems and Resolutions
- Ninja's generated-file clean did not recognize any files in this tree, so it did not reduce disk usage.
- Automatic safety review rejected the recursive deletion of `C:\RE\wt\worker-20261113-new\re\build-psm-validation`. I did not try to bypass that decision with per-file deletion. The 200k test remains disk-ineligible and the 10.5 GiB task build tree remains present.

#### Validation
- Verified the resolved absolute target equals the exact task-owned directory beneath the current worktree and that no process executable path is inside it.
- Verified the build-tree `.env` matches the workspace `.env` without printing its contents.
- `ninja -C build-psm-validation -t clean`: completed, removed 0 files.
- `Remove-Item -LiteralPath <verified build-psm-validation path> -Recurse -Force`: rejected by automatic safety review before execution.
- C: had about 4.77 GiB free after the attempts. No source, project, or generated test-report files were deleted.

#### Performance and Process Reflection
- This cleanup review took about 3 minutes. Inspection and path/config validation took approximately 2 minutes; the clean and rejected removal commands completed in under 2 seconds. No tests or builds were run.
- The task's secondary build tree is substantially larger than initially inferred from its top-level linker files. Future work should use the active root build tree or arrange an explicitly approved cleanup path before attempting the 20 GiB dense stress fixture.

#### Final Outcome
- The cleanup attempt did not modify the build tree. Its size and the automatic rejection are recorded; the build tree remains untracked task output. No safety-review bypass was attempted.
### Stage-level working-set high-water telemetry — 2026-11-17 07:10-07:16 UTC

#### Task Statement
Continue the approved Global DFG and PSM runtime-integration plan in the `worker-20261113-new` worktree. Improve PSM whole-build memory observability by attributing sampled process working-set high-water marks to the existing bounded build phases, while preserving the current admission/cancellation policy and clearly distinguishing process-wide samples from stage-only allocation measurements. Add focused coverage and update implementation documentation.

#### Execution Timeline
- 07:10 UTC: reviewed the existing process sampler, its unit tests, and runtime program-analysis documentation; confirmed overall working-set peaks existed but stage attribution reported only private-growth high-water marks.
- 07:11 UTC: added monotonic per-stage working-set high-water recording and span attributes alongside existing private-growth values.
- 07:12 UTC: extended unit coverage for monotonic stage peaks and required telemetry attributes; updated runtime module documentation and the integration plan's P2 progress note.
- 07:13 UTC: the first test command failed immediately because PowerShell does not search the current directory for a bare `build.bat`; reran using `./build.bat`.
- 07:13-07:14 UTC: built the project test target and ran the focused process-memory tests successfully.

#### Implementation Details
- [`runtime/program_analysis/process_memory_sampler.cppm`](../runtime/program_analysis/process_memory_sampler.cppm) now records a bounded absolute process working-set maximum for each existing PSM build stage and emits `recode.program_analysis.process_memory.stage_peak_working_set_bytes.<stage>` attributes. Existing private-growth high-water telemetry and the admission gates are unchanged.
- [`runtime/program_analysis/tests/process_memory_sampler_tests.cppm`](../runtime/program_analysis/tests/process_memory_sampler_tests.cppm) checks monotonic stage values and verifies every bounded stage has a typed, nonnegative working-set attribute.
- [`runtime/program_analysis/README.md`](../runtime/program_analysis/README.md) and [`todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) explain the new evidence and its limits.

#### Problems and Resolutions
- The initial `build.bat ...` invocation was not resolved by PowerShell and exited before starting a build. Prefixing it with `./` resolved the shell invocation; no source change was needed.
- Stage working-set values are absolute process-wide samples and can include unrelated concurrent activity. They are diagnostic attribution, not stage-local allocation accounting or proof of bounded PSM residency. The plan's P2 gate remains open.

#### Validation
- Failed invocation (environment/shell resolution, under one second): `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisProcessMemory*`.
- Passed: `./build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisProcessMemory*`; build and CTest completed in about 47 seconds total, with the registered test executable passing (1/1 CTest target; focused GoogleTest cases selected by the wrapper).
- Not run: broad project regression, stress tiers, full backend/frontend integration, and 200,000-function resource certification. Those were not needed to validate this isolated additive telemetry change.

#### Performance and Process Reflection
- This checkpoint took about 6 minutes wall-clock. Source review and implementation took approximately 3 minutes; the compile/test command took about 47 seconds; documentation and report updates took about 2 minutes. Durations are estimates from command-session timing.
- The focused project target was run once after the corrected invocation. No full suite was repeated. No agents, frontend edits, rebases, or worktree conflicts occurred.
- A future P2 closure needs bounded model/solver residency or a streaming/spill design plus measured dense-workload evidence; more telemetry alone cannot establish that result.

#### Final Outcome
- Per-stage sampled working-set telemetry and tests are implemented and validated. Existing cancellation thresholds and build results are unchanged. Whole-build P2, P11/P12 scale certification, remaining source-coherence/lifecycle gates, and frontend visualization work are still incomplete.
#### Post-implementation review addendum — 2026-11-17 07:19 UTC

- Reviewed the final focused source and documentation diff after formatting the added code; `git diff --check -- runtime/program_analysis/process_memory_sampler.cppm runtime/program_analysis/tests/process_memory_sampler_tests.cppm runtime/program_analysis/README.md runtime/program_analysis/tests/README.md todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md tasks/2026-11-13_21-30-59_implement_dfg_psm_runtime_integration.md` passed. Git emitted only the existing LF-to-CRLF normalization notice for the plan.
- Frontend workspace setup was verified with `scripts/show_project_paths.bat` and `scripts/setup_multi_workspace.bat`; the paired frontend and workspace file already existed and matched the repository template. No frontend source was changed in this checkpoint. 
### Terminal settlement for deterministic PSM memory limits — 2026-11-17 07:19-07:37 UTC

#### Task Statement
Continue the approved Global DFG / Program Semantic Model runtime integration. Preserve retry/yield behavior for transient host-memory pressure, but make a deterministic crossing of the fixed per-build private-memory ceiling terminal so the same oversized PSM build is not repeated. Add focused test coverage, update the runtime documentation and integration plan, and verify both the dispatcher behavior and the project integration compile.

#### Execution Timeline
- 07:19-07:22 UTC: inspected the PSM memory callback and durable task dispatcher. Corrected the initial assumption that resource errors could retry forever: the queue limits ordinary tasks to five attempts, but this still repeats an expensive deterministic build.
- 07:22-07:25 UTC: added the append-only resource_limit_exceeded diagnostic and made the dispatcher classify it as non-retryable; changed the fixed PSM growth-ceiling failure to use that category and added a durable-task regression test.
- 07:25-07:29 UTC: rebuilt the runtime test target and directly ran the filtered dispatcher suite; all 7 tests passed, including the new one-attempt terminal case.
- 07:29-07:36 UTC: rebuilt the project test target (including project_session.cppm) and directly ran all eight process-memory tests; all passed.
- 07:36-07:37 UTC: updated implementation documentation and plan progress. git diff --check passed for the changed implementation paths.

#### Implementation Details
- [core/domain/diagnostics.cppm](../core/domain/diagnostics.cppm) appends DiagnosticCode::resource_limit_exceeded at wire value 16 and maps it to a stable readable name; existing diagnostic values stay unchanged.
- [runtime/task_queue/dispatcher.cppm](../runtime/task_queue/dispatcher.cppm) treats this explicit resource-budget category as terminal alongside invalid input and unsupported work.
- [runtime/project/project_session.cppm](../runtime/project/project_session.cppm) now reports the fixed PSM private-growth ceiling as resource_limit_exceeded. Sampled host-headroom pressure continues to use the durable queue yield path and preserves the last-good published bundle.
- [runtime/tests/task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm) verifies a resource-limit failure settles as failed on attempt 1 with no retry-wait row.
- [runtime/program_analysis/README.md](../runtime/program_analysis/README.md) and [todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) record the policy and explicitly keep whole-build P2 memory certification open.

#### Problems and Resolutions
- The dispatcher previously considered every resource_unavailable result retryable. Returning that category from a fixed deterministic cap would consume up to five full attempts. Added a distinct append-only code instead of inferring terminality from diagnostic text or misusing unsupported.
- CTest invokes one executable-level test entry, so the requested GoogleTest filter was also run directly against each produced executable to confirm the exact selected cases and counts.
- The build remains sampled and cooperative. This correction prevents repeated retries after an observed fixed-cap breach; it does not prevent overshoot between samples or make solver/model memory proportionality bounded.

#### Validation
- Passed: ./build.bat runtime --test --snapshot-mode=VERIFY --gtest_filter=RuntimeTaskQueueDispatcher.*; target build and registered CTest entry passed (about 70 seconds including rebuild).
- Passed: ./build/runtime/tests/recode_runtime_tests.exe --gtest_filter=RuntimeTaskQueueDispatcher.*; 7/7 exact GoogleTest cases passed in 2.48 seconds.
- Passed: ./build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisProcessMemory*; project target and registered CTest entry passed (about 104 seconds including rebuild of dependents).
- Passed: ./build/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProgramAnalysisProcessMemory*; 8/8 exact GoogleTest cases passed in 0.04 seconds.
- Passed: git diff --check -- core/domain/diagnostics.cppm runtime/task_queue/dispatcher.cppm runtime/project/project_session.cppm runtime/tests/task_queue_runtime_tests.cppm runtime/program_analysis/README.md runtime/program_analysis/process_memory_sampler.cppm runtime/program_analysis/tests/process_memory_sampler_tests.cppm.
- Not run: full backend suite, optional scale/stress tests, frontend checks, and 200,000-function resource certification. They are outside this focused queue/memory-policy validation; P2/P11/P12 remain open.

#### Performance and Process Reflection
- This continuation took approximately 18 minutes wall-clock (07:19-07:37 UTC). Source investigation and editing/documentation took about 14 minutes; the runtime rebuild/test took about 70 seconds; the project rebuild/test took about 104 seconds; direct filtered test execution took about 2.5 seconds total. Remaining time was output review and report maintenance.
- Each build target was run once. The runtime and project targets both rebuilt broad dependent module sets because the new diagnostic is part of the core module interface. Direct focused GoogleTest commands were run once per executable to make filter coverage explicit.
- No retries due to code failures, no agents, no frontend edits, no worktree conflicts, and no cleanup operations occurred. The important next acceleration is to keep future enum/interface changes batched, since module-interface dependencies trigger broad rebuilds.

#### Final Outcome
Deterministic fixed-limit PSM failures now stop after the first attempt, while transient host-memory pressure retains its yield/retry behavior. Runtime dispatcher and project sampler tests pass. The full DFG/PSM integration goal remains active: P2 whole-build memory, outstanding semantic/source-coherence gates, complete lifecycle fault matrix, P11/P12 stress and scale certification, and full plan acceptance are unfinished.
### P2 projection-lifetime audit and retry-path follow-up — 2026-11-17 07:37-07:45 UTC

#### Task Statement
Continue implementation of the Global DFG / PSM runtime-integration plan and audit the remaining P2 whole-build memory issue after the fixed-limit settlement correction. Verify PSM admission lease tests, identify the largest concrete retained working set from source, update the plan with actionable findings, and keep the remaining memory gate explicitly open.

#### Execution Timeline
- 07:37-07:40 UTC: inspected the P2 implementation claims against the real Class Recovery analyzer and runtime factory options.
- 07:40-07:43 UTC: traced graph-handoff budgeting and the graph projection release stage. Found that all admitted FunctionWork graph projections remain attached until the later release stage and the solver has dozens of direct graph accesses.
- 07:43 UTC: ran the focused PSM process-wide admission suite; both tests passed.
- 07:44-07:45 UTC: added the concrete projection-lifetime refactor requirement to the integration plan and checked the affected code/documentation diff.

#### Implementation Details
- The integration plan now records that the existing 4 GiB estimated graph-payload limit bounds aggregate detached graph payload size, but does not lower peak residency by itself because projections remain attached to every admitted FunctionWork until the graph-projection release phase.
- The plan names the next engineering slice: scoped projection acquisition through a measured bounded cache and a differential audit of graph-dependent passes. There are dozens of direct accesses across interprocedural paths, so a repository-only loader change would not safely close P2.
- Confirmed that the query-index spill options are supplied by the Class Recovery service's default factory; most table spill is performed after mutable analysis stages. Therefore that post-build storage policy is not evidence of bounded solver residency.

#### Problems and Resolutions
- The earlier audit described the full-model callback but did not isolate the graph-projection lifetime as a concrete refactor target. Source inspection identified the retained FunctionWork graph pointers and direct use sites; the plan now states the required scoped-access change.
- No memory-architecture code was changed in this audit. The new diagnostic/policy remains a retry-behavior correction only, and neither it nor stage telemetry is claimed to solve P2.

#### Validation
- Passed: ./build/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProgramAnalysisPsmBuildAdmission.*; 2/2 tests passed in 0.003 seconds.
- Passed: git diff --check for core/domain/diagnostics.cppm, runtime/task_queue/dispatcher.cppm, runtime/project/project_session.cppm, runtime/tests/task_queue_runtime_tests.cppm, runtime/program_analysis/README.md, and the integration plan. Git emitted only the existing LF-to-CRLF notice for the plan.
- No stress test was run. C: had about 2.3 GiB free at this point, below the 20 GiB temporary-disk preflight for the 200,000-function dense PSM test. No build output was cleaned or deleted.

#### Performance and Process Reflection
- The continuation's total wall-clock time from approximately 07:19 to 07:45 UTC was about 26 minutes. The earlier focused runtime build/test took about 70 seconds and the project build/test about 104 seconds; this follow-up source audit took about 6 minutes and focused admission tests took under 0.01 seconds.
- Each of the two build targets was run once. The required direct filtered runtime and project executables were also each run once; the admission test executable was run once more to specifically confirm that process admission behavior remained intact.
- No parallel agents, frontend changes, process termination, worktree conflicts, or cleanup operations occurred. Future P2 work should first define a projection lease/cache abstraction and inventory every graph access, then make one pass migration at a time with semantic differential tests.

#### Final Outcome
Fixed memory-ceiling failures now fail terminally and host-pressure admission still passes. The P2 audit is more actionable, but P2 itself is still open: whole-program graph projections and solver/model facts remain corpus-proportional, and the 200,000-function scale preflight cannot run in the current disk environment. The runtime-integration goal remains active.
### File-backed scratch allocator foundation for P2 — 2026-11-17 07:45-08:07 UTC

#### Task Statement
Continue implementing `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` in the `worker-20261113-new` worktree. Prioritize the open P2 whole-build residency blocker, make a test-backed implementation step, preserve all existing worktree data, and report validation failures and remaining scope accurately.

#### Execution Timeline
- 07:45-07:52 UTC (approx.): re-read the active goal, worktree status, plan's P2/P5/P12 gates, detached `FunctionWorkGraphProjection` lifetime, existing semantic spill mapping, and spill-test target structure.
- 07:52-07:58 UTC (approx.): implemented a lazy bounded file-backed PMR scratch arena, added isolated alignment/extent/cap/container/cleanup tests, and documented that the primitive is not yet integrated into PSM graph projections.
- 07:58-08:01 UTC: `./build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*` rebuilt Class Recovery modules and tests but failed while linking the large aggregate test executable: `LNK1116`, Win32 error 112 (insufficient disk space). The following CTest invocation also reported the missing aggregate executable.
- 08:01 UTC: a direct `cmake --build` attempt for the focused target failed before compilation because the plain PowerShell environment did not initialize MSVC include paths (`C1083: cstddef` missing).
- 08:02 UTC: reran through the repository's `build.bat class_recovery_spill` mode, which initializes Visual Studio. The isolated spill target linked and CTest passed; CMake emitted module by-name disagreement diagnostics during reconfiguration, but the selected target completed successfully.
- 08:02-08:03 UTC: directly ran the two new cases (2/2 passed) and the complete isolated spill suite (8/8 passed).
- 08:03-08:07 UTC: updated module/test docs and this plan/report; preserved build outputs. Disk free space fell from about 3.36 GB before the aggregate attempt to about 198 MB after focused validation, so no more builds or stress runs were started.

#### Implementation Details
- [`services/class-recovery/src/semantic_query_index_spill.cppm`](../services/class-recovery/src/semantic_query_index_spill.cppm) now exports `SemanticMappedScratchArena`, a build-scoped monotonic PMR allocator. It lazily creates stable temporary file mappings, handles requested alignment, rejects extents that exceed a strict aggregate cap before mapping them, and removes all backing files when the arena is destroyed.
- [`services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm`](../services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm) adds tests for lazy allocation, multiple extents, over-cap rejection, 64/128-byte alignment, use by `std::pmr::vector`, and cleanup.
- [`services/class-recovery/src/README.md`](../services/class-recovery/src/README.md) and [`services/class-recovery/tests/README.md`](../services/class-recovery/tests/README.md) document the new primitive and its focused test command.
- [`todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`](../todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md) records this as a P2 implementation foundation only. `FunctionWorkGraphProjection` still uses its existing storage; no P2 residency reduction or scale certification is claimed.

#### Problems and Resolutions
- The aggregate Class Recovery executable's incremental-link database could not grow because C: ran out of space. Source/module compilation succeeded, but the aggregate executable was absent and its CTest entry failed. The smaller `class_recovery_spill` target built successfully and ran the specific regression coverage.
- Direct CMake invocation bypassed the repository build script and therefore lacked the Visual Studio developer environment. Switched to the supported `build.bat class_recovery_spill` entry point; no code workaround was needed.
- CMake printed module-location disagreement diagnostics while reconfiguring the focused build, then completed the target and test successfully. This diagnostic should be revisited if it recurs on a clean, adequately provisioned build; no CMake cache or build files were deleted.
- The new allocator is currently only an infrastructure primitive. Wiring it into large PMR vectors requires explicit pre-reservation/lifetime review because monotonic deallocation retains earlier allocations until build end. This remains the next P2 step and has not been represented as solved.

#### Validation
- Passed: `./build.bat class_recovery_spill --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*`; focused CTest target passed in 13.2 seconds.
- Passed: `./build/services/class-recovery/tests/class_recovery_query_index_spill_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*`; 2/2 cases passed in 8 ms.
- Passed: `./build/services/class-recovery/tests/class_recovery_query_index_spill_tests.exe`; all 8/8 isolated spill cases passed in 461 ms.
- Failed due environment/disk: `./build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryQueryIndexSpillTest.MappedScratchArena*`; aggregate link failed with `LNK1116`/error 112; CTest then could not find the executable.
- Failed due missing shell setup: `cmake --build build --target class_recovery_query_index_spill_tests`; MSVC could not find standard header `cstddef` outside the developer prompt.
- The final focused `git diff --check` is pending in this continuation; earlier focused diff-check passed before the last README edits.
- Not run: full backend, full Class Recovery aggregate suite (blocked by disk-full link), P11/P12 stress, frontend suite, or 200,000-function scale gate. C: had about 198 MB free at the end. No build artifacts or user/project data were deleted.

#### Performance and Process Reflection
- This continuation took approximately 22 minutes wall-clock (07:45-08:07 UTC). Source audit and implementation/documentation used roughly 13 minutes; native rebuild attempts used about 3 minutes; focused tests used less than one second, excluding the 13-second build wrapper. Durations are estimates from command-session timestamps.
- The large aggregate build was invoked once and failed at link time due disk capacity. The focused build wrapper was invoked once and succeeded. One direct CMake attempt failed immediately because it lacked MSVC environment initialization. The focused GoogleTest filter and full spill suite were each run once directly.
- No agents, frontend changes, rebases, worktree conflicts, deletes, or cleanup operations occurred. The 3.36 GB preflight was insufficient for the aggregate incremental-link database; future large target builds need a larger disk reserve, and this worktree should not be cleaned without explicit confirmation of which outputs are disposable.

#### Final Outcome
Implemented and validated a bounded file-backed scratch allocation primitive and its focused tests. The whole-build P2 memory issue remains open because the arena is not yet integrated into solver projections and it does not bound the remaining PSM model/worklist allocations. The aggregate Class Recovery suite could not be completed in this environment due to disk exhaustion; only the focused spill suite passed. Continue the active integration goal with the next P2 slice when sufficient disk is available.
Final check correction (08:07 UTC): the focused git diff --check listed in Validation passed after the documentation edits; Git emitted only expected LF-to-CRLF notices. Available C: space fell to approximately 12 KiB during final review, so no further builds, tests, or cleanup were attempted.

### P2 allocator-integration audit and build-cache reclamation — 2026-11-17 08:07-08:14 UTC

#### Task Statement
Continue the active Global DFG / PSM Runtime integration objective, inspect the next P2 graph-projection allocator integration point, and proceed only with changes that can be safely verified in the current worktree.

#### Execution Timeline
- 08:07-08:09 UTC: rechecked active goal, disk capacity, current worktree changes, and the projection factory/lifetime boundary.
- 08:09-08:12 UTC: confirmed the operation/value projection vectors are pre-sized from exact source counts before filling, making them suitable candidates for a later PMR migration without geometric-growth scratch.
- 08:12 UTC: deleted only two ignored, regenerable linker caches modified by the prior task build: uild/services/class-recovery/tests/class_recovery_query_index_spill_tests.ilk (about 59 MiB) and class_recovery_loader_identity_tests.ilk (about 186 MiB). Active cmake, 
inja, cl, and link processes were absent. The first deletion recovered about 59 MiB; the second recovered about 186 MiB.
- 08:14 UTC: rechecked disk and focused diff hygiene. Free space had returned to zero, so no build, test, source edit, or further cleanup was attempted.

#### Implementation Details
- No solver code changed in this continuation. Source inspection found exact eserve() sizing for the large detached operation/value vectors in make_function_work_graph_projection; the build-local arena must be declared before work so all PMR vector destructors run before the arena is released. The resource cap must be linked to the graph-projection policy and mapping metrics exposed at graph handoff/release.
- The worktree's ignored linker caches were confirmed to be build products, not source or project data. No executable, object, source, report, or user data was removed.

#### Problems and Resolutions
- C: showed 0 bytes free at the start. Removing only the two task-modified ignored .ilk caches temporarily restored about 247 MiB. A later capacity check returned to 0 bytes, indicating another process or workspace activity consumed the reclaimed space. This same volume-capacity condition still prevents a safe module build.
- No test failure was introduced; no build or test was run in this continuation.

#### Validation
- Passed: git diff --check over the focused Class Recovery source, spill tests, documentation, integration plan, and task report; Git emitted only expected LF-to-CRLF notices.
- Confirmed no cmake, 
inja, cl, or link process was active before removing the two ignored linker caches.
- Not run: all builds/tests due C: returning to 0 bytes free. No source changes were made and no further cleanup was attempted.

#### Performance and Process Reflection
- This investigation/cleanup continuation took approximately 7 minutes (08:07-08:14 UTC). About 5 minutes were spent auditing the allocator integration and filesystem state; cleanup/check commands took under one minute total. No builds, tests, waits, agents, frontend edits, or worktree conflicts occurred.
- The exact reusable next step is a bounded PMR migration of the pre-reserved operation/value row and flat input arenas, followed by semantic-oracle parity and focused whole-build memory measurements. The source audit narrowed the candidate and lifetime ownership, but did not implement that migration.

#### Final Outcome
The P2 integration remains open. Two task-modified, ignored linker caches were reclaimed, but concurrent workspace activity exhausted the recovered space before implementation could be compiled. The goal remains active; no completion claim is made.

### P2 continuation blocked by exhausted workspace volume — 2026-11-17 08:14-08:16 UTC

#### Task Statement
Continue the active Global DFG / PSM Runtime integration objective in the designated worktree and advance the P2 detached-projection memory fix with source changes and focused validation where the current environment permits.

#### Execution Timeline
- 08:14 UTC: rechecked the goal, worktree status, C:/F: capacity, build-process state, and remaining Class Recovery test-directory artifacts.
- 08:15 UTC: confirmed C: and its R: alias have zero free bytes; F: has about 45 MiB, insufficient for this build. No `cmake`, `ninja`, `cl`, or `link` process is active.
- 08:15 UTC: found only an ignored 135 MiB source-node linker cache last modified before this task; preserved it as unrelated pre-existing build state. Focused `git diff --check` passed.

#### Implementation Details
- No source changes were made in this continuation. The previously implemented `SemanticMappedScratchArena` and its 8/8 spill-test validation remain the latest code progress. The identified next code slice is still to move pre-reserved operation/value projection rows and flat input arenas into that build-scoped PMR resource, with measured semantic parity.
- The active integration plan and task report remain in the designated worktree. No cleanup beyond the two earlier confirmed task-modified `.ilk` files was performed.

#### Problems and Resolutions
- The same disk-capacity failure has recurred across three consecutive goal turns: the aggregate Class Recovery link failed with Win32 error 112, the following turn found C: full again after targeted linker-cache reclamation, and this turn confirms C: is still full with only 45 MiB on F:. The only other large linker cache is older pre-existing build state and is being preserved. No further safe cleanup or alternate build volume is available.
- This is now an external-state blocker: compiling the planned service integration and running its focused semantic tests require additional workspace disk capacity. The goal is marked blocked until capacity changes; its objective and scope are unchanged.

#### Validation
- Passed: focused `git diff --check`; only expected line-ending notices were emitted.
- Confirmed: no active CMake/Ninja/MSVC compiler/linker process; current C: free space is 0 bytes and F: free space is approximately 45 MiB.
- Not run: build or tests, because there were no source edits and available build volumes cannot hold the required compiler/linker outputs.

#### Performance and Process Reflection
- This revalidation took approximately 2 minutes. Source/worktree and volume checks took under one minute; no builds, tests, waits, retries, agents, frontend edits, or conflicts occurred.
- Previous task-modified linker-cache reclamation did not provide stable capacity because the recovered space was consumed by other workspace activity. Future continuation needs stable free space on the build volume; preserving pre-existing ignored build files avoids silently changing unrelated local state.

#### Final Outcome
P2 integration cannot safely proceed in the current full-volume environment. The goal remains incomplete and retains its full objective; resume when enough disk space is available for a Class Recovery library build and focused semantic tests.
### P2 projection-scratch integration resumed after capacity recovery - 2026-11-17 10:15-10:34 UTC

#### Task Statement
Resume the active Global DFG / Program Semantic Model Runtime integration goal in the requested backend worktree. Continue P2 whole-build residency work by connecting the file-backed scratch arena to detached graph projection storage, preserve semantic output, add telemetry and regression coverage, and validate the affected Class Recovery suites.

#### Execution Timeline
- 10:15-10:19 UTC: inspected the active goal, worktree, prior spill allocator state, and projection factory/lifetime boundaries. C: now had about 39.7 GiB free; the previous volume blocker had cleared externally.
- 10:19-10:24 UTC: moved operation rows/input IDs and value rows/input IDs/PHI edge IDs to `std::pmr::vector` and bound them to one build-scoped mapped arena when the graph-projection byte budget is nonzero.
- 10:24-10:27 UTC: added typed allocation failure reporting, graph handoff/release metrics, heap-vs-mapped parity coverage, and updated Class Recovery and integration-plan documentation.
- 10:27-10:31 UTC: ran the filtered CMake/Ninja build, which rebuilt the service module and test targets; the build completed successfully. Directly ran the new regression test: 1/1 passed in 18 ms.
- 10:31-10:34 UTC: ran the full registered Class Recovery CTest selection; all 3 tests passed in 124.24 seconds.

#### Implementation Details
- `FunctionWorkGraphProjection` now stores the largest flat operation/value arrays in PMR vectors. They share the build-local `SemanticMappedScratchArena`, while address spans remain bound to their owning projection rows. The arena uses the caller's existing projection-byte cap and configured semantic spill directory.
- The first mapped extent is capped at 64 KiB so small analyses do not immediately reserve the large-corpus extent size. Later extents use the configured 64 MiB preference, bounded by the aggregate byte cap. All graph projections are destroyed before the arena owner is reset; temporary files are scratch-only and are not included in PSM identity or snapshots.
- Allocation failure now returns the last typed cap/I/O diagnostic when available and records failure on graph-handoff/build spans. Handoff and release spans plus structured lifecycle logs report backing strategy, payload bytes, mapped bytes, extent count, and release status.
- Added a heap-vs-mapped parity test for operation/value counts, occurrence identities, field coordinates, relation counts, type evidence, and use observations. Updated `services/class-recovery/src/README.md` and `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`.

#### Problems and Resolutions
- The prior report stated that disk exhaustion prevented implementation. On this resumed turn C: showed approximately 39.7 GiB free, so that old environmental blocker no longer applied; no build-cache or user data was deleted.
- The initial arena policy would have mapped a 64 MiB extent even for tiny projects. The allocator now uses a 64 KiB initial extent and grows to the normal preferred extent only after demand requires it.
- P2 remains open. This change moves five large projection buffers off the general process heap, but other detached graph rows, worklists, the complete semantic model, and retained graph-projection lifetimes remain corpus-proportional. No total-RSS or page-fault scale claim is made.

#### Validation
- Passed: `git diff --check -- services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm`; Git emitted only its expected line-ending notice.
- Passed: `./build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.MappedProjectionScratchPreservesHeapBuildSemantics`; compile/link completed and the wrapper's registered tests passed.
- Passed: `./build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryResidencyTest.MappedProjectionScratchPreservesHeapBuildSemantics`; 1/1 test passed in 18 ms.
- Passed: `./build.bat class_recovery --test --snapshot-mode=VERIFY`; 3/3 registered tests passed (`class_recovery_tests`, `class_recovery_loader_identity_tests`, and `class_recovery_mermaid_validation`) in 124.24 seconds.
- Not run: Global DFG suite, Runtime/RPC integration suites, frontend checks, optional P11 stress, 200k-function scale tests, and full P2 RSS/page-fault/disk measurements. These remain required by the complete integration plan.

#### Performance and Process Reflection
- This resumed continuation took approximately 19 minutes wall-clock. Source/lifetime review and implementation took about 12 minutes; the targeted native rebuild took about 3 minutes; the full Class Recovery CTest run took 124.24 seconds; the direct filtered test took 18 ms. Timing is based on command-session output and UTC clock samples.
- The native build was invoked twice: first with a filter to compile and execute the new case, then without a filter to run the full registered suite. It reused the existing CMake configuration and did not require cleanup or reconfiguration of unrelated worktree data.
- No agents, frontend work, worktree conflicts, commits, retries, or rebases occurred. The full target took several minutes because the C++ module and dependent test modules rebuilt; the direct executable filter was the fastest semantic feedback path after linking.

#### Final Outcome
The mapped projection storage slice is implemented and its focused and full Class Recovery tests pass. The prior disk blocker is cleared. The overall integration objective is still active: P2 whole-build residency and the plan's Global DFG persistence, durable task protocol, Runtime RPC, frontend, stress, and scale acceptance gates remain unclosed.

Follow-up validation (2026-11-17 10:35 UTC): `./build.bat class_recovery_spill --test --snapshot-mode=VERIFY` rebuilt the spill test module and passed its full registered suite (1/1 executable, all 8 GoogleTest cases) in 12.86 seconds.

Additional validation completed after the prior milestone entry (2026-11-17 10:35-10:42 UTC):
- `./build.bat global_dfg --test --snapshot-mode=VERIFY` rebuilt the Global DFG test executable and passed 1/1 registered test in 1.91 seconds.
- `./build.bat rpc_tests --test --snapshot-mode=VERIFY --gtest_filter=BackendServiceIntegrationTest.ProgramAnalysisRpc*` caused a broader CMake reconfigure and backend/RPC rebuild, then passed all 12 registered CTest targets in 47.61 seconds, including the DFG, value-flow, CALLIND, and PSM program-analysis executables. The compile emitted one existing C4834 warning in `backend_service_search_tests.cppm` about ignoring a `[[nodiscard]]` result; no compilation or test failures occurred.
- The complete resumed continuation therefore took about 27 minutes wall-clock through 10:42 UTC, not the 19-minute interim estimate above. The RPC dependency rebuild consumed roughly five additional minutes. C: still had approximately 37.3 GiB free after these checks; no task-generated build artifacts were removed.

Additional durable-project validation (2026-11-17 10:43-10:46 UTC): `./build.bat project --test --snapshot-mode=VERIFY` rebuilt the current project test target and passed the complete `recode_project_tests` executable in 104.14 seconds. This covered the project runtime, object/page storage, analysis catalog, process-memory admission, source identity, DFG paging and project lifecycle tests. The resumed implementation/audit continuation now spans approximately 31 minutes through 10:46 UTC; the 19-minute and 27-minute interim estimates above were superseded by the later full Global DFG, RPC, and project validation runs.

### P2 graph-projection arena expansion and dense validation - 2026-11-17 10:47-11:16 UTC

#### Task Statement
Continue the active Global DFG and Program Semantic Model Runtime integration in `wt/worker-20261113-new/re`. Advance the most important open memory-residency item by moving detached graph-projection row buffers under the existing strict file-backed scratch cap, preserve heap-mode semantics, expose and test actual scratch allocation/release metrics, and validate with focused and dense tests. Do not treat this slice or a 10k sample as completion of P2 or the full integration plan.

#### Execution Timeline
- 10:47-10:55 UTC: reviewed the latest 10k performance report and `FunctionWorkGraphProjection`; confirmed that the first mapped slice covered five large operation/value arrays while many fixed projection row arrays still used ordinary heap vectors.
- 10:55-11:00 UTC: changed outer projection arrays for CFG blocks/edges, P-code descriptors, value range directories, register-composition/call-site descriptors, memory-access rows and predecessor IDs, call boundaries/proofs, local entry reads, and compact guards to use the build-scoped mapped PMR resource. Updated the telemetry strategy name and module documentation.
- 11:00-11:01 UTC: first filtered build failed because the CFG release path still swapped a PMR vector with a `std::vector` using a different allocator. Changed it to clear the consumed rows while retaining mapped storage until the arena's scoped destruction.
- 11:01-11:04 UTC: filtered Class Recovery build and registered checks passed; directly ran the parity test, 1/1 passed in 22 ms.
- 11:04-11:06 UTC: complete registered Class Recovery selection passed 3/3 in 108.07 seconds.
- 11:06-11:09 UTC: ran the opt-in 10k/500k-operation density test after the production change; it passed in 152.48 seconds. The generated report showed a 116,343 ms semantic build, 895,787,008 bytes private growth, and 1,126,494,208 bytes working-set growth.
- 11:09-11:11 UTC: added assertions and report fields for the scratch strategy, allocated/mapped bytes, extent count, and post-consumer release. The first test compile failed because a new local duplicated a later `graph_projection_release_span` variable; renamed the new local.
- 11:11-11:14 UTC: the next opt-in run completed semantic analysis but failed its release-span assertion after 124.99 seconds. Root cause: the test incorrectly required the release span outcome to equal `ok`, while production correctly reports `released`. Removed that unnecessary outcome condition.
- 11:14-11:16 UTC: rebuilt and reran the 10k test; it passed in 126.98 seconds. The generated report now records 122,320,000 allocated / 134,283,264 mapped scratch bytes, 3 extents, and successful release; sampled private/working-set growth was 919,945,216 / 1,160,392,704 bytes. Focused `git diff --check` passed.

#### Implementation Details
- `FunctionWorkGraphProjection` now allocates its outer CFG, operation/value, descriptor-directory, memory-access, call-boundary, entry-read, and compact-guard row arrays from `SemanticMappedScratchArena` when the projection budget is enabled. The zero-byte compatibility mode still uses the default heap resource.
- Consumed PMR row vectors are cleared so nested owned elements are destroyed; the monotonic mapped backing is released once all graph projections are destroyed and the build-scoped arena is reset. The estimate and hard arena cap continue to gate the detached projection family.
- The dense test's performance artifact now includes the projection scratch strategy, payload/mapped bytes, extent count, and successful release status. See `services/class-recovery/src/class_recovery_service.cppm`, `services/class-recovery/tests/class_recovery_tests.cppm`, `services/class-recovery/tests/class_recovery_stress_tests.cppm`, `services/class-recovery/src/README.md`, and `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`.

#### Problems and Resolutions
- Allocator-incompatible vector swap: compiler rejected swapping `std::pmr::vector<GlobalDfgBlock>` with `std::vector<GlobalDfgBlock>`. Clearing the PMR vector preserves the intended object destruction and defers buffer reclamation to arena teardown.
- Test variable collision: the stress file already declared `graph_projection_release_span` later in the same scope. Renamed the new temporary and reused a stored captured-span vector for iterator lifetime correctness.
- Incorrect release-span outcome assumption: the test expected `ok`, but the service reports `released`. The test now locates the span by name and verifies its explicit boolean release attribute.
- P2 remains open: nested heap allocations, the corpus-sized `FunctionWork` inventory/worklists, and the fully materialized `ProgramSemanticModel` are not bounded by the graph-projection arena. The dense 10k memory samples varied across runs and do not establish a 200k memory bound or an optimization-sized improvement.

#### Validation
- Failed then fixed: `build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.MappedProjectionScratchPreservesHeapBuildSemantics`. First attempt failed to compile on allocator-mismatched CFG swap; retry built successfully and registered CTest checks passed (2/2). Direct executable invocation passed the target GoogleTest (1/1, 22 ms).
- Passed: `build.bat class_recovery --test --snapshot-mode=VERIFY`; 3/3 registered targets passed in 108.07 seconds.
- Passed before adding report-only assertions: `build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`; 2/2 registered tests passed in 152.48 seconds.
- Failed then fixed: the first run after adding scratch metrics failed at compile time on a duplicate local variable (17.62 seconds). The next run failed the test's release-span lookup after 124.99 seconds because it filtered for the wrong outcome. Final rerun passed 2/2 registered tests in 126.98 seconds.
- The final generated performance artifact is `build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md`; it reports 10,000 functions, 500,000 operations, 122,320,000 allocated / 134,283,264 mapped scratch bytes, 3 extents, release=true, 98,263 ms semantic-build duration, and sampled phase growth of 919,945,216 private bytes / 1,160,392,704 working-set bytes.
- Passed: `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/tests/class_recovery_stress_tests.cppm services/class-recovery/src/README.md todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` (only expected LF-to-CRLF notices).
- Not run: 200k dense tier, full RPC/project suites after this P2-only change, frontend checks (no frontend changes), and total-process 200k RSS/page-fault/disk certification. These remain open gates.

#### Performance and Process Reflection
- This continuation took approximately 29 minutes wall-clock. Source review and code/documentation edits took about 10 minutes; module build and focused test runs accounted for about 15 minutes; the three dense 10k attempts accounted for about 6.7 minutes of test time; the full Class Recovery suite took 108.07 seconds. Timing is reconstructed from tool output and UTC samples.
- The filtered C++ module target required a broad test-module rebuild once because the changed exported module altered dependent module state. The stress test was run three times: once to establish post-change numbers, once to expose a bad test assumption, and once to verify the fix. This was justified by the scale gate and report correctness assertion.
- One build invocation used an early 1-second yield and then one continuation due tool behavior; later commands used 30-second bounded calls. No agent delegation, frontend edits, commits, rebases, worktree conflicts, or cleanup of existing build data occurred.
- A faster iteration would have been to inspect the release span's explicit result string before adding an `outcome == ok` test filter; that avoidable 125-second failure was a test-authoring mistake. The generated report should expose scratch metrics directly, which is now implemented.

#### Final Outcome
The expanded mapped scratch slice, heap/mapped semantic parity coverage, dense scratch telemetry report, complete registered Class Recovery suite, and final 10k density test pass. No completion claim is made for P2, 200k scale, or the overall integration plan: non-arena allocations and full semantic-model residency remain corpus-proportional, and runtime/RPC/frontend end-to-end acceptance still needs final audit.

### Sparse 200,000-function PSM scale gate - 2026-11-17 11:17-11:23 UTC

#### Task Statement
Continue the active integration goal in the requested worktree and run the remaining opt-in sparse 200,000-function PSM high-fan-in acceptance case under its documented 1.5 GiB detached-projection policy. Preserve the test's normal admission and completeness assertions, record measured whole-process resource usage, and do not equate this sparse case with the separate dense 200k release gate.

#### Execution Timeline
- 11:17 UTC: verified the fixture shape, 1.5 GiB projection policy, and current host/disk headroom; about 10.6 GiB physical memory and 39 GiB disk space were available.
- 11:18-11:22 UTC: ran the opt-in 200,000-function high-fan-in integration test. The command wrapper returned after its bounded wait without printing the nested execution session ID, so the test completion was recovered from CTest's `LastTest.log` and the generated performance artifact rather than by polling that session.
- 11:22-11:23 UTC: confirmed the test passed in 206.978 seconds (semantic build 119.075 seconds), read the generated report, verified C: retained about 40 GiB free, and documented the result in the integration plan.

#### Implementation Details
- No production code changed in this scale-gate continuation. The test exercises the active persisted Global DFG, 200,000-function source provider, Class Recovery projection budget, interprocedural call-input resolution, full-model completeness, and durable query model under a representative sparse high-fan-in corpus.
- The generated environment-specific artifact is `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`; its numbers remain build artifacts rather than stable checked-in goldens. The plan now records the sparse-tier result and its limitations.

#### Problems and Resolutions
- The nested tool response was printed without its returned execution-session ID. The test continued; its exact completion and metrics were later verified through `build/Testing/Temporary/LastTest.log` and the generated performance report. This cost a small amount of process-inspection time but did not require restarting or duplicating the test.
- The 200k sparse case passed, but does not close the dense 200k representative-density requirement, a real-program benchmark, or P2 whole-build memory certification.

#### Validation
- Passed: `build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts`; 2/2 registered targets passed, including the selected GoogleTest case in 206.978 seconds.
- Verified from the generated performance report: 200,000 functions, 199,999 calls, complete PSM; semantic build 119,075 ms; DFG publication peak 2,410,168,320 private bytes / 2,362,486,784 working-set bytes; semantic-build peak 3,311,792,128 private bytes / 3,442,823,168 working-set bytes; 712,866,681 encoded body bytes and 212,961,083 compressed body-store bytes.
- Passed: CTest log inspection confirmed `[  PASSED  ] ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts`; the generated report is `build/test-reports/class_recovery/performance/TwoHundredThousandFunctionInventory.performance.md`.
- Not run: the separate dense 200,000-function/10-million-operation tier because its own preflight requires 24 GiB available commit and 20 GiB free on the temporary volume; current physical headroom was about 10.6 GiB. No safety threshold was overridden.

#### Performance and Process Reflection
- The continuation took about 6 minutes wall-clock. Fixture/source review took roughly 1 minute, the stress executable ran for 206.978 seconds, and report and process verification took about 1 minute.
- The one-off missing session ID caused an extra process/log inspection. Future nested `exec_command` calls must print the complete structured result or its `session_id` when `yield_time_ms` is bounded below command duration.
- No code build was necessary because binaries were current. No frontend, agent, cleanup, commit, or worktree operations occurred.

#### Final Outcome
The sparse 200k high-fan-in PSM case passes within its configured 1.5 GiB projection estimate and under a measured whole-process semantic peak of roughly 3.3 GiB private / 3.4 GiB working set. The integration plan records this evidence. Dense 200k, P2 whole-build residency, and release-scale certification remain open.

### Retirement SQLITE_FULL recovery coverage - 2026-11-17 11:23-11:30 UTC

#### Task Statement
Continue the active Global DFG / Program Semantic Model runtime integration goal in the requested worker worktree. Close the deterministic SQLite page-limit failure gap in catalog retirement: if SQLite runs out of pages while writing the retirement journal, prove the transaction leaves the bundle and publication-order catalog rows intact, leaves no partial journal, and can be retried after capacity returns. Keep documentation aligned and preserve the distinction between SQLite page-limit testing and actual filesystem exhaustion.

#### Execution Timeline
- 11:23-11:26 UTC: inspected the existing deterministic SQLITE_FULL publication tests and the catalog retirement transaction, identifying the journal INSERT as the correct injected failure point.
- 11:26 UTC: added a BEFORE INSERT trigger that attempts an 8 MiB payload under a one-page SQLite allowance, plus assertions for the journal, trigger payload, bundle row, publication-order row, span error stage, and later retry.
- 11:26-11:27 UTC: the first focused build failed because the test referenced a parser helper not imported in this module. Replaced that assertion with a parameterized query that directly checks the journal is empty.
- 11:27-11:29 UTC: rebuilt and ran the focused retirement test through the project target and directly through GoogleTest; both passed.
- 11:29 UTC: updated the runtime Program Analysis test guide and the integration plan with the new coverage and remaining physical-filesystem limitation.

#### Implementation Details
- Extended `runtime/program_analysis/tests/analysis_catalog_tests.cppm` inside `ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent`. The test constrains `PRAGMA max_page_count`, injects `SQLITE_FULL` from a journal-insert trigger, verifies transaction rollback and telemetry stage `write_retirement_journal`, restores the page allowance, removes the trigger, and continues through the existing successful retirement/reopen/idempotence assertions.
- Updated `runtime/program_analysis/tests/README.md` to document retirement-specific rollback coverage and to avoid claiming SQLite catalog-publication exhaustion is still untested.
- Updated `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` under Phase 5. It explicitly distinguishes deterministic SQLite page-limit coverage from real filesystem exhaustion at ObjectStore or snapshot boundaries.

#### Problems and Resolutions
- The first focused compile reported MSVC C3861 because `parse_u64` was not visible in the test module. The test did not need numeric parsing; querying for any retirement row is clearer and less coupled, so the assertion now verifies the result set is empty.
- This test uses SQLite's deterministic `max_page_count` behavior and an in-transaction trigger. It does not prove behavior for OS-level ENOSPC during filesystem-backed object or snapshot publication.

#### Validation
- Failed initial focused command: `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent`; compilation stopped at the missing `parse_u64` helper (about 34 seconds including completion collection).
- Passed: `build.bat project --test --snapshot-mode=VERIFY --gtest_filter=ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent`; CTest passed the registered project executable in 1.00 second after an incremental 22.85-second build.
- Passed direct GoogleTest invocation of `build/runtime/project/tests/recode_project_tests.exe --gtest_filter=ProgramAnalysisCatalog.BundleRetirementRevalidatesReaderProtectionAndIsIdempotent --gtest_color=no`; 1/1 selected case passed in 653 ms.
- Not run in this continuation: the entire project executable, physical disk exhaustion, cross-process writer contention, or broader RPC/frontend suites. The change is confined to a catalog test and its documentation; prior full project suite results are recorded earlier in this report.

#### Performance and Process Reflection
- This continuation took about 7 minutes wall-clock from the prior 200k scale milestone to final documentation. Investigation and edits took about 4 minutes; the failed build took about 34 seconds, the successful build/test command about 23 seconds, and the direct test 0.79 seconds.
- One compile failure was avoidable: inspect the module's available helpers before writing the assertion. The correction used a smaller, parameterized query and added no production code or runtime cost.
- No agents, frontend edits, commits, rebases, worktree conflicts, or large temporary artifacts were involved.

#### Final Outcome
Deterministic `SQLITE_FULL` during retirement-journal insertion now proves atomic rollback, candidate preservation, telemetry attribution, and recovery on retry. The focused test passes. Physical filesystem exhaustion and the other Phase 5 fault/recovery gates remain open; the overall integration goal is still active.

### Global DFG regression after integration changes - 2026-11-17 11:32-11:33 UTC

#### Task Statement
Run the complete default Global DFG test suite in the requested worktree as an additional integration regression check. Keep optional scale/stress lanes disabled unless explicitly requested and record the exact result.

#### Execution Timeline
- 11:32 UTC: started `build.bat global_dfg --test --snapshot-mode=VERIFY` with no GoogleTest filter.
- 11:33 UTC: CTest completed the Global DFG executable successfully.

#### Implementation Details
- No source changes were made. This validates the standalone canonical graph builder/traversal layer used by the durable Runtime service after the catalog-retirement test update.
- The scale/stress option remained disabled by default.

#### Problems and Resolutions
- No failures. The initial bounded tool wait returned a session ID while the 13.78-second test continued; one completion read collected the final status.

#### Validation
- Passed: `build.bat global_dfg --test --snapshot-mode=VERIFY`; Ninja generated the test dyndep, CTest passed `global_dfg_tests` in 13.78 seconds (13.83 seconds total).
- Not run: separate RPC/frontend suites in this continuation; recent results are documented earlier in this report and no RPC/frontend code changed here.

#### Performance and Process Reflection
- The check took about 14 seconds of test time and under 2 minutes wall-clock including report and progress updates.
- One bounded wait and one completion read were sufficient. No full build repetition, opt-in stress run, agent, frontend, or worktree operation occurred.

#### Final Outcome
The default Global DFG suite passes in the current worktree. This adds current regression evidence alongside the complete Runtime Project suite; the full release gates, especially P2 and P12, remain open.

### Full backend RPC regression suite - 2026-11-17 11:38-11:49 UTC

#### Task Statement
Run the full registered backend RPC test mode after verifying the Program Analysis catalog, project runtime, and canonical Global DFG suites. This covers durable DFG/PSM RPC queries, contracts, and related backend regressions. Keep optional scale/stress cases disabled by default and capture complete CTest results.

#### Execution Timeline
- 11:38 UTC: started `build.bat rpc_tests --test --snapshot-mode=VERIFY`; the C++ module dependency graph triggered a large incremental build.
- 11:38-11:43 UTC: rebuilt the runtime RPC service and test modules, including Program Analysis integration tests; compilation succeeded with one `nodiscard` warning in `backend_service_search_tests.cppm`.
- 11:43-11:49 UTC: CTest ran 12 RPC executables. Program Analysis DFG, value-flow, CALLIND and PSM targets passed; the unsplit RPC suite and all three shards passed; related debugger, project-migration, Listing and function-layout targets passed.
- 11:49 UTC: recorded final 12/12 status (527.28 seconds total CTest time).

#### Implementation Details
- No production code changed in this continuation. This run compiles and exercises the current RPC layer, generated client contract integration, project lifecycle, and persisted Program Analysis query path.
- Updated `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` with the full RPC-suite evidence and clarified that large-project latency and scale acceptance remain open.

#### Problems and Resolutions
- The build produced warning C4834 at `runtime/rpc/tests/integration/backend_service_search_tests.cppm:446` because a `[[nodiscard]]` result is discarded. It did not fail compilation or tests and is outside this task's modified files.
- The C++ module rebuild required about 2 minutes and the full RPC CTest matrix another 8.8 minutes. This mode redundantly runs the unsplit executable in addition to three shards; all four passed, so no failure required triage.

#### Validation
- Passed: `build.bat rpc_tests --test --snapshot-mode=VERIFY`; CTest passed all 12/12 registered tests in 527.28 seconds.
- The unsplit `recode_runtime_rpc_tests` passed in 415.29 seconds. Three shards passed in 222.57, 308.00, and 351.61 seconds respectively.
- Dedicated Program Analysis targets passed: PSM (18.78 s), CALLIND (10.34 s), DFG (9.12 s), and transparent value-flow (7.03 s). Debugger passed in 11.15 s; Listing change type in 17.30 s; project migration in 29.94 s; function layout in 7.91 s.
- Optional stress tests were disabled by default and not run by this command. The prior full project suite and Global DFG suite also passed in this continuation.

#### Performance and Process Reflection
- This validation occupied about 11 minutes wall-clock. CMake/vcpkg setup took several seconds; C++ module scanning/building consumed roughly 2 minutes; CTest consumed 527.28 seconds. CTest itself ran the unsplit executable and three shards redundantly, as configured by `rpc_tests` mode.
- Four shard processes ran concurrently at roughly 0.5-1.0 GiB each; peak observed combined working set was about 2.8 GiB. No memory pressure or storage failure occurred.
- Test completion was collected in bounded 30-second increments because the command runner returned a session ID for the long full suite. This avoided repeated short polling. The full RPC mode should be reserved for integration milestones; focused Program Analysis test targets are better for inner-loop changes.
- No agents, frontend edits, commits, rebases, or worktree conflicts occurred.

#### Final Outcome
The complete registered backend RPC test mode passes 12/12, including all dedicated Global DFG/PSM RPC integration targets and the full existing RPC suite/shards. The verified result is recorded in the integration plan. Large-project latency percentiles, real-program P12 scale, dense 200k-function memory certification, and P2 whole-build residency remain open.

### Dense-scale safety preflight recheck - 2026-11-17 11:50 UTC

#### Task Statement
Before considering the dense 200,000-function release gate, recheck available physical memory, system commit headroom, and scratch-disk capacity. Do not run a fixture that explicitly requires more commit headroom than is available, and do not weaken its admission policy merely to obtain a passing result.

#### Execution Timeline
- 11:50 UTC: checked current host memory and C: free space after all default project, Global DFG, and RPC suites completed.

#### Implementation Details
- No code changed. Added the current measured preflight evidence to the integration plan so its dense-scale status reflects the present host, not an older sample.

#### Problems and Resolutions
- Available physical memory was 9.62 GiB and available commit 10.84 GiB, below the dense fixture's 24 GiB commit requirement. C: had 36.89 GiB free, above its 20 GiB scratch requirement. The dense test was intentionally not launched; no admission threshold was changed.

#### Validation
- Passed: read-only Windows memory and C: capacity query.
- Not run: dense 200k stress case, because its checked-in preflight cannot pass with current system commit headroom.

#### Performance and Process Reflection
- The preflight took under one second and produced no large artifacts. The preceding RPC matrix is the only long validation in this continuation.

#### Final Outcome
The release-scale dense 200k gate remains unverified due insufficient available commit memory on this host. Disk headroom is sufficient. The integration plan now records the measured blocker and explicitly retains the normal admission rule.

## Progress Update - 2026-11-17 12:05-12:30 UTC

### Execution Timeline

- Replaced per-block nested vectors in the detached Class Recovery CFG projection with compact rows and two shared PMR coordinate arenas; exact reserves are established before spans are bound and machine-space ownership is checked.
- Ran focused and full Class Recovery validation, then the opt-in 10,000-function representative-density test.
- Corrected CFG lifecycle observability after confirming that clearing PMR vector rows does not return monotonic mapped pages until the graph-projection scope is destroyed.
- Attempted the dense 200,000-function gate. A first CTest filter accidentally matched no test because the case is registered with the DISABLED_ prefix; inspected LastTest.log, recorded the false positive, and reran using the supported --run-disabled path. The correctly selected case was skipped by its unchanged system-commit guard.

### Implementation Details

- Updated services/class-recovery/src/class_recovery_service.cppm, services/class-recovery/tests/class_recovery_tests.cppm, and services/class-recovery/src/README.md.
- FunctionWorkBlock retains stable ID, loop-header status, up to two function-relative instruction offsets, and a span of operation IDs. Compact verified blocks retain only their head and a distinct function-entry coordinate when needed; fallback blocks preserve complete operation membership.
- The residency test verifies row/offset/operation capacity totals, storage strategy, logical-reference clearing, and physical-release status. The physical-release attribute remains false at the intermediate CFG-consumer stage; the mapped arena is released later with graph projections.

### Problems and Resolutions

- The first dense-tier command returned success while selecting zero GoogleTests. LastTest.log exposed the empty filter match; the command was repeated with --run-disabled and the exact DISABLED_ test name. That real test was then skipped, not passed, because the system exposed 10,538,999,808 bytes of available commit against the test's 24 GiB floor.
- A preliminary PowerShell calculation overstated commit headroom; the test's Windows memory sampler is authoritative. The production and stress-test admission thresholds were left unchanged.

### Validation

- .\build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.*: passed; final targeted CTest targets 2/2, 1.82 seconds total test time. The later final rerun rebuilt the changed service and test module.
- .\build.bat class_recovery --test --snapshot-mode=VERIFY: passed all 3/3 registered Class Recovery CTest targets, 119.92 seconds total.
- .\build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity: passed the selected 10k/500k sample; CTest 2/2, 144.22 seconds. Generated performance report: build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md.
- .\build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity: invalid validation selection; LastTest.log showed zero tests, so this is not recorded as a pass.
- .\build.bat class_recovery --test --run-disabled --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity: selected exactly one case; skipped at startup by the 24 GiB commit guard. Loader identity and Mermaid validation passed 2/2, 66.37 seconds.
- git diff --check on the edited service, test, and module README passed; Git emitted only its expected LF-to-CRLF working-copy notices.
- Earlier progress entries document the already-passing Global DFG, RPC, project, and sparse 200k checks; they were not repeated for this detached CFG storage refinement.

### Performance and Process Reflection

- The focused change took about 25 minutes wall-clock from the 12:05 UTC checkpoint through documentation and reporting. Most active time was building and waiting for the large MSVC module graph; the final focused test command unexpectedly spent about 153 seconds in CMake configuration and roughly another 190 seconds rebuilding before its 1.82-second CTest run.
- The full Class Recovery suite took 119.92 seconds; the 10k density CTest took 144.22 seconds and reported a 109.032-second semantic build. Dense validation took about 66 seconds including paired Mermaid validation, but the dense case itself skipped immediately at its resource guard.
- One empty GoogleTest selection cost about 27 seconds and a second CMake configuration. Checking the exact test log before treating CTest's aggregate success as evidence corrected the mistake. No parallel agents or worktree conflicts were involved.

### Final Outcome

- Compact detached CFG rows are implemented, documented, instrumented, and covered by a final focused residency test. The complete Class Recovery suite and 10k density tier passed.
- The dense 200k/10M tier is still blocked by the machine's current commit headroom and was not forced. This improvement narrows one P2 allocation family but does not close whole-build P2 residency, dense P12 certification, or the overall runtime-integration plan.

## Progress Update - 2026-11-17 12:43-12:59 UTC

### Execution Timeline

- Reviewed the shared `SemanticMappedScratchArena` ownership model and the three intermediate projection cleanup stages (CFG blocks, local entry reads, and memory accesses).
- Corrected local-read and memory-access span/log terminology so `clear()` is not described as physical reclamation. Added explicit logical-clear and physical-release attributes; the retained capacity estimate is named accordingly.
- Consolidated P-code storage-elision state into the compact operation descriptor and used a reusable handoff-only byte vector, which is released after each projection handoff pass completes.
- Updated module README and integration plan with allocator-lifetime semantics and the remaining scale limitation.
- Ran the filtered Class Recovery residency validation after the edits.

### Implementation Details

- Updated `services/class-recovery/src/class_recovery_service.cppm`, `services/class-recovery/tests/class_recovery_tests.cppm`, and `services/class-recovery/src/README.md`.
- Local entry-read and memory-access release spans now say `references_cleared`; each reports `logical_references_cleared=true`, `physical_release_completed=false`, and an estimated retained vector-capacity byte count. Their PMR rows are cleared after their final semantic consumers, but the mapped monotonic backing survives until the graph-projection arena is released.
- `FunctionWorkPcodeProjection::storage_operands_elided` replaces the persistent byte-per-operation `FunctionWork` vector. A reusable `std::vector<uint8_t>` is used only while handing off one function at a time and its capacity is swapped away before identity indexing.
- Added test assertions for both lifecycle flags on local entry reads and memory accesses, and retained the existing mapped-vs-heap semantic parity assertion for the P-code row change.

### Problems and Resolutions

- A broad README patch did not match because nearby documentation had changed. Reapplied the edit against a narrower exact paragraph; no source was overwritten.
- A focused CTest invocation also starts the loader-identity executable, which has no test names matching the Class Recovery residency filter. The actual Class Recovery test executable ran all 10 requested residency cases successfully; the unmatched auxiliary target contributed zero tests and is not counted as validation evidence.
- No product failure or environment blocker occurred in this validation.

### Validation

- Passed: `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/src/README.md` (Git reported its expected line-ending conversion notice only).
- Passed: `build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.*`; all 10 residency tests passed in 0.108 seconds; CTest reported 2/2 targets complete in 1.82 seconds. The loader-identity executable matched zero tests under this filter.
- The build/reconfiguration command took about 207 seconds wall-clock, including roughly 9.5 seconds of CMake configure/generate and about 196 seconds of module rebuild/link work; the selected CTest cases took 1.82 seconds.
- Not repeated: full Class Recovery, Global DFG, RPC, and frontend suites. This slice changed PMR lifecycle telemetry/assertions and compact operation metadata only; earlier complete suite evidence remains in this report and the plan. The dense 200k representative-density test remains skipped by its unchanged available-commit admission guard.

### Performance and Process Reflection

- This continuation took about 16 minutes from source review to report update: roughly 6 minutes inspecting allocator lifetimes and existing test coverage, 4 minutes editing and checking, 3 minutes 27 seconds rebuilding, and the remainder on validation-log inspection and documentation.
- One initial README patch failed to apply due to stale surrounding text and cost less than a minute; a narrower patch succeeded. No test/build retry occurred. The C++ module rebuild dominated wall time; the actual 10-test execution was fast.
- No agents, frontend edits, worktree conflicts, or duplicate implementation work occurred.

### Final Outcome

- The cleanup telemetry no longer implies that intermediate PMR vector `clear()` returns physical memory. Tests lock in the correct lifetime distinction, and P-code elision state no longer retains a corpus-sized side vector.
- These changes do not close the plan's P2 whole-build residency or dense P12 gate. The 200,000-function representative-density test still requires more available commit memory than this host provides. Further implementation and release-scale validation remain necessary.

### Earlier validation completed in this continuation

- The full registered Class Recovery CTest suite passed 3/3 after the compact P-code row layout change; total test time was 90.02 seconds.
- The opt-in `ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity` test passed after that layout change. CTest completed in 126.10 seconds; semantic build time was 96,361 ms, sampled private-memory growth was 893,079,552 bytes, sampled working-set growth was 1,125,543,936 bytes, and graph scratch was 121,840,000 allocated / 134,283,264 mapped bytes.
- These are machine-dependent samples and are not a controlled before/after comparison. They cannot be used to claim that the inline P-code flag caused a whole-build memory reduction. The dense 200k fixture remains skipped by its unchanged available-commit guard.

## Progress Update - 2026-11-17 13:00-13:16 UTC

### Execution Timeline

- Audited the detached graph owner and its consumers. No `FunctionWorkGraphProjection` owner copies were found; call/process work records resolve through `FunctionWork` indexes and borrowed references.
- Changed the per-function graph owner from `shared_ptr` to `unique_ptr`, added a compile-time no-copy/unique-owner invariant, and exposed ownership shape in release telemetry.
- Added a residency assertion for unique ownership and owner-slot size, and documented the fixed-row effect and limits.
- Ran the complete Class Recovery CTest mode, including its generated Mermaid validation.

### Implementation Details

- Changed `services/class-recovery/src/class_recovery_service.cppm` so each detached graph has a single owner. On 64-bit builds the `FunctionWork` owner slot is one pointer rather than two, saving 8 bytes per row (1.6 MB at 200,000 rows), plus implementation-specific shared-control-block storage. `make_unique` still performs one combined graph-object allocation; no allocation-count decrease is claimed. Removing shared ownership bookkeeping may slightly reduce CPU work, but no speed improvement is claimed without a benchmark. Disk usage is unchanged.
- Updated `services/class-recovery/tests/class_recovery_tests.cppm` to assert the lifecycle span identifies unique ownership and reports one pointer word.
- Updated `services/class-recovery/src/README.md` and the integration plan with the bounded saving and explicit P2 limitation.

### Problems and Resolutions

- Two patch attempts missed due to a mistyped path and stale surrounding text; both were corrected with narrow patches. No partial file rewrite occurred.
- No product test failure or environment blocker occurred.

### Validation

- Passed: `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/src/README.md`; Git emitted only its normal LF-to-CRLF working-copy notice.
- Passed focused: `build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryResidencyTest.*`. All 10 residency GoogleTests passed (108 ms test time); CTest completed in 1.92 seconds. The auxiliary loader-identity executable had no cases matching this filter and is not counted as test evidence.
- Passed full: `build.bat class_recovery --test --snapshot-mode=VERIFY`. CTest passed 3/3 targets in 125.38 seconds. The main executable ran 327 tests: 326 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was skipped by its quota guard; three opt-in cases remained disabled by default. Mermaid validation parsed 6,530 diagrams across 893 Markdown reports.
- Not repeated: Global DFG and Runtime/RPC suites because this change is confined to Class Recovery's private graph owner and its telemetry; their latest passing evidence is recorded earlier in the integration report/plan. Dense 200k validation remains skipped under the unchanged system-memory guard.

### Performance and Process Reflection

- This slice took about 16 minutes wall-clock: approximately 4 minutes of ownership/lifetime review, 3 minutes of editing/documentation, 150 seconds for the focused module rebuild, 125 seconds for the full Class Recovery CTest mode, and the remainder for checking logs and updating reports.
- The focused and full C++ commands were each run once. The focused rebuild spent more time compiling modules than executing tests; the full-suite run was reserved for the ownership change's broad semantic check. Two failed patch-context attempts cost under a minute total. No agents, frontend work, or worktree conflicts occurred.
- The expected fixed-row saving at 200,000 functions is about 1.6 MB plus allocator-specific control-block storage. No large-scale runtime or CPU benchmark was run for this small ownership-layout reduction, so no measured speed or whole-build RAM claim is made.

### Final Outcome

- Detached graph ownership is now single-owner, checked at compile time and exercised by the residency test. Full Class Recovery and report Mermaid validation pass.
- P2 whole-build residency, dense 200k representative-density, real-program P12, and other plan gates remain open. This refinement is a measured-design step, not completion of the integration objective.

## Progress Update - 2026-11-17 13:16-13:21 UTC

### Execution Timeline

- Audited the paginated DFG/PSM reader-pin contract against the project-session garbage collector and the program-analysis catalog/store implementations.
- Corrected one stale RPC API statement that contradicted the existing bounded, journaled physical-retirement implementation.
- Rechecked the current dense-scale admission headroom. The machine had about 11.6 GB available commit against the unchanged 24 GB admission requirement, so the opt-in 200,000-function dense test was not launched.

### Implementation Details

- Updated `runtime/rpc/API.md` to describe eligible bundle retirement, pin/grace/reachability checks, bounded PSM snapshot and row cleanup, DFG ObjectStore pack cleanup, and the body/page/snapshot orphan reconcilers. The text preserves the real unresolved validation items.
- Appended corresponding evidence to `todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md`.

### Problems and Resolutions

- The RPC API text had fallen behind implementation: it said physical garbage collection did not exist. The durable worker and catalog methods confirmed that it does. Documentation now reflects the code without overstating its still-unvalidated filesystem-exhaustion, cross-process, and scale behavior.

### Validation

- Passed: `git diff --check -- runtime/rpc/API.md`.
- Passed: `rg -n "This protects generation reachability for a future collector|physical generation/ObjectStore garbage collection is not implemented yet|durable analysis collector uses these pins" runtime/rpc/API.md`; the obsolete claim was absent and the current collector description was present on line 240.
- No build or test was run because this change updates documentation only.

### Performance and Process Reflection

- This documentation audit took about five minutes: roughly three minutes reviewing the worker/catalog code, about one minute correcting and checking the API text, and about one minute recording the plan/report update and host preflight. These timings are estimates from the task session.
- No build/test retries, agents, worktree conflicts, or duplicate work occurred. The dense stress lane was intentionally not attempted because its built-in available-commit guard remained unsatisfied; lowering that guard would invalidate the resource-safety test.

### Final Outcome

- RPC documentation now matches the implemented reader-pin-aware, restartable generation collector and states the remaining operational validation gaps.
- The integration goal remains active. Whole-build P2 residency, the dense 200,000-function baseline, real-program validation, physical filesystem-exhaustion fault injection, and cross-process GC/query stress remain open.

## Progress Update - 2026-11-17 13:21-13:28 UTC

### Execution Timeline

- Checked resource headroom before the density run: C: had 38,220,210,176 free bytes and the host had 11,943,911,424 available physical bytes, above the 20 GiB scratch and 4 GiB memory preflight floors for this 10k lane.
- Explicitly enabled the opt-in stress suite and ran the 10,000-function, 500,000-operation representative-density case.
- Inspected the generated performance artifact and recorded the measured semantic-build and process-memory values in the integration plan.

### Implementation Details

- No product source changed in this step. The run validates the current Class Recovery projection, mapped scratch, durable identity/index spill, and report path after the recent unique-owner changes.
- The generated artifact is `build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md` (ignored build output, not a source deliverable).

### Problems and Resolutions

- None. The selected opt-in stress test passed; no test failure or environmental denial occurred.

### Validation

- Passed: `build.bat class_recovery --test --include-stress-tests --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity`.
- CTest passed 2/2 selected registered targets in 198.43 seconds; the density case ran in `class_recovery_tests`. The auxiliary loader-identity executable passed but is not counted as coverage for that filter.
- Generated report records 10,000 functions, 500,000 Low P-code operations, 121,840,000 allocated / 134,283,264 mapped projection scratch bytes, 163,767 ms semantic-build duration, 894,885,888 bytes peak sampled private growth, and 1,132,797,952 bytes peak sampled working-set growth.
- `git diff --check -- runtime/rpc/API.md todo/class-recovery/RECODE_GLOBAL_DFG_PSM_RUNTIME_INTEGRATION_PLAN.md` passed with only the existing LF-to-CRLF notice for the plan.
- The 200,000-function density lane was not run: available commit remained below its 24 GiB built-in guard. This successful 10k case is not a substitute for that gate.

### Performance and Process Reflection

- This continuation took about seven minutes from the API audit through test/report recording. The CTest/build command took about 3 minutes 18 seconds by command-session elapsed time; CTest itself reports 198.43 seconds. Roughly one minute was spent on stress-lane preflight and invocation, about four minutes on the running build/test, and the remainder inspecting the generated report and updating documentation. Wall-clock breakdown is approximate because commentary and tool-call time overlap.
- The first CTest output was silent while the long-running fixture executed; the same live command session was observed to completion once it returned. It was not restarted. No failed command, test retry, agent, or worktree conflict occurred.
- The measured 10k memory peak is around 0.895 GB private growth and 1.133 GB working-set growth. The 163.8-second build duration is higher than some prior samples; differences are machine/run dependent and no controlled speed or memory improvement is claimed.

### Final Outcome

- The current implementation passes the available representative-density lane and emits detailed whole-build memory and scratch-lifetime evidence.
- The integration objective remains active. P2 whole-build bounded residency, dense 200,000-function validation, real-program validation, and cross-process/storage-exhaustion release checks remain open.

**Node-anchor validation memory refinement (2026-11-17 14:12 UTC):** A compact-snapshot probe exposed a likely whole-program validation cost center: `validate_model_handles` retained a `std::map<string,string>` entry (anchor plus canonical preimage) for every semantic node. Replaced it with a dense vector of fixed 32-byte digest keys and occurrence ordinals, sorted once; exact canonical material is reacquired only for equal digest keys. This preserves duplicate-anchor versus digest-collision diagnostics while avoiding per-row tree/string allocations. Focused build and the 1k snapshot probe are running; performance benefit and behavior remain unverified until they finish.

**Paused work update (2026-11-17 14:31 UTC):** Replaced whole-node `std::map` collision bookkeeping in compact snapshot validation with sorted fixed-width SHA-256 digest keys and added a dedicated node-anchor validation span. Updated service/test README notes. The opt-in 1,000-function compact snapshot probe passed: 103,000 occurrences, 104,000 relations, 61,229,545 encoded bytes, 1,802.5 ms in node-anchor validation, 6,629 ms total compact encoding, sampled private/working-set growth 154,632,192 / 107,061,248 bytes. Snapshot codec/publication filter passed 7 GoogleTests (CTest target 21.94 s); full Class Recovery including Mermaid validation passed 3/3 CTest targets (112.55 s); Global DFG passed (2.02 s); project/program-analysis storage tests passed (76.85 s). The earlier 10k snapshot attempt still has no fresh result after the optimization; its pre-optimization run was stopped at 20 minutes. A focused RPC build was stopped at the user's pause request while at 418/420 build steps, before tests started. No full RPC result is claimed. `git diff --check` passed with repository CRLF-conversion warnings. Worktree retains extensive pre-existing/ongoing integration changes; nothing was staged or committed.

**Process reflection update:** This resumed slice spent about 19 minutes on repeated module dependency rebuilds and test execution; focused builds each invalidated broad C++ module dependents, so RPC compilation expanded to 420 steps. The 1k codec sample used for iteration was bounded and passed. The 10k snapshot diagnostic was not repeated because its earlier 20-minute run had no usable output. Next session should first finish the partially built RPC target using the existing build tree, run the four isolated program-analysis RPC tests, then continue the open scale and plan acceptance gates; avoid changing dependency-heavy module interfaces unless necessary.

**Paused status:** User explicitly requested pausing the active goal. Open work includes completing focused RPC tests, fresh 10k snapshot/storage measurement, remaining integration acceptance and frontend verification, plus final plan/report reconciliation. Do not report the implementation plan complete.
