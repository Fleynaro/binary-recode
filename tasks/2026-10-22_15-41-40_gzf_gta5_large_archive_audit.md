# GZF GTA5 Large Archive Migration Audit

## Task Statement

Assess whether the Ghidra GZF migration can read and import the user-supplied `GTA5-base.exe.gzf` archive, reported to contain approximately 169,000 functions. Confirm that its contents are read and migrated correctly, identify and fix errors if found, and verify that archive streaming prevents excessive RAM growth.

## Execution Timeline

- 2026-10-22 15:41:40 UTC — Started by checking the current worktree, the archive's presence and size, and runtime RPC requirements. The archive is present and is approximately 227 MB compressed.
- 2026-10-22 15:44:57 UTC — Confirmed streaming boundaries and started the real backend for an isolated RPC import. Verified its `.env` enables TRACE logging and that startup telemetry reports the logging source as `dotenv`.
- Approximately 2026-10-22 15:45:38 UTC — First archive import stopped during extraction with `A GZF table record uses indirect chained-buffer storage`. This provided a concrete compatibility case; process RAM stayed near baseline during the 41-second attempt.
- 2026-10-22 15:50–16:03 UTC — Traced the row encoding through Ghidra's `VarRecNode`, `VarKeyRecordNode`, `FixedKeyVarRecNode`, and `ChainedBuffer` Java sources. Added on-demand indirect-row decoding, a focused synthetic regression test, and a migration-specific long RPC-client timeout. The focused GZF test passed, and the backend rebuilt successfully.
- 2026-10-22 16:03 UTC — Restarted the isolated Extension Development Host with the rebuilt backend. Confirmed the new instance is live and its startup telemetry still reports TRACE configuration from `dotenv`.
- 2026-10-22 16:12:28 UTC — Second large-archive attempt reached BufferSubMemoryBlock projection and failed after about 2m20s because the implementation treated a logical `DBBuffer` as one physical block. Backend peak working set was about 33 MiB and private bytes about 20 MiB.
- 2026-10-22 16:15–16:21 UTC — Confirmed in Ghidra's `DBBuffer.java` that DBBuffer wraps ChainedBuffer and can span physical blocks. Updated memory-block reads and expanded the focused regression test to verify full and partial chain reads; rebuilt the migration target and RPC backend.
- 2026-10-22 16:12:28–16:45:57 UTC — Third attempt processed the 226,845,847-byte archive, then failed during `extract_source`. The RPC client's 30-minute timeout fired before the backend returned its failure response. The operation continued for another 2m43s after client timeout, cleaned up its temporary `.gbf`, and left the project closed with no destination. Loki preserves the failed `extract_source` stage, but the response message was lost; the corresponding Tempo trace was not available to retrieve.

## Implementation Details

- [`services/migrators/ghidra/gzf/gzf_database_reader.cppm`](../services/migrators/ghidra/gzf/gzf_database_reader.cppm) now reads `IndFlag` rows as ChainedBuffer IDs, resolves one record only when its synchronous row callback is about to consume it, and releases the materialized bytes before the next row.
- [`services/migrators/ghidra/gzf/gzf_chained_buffer_reader.cppm`](../services/migrators/ghidra/gzf/gzf_chained_buffer_reader.cppm) can decode chains from the existing open database stream, clearing stream state before every seek so a prior short read cannot poison a later chain-page read.
- [`services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm`](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) constructs an indirect long-key fixture record from an existing inline row and asserts that decoding yields identical fields.
- [`runtime/rpc/rpc-agent.ps1`](../runtime/rpc/rpc-agent.ps1) gives synchronous `project/migrate` calls a 30-minute client timeout, avoiding the default 100-second HttpClient timeout during large archive imports.
- Updated [`services/migrators/ghidra/gzf/README.md`](../services/migrators/ghidra/gzf/README.md) and [`services/migrators/ghidra/gzf/GHIDRA_PORT.md`](../services/migrators/ghidra/gzf/GHIDRA_PORT.md) to document indirect records, the single-row memory bound, and original Ghidra behavior.

## Problems and Resolutions

- The first real import failed on `IndFlag` rows that reference serialized `DBRecord` contents through `ChainedBuffer` IDs. Ghidra's `VarRecNode.java`, `VarKeyRecordNode.java`, and `FixedKeyVarRecNode.java` confirm the byte flag and ID-in-row-slot encoding; `ChainedBuffer.java` defines direct/indexed payload traversal. The native reader now materializes that row on demand and preserves the existing synchronous streaming extraction path.
- PowerShell on this host rejected the `Get-Date -AsUTC` option in a combined inspection command. Replaced it with `(Get-Date).ToUniversalTime()`; no source or runtime state was affected.
- An immediate same-command process check briefly observed the explicitly stopped isolated backend before Windows had reaped it. `Wait-Process` confirmed it exited, after which the backend rebuilt successfully.
- The first `rpc-agent call ... project/status {}` form was rejected because `cmd.exe` stripped the nested JSON quoting. Repeating the read-only call with omitted params used the agent's documented default `{}` and succeeded.
- The second full import exceeded the RPC tool's default 100-second `HttpClient` timeout. The RPC helper now gives only synchronous `project/migrate` calls a longer timeout; the third run demonstrated that 30 minutes is insufficient for this 0.69 GiB expanded archive. Its backend eventually failed at `extract_source` after 33m29s, but the client had already timed out, so the specific returned diagnostic was lost. Increase the migration timeout to 90 minutes before retrying; the new attempt must preserve the complete RPC response.

