# Execution Report: GTA5 Migration and RPC Latency

## Task Statement

Launch the `dev:extension:gta5` profile after the user removed the old project and let the GTA5 migration complete. Exercise listing RPCs, rename a vftable type and a global variable, decompile a selected function, and rename that function. Measure latency with a goal of keeping operations below two seconds, investigate slow operations in Grafana, and fix measured bottlenecks. Follow up on why the requested decompilation appeared to wait behind queued work, and investigate the additional slow operation `op_c203432d-43ac-4e1c-bcf6-81cbd386dbe4`.

## Execution Timeline

- 2026-11-13 00:10 UTC — Started the task and created this report.
- 2026-11-13 00:10–00:30 UTC — Launched the GTA5 profile, completed migration, and exercised listing/search, type/global/function operations. Exact latency and task details are summarized below.
- 2026-11-13 00:34 UTC — Queried Tempo for `op_c203432d-43ac-4e1c-bcf6-81cbd386dbe4` (trace `51c49fc001adde1bcf766b4f9fdc3d78`). `source/resolveSymbol` took 5,154 ms; nested `rpc.source.map` took 5,150 ms. SQLite snapshots were 1.5–2.3 ms, the function artifact read/JSON parse were about 4/8 ms, and RPC dispatch lock wait was 0.024 ms. Thus the trace rules out SQLite, artifact I/O, and the RPC mutex as its main cost.
- 2026-11-13 00:34–00:45 UTC — Compared repeat requests: equivalent source resolution completed in about 1.49–1.51 s after the slow sample. Added phase spans around generated function signature recovery, declaration-entry mapping, function layout lookup, line alignment, and overall function entry construction in [backend_source_rpc_mapping.cppm](../runtime/rpc/backend_source_rpc_mapping.cppm), so a subsequent trace can identify which map subphase is responsible. The current running backend predates these spans.
- 2026-11-13 00:34–00:45 UTC — Inspected the decompilation task for `FUN_140394764`: queue task attempt 2 completed in 49.2 ms, including a 34.8 ms native decompiler call. At that earlier snapshot, the queue reported five active workers, 238 running rows, two retry-wait rows, and no pending decompilation functions; source-refresh tasks were also present. The trace does not show a request-lock wait. Current queue status is fully drained: zero active workers, pending, running, and retry-wait tasks; 249 completed.
- 2026-11-13 00:35–00:50 UTC — Grafana showed function rename `FUN_140394764` took 7.556 s, including 6.815 s in `source.symbol.rename`. Its fallback enumerated 82,197 data types in 512-row pages before trying the indexed function identity. Added a direct indexed function-identity path before that type-child fallback in [mutations.cppm](../runtime/rpc/service/source/mutations.cppm). This avoids the project-wide type enumeration for normal function IDs.
- 2026-11-13 00:35–00:50 UTC — Type and global renames also synchronously regenerated large headers: approximately 1.6 s publication for a 512-member type header and 1.9 s for a 1,000-member global header. These are separate measured latency issues; this task did not change their publication contract.
- 2026-11-13 00:50–00:53 UTC — Built `recode_runtime_rpc`; both changed module translation units compiled, but the target stopped when MSVC failed to locate the standard header `sstream` compiling `backend_service.cppm`. `git diff --check` passed. The user’s active backend process (PID 33412) remains on its existing binary; it was not restarted.

## Implementation Details

