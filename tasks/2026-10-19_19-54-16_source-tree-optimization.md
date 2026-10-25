+# source/tree Optimization Plan and Execution Report

## Task Statement

The user requested a detailed Markdown optimization plan for the source/tree RPC, covering all plausible optimization approaches. After writing the plan, begin applying and measuring optimizations in stages. Launch the real integrated Extension Host with pnpm run dev:extension:real:ready and use RPC/Grafana evidence to reduce the previously measured approximately 30-second source/tree handler to a few seconds. The user asked to set a goal.

The user attached a screenshot containing this task: “Good. Then prepare a detailed .md file with an optimization plan for source/tree. Include every possible optimization approach. Then start applying different optimizations and measuring speed (run dev:extension:real:ready). We need to reduce 30 seconds of work to a few seconds. Set a goal.”

Work in the paired storage-scaling backend/frontend worktrees. Preserve and reuse the existing build directory. Treat RECODE_AUTO_FUNCTION_GENERATION_LIMIT=0 as disabling automatic project-wide function decompilation; do not assume that it disables the source/tree endpoint itself. Keep implementation focused on measured costs and report any limits or unfinished validation. The target is a few seconds, with a stretch target below 3 seconds on the same sample PE and project.

## Optimization Plan

### Baseline and measurement discipline

1. Reuse the recorded source/tree baseline: rpc-agent wall time 28.78 seconds and backend handler time 27.996825 seconds. Keep the same project, input image, source version, generation flags, and warm/cold cache state for before/after comparisons.
2. Separate the RPC timeline into client queue/send, backend dispatch queue, BackendService handler, source-tree preparation, publisher stages, response construction, JSON serialization/transport, and UI wait. Do not attribute client wait to the handler without matching span timestamps.
3. Record bounded aggregate counters and durations: data-type count, type-file count, function count, artifact-cache hits/misses, manifest hits, rows/pages queried, projection snapshot count, PRAGMA count, filesystem stat/read/write/remove counts, output file count, response bytes, and generation mode. Do not emit spans per function or per SQL row.
4. For every candidate change, run one bounded probe against the same live PE, correlate operation_id and trace_id in Grafana, compare the backend handler duration and frontend end-to-end duration, and note cache state. Do not repeat huge source/tree payloads without suppressing or summarizing output.

### Candidate optimizations, ordered by evidence and likely return

#### P0: Attribute the 28-second handler before changing behavior

- Build and run the source-tree aggregate diagnostics already added to the worktree. Compare inventory preparation, type publication, global-header preparation, function inventory/publication, manifest work, and finalization.
- Add a single aggregate database diagnostic for query/snapshot/PRAGMA counts and accumulated database time if the existing spans cannot identify where calls originate.
- Add bounded filesystem and result-size counters where timings suggest file enumeration, existence checks, writes, or response construction.
- Inspect the generation flags and report them with the aggregate summary so the trace remains useful even when nested spans are dropped.
- Use sampling/profiling only after timings identify a CPU-bound stage. Avoid per-item tracing and high-memory profilers on the user's constrained machine.

#### P1: Remove repeated database work

- Find repeated projection.query_snapshot and PRAGMA loops in the measured source/tree operation. Identify callers and SQL statements before rewriting.
- Replace per-entity snapshots with batched reads, joins, and bounded page reads. Fetch a whole type-file/type binding set in a small number of statements instead of re-opening a snapshot for each binding or entity.
- Reuse a request-scoped read snapshot/connection when the storage contract permits it; avoid repeated schema introspection and PRAGMA setup on the hot read path.
- Check SQLite EXPLAIN QUERY PLAN and add targeted indexes only for demonstrated scans or sorts. Keep indexes aligned with actual predicates and ordering; measure write/storage overhead.
- Avoid querying artifacts one function at a time when a batch cache or manifest can answer availability for the complete function set.
- Keep all database work bounded by selected entities or current source revision; never load unrelated analysis payloads merely to render a file inventory.

