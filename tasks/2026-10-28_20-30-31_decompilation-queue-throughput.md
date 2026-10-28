# Decompilation Queue Throughput Investigation

## Task Statement

Investigate why the durable decompilation task queue processes about two tasks per second. Use Grafana logs and traces to find the source of the slowdown, inspect the backend for broad scans or repeated work, and implement a safe optimization. Preserve event-log integrity, concurrent correctness, bounded memory, and existing queue behavior. Validate with focused tests only; do not run the full backend suite.

The user attached a Task Queue screenshot showing 264 pending tasks, 8 running tasks, 8 active workers, a concurrency limit of 8, 85 completed tasks, and a displayed 15-second rolling throughput of 2.68 tasks/s.

## Execution Timeline

- **2026-10-28 20:30:31 UTC** — Started the investigation and created this report.
- **20:31–20:34 UTC (approx.)** — Queried Grafana Tempo for three completed queue executions and inspected the dispatcher spans. Enqueue and capacity-wait spans were negligible; workers were busy, not waiting for queue capacity.
- **20:34 UTC (approx.)** — Followed a 10.06-second task trace. It contained 72 `event_store.read_event` calls totaling 9.51 seconds. `decompiler.prototype.install` contained 35 such reads totaling 4.26 seconds. SQLite `SELECT` spans totaled about 11 ms.
- **20:35–20:42 UTC (approx.)** — Inspected `AppendOnlyLog`, added shared locks for immutable reads, a bounded verified-frame checksum cache, and telemetry for read lock wait and checksum work. Added focused event-store tests.
- **20:43 UTC (approx.)** — First focused runtime build completed but the new cache test failed because the test-only span capture filter omitted `recode.event_store.*` fields. Added that bounded instrumentation prefix.
- **20:43–20:45 UTC (approx.)** — Rebuilt the affected runtime and telemetry dependencies and reran the three focused event-store tests; they passed.
- **20:46–20:48 UTC (approx.)** — Reviewed cache lifecycle more closely and found that each normal append would invalidate all frame checksums. Changed successful appends to advance the file fingerprint while preserving previously verified immutable frames, then extended the regression test to cover this path and external corruption.
- **20:48–20:49 UTC** — Final focused build/test passed; `git diff --check` passed. No full test suite or live RPC run was performed.
- **2026-10-28 20:49:36 UTC** — Final report update. Total elapsed wall time was approximately **19 minutes**.
- **20:55–21:02 UTC (follow-up, approximate)** — Waited for the user's `dev:extension:real:migration` launch, confirmed the live backend was the intended migration fixture, verified TRACE logging was active from `.env`, and queried project, source-tree, and task-queue status over RPC.
- **21:00–21:02 UTC (follow-up)** — Read the completed queue history and correlated recent `task_queue.execute` traces in Grafana. The queue drained without failed or pending tasks; updated this report with measured post-change evidence.

## Implementation Details

### Evidence and root cause

The Grafana evidence identifies event-history reads as the measured hot path in the sampled slow task, rather than SQLite lookup latency or queue dispatch:

- One `task_queue.execute` span lasted **10.061 s**.
- Its 72 `event_store.read_event` spans totaled **9.511 s**, with individual reads up to about **329 ms**.
- The 35 point reads nested under `decompiler.prototype.install` totaled **4.261 s**.
- `decompilation_index.snapshot.type_scope` had six point reads totaling about **827 ms**.
- `source.function.artifact.prepare` had nine point reads totaling about **1.307 s**.
- SQLite `SELECT` spans totaled about **11 ms**. Per-query SQL spans were generally fractions of a millisecond; the surrounding event-store operation dominated.
- Other sampled task executions were **7.546 s** and **7.304 s**. Queue submission/capacity waits were tiny, while the screenshot showed all eight workers occupied.

The point-read path held one exclusive mutex even though it reads immutable indexes and files. Each `read_event` also opened `events.log` and verified the complete containing frame checksum. Nearby event sequences appeared repeatedly in the same frame groups, so the same frame bytes were hashed over and over. SQLite was not the bottleneck in the observed trace.

The pre-change evidence was obtained with Grafana Tempo queries against trace `651cf458268cf087ee379d5f662a2cbe`; large trace payloads were reduced to relevant span names, durations, attributes, and parent relationships. After the user restarted `dev:extension:real:migration`, a live RPC session became available for post-change measurement.

### Post-change live validation