## Validation

- Confirmed that the requested archive exists at the supplied path and is 226,845,847 bytes.
- First GTA5 import attempt: failed during source extraction after 41 seconds with operation ID `op_b7b654f0210d45ee875e28c65176befa` and trace ID `0cf8e9c8330fed12aa123b07553ee434`; cause was unsupported indirect DBRecord storage.
- First-attempt memory sampling every five seconds: backend peak working set about 20 MiB and peak private bytes about 10 MiB; minimum host free physical memory 12.42 GiB versus 13.12 GiB at start. These values cover the failed extraction attempt only.
- Second GTA5 import attempt: failed during source extraction after 2m20s with operation ID `op_190357b6a5164d6689af62e7cb765a65` and trace ID `1db1cbc2908c3640f8d52273995dc035`; cause was the assumption that a BufferSubMemoryBlock's DBBuffer fits in one physical page.
- Third GTA5 import attempt: operation ID `op_c13cb9604375487a935b8c4ce430a720`, trace ID `975c3527cf6d725879106340e0936ee4`; Loki reports failure category `source_extraction_failed` and stage `extract_source` at 16:45:57 UTC. The RPC client timed out at 30:00, backend completed with failure at 33:29, and the destination was not created. Tempo search did not return the trace, so its error message could not be recovered.
- Third-attempt memory sampling every five seconds: peak backend working set 1,310.8 MiB and private bytes 1,417.3 MiB; after the one large temporary allocation, current RSS returned to approximately 56 MiB and private bytes to 41 MiB. Free physical RAM reached a minimum of 5,176 MiB and ended the call around 10,525 MiB. The expanded 738,213,888-byte `.gbf` remained disk-backed and was removed after the operation failed.
- Focused command: `build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ReadsIndirectLongKeyRecordsThroughChainedBuffers`; passed twice (two invocations; the latest selected test passed in 0.08 s; each command completed in under one minute).
- Backend command: `build.bat rpc`; passed twice, once in 2m24.7s and once in 1m54.4s. Both rebuilt the affected module graph because the C++ module import dependency changed.
- RPC runtime check: new backend instance `op_f7b94403742606595a442363e9e6353c` reported project state `closed`; latest startup record reports build revision `e568c27d01d9`, `recode_telemetry_global_level_source=dotenv`, global minimum severity `TRACE`, and component-level source `dotenv`.
- A successful large-archive import, per-family entity counts, generated project inspection, and final storage sizes remain pending. A 90-minute migration timeout is now configured for the next RPC retry.

## Performance and Process Reflection

- Elapsed wall time at 16:46:47 UTC was about 65 minutes (estimates from command timestamps: roughly 12 minutes of source investigation/review, under 10 minutes of code/test editing, about 6 minutes in focused/backend builds, and the remainder in RPC startup and three import attempts). Actual development time is interleaved with tool waits, so these activity categories are estimates rather than exclusive intervals.
- Ran two focused GZF unit-test commands and two RPC backend builds; no unrelated or full-project test suite was run. Backend builds took 2m24.7s and 1m54.4s; the 318-action C++ module graph regeneration was the most expensive validation.
- Three real large-archive RPC attempts ran for about 41 seconds, 2m20s, and 33m29s backend time. The third RPC client timed out at 30 minutes; the backend then continued for another 2m43s until failure. Its sampler ran every five seconds and kept per-item data out of its own memory except one temporary large allocation. No worktree conflict or duplicate implementation occurred.
- Two startup/CLI invocations failed due to short-lived process reaping and Windows argument handling; one unsupported PowerShell `Get-Date` switch also failed. These setup retries cost under one minute. The third migration's timeout prevented recovery of the server response and required increasing the client timeout before another attempt.
- The next similar large-archive task can be faster by checking Ghidra's indirect DBRecord and BufferSubMemoryBlock representations before the first full archive run, and by setting a timeout from the archive's measured extraction time before using synchronous RPC.

## Final Outcome

- In progress: Ghidra indirect-row compatibility fix is implemented, the focused regression test passes, and the rebuilt RPC backend is live. The GTA5 import must still complete successfully before the large-archive acceptance criteria can be reported as satisfied.