- `source/resolveSymbol` operation `op_c203...` spent 5.15 seconds inside generated-source mapping. Its child spans show negligible indexed SQL, file read, JSON parse, and dispatch-lock time. Existing spans lacked internal timing, so phase-level spans were added. Since the running backend predates the instrumentation and the repeat was fast, the exact expensive subphase remains unconfirmed; no speculative optimization was applied to the mapping algorithm.
- Function rename used an avoidable fallback that enumerated all 82,197 data types to check legacy field/member IDs before looking up an ordinary function. The new path first queries `function_by_identity(id)` for non-parameter/non-local IDs and applies the rename directly if found. It preserves the legacy fallback for IDs that need it. Expected cost is indexed lookup plus the changed function, rather than all project types; retained RAM and disk cost are negligible.
- Earlier authorized RPC mutations persist in the open GTA5 project: vftable `CObject_vftable_latency_probe`, global `vftable_meta_ptr_2_latency_probe`, and function `FUN_140394764_latency_probe`.
- Migration completed for the GTA5 project: 169,884 imported functions, approximately 738 MB project database. The runtime queue’s current status reports 169,485 indexed eligible functions, zero active task rows, and 249 completed tasks.

## Problems and Resolutions

- **Slow source resolution:** Tempo localizes the delay to `rpc.source.map`, but does not identify the subphase because the active backend lacks internal spans. Added spans for the next run. The operation was not reproduced at the same latency once the surrounding queue drained; equivalent calls then took about 1.5 seconds.
- **Apparent decompilation wait:** The native decompiler call itself took 34.8 ms and its task completed in 49.2 ms. Queue traces show concurrent source-refresh activity but no held RPC mutex. Therefore the wait was outside the decompiler’s measured work; queued work could have contributed scheduling/CPU pressure, but the trace does not establish it as the sole cause.
- **Slow function rename:** Found and fixed a full type-catalog enumeration before direct function lookup. Validation is limited to successful compilation of the modified module object; full target completion was blocked by the toolchain’s missing `sstream` header.
- **Type/global rename latency:** Grafana identified synchronous full-header publication and large response preparation as distinct contributors. This remains a follow-up optimization; the specific new `op_c203...` trace was not caused by those rename paths.

## Validation

- Completed the GTA5 migration and exercised runtime listing, bounded listing/search, and authorized vftable/global/function rename RPCs.
- Grafana/Tempo traces inspected: slow source resolve (5.154 s); repeat source resolves (~1.49–1.51 s); function decompile queue task (49.2 ms, native decompiler 34.8 ms); function rename (7.556 s); type rename (~4.39 s backend); global rename (~2.388 s backend).
- `cmake --build build --target recode_runtime_rpc --config RelWithDebInfo --parallel 4` — failed after 10.6 s at `runtime/rpc/backend_service.cppm` with MSVC error C1083 (`sstream`: no such file or directory). Before the failure, the changed `mutations.cppm` and `backend_source_rpc_mapping.cppm` objects compiled successfully. This is an environment/toolchain include failure, not a diagnosed source error.
- `git diff --check` — passed.
- No tests were run, in accordance with the instruction not to run tests unless requested. The active VS Code backend was not restarted to avoid interrupting the user’s open profile.

## Performance and Process Reflection

Elapsed wall-clock time from report start to final update is about 43 minutes. Approximate breakdown: 25 minutes on migration and RPC exercises, 15 minutes on Tempo/queue/source-path investigation, and 3 minutes on targeted implementation/build/reporting. The RPC build ran once, took about 10.6 seconds, and failed at a missing standard header after compiling both changed translation units. No test/build retries, worktree conflicts, or parallel-agent overhead occurred. `git diff --check` ran once and passed. A focused static-library target was selected instead of a full build; the active backend could not safely be restarted during the user’s session. A future run should rebuild/restart the backend before reproducing `source/resolveSymbol`, then compare phase-span durations from a cold and warm call and monitor queue active-worker counts concurrently.

## Final Outcome

Migration and requested RPC exercises completed. The decompile task itself was fast once executed; no request mutex was held, and the queue is currently drained. The new slow operation is localized to source-map processing, but its exact hot subphase remains unverified because the live process was not rebuilt with the added timing spans. The O(project types) function-rename fallback was removed for ordinary function IDs, though a complete target build could not finish because MSVC could not find `sstream`. Type/global rename header publication and source-map subphase optimization remain follow-up work. Older development project data may need recreation if later changes alter its storage format; no storage format was changed here.