#### P1: Cache stable source-tree inputs safely

- Cache type-to-file bindings, normalized type groups, global-symbol inventory, and function path records by project identity and source/model revision.
- Cache manifest validation and artifact-presence summaries; avoid repeating filesystem checks for every function on every source/tree call.
- Reuse the last canonical GeneratedSourceTree response for an unchanged revision, or compute a compact revision-keyed tree snapshot and return it without rebuilding JSON/file objects.
- Invalidate narrowly on type/global/function mutations and project reload. Keep revision checks explicit so stale inventory is never presented as current.
- Coalesce concurrent identical source/tree requests with single-flight behavior rather than repeating the same scans.

#### P1: Make filesystem publication incremental

- Avoid recursively walking generated directories when a current manifest supplies the expected file set.
- Compare generated content/version/digest before writing; skip unchanged writes and metadata updates.
- Remove stale files only when the source revision changed or a manifest reconciliation is required. Batch removals and avoid repeated directory creation/existence checks.
- Keep generated-root setup and manifest writes atomic and preserve user-owned directories.
- If publication work is only needed for a selected source entity, publish that entity rather than reconciling the entire tree.

#### P1: Reduce inventory and response cost

- Measure response JSON size and encoding time independently. Reserve arrays/maps and avoid copying large function/type records while assembling the response.
- Add an inventory-only or incremental/delta RPC shape if consumers do not need absolute paths and full metadata on every refresh. Keep API changes additive and update contracts/docs/tests.
- Consider pagination or query filters for very large projects so the frontend can request visible or searched entities instead of receiving every function record.
- Keep source/tree/status lightweight and separate from bulk inventory generation. Return generation progress without attaching all source text.
- Prefer stable file IDs plus relative paths where the frontend can derive other fields. Do not remove fields until call sites and API contracts are mapped.
- Avoid generating or returning function source bodies from source/tree; return inventory metadata and let source/refreshEntity materialize one requested function.

#### P2: Avoid unnecessary source/tree calls and duplicate work

- Audit every frontend call site and trigger condition. Skip refreshes when source/model revision has not changed.
- Deduplicate startup, post-analysis, editor-watcher, and mutation-triggered refreshes; share the in-flight promise and cancel superseded work.
- Replace full refreshes after one-file changes with source/tree/status, source/refreshEntity, or a targeted changed-file result where semantics allow.
- Do not initialize the generated-source provider when no feature needs generated files, if activation architecture permits lazy initialization.
- Keep explicit Generate All as the only project-wide generation entry point when automatic generation limit is zero.

#### P2: Improve the serialized RPC path

- Measure queue wait separately from handler time. The current stdio server handles frames sequentially and BackendService serializes request/state access, so one expensive source/tree blocks unrelated calls.
- Optimize source/tree first. If queue delay remains significant, consider allowing independent immutable reads to run concurrently using a revision-pinned snapshot and narrower locks.
- Keep mutations serialized and preserve a consistent model/source revision. Do not simply remove request_mutex_ or state locks; define ownership and invalidation rules first.
- Consider moving expensive inventory computation to an immutable snapshot/worker and returning the last completed snapshot promptly, while clearly reporting snapshot revision and freshness.
- Ensure cancellation and stale-result rejection work if frontend calls are superseded.

#### P2: Reduce native work only when measurements show it is involved

- Automatic full-function source generation is already disabled by RECODE_AUTO_FUNCTION_GENERATION_LIMIT=0. Verify the effective runtime setting and that normal calls do not pass generateAll=true.
- If one-function artifact repair is active unexpectedly, record its count and duration and prevent repeated repairs per unchanged revision.
- Keep source generation on demand and outside the interactive inventory read where possible. Do not remove required generated source behavior without checking editor, source-map, and mutation workflows.

#### P3: Algorithm and allocation improvements

