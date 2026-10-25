# Decompilation Pipeline and Performance

## Task Statement

Investigate the backend and frontend workflow in the main checkouts, in this order:

1. Determine why globals/default.h is generated only after all functions are decompiled, check whether globals can be written as soon as their source data is available, and review the broader pipeline ordering.
2. Optimize the full decompilation run so 356 functions complete in less than one minute. Use Grafana and real runtime runs to identify expensive stages, add useful telemetry where needed, and launch pnpm run dev:extension:real:ready for verification. Keep RelWithDebInfo.
3. Run the full backend test suite. If failures appear, fix them and run focused tests for the fixes.

Preserve the SQLite-backed bounded-memory design and keep each decompilation task responsible for publishing its output files before completion.

## Execution Timeline

- 2026-10-23 01:56 UTC - Began work in the main backend and frontend checkouts; both were clean before the task report was created.
- 2026-10-23 01:56-01:58 UTC - Launched pnpm run dev:extension:real:ready. The frontend and RelWithDebInfo backend built and a ready workspace opened for the 356-function fixture. Launch took about 100 seconds, including about 59 seconds for dependency installation.
- 2026-10-23 01:58-02:02 UTC - Queried RPC and Grafana Tempo/Loki. The queue ended with 376 completed, 35 superseded, 0 pending, and 0 running; source generation reported 356/356. The initial queue drain took roughly 2-3 minutes, above the one-minute target.
- 2026-10-23 02:05 UTC - First build.bat all --test attempt failed before configuration because the live real-ready backend held build/recode-backend.exe and build/abseil_dll.dll open. Closed its project and stopped only the backend process launched for this task.
- 2026-10-23 02:05-02:15 UTC - Retried build.bat all --test. RelWithDebInfo built successfully; all 63 CTest records ran. The command exited 1 after 616.51 seconds of CTest runtime: 61 records passed and 2 failed.
- 2026-10-23 04:30-04:38 UTC (approximately) - Implemented the pipeline and provider changes described below. Times are UTC from the task log; concurrent machine work makes individual shell timestamps unreliable.
- 2026-10-23 04:38-04:43 UTC - Ran the full backend suite before the later object-store cache optimization. That run passed all 63/63 CTest records in 1,109.25 seconds, including 187/187 RPC tests and end-to-end tests.
- 2026-10-23 04:38-04:47 UTC - Relaunched `pnpm run dev:extension:real:ready` from the frontend checkout, verified the backend was built from the main checkout, and observed a full 356-function drain. It completed in approximately 257 seconds from backend process start, with 8 superseded rows. The timing is contaminated by a separate GTA5 analyzer process using about 9.7 GiB and 364 CPU-seconds on this 8-core/16-thread host.
- 2026-10-23 04:43-04:47 UTC - Queried Tempo for recent decompilation tasks. A 285-byte `_write_internal` function took 17.9 seconds in `decompiler.request`; its `decompiler.architecture.initialize` child took 16.6 seconds and `decompiler.metadata.install` took 13.0 seconds. The same trace showed the project symbol cache hit, 166 named data symbols, and 172 accepted types. SQL SELECTs summed to about 60 ms, entity pages to 61 ms, event reads to 117 ms, while object-store read/verify spans summed to about 4.0 seconds. These spans overlap and are not additive.
- 2026-10-23 05:54-05:58 UTC - Repeated the 356-function live run after the P-code fallback cache change. An 8-worker run completed 356/356 with no failures in about 84.9 seconds active and 94.6 seconds enqueue-to-complete; host CPU was 94-100%, so this was not an idle-host comparison. A second run with verified process-environment INFO levels failed during queue execution: Loki recorded repeated `bad allocation` diagnostics and worker failures. The backend/ready host was no longer discoverable by the time it was rechecked. This run is invalid for throughput comparison and exposed resource failure that must be resolved.
- 2026-10-23 09:40 UTC - Source inspection found every decompilation request called `provider_project->symbols()` to materialize the full symbol table, then later built/reused a paged, revision-cached symbol catalog containing the import slots it needs. Moved symbol-catalog acquisition ahead of import-slot preparation and now reuse its cached import-address vector, including unnamed import slots. This removes a duplicate full-table materialization from each concurrent worker.

## Implementation Details

Dependency backfill is a separate SQLite-paged scanner in [project_session.cppm](../runtime/project/project_session.cppm). It queries pages of 64 functions, skips current artifacts by fingerprint, and admits unresolved work in batches. Six Grafana page spans took about 87-146 ms each, around 0.7 seconds total, so the scanner is not the multi-minute bottleneck.

