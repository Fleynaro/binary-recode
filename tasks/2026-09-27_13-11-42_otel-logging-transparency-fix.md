# Execution Report: OTel and Logging Transparency

## Task Statement

Audit backend operations through the real VS Code extension and its JSON-RPC HTTP endpoint. Start the frontend with `dev:extension:real:ready`, use `runtime/rpc/rpc-agent.bat` to perform representative operations, retain each returned `operation_id` and `trace_id`, and inspect the matching Tempo traces and Loki logs. Assess whether telemetry is sufficiently detailed, concise, complete, and faithful to the operation. In particular, inspect the decompilation result for the function affected by a symbol rename. Run with the expanded decompiler tracing described in [the decompiler trace task](2026-09-24_16-27-00_decompiler-trace-internals.md). Present the operation-by-operation evidence and any missing or irrelevant telemetry in this Markdown report.

The subsequent implementation steering limited changes to OpenTelemetry and logging. Improve useful information while removing redundant noise without dropping diagnostic detail. Keep the system observable enough to explain what each operation did.

## Execution Timeline

- 2026-09-27 13:11:42 UTC: Started in the paired task worktree and created this report before investigation.
- Read the required extended decompiler trace task, the project observability guidance, and the runtime RPC API.
- Launched the real-ready extension with `RECODE_LOG_LEVELS=decompiler=TRACE`; used the paired worktree backend selected by `rpc-agent.bat discover`.
- Exercised status, function and decompiler reads, a parameter rename, and type creation. Inspected the resulting operation traces and logs in Tempo/Loki.
- The initial 56-function type-create trace exposed a context-stack bug: service/worker spans had escaped into separate roots. The SDK Token destructor already detached context; the wrapper also detached it explicitly.
- Implemented the single-detach fix, preserved the operation context, removed a redundant per-function queue log, and bundled successful decompiler rule rewrites while retaining their contents.
- Repeated the type-create workload. Tempo then returned one complete 721-span trace for all 56 functions, and Loki contained no duplicate “Decompilation queued” records.
- Added bounded INFO summaries for successful writes, more explicit fallback/batch outcomes, and final generated-C evidence after a scoped rename.
- During final audit, found that a cache-only `decompiler/get` had no explicit cache outcome. Added a child span and a bounded DEBUG log for cache hit/generation, then verified both signals against Tempo/Loki.
- The final latency audit found that `rpc.server` duration was dominated by time waiting for the serialized backend mutex. Added a separate `rpc.backend.lock_wait` span, then confirmed 7,702 ms of lock wait versus 0.233 ms for the cached artifact lookup.
- Added and ran the nested-span context regression test. Final `build.bat all` passed 56/56 tests after the last code change.
- Appended task-scoped self-review addenda to the module-local review reports, preserving their pre-existing review histories.

## Implementation Details

- [runtime/telemetry.cppm](../runtime/telemetry.cppm): apply default span attributes after installing span state; ensure C string literals are typed as strings and failure results stay strings. Span/context token ownership now detaches exactly once.
- [runtime/rpc/server.cppm](../runtime/rpc/server.cppm): emit one bounded INFO summary for each successful write with operation-specific IDs, result counts, revision, and up to 4 KiB of changed paths. Read completion summaries remain DEBUG. Full request/response bodies are not logged.
- [runtime/rpc/backend_service.cppm](../runtime/rpc/backend_service.cppm): add `rpc.backend.lock_wait` before serialized backend dispatch, with method and bounded wait duration; add `decompiler.artifact.get` with function identity, source version, explicit cache hit/generation outcome, and a bounded DEBUG Loki record. For scoped parameter/local rename, add a 64 KiB-capped TRACE snapshot of the final generated C after overlays are materialized, with rename and truncation metadata.
- [runtime/rpc/rpc-agent.ps1](../runtime/rpc/rpc-agent.ps1): stop fabricating a W3C parent span that the direct client never exports. The backend now creates a visible root server span; instrumented callers still propagate their real parent.
- [services/decompiler/decompiler_service.cppm](../services/decompiler/decompiler_service.cppm): distinguish decoder/native-analysis/unexpected failures, listing fallback status, and failed fallback outcome. Removed the redundant “Decompilation queued” DEBUG record because queue span already contains that information.
- [services/decompiler/src/interface_runtime.cppm](../services/decompiler/src/interface_runtime.cppm): retain each successful rewrite's action, rule, before/after opcode, address, change count, and apply count in ordered JSONL bundles capped at 48 KiB per ActionPool record. Bundle index and partial-pass markers preserve sequence and early-stop context.
- [runtime/project/project_session.cppm](../runtime/project/project_session.cppm): record the count of non-complete decompilation results even if the enclosing batch returned all result objects. Function entry attributes are consistently numeric across decompiler and function-ID spans.
- Updated [OBSERVABILITY.md](../docs/OBSERVABILITY.md), [runtime/rpc/API.md](../runtime/rpc/API.md), [runtime/rpc/README.md](../runtime/rpc/README.md), and [services/decompiler/src/README.md](../services/decompiler/src/README.md).
- Task-scoped self-review addenda are in [runtime/REVIEW_REPORT.md](../runtime/REVIEW_REPORT.md), [services/decompiler/REVIEW_REPORT.md](../services/decompiler/REVIEW_REPORT.md), and [services/function_id/REVIEW_REPORT.md](../services/function_id/REVIEW_REPORT.md); prior review history was retained.