- Profile identified CPU-heavy loops; replace repeated linear searches such as scanning all types for every type-file binding with a prebuilt ID-to-type map.
- Precompute normalized paths and function file names once per revision.
- Use move semantics and capacity reservation for large JSON arrays and sets; avoid duplicate intermediate vectors and strings.
- Reuse immutable rendered type/global output when content and revision are unchanged.
- Add targeted C++ benchmarks or repeatable integration measurements only for a confirmed hot algorithm, keeping peak RAM bounded.

### Staged execution and acceptance criteria

- Stage 0: Build/relaunch the real Extension Host, record fresh baseline with source-tree stage metrics, generation mode, response bytes, and trace IDs.
- Stage 1: Apply the smallest high-return fix supported by those metrics (expected candidates: repeated projection snapshots/PRAGMAs, redundant inventory/file checks, or duplicate calls). Run only focused tests and rebuild with the existing build directory.
- Stage 2: Relaunch dev:extension:real:ready and compare the same operation and warm/cold state. Check listing, Global Search, generated source, and XREF calls remain correct.
- Stage 3: Continue with the next measured hotspot until the same source/tree scenario is in the low single-digit seconds. If this cannot be reached safely, identify the remaining cost and quantify it.
- Acceptance: no correctness regressions; generation remains disabled at limit zero unless explicitly requested; RPC handler time and user-visible source-tree completion are both measured; source/tree is reduced from approximately 28 seconds to a few seconds; focused tests pass; the real ready extension session is launched at the end.

## Execution Timeline

- 2026-10-19 19:54:16 UTC — Created this report at task start after reading the user's attached screenshot.
- 2026-10-19 19:57–20:02 UTC (approx.) — Launched `pnpm run dev:extension:real:ready` in the paired `storage-scaling` worktrees. The existing `build` directory completed its first RPC build (372 Ninja steps); the script prepared the real analyzed PE workspace and opened the Extension Development Host.
- 2026-10-19 20:02:16 UTC — `project/status` returned `analysisStatus=ready`. Its 13,966.738 ms backend lock wait explained the preceding client delay; the actual handler took 0.029 ms. Startup telemetry confirmed global and component logging settings came from the executable-adjacent dotenv file at TRACE severity.
- 2026-10-19 20:03:02 UTC — Captured baseline `source/tree`, operation `op_f954e5cd5c0e43fca720c301de1254b4`, trace `eb75a0ac782ca0f95ac9412b24feaf46`: RPC-agent wall 22.599 s; backend handler 21.664 s; publisher type stage 21.543 s; 388 type headers, 415 bound type descriptors, 356 functions, 1,101 returned files, and 1,827,766 bytes in the captured RPC-agent text output. Decompilation was not requested (`generateAll=false`, `backgroundGeneration=false`) and the runtime generation limit was zero.
- 2026-10-19 20:05:45 UTC — Captured a second pre-change warm baseline, operation `op_60b62ab7c5ac4cd681a236432a057857`, trace `6158d6ceb4c036eef2c74b40f5376cb2`: backend handler 17.981 s and publisher type stage 17.876 s. The result still rewrote the same 388 type headers.
- 2026-10-19 20:06–20:09 UTC (approx.) — Applied the request-scoped descriptor index and added aggregate type-render/write timing fields. The first ready relaunch failed after 19.0 s because the backend launched by this task still held the shared executable/DLL. Stopped only that task-owned backend process, left its VS Code window open, and reran ready mode. The incremental C++ build completed in 14 Ninja steps and the real Extension Development Host launched successfully.
- 2026-10-19 20:10:10 UTC — Measured the first optimized `source/tree`, operation `op_3262ce0044ee48f68a0d32bade80839e`, trace `44254f1f7bfc0929aa3d8969d0c0c186`: RPC-agent wall 2.127 s; backend handler 1.198 s; type stage 1.080 s; type rendering 17.983 ms; writes 1.011 s. The trace fell from 12,956 to 1,697 spans, and `projection.query_snapshot` spans from 10,529 to 1,623.
- 2026-10-19 20:10:50 UTC — Measured a warm repeat, operation `op_2abb2be8c15a4ccc935cdadbf006023b`, trace `2175e3566f8393deb8170caff3499461`: backend handler 2.653 s; type stage 2.341 s; rendering 89.099 ms; writes 2.146 s. This exposed repeated identical filesystem publication as the next bounded candidate.
- 2026-10-19 20:12–20:24 UTC (approx.) — Added a 16 KiB chunked byte-comparison fast path to skip unchanged generated-file replacement while retaining readonly permissions. Ran the focused RPC test filter twice: the first build failed after 98.4 seconds with a Ninja dyndep/link race (`LNK1104` for an object that was produced in the following step); the retry reconfigured the existing build and passed in about 118 seconds. No new build directory was created.
- 2026-10-19 20:20–20:23 UTC (approx.) — Rebuilt and relaunched `dev:extension:real:ready` after the test-enabled CMake configuration; the production build completed 315 Ninja steps using two jobs, then the real Extension Development Host opened successfully.
- 2026-10-19 20:23–20:24 UTC (approx.) — Measured two same-project warm `source/tree` calls: operation `op_bc5c80f30d1a4607be1d9fefd7ce28ed`, trace `4126e941cbcba82bf5c5c80a0f55601d`; and operation `op_73759d61ad1341bda73ff155978e7ede`, trace `53c1c36c94e2b50dadaf962627575a3b`. Backend handler times were 0.623 s and 0.718 s; type writes took 0.434 s and 0.517 s. Compared with the pre-candidate warm run (2.653 s handler, 2.146 s type writes), both probes were faster, so the unchanged-file candidate is retained.
- 2026-10-19 20:24 UTC — Completed `git diff --check`; the report records both measured candidates, focused validation, and the remaining limits.