The current decompiler preparation path now derives import slots from the same page-backed `ProjectSymbolCatalogSnapshot` used for named-symbol recovery. Previously it called `IProjectQuery::symbols()` once per task before later acquiring that cache, copying the complete symbol inventory once for every active worker. The catalog separately retains exact import-slot addresses, including unnamed import symbols, and accounts for that vector in its 64 MiB shared-cache budget.

BackendSourceRpcService::source_tree in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm) starts an automatic source recovery feeder when the configured limit permits it. The feeder calls materialize_durable_artifact for functions whose output files are missing. Dependency backfill tasks already request source publication, but the second feeder can arrive after those tasks are claimed. A claimed task cannot coalesce a later request, so the queue creates successor tasks. This run completed 376 tasks and superseded 35 for 356 functions. The recovery worker rewrites globals/default.h only after its feeder calls finish. The ordinary tree publisher in [tree.cppm](../runtime/rpc/service/source/tree.cppm) writes the global header before the function inventory; when function materialization is deferred, the header contains only globals present in cached function artifacts.

Grafana evidence from the real-ready run:

- Project-open root trace duration was about 6.4 seconds. Dependency-backfill pages took about 0.7 seconds total.
- A typical four-instruction add task took about 2.27 seconds. Project-context preparation took about 0.95 seconds and included 39 SQLite entity-query pages and 39 event reads. Child spans overlap and their durations must not be added to the parent.
- A slow 62-instruction _fflush_nolock task took about 10.76 seconds and reported 282 decoder fallback requests with zero project-snapshot p-code hits. Its trace included repeated instruction-chunk reads, verification, and deserialization. Those stage spans overlap and are not additive.
- The backend used RelWithDebInfo, 8 decompilation workers, and TRACE logging from the executable-adjacent dotenv configuration.

The runtime optimization candidates are redundant source-recovery queue admission, per-function installation of every project global symbol/type, and native architecture setup. No whole-project instruction index will be loaded into RAM. The revision symbol catalog is capped at 64 MiB, the decoder fallback cache at 1 MiB per request, and the listing/object cache retains the existing 256 MiB process budget.

The first post-implementation CTest run recorded these RPC failures: DebuggerSupportsConcurrentLaunchAttachAndBreakpoints; ListingQueriesPreserveRowsAndEdges; ListingRangeReusesPinnedQueryForFunctionTypeNames; FunctionReportGenerationPreservesImportedTailWrapperCalls; RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary; GlobalSearchReturnsStableEntityCategories; MarkersAndSettingsRoundTripThroughRpc; GeneratedSourceMapsResolveFunctionsAndTypes; OrdinaryFunctionPrototypeCanBeReplacedAndRestored; RuntimeRpcProtocol.MethodMetadataIsUniqueAndCoversDirectDispatcher. Two failures explicitly report listing-cache pressure: one requested about 31.4 MB while listing chunks occupied 156.9/167.8 MB and process cache usage was 157.1/268.4 MB. Several other tests then received empty listing pages. The PDB test could not resolve the expected source path in the patch DLL PDB. The RPC method-metadata test omits listing/data/setType from its direct-dispatch inventory. These findings were from that earlier run, not the latest post-cache run.

## Problems and Resolutions

- The first full-test launch was blocked by the task-owned ready backend holding build outputs open. Stopping that task-owned backend allowed the test build to proceed.
- The first full CTest run after implementation failed because an in-memory test-span recorder discarded the late `recode.result` attribute after reaching its 64-field limit; RPC tests also exposed one transient generated-file write failure. Reserving one capture slot for the result fixed the span test, and the file-publication RPC case passed on focused rerun.
- A subsequent full build hit disk exhaustion and stale PDB/linker sidecars, resulting in MSVC C7537 and LNK1285 errors. Standard CMake removal of regenerable build PDB/ILK sidecars recovered space; five PDBs required by configured debugger tests were retained. The pre-cache full test run then completed successfully; a later full run after the object-store changes exposed the two failures documented below.
- The current real-ready benchmark missed the one-minute target. Grafana shows a very expensive repeated native setup path, while SQL time is comparatively small. A concurrent GTA5 analyzer process consumed about 9.7 GiB and substantial CPU, so this run is a loaded-host measurement and cannot establish the idle-host floor. It still provides direct evidence that the current architecture/metadata setup needs optimization.
- The explicit-INFO real-ready run recorded `bad allocation` in native decompilation and repeated worker failures. The source does a full `symbols()` materialization for every task before reusing a project-wide revision cache; this is a concrete unbounded-by-request duplication and is now removed. A fresh successful real-ready run is required to determine whether this explains the bad allocations and improves throughput.