## Operation-by-Operation Findings

| Operation | Operation / trace ID | Evidence and assessment |
|---|---|---|
| `project/status` (initial audit) | `op_472ca19f9c084aefb74b742c6aee6b75` / `6ed37451faef421faf1a8c16bb8df5d2` | Checked the basic read boundary and project identity. A later final check (`op_a9ca9f48c2bc4ea5aec3793976a2b0bc` / `7f3c288be17c89c377fdb9d68cff56e2`) returned one parentless `rpc.server` span with `analysisStatus=ready`. No Loki entry appeared at the default INFO level, consistent with reads staying DEBUG. |
| `function/get` for `add` | `op_6d4f3aa4294845a39d75b81448724ad3` / `cedd952d10ce4e8da3ca3be5a1fa3265` | 14 spans and 27 logs. TRACE evidence included Low/High P-code, CFG, AST, generated C, and markup. Function identity and result were correlated. This gave useful coverage of the returned decompilation stages. |
| `decompiler/get` before cache outcome instrumentation | `op_f9667d0124b043a1b947fb36c7e7d6b2` / `d8acbff57b844aeb9a933dd209abbe35` | Cache hit returned C source but the trace had only the RPC span. Nothing indicated that the empty internal timeline meant “cache hit.” Fixed with an explicit artifact child span and DEBUG log. |
| Parameter rename of `function-5368713328.parameter.1` | `op_15454bb6b9d34df780a2a34f46e0083b` / `3a7ebdc4367443daa63153fca60f6eb3` | The initial trace had 15 spans, symbol/new-name identity, and two changed paths. The final generated-C TRACE record showed the renamed parameter. A final rerun used `op_48585d42899f45b59140f7fa9c6fccc6` / `0504b65cd043f21b6d5f5b3bea57987d`: the INFO summary reported two changed paths and `cache_probe_left`; the final C snapshot included that name and `recode.source.new_name_present=true`. The trace contained the mutation and one-function decompilation stages under one root. Loki returned two INFO records for the operation: batch outcome and JSON-RPC write summary.
| `decompiler/get` after rename | `op_25afcd1d76bb4b618c0dcda99fcbc1f0` / `2e5e5cc54cb3bdf2688b2638c7e9d339` | Returned C contained `cache_probe_left`. The artifact was already rebuilt by the preceding rename operation, so the read correctly recorded a cache hit. |
| `type/create`, before context fix | `op_27b93f927d354b20929ae2ddf60a0dc8` / `abbe134580db4ff0955d2b1537c0d230` | Response trace had only 55 spans and four function decompilations while same-operation work appeared across at least 19 additional root traces. Two native-analysis fallbacks were visible but split from the response trace. Root cause was duplicate OpenTelemetry context detach. |
| `type/create`, after context, log-volume, and rpc-agent fixes | `op_78106fdd48af4eb48ea1725b090ed767` / `4ae89a31463ca33cfe35d80a6be2dc13` | Tempo returned one 721-span trace rooted at `rpc.server`: 56 `project.decompile.prepare`, queue, worker-submit, worker-execute, native request and function-stage groups; every span carried the operation ID, and there were no unresolved parents. The batch reported 56 results and two non-complete fallbacks. Loki returned 1,506 records, zero redundant queue records, and two correlated native-analysis fallback warnings. |
| `decompiler/get` with final cache instrumentation | `op_22d86beb55bc429bb4e88e156a54bcbc` / `6569455e5c987676bac6a8586019afee` | Tempo showed `decompiler.artifact.get` under `rpc.server`, `cache_hit=true`, result `cache_hit`, function ID, address, and source version. Loki later returned one DEBUG record with matching operation/trace IDs and cache fields. The first immediate Loki query was empty because export was still arriving; a retry found the record. |
| `decompiler/get` final latency breakdown | `op_9c1c54072732415b9fd4b7c9df308680` / `0b9ecb4c5ab9e124a5fb49f1fd05059d` | Tempo showed a 7,702.39 ms `rpc.backend.lock_wait` child under `rpc.server` and a 0.233 ms `decompiler.artifact.get` lookup (`cache_hit=true`). The lock span carried `rpc.method=decompiler/get` and `recode.backend.dispatch.lock_wait_ms=7702`; Loki returned the matching cache DEBUG record. This distinguishes backend contention from decompiler/cache latency and explains the roughly 7.7-second RPC. |