The live project was `test_analyzers_integration.exe` in the user's `dev:extension:real:migration` workspace, not GTA5. RPC reported `project/status=ready`, `taskQueue/status` reported **357 completed, 0 pending, 0 running, 0 failed**, and source-tree generation was idle. The queue's startup backfill tracked 356 functions. The 357 queue records completed over **23.28 seconds** (about **15.34 terminal tasks/s**); worker runtimes averaged **459 ms**, median **350 ms**, and p95 **1.218 s**. The count is queue tasks, not a claim that the project contains 357 functions.

Fresh Grafana traces support the expected hot-path change: sampled post-change queue executions were about **243–613 ms**. Across representative traces, there were 6–46 point event reads per task, all reported `frame_checksum_cache_hit=true`; those reads together took roughly **1.05–11.16 ms**. The earlier sampled 10.061-second task spent 9.511 seconds in repeated event reads. The remaining sampled work is now mainly decompilation and source/artifact publication, rather than event-log verification. These are observations from separate executions and a small integration fixture, not a controlled same-workload benchmark or a GTA5 result.

The live startup record confirmed TRACE logging was configured from `.env`, as required for runtime diagnosis. `project/status`, `taskQueue/status`, `source/tree/status`, and `taskQueue/list` returned successfully. No error or failure was reported by this run.

### Changes

- [`../runtime/event_store/append_only_log.cppm`](../runtime/event_store/append_only_log.cppm) now uses a `std::shared_mutex` for point reads, bounded event batches, revision reads, and history-position reads. Append, flush, close, and operations that invoke visitor code retain exclusive synchronization.
- A fixed-size **256-frame FIFO** caches successful frame-checksum verifications. Each cached state is only a frame offset, not event payloads. The cache is scoped to event-log byte length and modification time. If metadata cannot be read or changes unexpectedly, the next read performs full checksum verification and refreshes/invalidate the cache.
- The append path advances the cache fingerprint after a successful append made by this `AppendOnlyLog` instance, preserving checksums for unchanged prior frames. It only does so when the pre-append fingerprint matches the current cache and the resulting file length equals the exact committed frame length. Failed or unexpected writes do not receive this optimization.
- `read_event` and `read_events` record shared-lock wait, cache hits, unique frames verified, and bytes checksummed. Appends record whether their successful write preserved cached frame checksums.
- [`../observability/cpp/telemetry.cppm`](../observability/cpp/telemetry.cppm) now retains bounded `recode.event_store.*` attributes in test span captures so the runtime tests can verify the cache decision directly.
- [`../runtime/tests/event_store_runtime_tests.cppm`](../runtime/tests/event_store_runtime_tests.cppm) verifies first-read checksum verification, cache hits for subsequent reads, preservation across an ordinary append, concurrent readers returning the requested event identities, cache invalidation and corruption rejection after an external same-size edit, and the existing indexed batch-read behavior.

At the AGENTS.md 200,000-function/10-million-instruction/500,000-reference planning baseline, this change adds no data proportional to project contents. The cache holds at most 256 offsets plus a FIFO and one filesystem fingerprint; estimated retained state is under 32 KiB. It does not cache payloads, add SQLite rows, or change the event-log disk format. The likely speed benefit is avoiding repeat checksum passes over shared frames and allowing read-only worker calls to proceed concurrently. Exact end-to-end throughput improvement remains unmeasured until the backend restarts and a comparable queue trace is captured.

### Relevant source links

- Event store interface: [`../core/contracts/event_store.cppm`](../core/contracts/event_store.cppm)
- Event-log point and batch reads, cache, and append lifecycle: [`../runtime/event_store/append_only_log.cppm`](../runtime/event_store/append_only_log.cppm)
- Provider prototype installation stage: [`../services/decompiler/src/decompiler_impl.cppm`](../services/decompiler/src/decompiler_impl.cppm)
- Event-store tests: [`../runtime/tests/event_store_runtime_tests.cppm`](../runtime/tests/event_store_runtime_tests.cppm)
- Telemetry capture filtering: [`../observability/cpp/telemetry.cppm`](../observability/cpp/telemetry.cppm)

## Problems and Resolutions

- **Initial focused test failure:** `EventLogCachesVerifiedFramesAndInvalidatesOnExternalChange` could not observe its cache-hit span field. The event store emitted it correctly, but test capture deliberately filtered out `recode.event_store.*`. Added this component prefix to the existing bounded test-only capture allowlist.
- **Append invalidation concern:** The initial cache design keyed the cache by event-log size and modification time; normal decompilation appends would therefore clear old-frame checksums between tasks. Fixed by advancing the cache fingerprint only for a verified append from the same instance, preserving previously checked immutable frames. Added coverage for that behavior.
- **Corruption-test determinism:** Same-size external edits need a distinct fingerprint even on coarse timestamp filesystems. The test explicitly advances modification time after changing a byte, then confirms the frame checksum failure remains visible.
- **Runtime verification limitation (resolved for the small migration fixture):** the first implementation pass had no live backend instance, so only pre-change Grafana evidence was available then. On the user's subsequent `dev:extension:real:migration` launch, RPC and fresh Grafana traces confirmed the queue completed without errors and measured the post-change throughput above. Large-project behavior, especially GTA5, remains unmeasured by this follow-up.