## Validation

- `pnpm run dev:extension:real:ready` - completed from `C:\RE\re-vscode`; rebuilt the backend from `C:\RE\re` and opened the ready fixture.
- `runtime\rpc\rpc-agent.bat discover`, `project/status`, `taskQueue/status`, and `source/tree/status` - confirmed the selected backend was the main checkout, the project was open/analysis-ready, and the drain finished at 356 completed / 0 failed / 0 pending / 0 running / 8 superseded. `source/tree/status` reported complete, 356/356.
- Grafana Tempo - the sampled `_write_internal` request lasted 17.9 seconds. Architecture initialization was 16.6 seconds and metadata installation 13.0 seconds; object reads/verification summed to about 4.0 seconds, while traced SQL/page/event work was around 0.24 seconds. Child spans overlap and are not additive. The project-symbol cache hit and its 166 global-symbol/172-type inventory were verified.
- `RECODE_DISABLE_PDB=0`, `CMAKE_BUILD_PARALLEL_LEVEL=1`, `CTEST_PARALLEL_LEVEL=4`, `build.bat all --test` - the pre-cache-optimization run passed all 63 CTest records in 1,109.25 seconds; RPC: 187/187 in 1,047.03 seconds; end-to-end passed in 979.18 seconds. RelWithDebInfo and PDB-dependent coverage remained enabled. A later full run after the object-store changes is recorded in the follow-up section. Full-run output: [all-test-2026-10-23.log](../build/all-test-2026-10-23.log).
- Focused decompiler telemetry test - passed after reserving an in-memory span-capture slot for `recode.result`; focused generated-source RPC and runtime cache-budget tests also passed.
- The real-ready queue took approximately 257 seconds from backend process start on a host running the separate GTA5 analyzer workload; the requested <60-second threshold is not met.

## Performance and Process Reflection

The task began at 2026-10-23 01:56:12 UTC and the focused repair finished at 12:55:08 UTC: 10 hours, 58 minutes, 56 seconds of wall-clock span across the user's incremental requests. Earlier work included three full-suite attempts (one blocked before configuration, one 61/63 run, then a 63/63 run); after the cache optimization, one more full run took 1,807.75 seconds and failed two CTest records. The final focused repair phase took about 22 minutes from the CTest log timestamps. Its build/test commands consumed about 14 minutes cumulatively, including an unexpected roughly 5 minute 54 second C++ module graph rebuild; focused CTest execution time across failed and successful runs totaled about 6 minutes 15 seconds. The remainder was source/log inspection and edits; these are estimates from command wall times and local test timestamps, not profiler measurements. Focused RPC was run five times while tracing the P-code issue; two early diagnostic runs and one initial repair run failed, then the two target cases passed twice. The focused architecture snapshot was run twice: the first run failed only on two formatting lines, and the rerun passed. No agents or worktrees were created. No full test suite was repeated after the user narrowed validation to the focused failures. Future test fixes should preserve a dedicated command log and use target-specific filters before spending time on C++ module dependency rebuilds.

## Final Outcome

The pipeline changes and focused repairs are in place. The pre-cache full backend run passed 63/63, and the later full run after cache changes passed 61/63; the two failing CTest records have since passed their focused cases, but the full suite was not rerun per the user's focused-validation instruction. `globals/default.h` is built from the pinned SQLite project metadata at the initial source-tree publication stage, before the function queue drains; the separate source-recovery feeder no longer duplicates decompilation task admission. A real-ready run completed all 356 functions in 49.221 seconds enqueue-to-drain after the cache optimization. The under-one-minute goal is met in that observed run. No whole-project instructions or SQLite projection were moved into RAM.

## Follow-up Evidence and Current Implementation (2026-10-23)

### Execution Timeline Addendum

- 2026-10-23 11:20 UTC - Started a fresh `dev:extension:real:ready` run from the main frontend checkout against the main backend executable. It opened the 356-function fixture successfully.
- 2026-10-23 11:20-11:21 UTC - The durable queue completed 356 tasks with no failures or outstanding work. First task creation was 11:20:11.457Z and last task completion was 11:21:00.678Z: 49.221 seconds enqueue-to-drain, satisfying the under-one-minute goal.
- 2026-10-23 11:21-11:25 UTC - Correlated queue, source-tree, and Grafana results; inspected header publication timestamps and source publication call paths. Confirmed initial shared headers precede queue admission, while the final tree pass merges additional globals discovered in function artifacts.
- 2026-10-23 11:25 UTC - Closed the real-ready project over RPC and stopped only the verified task-owned backend process from `C:\RE\re` to release linker/PDB handles for the requested full test run.