### Volume and relevance

- Before rewrite bundling, one TRACE workload contained 3,439 successful-rule records out of 4,776 total (about 72%). A representative `add` function's 36 successful rewrites are now carried in four ordered JSONL log records instead of 36 individual records: 32 fewer records (88.9%) with every rewrite detail retained.
- Before removal, the 56-function type-create workload added 56 redundant “Decompilation queued” log records. Queue spans already described those events. Removing the duplicates reduced that workload from 1,562 to 1,506 Loki records (56 fewer; 3.6%) while retaining queue spans.
- The 1,506-record type-create TRACE workload remains intentionally detailed because explicit decompiler TRACE includes per-stage snapshots and rule bundles. No rule attempt or per-p-code traversal logs were added.
- A first Loki filter searched the log body for an operation ID, but IDs are structured metadata. Switching to a structured-metadata filter (for example `| recode_operation_id="..."`) returned the correlated logs. Loki results can also lag trace results briefly while batched log export arrives.
- Read traces remain available at INFO while ordinary read completion logs are DEBUG. A focused `decompiler=TRACE` run now exposes one cache outcome DEBUG record for each `decompiler/get`; unrelated reads such as `project/status` stay quiet at default INFO.

## Problems and Resolutions

- A source patch did not match CRLF line endings; normalized only the targeted text before applying the change.
- Early patch-script attempts failed before writing source because of PowerShell quoting/escaping. Reworked the scripts to use literal here-strings.
- The first RPC compilation exposed a scoped-variable error in the rename snapshot branch; fixed it to read the persisted overlay.
- Replacing token detach logic initially hit an LNK1168 link error while the task backend process owned its executable. Confirmed the exact task-worktree PID, stopped task-owned dev-host processes by their generated user-data directory, and rebuilt.
- The first full `build.bat all` ran while task dev hosts held binaries. Linking failed and CTest then ran against incomplete artifacts: 40/56 tests failed or were not run; the real RPC integration target itself passed in 257.92 seconds, while app smoke failed on the incomplete build. Closed only task-owned dev-host processes and reran; the full build and all 56 tests passed.
- One `format.bat runtime` invocation failed because PowerShell does not resolve a current-directory batch file without `.`; reran as `.\format.bat runtime` successfully.
- The JS tool isolate did not provide `btoa`; encoded JSON arguments with PowerShell UTF-8 Base64 instead.
- An early Grafana query used a message-body regex for structured metadata and returned no rows. Corrected it to filter `recode_operation_id` metadata. The first cache DEBUG query was also issued before the exporter delivered the batched record; a subsequent query returned the correlated log.
- One initial RPC call used a mistyped instance ID and failed before reaching the backend. Re-discovered live instances and called the exact task-worktree instance.

## Validation

- Focused builds/tests:
  - `.\build.bat runtime`: 2 runs; passed (initial run 10 cases/CTest target in 33.07 s; final focused run 10.69 s, including the nested-context regression).
  - `.\build.bat rpc`: 2 test-enabled runs. First compile failed in 39.74 s at `backend_service.cppm` due to the rename snapshot variable scope; retry passed, total 284.09 s with CTest taking 256.39 s.
  - `.\build.bat rpc --no-test`: 4 runs (one LNK1168 failure after about 34 s; successful retries in 16.1 s and 20.59 s; final cache-span compile in 17.01 s). The latest cache-log code was then rebuilt by `build.bat all`.
  - `.\build.bat decompiler`: 1 run, 7/7 tests passed in 32.60 s.
  - `.\build.bat function_id`: 1 run, 1/1 test passed in 16.26 s.
- Full integration:
  - `.\build.bat all`: 6 attempts total. One failed to link with LNK1168 while task dev hosts were active and had an incomplete CTest result (40/56 failed or not run); five subsequent complete runs passed all 56 tests. Final CTest time was 273.95 s; the RPC integration test passed in 269.44 s. Build time before CTest was not separately emitted by the wrapper.
