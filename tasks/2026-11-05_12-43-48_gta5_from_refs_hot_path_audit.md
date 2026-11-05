# GTA5 FROM REFS Hot-Path Audit

## Task Statement

Audit the GTA5 `FROM REFS` hot path using the historical migration trace and the October 2026 VTune report. Determine whether time is spent in packed-row decoding, fact transformation, ordered emission, or consumer backpressure. Check whether producer and consumer batch boundaries mismatch and inspect `project_session`/SQLite projection throughput. Make no GZF production changes; do not build, test, run GTA5, or run VTune. Report source-linked findings and whether bounded parallel row processing has a defensible speed benefit.

## Execution Timeline

- 2026-11-05 12:43:48 UTC — Began the read-only audit; left production files untouched.
- 2026-11-05 12:44–12:52 UTC — Correlated the GTA5 operation's reference-stage metrics with the GZF reader, transform, migration pipe, and project-session implementation.
- 2026-11-05 12:53–13:01 UTC — Checked producer/consumer batch caps and SQLite multi-row projection code. Queried operation-scoped Loki warnings for SQLite batch statements.
- 2026-11-05 13:02:14 UTC — Drafted the report with source and Loki findings.
- 2026-11-05 13:03:50 UTC — Finalized the report. Total elapsed wall time: 20 minutes 2 seconds.

## Implementation Details

No production code or tests changed. The source confirms the reference producer emits ordered envelopes capped at 2,048 rows. `project_session` accepts the same 2,048-row contract and flushes reference-set parts at the same limit, so there is no producer/consumer row-chunk mismatch ([migration contract](../core/contracts/migration.cppm:18), [project-session validation](../runtime/project/project_session.cppm:802), [reference part sizing](../runtime/project/project_session.cppm:3068), [GZF reference batch flush](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm:1943)).

The reader separately bounds its packed-row decode work to 4 MiB or 4,096 records, whichever is reached first, and invokes the ordered owner callback only after decoding the bounded batch ([GZF database reader](../services/migrators/ghidra/gzf/gzf_database_reader.cppm:194)). The producer-to-consumer `MigrationEntityPipe` is bounded to 64 MiB and 8,192 entities; `push()` computes `accounted_bytes()` and waits on a condition variable while the queue is full ([pipe](../runtime/rpc/backend_service.cppm:100), [reference byte accounting](../core/contracts/migration.cppm:101)).

Project-session publication retains the 2,048-row reference part, then groups canonical events into batches bounded by 16,384 events or 48 MiB ([event batching](../runtime/project/project_session.cppm:2997)). SQLite groups consecutive reference-part events and inserts reference rows using multi-row SQL statements capped at 1,024 rows, further limited by SQLite's bind-variable limit; it does not issue one SQL insert per reference ([reference projection batching](../runtime/storage/reference_projection.cppm:463)). Address-space dictionary lookup is cached per connection, so the per-row helper calls do not imply one SQL lookup per reference ([address-space cache lookup](../runtime/storage/reference_projection.cppm:134)).

The operation-scoped Loki completion record for `op_c8669a14-a725-4d16-b9da-b9b07bc2910e` reports 2,950,980 source rows and 2,975,777 reference entities. The reference stage took 131.341 seconds: emit/push accounted for 111.647 seconds (85.0%), transformation for 0.835 seconds (0.6%), and packed record field decode for 2.997 seconds (2.3%) with eight workers. The accounted decode batch peak was 2,279,388 bytes and the reference-envelope peak was 2,922,701 bytes. The difference among these recorded phase durations is about 15.863 seconds; its attribution is not isolated by the current metrics and may include serial packed-reference expansion and traversal/orchestration.

The emit timer surrounds the callback that pushes to `MigrationEntityPipe`; it combines the `accounted_bytes()` scan, queue synchronization, and any time waiting for consumer capacity. The high measured emit duration therefore locates the bottleneck at the producer-to-consumer handoff, but does not isolate condition-variable wait time from accounting cost. Operation-scoped Loki also returned 70 SQLite slow-statement warnings in the 30-minute query window. Warnings covered batches of up to 16,384 events; the worst reported statement was 1,177.4 ms in an 8,494-event batch. The prior full-run report records that batch at 4.29 seconds overall. These are direct signs of material storage-consumer work, though the warning does not identify which SQL statement caused the maximum.

The October 2026 VTune report is a whole extraction-prefix diagnostic rather than a reference-family profile. Its 12-worker run took 451.3 seconds and highlighted allocator, character-vector growth, JSON destruction/lexing, and map operations; VTune also reported unavailable hardware sampling and a missing application-thread context. Those totals cannot be attributed to `FROM REFS` ([VTune audit](../tasks/2026-10-22_15-41-40_gzf_gta5_large_archive_audit.md)).

## Problems and Resolutions

- Tempo retrieval of the historical trace returned an empty payload. The operation-correlated Loki completion record supplied the detailed reference phase counters, and the Oct. 31 validation report supplied full-run context.
- The task report expected from the preceding continuation summary was not present in this checkout when checked. I created it during finalization using the recorded task-start timestamp; this missed the repository rule to persist the report at task start.
- A broad source search initially included a nonexistent `cmake` path and a PowerShell wildcard that `rg` could not resolve. Both searches exited without changing files; narrower explicit-path searches provided the needed source references.
- `accounted_bytes()` and pipe waiting share one measured emit timer. Their individual costs remain unseparated, so the report attributes the hot path to the handoff and identifies the missing wait/high-water measurement as follow-up instrumentation.

## Validation

- Read-only PowerShell inspections used `rg -n` and `Get-Content` against the files cited above; each completed source inspection in approximately 0.1–0.3 seconds.
- Queried Loki datasource `loki` for the exact operation and phrase `SQLite projection batch contained slow statements`, from `2026-10-31T15:20:00Z` through `15:50:00Z`, limit 100. Loki reported 36,440 scanned lines and returned 70 warning records without truncation.
- Queried the operation's reference completion log and used the exact values listed above. The trace ID was `03e943882370867695b5eae34545afa9`.
- No build, tests, GTA5 migration, or VTune run was performed, as required. No SQLite database was modified or queried directly.

## Performance and Process Reflection

- Total wall-clock duration was 20 minutes 2 seconds. About 18 minutes went to read-only investigation and about 2 minutes to report finalization; editing production code took 0 minutes, build/test time was 0 minutes, and no external-process wait was needed. Individual source reads took about 0.1–0.3 seconds; Grafana query results returned in under one second at the client.
- The focused operation-scoped Loki query was more useful than repeating a broad trace/profile. The missing metric is the split between `MigrationEntityPipe::push()` queue wait and `accounted_bytes()` traversal, plus queue occupancy/high-water marks. Adding those counters to a later coordinated change would make a repeat audit faster and would distinguish consumer throughput from per-envelope bookkeeping.

## Final Outcome

The 2,048-row producer and project-session chunks are aligned, and SQLite already uses bounded multi-row inserts. The evidence does not support adding parallel packed-row work now: emit/push dominates at 111.647 seconds, while field decode and transform together are under 4 seconds. Any row-parallel pipeline would have an unproven benefit, could add buffering on top of the existing 64 MiB queue, and would not increase SQLite consumer throughput. The theoretical ceiling from optimizing only the uninstrumented remainder is 15.863 seconds in this reference stage (about 3% of the 538.73-second full migration), and the actual safe gain is unknown. No GZF change is recommended from this audit. Next measurement should separate queue wait from accounting work and capture consumer batch duration/queue high-water in one paired GTA5 validation.