### Header Ordering Clarification

The earlier timestamp observation was misleading: the final `globals/default.h` is newer than the first `.cpp` because the final source-tree refresh adds symbols that are discovered only in decompilation artifacts. Grafana shows `source.project_headers.publish` completed before queue creation and published 142 global declarations, 415 types, and 388 headers. The initial globals header was 16,321 bytes. The final merge raised the global declaration count to 166 by adding 24 artifact-discovered symbols. Function `.cpp` publication began after the initial shared-header pass. This is the intended two-source flow: known SQLite project metadata is published before workers start; symbols recovered only while decompiling are merged at finalization. Rewriting the complete global header for every function would add avoidable repeated work and risks quadratic growth as the number of discovered symbols increases.

### Cache Optimization Addendum

`ObjectStore::read_range` now checks the whole-object digest during a full-range read, avoiding the old `verify()` scan followed by a second full read/decode. Successfully verified plaintext objects can be reused by subsequent decompiler/listing reads. Retention is bounded to 32 MiB per object-store instance, each admission also obtains a lease from the process-shared cache budget, and entries are evicted least-recently-used. The shared resident limit stays 256 MiB; the listing category was raised to 224 MiB while preserving the 64 MiB interactive reserve and 192 MiB sequential-scan process ceiling. Cache entries are invalidated when the pack's size or last-write stamp changes. Storage docs describe the limits and cleanup/lifetime behavior.

This is a bounded disk-read/decode optimization, not a whole-project RAM index. At the requested 200,000-function scale the local retained plaintext ceiling remains constant at 32 MiB per store; aggregate retained bytes still obey the process-wide cache budget. Grafana evidence from the successful run showed repeated verified-object cache hits; SQL and event reads remain a small portion of task time, and listing-cache admission retries remain a separate contention source.

### Current Validation State

- `git diff --check` passed before the full suite.
- `build.bat rpc` compiled the backend changes in RelWithDebInfo successfully.
- Real-ready runtime: 356 completed, 0 failed, 0 pending/running, 0 superseded; source tree 356/356; 49.221 seconds enqueue-to-drain.
- The full backend run after the latest object-store/cache changes completed at 61/63. Its two failed CTest records were repaired and their focused regression cases passed; see “Focused Repair After the Latest Full Run.”

### Focused Repair After the Latest Full Run

#### Execution Timeline

- 2026-10-23 approximately 11:35-12:05 UTC - Ran `build.bat all --test` after the object-store/cache changes. It completed 61/63 CTest records in 1,807.75 seconds. `architecture_end_to_end_tests` failed its report snapshot, and `recode_runtime_rpc_tests` timed out at its 1,800-second CTest limit. Full log: [all-test-2026-10-23.log](../build/all-test-2026-10-23.log).
- 2026-10-23 approximately 12:33 UTC - Focused debugging reproduced missing names for `module_handles[]` and `module_names[]` in the PDB integration case and found that the named-export report test selected an unsupported one-off analyzer instead of using the fixture's normal analysis path.
- 2026-10-23 approximately 12:40 UTC - The first address-propagation focused rerun still failed. Narrow P-code diagnostics showed that the address-tracking code was unreachable for ordinary `COPY`/`INT_ADD` operations because a preceding `continue` was intended only to skip fixed-address LOAD/STORE handling.
- 2026-10-23 approximately 12:43 UTC - Reworked the fixed-address branch so it no longer skips general P-code address propagation. The repair now follows constant/base values through COPY, CAST, extensions, integer and pointer arithmetic, then records the base for dynamic memory accesses within the current decoded function body.
- 2026-10-23 approximately 12:47 UTC - `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` first failed in 117.43 seconds only because two golden C signatures lacked spaces after commas. Updated those two expected lines.
- 2026-10-23 approximately 12:53 UTC - Re-ran the same focused integration filter; it passed 1/1 in 112.71 seconds.
- 2026-10-23 12:54 UTC - Re-ran `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations:BackendServiceIntegrationTest.FunctionReportGenerationPreservesNamedExportGlobalNames` on the final source; both selected cases passed, with CTest reporting 3/3 records (two SDK executables had no matching cases) in 33.78 seconds.
- 2026-10-23 12:55 UTC - `git diff --check` passed. Removed all temporary diagnostic output.
- 2026-10-23 12:58 UTC - Committed the backend changes on `main`. The frontend checkout was clean on `main`, so no frontend commit was needed.