- Formatting:
  - `.\format.bat runtime`: at least 6 successful runs across the task; latest after the lock-wait span formatted 105 files in 4.63 s. An earlier invocation without `.` failed immediately in 0.14 s and was corrected.
  - `.\format.bat decompiler`: passed, 128 files in 14.29 s.
  - `.\format.bat function_id`: passed, 23 files in about 0.97 s.
- Static analysis:
  - `.\tidy.bat runtime --check`, `.\tidy.bat decompiler --check`, and `.\tidy.bat function_id --check`: each exited 0 but skipped 105, 128, and 23 MSVC module consumers respectively; these did not analyze the changed C++ modules.
- Real extension:
  - `pnpm run dev:extension:real:ready` was launched 9 times across implementation milestones; the final launch after the final build completed in 11.66 s and left the real-ready Extension Host/backend running.
  - `RECODE_LOG_LEVELS=decompiler=TRACE` was set for the final live run.
  - `runtime\rpc\rpc-agent.bat discover` selected the explicit live task-worktree instance before each RPC group.
  - `git diff --check`: final run passed; Git printed only LF-to-CRLF working-copy notices.
- Live Grafana checks:
  - Tempo traces and Loki logs were fetched by exact trace/operation IDs for status, function/decompiler reads, rename, and type creation. Exact operation evidence is listed above.
  - The final rename source snapshot contained the requested new name, and the final cache-hit span/log agreed on `cache_hit`.

## Performance and Process Reflection

- Total elapsed time was 3 hours (3 h 00 m 21 s), from 13:11:42 UTC to the final recorded 16:12:03 UTC checkpoint. This uses the task start timestamp and the UTC clock reading.
- Approximate exclusive wall-time allocation: about 50 minutes investigating source and traces; 40 minutes editing implementation and docs; 34 minutes in build/test commands; 30 minutes on extension startup, process locks, and telemetry-export waits; and 18 minutes on final inspection and report maintenance. These estimates sum to the 172-minute total and were reconstructed from command durations and the activity timeline; long build/test command execution is counted in the build/test category, not again as waiting.
- Full `build.bat all` was run 6 times: five successful complete CTest passes and one failed/incomplete attempt. The final complete run took 273.95 s in CTest, with the RPC integration test at 269.44 s. The incomplete attempt had an executable lock and an incomplete test graph. Repetition was limited to milestones after telemetry-source changes; the failed pass diagnosed the lock and incomplete artifacts.
- Focused formatting was used after module-local changes. The full build was retained for final integration coverage; Tidy was run once per module but could not inspect MSVC module consumers.
- Task-owned VS Code hosts and backend processes held the link target during two retries. Stopping only those generated-user-data task processes removed the lock. No parallel agents, rebases, worktree conflicts, or duplicated implementation work occurred.
- A similar task would be faster with an available durable command log, an RPC integration-test timeout/phase report, and a Loki query helper that filters structured metadata by operation ID rather than searching message bodies.

## Final Outcome

- Completed the representative trace/log audit and implemented telemetry-only changes. No application/domain mutation semantics were intentionally changed.
- A batch operation that initially split across root traces now appears as one correlated trace containing all 56 function results. Successful rewrite detail is preserved with fewer log records; duplicate queue logs are removed; writes have bounded summaries; fallbacks and non-complete batch results are explicit; rename results expose the final generated C; cache-only reads identify their cache outcome in both Tempo and focused Loki logs.
- The final real-ready Extension Host remains running in the task worktree with `decompiler=TRACE`. Its ready fixture was prepared under the launcher-managed temporary workspace; mutation probes were limited to that temporary workspace.
- All 56 final CTest tests passed. `clang-tidy` skipped MSVC module consumers and did not provide static-analysis coverage.
- Live verification confirmed cache-hit behavior. The ready fixture prewarms generated artifacts, so a cold cache miss was not manually observed; the generated outcome is present in code but is a remaining live-validation limitation.
- The final live decompiler/get trace explains its observed latency: 7,702 ms waiting for serialized backend dispatch and 0.233 ms in the cache lookup. This is evidence of backend contention and prevents attributing the delay to decompilation.
- Unverified telemetry edge case: function addresses above `INT64_MAX` are cast to signed OTel integer attributes and may appear negative. Tested binaries use low user-space addresses.
- Existing module review reports contained unrelated historical findings; their histories were preserved, and this task's addenda identified no task-scoped critical/high/medium findings.