## Validation

- **Passed:**
  - `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.EventLogResolvesSelectedEventsFromRebuiltIdentityIndex:RuntimeInfrastructureTest.EventLogCachesVerifiedFramesAndInvalidatesOnExternalChange:RuntimeInfrastructureTest.EventLogReadsSelectedEventsInOneVerifiedBatch`
  - Final CTest target `recode_runtime_tests` passed with those three GoogleTest cases selected; target runtime was **0.27 s**, CTest total **0.30 s**.
  - `git diff --check` passed.
- **Failed attempts and focused retries:**
  - The initial three-test build/test (approximately **88 s**) compiled successfully, but the new test failed on its missing captured telemetry attribute.
  - Direct diagnostic run, `.\build\runtime\tests\recode_runtime_tests.exe --gtest_filter=RuntimeInfrastructureTest.EventLogCachesVerifiedFramesAndInvalidatesOnExternalChange`, took **0.3 s** and confirmed the event span existed while the test-only allowlist hid the cache attribute.
  - Focused rebuild of the new case after widening the test capture prefix took **9.1 s** but still failed because the allowlist change had not been included in that earlier diagnostic build invocation's current test binary; after rebuilding telemetry dependencies, the three-case selection passed.
  - After adding append-preservation coverage, the final focused build/test took **34.7 s** and passed. It rebuilt the event-store/runtime test dependencies incrementally; the full backend suite was intentionally skipped per task constraints.
- No production-scale throughput or memory benchmark was run. The cache's upper memory bound is fixed by construction; GTA5-scale queue throughput and peak RAM still need a large-project runtime trace.
- **Live follow-up validation:** `runtime\\rpc\\rpc-agent.bat discover` identified the running real backend; RPC status/list calls and Grafana Tempo traces were used to measure the queue. The current 356-function fixture completed 357 queue tasks in 23.28 seconds with zero pending/running/failed tasks at inspection. The end-to-end task rate was about 15.34 tasks/s; representative event-read time was 1.05–11.16 ms across 6–46 reads per task. This confirms the regression target on the small migration fixture only; no GTA5-scale throughput or peak-RAM claim is made.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 31 minutes 27 seconds through the live follow-up (20:30:31–21:01:58 UTC); the implementation-only phase took about 19 minutes.
- **Investigation:** approximately 4 minutes of initial Grafana trace inspection/source tracing plus about 4 minutes of follow-up RPC and post-change trace analysis; later code review added about 3 minutes to catch normal-append cache invalidation.
- **Editing:** approximately 5 minutes, including the cache, concurrent read locks, instrumentation, and tests; about 2 minutes to record live results in this report.
- **Build/test waiting:** approximately 3 minutes 40 seconds across the initial failing focused run (~88 s), direct diagnostic (~0.3 s), telemetry/capture retry (~9 s plus an incremental dependency rebuild/test run of ~88 s), and final focused run (~35 s). No build or test was rerun during live runtime validation. Timings for the initial runs are estimated from command session output; final focused run was measured from tool wall time.
- **Validation selection:** only the affected runtime target and three event-store cases were run; this follows the instruction to avoid the expensive full backend suite for this task.
- **Tooling/environment overhead:** the first build reconfigured/rebuilt a broad set of modules and waited on three 30-second command windows. Subsequent focused invocations were incremental. No worktree, agent, merge, or file-conflict overhead occurred.
- **Next time:** extract trace summaries in-tool immediately, inspect the capture allowlist before adding telemetry assertions, and include append lifecycle in cache design/tests before the first compile. A live backend should be available before implementation if a direct before/after throughput claim is required.

## Final Outcome

Implemented concurrent event-log readers and a fixed-memory, append-aware verified-frame checksum cache with targeted telemetry and regression tests. The focused runtime build and all three selected tests pass. Grafana evidence supports the event-store checksum/serialization path as the sampled queue bottleneck; SQLite query time was negligible. The live `dev:extension:real:migration` integration fixture then drained 357 queue tasks in 23.28 seconds with zero pending/running/failed tasks at inspection (about 15.34 tasks/s); recent event-log point reads were all cache hits and took only milliseconds in aggregate. This validates the optimization on the 356-function integration fixture. GTA5-scale throughput, peak RAM, the full backend test suite, and commit remain outstanding; the full suite was intentionally not run for this task.