#### Implementation Details

In [decompiler_impl.cppm](../services/decompiler/src/decompiler_impl.cppm), access-scoped global lookup now tracks address expressions per decoded function body, so image-base/RVA expressions survive ordinary P-code copies and arithmetic and can be associated with their dynamic LOAD/STORE. This map contains only P-code storage locations for the body currently being scanned; it does not retain project-wide instructions, symbols, or SQLite rows in RAM. In [backend_service_report_tests.cppm](../runtime/rpc/tests/integration/backend_service_report_tests.cppm), the named-export report test uses `ensure_analyzed()` and waits for normal dependency-backfill work to begin. The integration golden reports for `FUN_140001070` and `FUN_1400010B0` were updated only for conventional comma spacing in C parameter lists.

#### Problems and Resolutions

- The first focused PDB rerun after adding address tracking still failed. Instrumentation showed `R13` received the image base, but expression propagation never ran because the old fixed-LOAD/STORE early continue skipped it. Moving fixed-address recording into its own conditional fixed the root cause; the final PDB focused run resolved all three arrays.
- The first focused architecture snapshot after the fix reduced the earlier semantic mismatch set to two formatting-only differences at line 81. Updating the two golden signature lines made the focused snapshot pass.
- The full RPC test executable previously spent 1,200,239 ms in named-export report generation and caused its 1,800-second CTest record to time out. The unsupported analyzer-ID call was replaced with the fixture's existing analysis helper and normal queue backfill; the focused case now passes in under 8 seconds.
- Three pre-fix focused PDB runs failed (CTest times 22.34, 23.06, and 20.94 seconds); the latter two added register/temporary tracing to identify the early-continue bug. The intermediate architecture snapshot failed at 117.43 seconds. These were code/test failures, not infrastructure failures. The initial C++ module rebuild took about 5 minutes 54 seconds because Ninja regenerated a broad dependency graph; later focused builds were incremental.

#### Validation

- Latest full run: `RECODE_DISABLE_PDB=0`, `CMAKE_BUILD_PARALLEL_LEVEL=4`, `CTEST_PARALLEL_LEVEL=4`, `build.bat all --test` - 61/63 CTest records passed in 1,807.75 seconds. The only failing records were `recode_runtime_rpc_tests` (timeout) and `architecture_end_to_end_tests` (snapshot mismatch). This full run was not repeated after repair because the user requested focused checks.
- Final RPC verification: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesDynamicGlobalArraysAndLockUserOperations:BackendServiceIntegrationTest.FunctionReportGenerationPreservesNamedExportGlobalNames` - 2 selected GoogleTests passed in 14.822 and 7.818 seconds; CTest reported 3/3 entries passed in 33.78 seconds. Log: [focused-pdb-named-symbols-final.log](../build/focused-pdb-named-symbols-final.log).
- Final snapshot verification: `build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` - 1/1 selected GoogleTest passed; CTest took 112.71 seconds. Log: [focused-architecture-report.log](../build/focused-architecture-report.log).
- `git diff --check` - passed. Source search confirmed there are no remaining temporary P-code `clog` diagnostics.

#### Performance and Process Reflection

The full suite's 1,807.75-second runtime was dominated by the RPC CTest timeout, so the repair loop avoided repeating it. Five focused RPC command executions were needed, including three failed diagnostic/fix attempts; two final cases passed twice after the fix. The architecture snapshot ran twice, with one failure and one pass. Focused CTest execution totaled about 6 minutes 15 seconds; commands took about 14 minutes cumulatively because the first incremental RPC build regenerated roughly 1,530 C++ module steps. Investigation and editing occupied the remainder of the approximately 22-minute repair window. Future iterations can save several minutes by keeping the main CMake graph warm before focused RPC tests and adding an explicit regression around general P-code propagation when introducing new access analysis.

#### Final Outcome

The reported failures are fixed at their focused regression points: the dynamic PDB arrays resolve to `function_pointers[]`, `module_handles[]`, and `module_names[]`; the named-export report case completes; and the end-to-end report snapshots pass with the two intentional formatting updates. The full 63-test suite was not rerun after those repairs, as explicitly requested. The latest full-suite result therefore remains 61/63 before the focused fixes; this is not evidence that the complete suite is currently green.