## Implementation Details

The first measured optimization is in [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) and [`runtime/rpc/service/source/text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm). `source_tree()` already had the complete immutable type inventory, but its callback constructed a new generated-text context for every one of 388 type files. Each context reopened a project query and enumerated every type-file binding; dependency and spelling callbacks then resolved referenced types through the query repeatedly. The optimized path builds one request-scoped ID-to-descriptor pointer index from the already-loaded type vector and shares one render context for the complete publication. The borrowed references remain scoped to the synchronous `source/tree` call, avoiding an additional project-sized type copy.

The before/after telemetry supports retaining this candidate: source-tree backend handler time fell from 17.981 seconds on the pre-change warm baseline to 1.198 seconds on the first optimized run, with the type stage falling from 17.876 seconds to 1.080 seconds. The query-snapshot span count also fell from 10,529 to 1,623. This is a measured reduction of about 93.3% in handler time (warm baseline versus first optimized run).

[`runtime/rpc/service/source/tree.cppm`](../runtime/rpc/service/source/tree.cppm) now records aggregate render time, write time, total generated type bytes, and type-file write count. This exposed the next remaining cost: on the warm optimized repeat, 2.146 seconds of a 2.653-second handler was spent replacing 388 already-generated type headers. The second candidate adds an exact, fixed-buffer file-content comparison in [`runtime/rpc/service/source/generated_source_repository.cppm`](../runtime/rpc/service/source/generated_source_repository.cppm), skips replacement when bytes match, and restores readonly permissions only if needed. Its focused regression coverage is in [`runtime/rpc/tests/unit/generated_source_repository_tests.cppm`](../runtime/rpc/tests/unit/generated_source_repository_tests.cppm). Two comparable post-change probes reduced backend handler time to 0.623–0.718 seconds and type write time to 0.434–0.517 seconds, so this candidate is retained. The comparison still reads existing bytes, but avoids temporary-file creation, permission churn, and replacement when content is unchanged.

## Problems and Resolutions

- The first `rpc-agent discover` immediately after launch returned no instance even though the ready script had printed its backend-launch message. A second discovery succeeded with the correct `storage-scaling` workspace; this was a startup publication race, not a failed backend.
- A first `project/status` call was invoked with unquoted `{}` from PowerShell and the RPC agent printed its usage message without sending a request. Quoting the JSON object fixed the invocation.
- A Grafana LogQL attempt used an unquoted dotted structured-metadata field and was rejected with a parse error. Querying the distinctive startup log line instead returned the configuration event and confirmed both `RECODE_LOG_LEVEL` and `RECODE_LOG_LEVELS` came from dotenv.
- The first attempt to rebuild after the initial ready launch failed with `Access is denied` for the backend executable and `abseil_dll.dll`; the task-owned backend still had both files open. Stopping only that backend process released the lock; the VS Code window remained open and the incremental build then succeeded.
- Initial fresh `source/tree` duration varied from 21.664 s to 17.981 s before the code change. After request-scoped lookups, the first call took 1.198 s, while a warm repeat took 2.653 s because file replacement took 2.146 s. With byte-identical publication skipped, two subsequent calls completed in 0.623 s and 0.718 s in the backend; their write stages took 0.434 s and 0.517 s. The candidate reduced both handler and write-stage time in both probes and is kept.
- The initial `dev:extension:real:ready` build emitted existing MSVC `C4251` warnings and a Vite large-chunk warning; the command completed successfully. These warnings did not stop the focused build or RPC measurement.
- Several exploratory commands failed due to incorrect context or syntax: reading `package.json` from the backend root (<1 s), an `rg` path that named a nonexistent `runtime/core` directory (<1 s), and the unquoted empty RPC params noted above (<1 s). All were corrected; no project code failed because of them.

## Validation

- `pnpm run dev:extension:real:ready` completed successfully three times for this task. The initial run built the RPC backend in 372 Ninja steps; a later launch incrementally rebuilt 14 steps in the same `build` folder. One intermediate attempt failed after 19.0 s because the task-owned running backend locked the executable and one DLL. After focused tests enabled the test configuration, the final ready launch rebuilt 315 steps in the same directory with two jobs and succeeded.
- Focused `project/status` returned `analysisStatus=ready`; startup telemetry reported dotenv configuration source and TRACE logging.
- Six bounded `source/tree` probes were sent with `rpc-agent.bat call-file` using `backgroundGeneration=false` and `generateAll=false`; every response was stored outside the chat. Each RPC-agent capture was 1,827,766 bytes. All six traces were inspected through Grafana Loki and Tempo by operation/trace ID.
- Pre-change source/tree: 22.599 s RPC-agent wall / 21.664 s backend handler / 21.543 s type publication stage; warm repeat 17.981 s handler / 17.876 s type publication.
- First optimized source/tree: 2.127 s RPC-agent wall / 1.198 s backend handler / 1.080 s type publication; 17.983 ms aggregate type rendering and 1.011 s writes. Trace span count changed from 12,956 to 1,697; `projection.query_snapshot` count changed from 10,529 to 1,623. The RPC result remained successful and returned 1,101 files, with generation deferred over the configured function limit.
- Warm optimized repeat before the file comparison: 5.437 s RPC-agent process wall / 2.653 s backend handler / 2.341 s type publication; 89.099 ms rendering and 2.146 s writes. Grafana showed only 0.056 ms backend lock wait, so this delay was inside source-tree publication rather than queueing.
- Focused validation command, run twice with `CMAKE_BUILD_PARALLEL_LEVEL=2`: `build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedSourceRepository.PublishesFilesAndReportsFilesystemFailures:RuntimeRpcTypeRendering.*:RuntimeRpcGeneratedFunctionArtifact.*`. The first run failed after about 98.4 s with `LNK1104` because Ninja tried to link before the concurrently-produced SDK test object completed; this was a build-graph race. The retry took about 118 s, completed the reconfigure/build, and passed all three selected CTest entries: `recode_runtime_rpc_tests` (0.18 s), `recode_patch_sdk_tests` (0.07 s), and `recode_patch_sdk_runtime_tests` (0.10 s). The new repository test verifies identical bytes skip the temporary-file path and preserve readonly permissions; changed bytes still publish.
- Two post-candidate RPC-agent `source/tree` probes completed in 1.842 s and 1.816 s client wall time (each capture 1,827,766 bytes): operation `op_bc5c80f30d1a4607be1d9fefd7ce28ed`, trace `4126e941cbcba82bf5c5c80a0f55601d`; operation `op_73759d61ad1341bda73ff155978e7ede`, trace `53c1c36c94e2b50dadaf962627575a3b`. Their Grafana handler durations were 0.623 s and 0.718 s; publication type stages were 0.490 s and 0.587 s, type writes 0.434 s and 0.517 s, and rendering 11.260 ms and 15.958 ms. Both returned successfully with 1,101 files, 844 types, and 356 functions while generation remained deferred.
- The second trace contained 1,697 spans: three SQLite projection snapshots/PRAGMA cycles and 28 indexed entity-page reads, alongside 1,623 lightweight `projection.query_snapshot` wrapper spans. These counts did not translate into a multi-second handler after the changes. No per-item spans were added.
- `git diff --check` passed. Full project tests and stress tests were not run; only the focused filter was used to keep RAM and runtime bounded. The existing `build` directory was reused, with two build jobs.

## Performance and Process Reflection

- Task started 2026-10-19 19:54:16 UTC; final report update was at about 20:25 UTC, for roughly 31 minutes total wall time. The initial integrated build and launch took about 4 minutes 32 seconds; the 14-step incremental build/launch took about 50 seconds; and the final post-test ready build/launch took about 167 seconds. A separate ready attempt lost 19 seconds to a backend executable/DLL lock.
- Investigation and trace review took an estimated 7–9 minutes across baseline attribution, code-path tracing, and post-change comparisons. The request-scoped index/render-context edit took about 2 minutes; the unchanged-file candidate and focused test edit took about 2 minutes; report/documentation updates took about 3 minutes. The two initial RPC probes took 22.8 s and 19.1 s including local RPC-agent formatting. The first optimized probes took 2.3 s and 6.2 s; two post-file-comparison probes took 1.842 s and 1.816 s. For backend performance, Loki/Tempo handler spans were used instead of client wall time.
- One shared `build` directory was reused; no build-t10/build-t11 folders, extra worktrees, stress tests, or full test suites were created or started. No agents were used.
- The focused test build's first attempt lost about 98 seconds to a Ninja dependency race (`LNK1104`); the retry succeeded after about 118 seconds. The separate ready build after changing CMake test configuration completed 315 steps in roughly 167 seconds. These are recorded as failed/retried validation costs, not code test failures.
- Full and stress tests were intentionally omitted: the task requested iterative performance measurements and the relevant focused cases passed; broad suites would add RAM and wait without testing a wider changed contract. No subagents or additional worktrees were used, and the same `build` directory was reused throughout. A similar run can be faster by checking the paired worktree/runtime process before the first build and avoiding the initial build-configuration transition between focused tests and ready mode.

## Final Outcome

Both measured optimizations are retained because each reduced the measured time. The request-scoped type descriptor index and shared renderer lowered a warm handler from 17.981 seconds to 1.198 seconds. Skipping replacement of byte-identical generated files then lowered two comparable warm handlers from 2.653 seconds to 0.623 and 0.718 seconds; the associated type write stage fell from 2.146 seconds to 0.434 and 0.517 seconds. The task target is met: the small ready-mode PE's `source/tree` handler now completes in under one second, and RPC-agent wall time is under two seconds for the same 1,101-file response. Focused repository/type-rendering/function-artifact tests passed and the final `dev:extension:real:ready` session is running. Full/stress tests were not run. Remaining performance work should target larger projects or the roughly 0.5-second current filesystem/read-and-compare stage only if subsequent measurements show it is user-visible. No commit was requested or created.

