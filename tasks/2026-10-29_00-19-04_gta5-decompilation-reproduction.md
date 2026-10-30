# GTA5 Function Decompilation Latency Investigation

## Task Statement

Run `dev:extension:real:migration:gta5`, reproduce and investigate slow GTA5 function decompilation with Grafana and source-level evidence, determine the specific bottleneck, fix it, then enqueue and decompile the same function again to confirm the improvement. Preserve the existing project data, keep the change compatible with normal listing behavior, and use focused validation rather than a full backend test run.

The investigation also checked the user's earlier operation IDs where retained telemetry was available: migration operations `op_d3e8845d-fb08-43e1-9c17-b187893abd44`, `op_bd55f8f7-a980-4de6-9289-530b6bd84f7b`, `op_cd428a10-0f8d-4498-b7ba-8e279bac4c9b`, and decompilation operation `op_88e3f87148bc2379a1796f8cfa8893fa`.

## Execution Timeline

- 2026-10-29 00:19:04 UTC — Created this execution report before investigation.
- 00:21–00:23 UTC — Ran `pnpm run dev:extension:real:migration:gta5`. The VS Code extension host opened the already migrated GTA5 project; the launcher reused its existing project state, so this was not a fresh GZF extraction/import.
- 00:20–00:22 UTC — Re-enqueued `function-5381133628` (`FUN_140bd953c`, entry `0x140bd953c`) through `source/refreshEntity`. Decompilation task #542 completed in 9.964 s; Tempo trace `4bfd08275b8403c4e9be74545fbda803` captured the baseline.
- 00:22–00:39 UTC — Inspected the baseline trace and the decompiler/listing query path. Searched Loki and Tempo for the historical operation IDs listed above; none remained in the queried retention windows. A first bounded-cache hypothesis was implemented and disproven by a repeated request.
- 00:39–00:54 UTC — Rebuilt/relaunched and repeated the same function as task #543. It still took about 10.8 s and read 331 instruction-chunk objects / 1,986,600,587 bytes. Added short-lived diagnostic instrumentation for small function-body ranges.
- 00:54–01:04 UTC — The diagnostic repeat (task #544, operation `op_0ae4f0c6e535b9204c697d83fc04807f`, trace `eb5f295a8a179ac85a8c9c7ff5c1b11f`) established the cause: the function body was only 169 bytes, but each snapshot searched up to the maximum possible record overlap of 1 MiB, crossing 65 listing scopes. Removed temporary diagnostic instrumentation after capturing the evidence.
- 01:04–01:07 UTC — Added an explicit “known record boundary” option to the listing range contract and disabled preceding-record overlap only for exact decompiler function-body ranges. Kept the general listing default unchanged. Added a focused regression assertion for both range behaviors.
- 01:07–01:10 UTC — Ran the focused runtime and decompiler tests and rebuilt the RPC backend. The first RPC link attempt failed because the running backend held its executable; stopped that task-owned backend process, rebuilt successfully, and relaunched through `dev:extension:real:migration:gta5`.
- 01:08–01:10 UTC — Re-enqueued the same function. Task #545 completed in 796 ms. Inspected its Tempo trace `183298f38eaed0312d518e8a4676a1e9` and confirmed the reduced instruction-chunk reads. The latest backend startup log in Loki reports logging levels loaded from `dotenv`.

## Implementation Details

The slow path was a mismatch between a generic listing viewport and an exact function-body query. General listing ranges must include an instruction/data record that starts before the viewport but overlaps its start. To support a possible data record up to 1 MiB long, `SqliteListingQuery::range_page` searched backward by as much as 1 MiB before every requested start. That is correct for an arbitrary viewport, but exact function body ranges already begin at instruction boundaries and do not need this look-behind.

For `function-5381133628`, the root body was 169 bytes and produced 52 instructions. Before the fix, each of six body snapshots visited 65 candidate listing scopes because the generic 1 MiB overlap bound was applied. The baseline request took 9.964 s, with 331 instruction-chunk object reads totalling 1,986,600,587 bytes. The diagnostic trace showed the first candidate scope was exactly 1 MiB before the function's actual scope. Switching the body reader to the interactive chunk cache alone did not change the read count or latency; that hypothesis was rejected.

The fix adds `include_candidates_overlapping_start` to `ListingQueryRange`, defaulting to `true`. Existing listing requests therefore retain their previous overlap semantics. `query_instructions_in`, used for known exact function body ranges, sets the flag to `false`; SQLite then starts at the requested lower bound and avoids enumerating preceding unrelated scopes. A focused regression test checks that an ordinary range still returns an instruction overlapping its start while an exact-boundary range does not.

The decompiler query span now also records bounded counters for body range count/bytes, listing pages, and candidate rows. These counters add no project-wide work and retain no data after the request. The existing request-local DTO cache remains capped at 1 MiB per active request (up to 8 MiB at the configured eight-worker limit); the change adds no persistent rows, disk usage, or unbounded RAM index. At the planning baseline of 200,000 functions and 10 million instructions, the fixed query work remains bounded by the function's requested ranges and the selected SQLite scopes rather than a 1 MiB backward walk per range.

Measured result for the same function:

| Metric | Before | After | Change |
| --- | ---: | ---: | ---: |
| Decompilation task duration | 9.964 s baseline (10.8 s diagnostic repeats) | 0.796 s | 12.5x faster than baseline; about 92% less time |
| Instruction-chunk object reads | 331 | 5 | 98.5% fewer |
| Bytes read from instruction chunks | 1,986,600,587 B | 30,634,627 B | 64.8x fewer bytes |
| Root body | 169 B / 52 instructions | 169 B / 52 instructions | Same requested function |

The post-fix trace reports 5 object reads, 5 chunk deserializations, and 20,475 instruction records. The root body snapshot took 37.28 ms; all six body snapshots totalled about 154 ms. `decompiler.native` took about 247 ms and the task span about 796 ms. `decompilation_index.snapshot.type_scope` still takes about 281 ms for an empty-query enum/type catalogue read; this is now a secondary, separately scoped optimization opportunity and is not the cause of the 10-second regression.

Relevant source: [project_query.cppm](../core/contracts/project_query.cppm), [sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm), [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm), [event_projection_runtime_tests.cppm](../runtime/tests/event_projection_runtime_tests.cppm), and [decompiler README](../services/decompiler/README.md).

## Problems and Resolutions

- The historical migration/decompilation operation IDs were not present in the retained Grafana data queried for this task. Their causes were not inferred from missing traces. New reproduction traces were used instead.
- The first cache-only change was a plausible but incorrect primary-cause hypothesis: the repeated request remained around 10.8 s with the same 331 reads. It was superseded by the measured exact-range look-behind fix. The bounded interactive cache remains useful for repeated scopes within a body but is not credited for the observed primary improvement.
- The diagnostic trace showed an exact function boundary being treated as an arbitrary viewport. The root cause and scope walk were fixed without changing the default behavior of ordinary listing ranges.
- The first `build.bat rpc` attempt after the final change failed at link time because the running backend executable was locked by the task's own GTA5 session. Stopping that backend process and rebuilding resolved the environment conflict; the subsequent RPC build succeeded.
- An initial RPC command with PowerShell-escaped JSON was rejected by `rpc-agent` argument parsing. Re-running through `call-base64` succeeded; no project data changed from the failed call.
- The final `dev:extension:real:migration:gta5` run reused the existing migrated project, as designed. It verified the built frontend/backend session and repeated decompilation but did not rerun the full archive migration.

## Validation

- `build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.ListingChunkRangeAndPointQueriesKeepAddressSpacesDistinct` — passed. Build/test command wall time: 94.47 s; selected CTest execution: 0.27 s, CTest total 0.68 s. It verifies old overlapping-range behavior and the new exact-boundary behavior.
- `build.bat decompiler --test --gtest_filter=DecompilerServiceProvider.*` — passed all 6 selected test executables. Wall time: 39.44 s; selected tests totalled 0.32 s. Existing `[[nodiscard]]` warnings in unrelated decompiler integration tests were emitted.
- `build.bat rpc` — passed and linked the backend. Wall time: 152.67 s; dependency changes caused 343 compile/link actions. One preceding attempt failed immediately due to the running executable lock described above.
- `pnpm run dev:extension:real:migration:gta5` — successful final launch in about 36.2 s. It opened the existing migrated GTA5 project rather than importing the archive again.
- `source/refreshEntity` for `function-5381133628` — successfully queued and completed task #545. RPC operation `op_cdec7846f0394768bddceb3e332b2f74`; trace `33e2b29036bb67de5f80b284df0398c9`; decompilation task span `op_094ba23145d5138f26f6b14c7b6245cc`; end-to-end task duration 796 ms; generated source result `source:545`.
- Grafana Tempo trace `183298f38eaed0312d518e8a4676a1e9` — verified the 5 chunk reads, 30,634,627 bytes, body snapshot timing, and successful task completion. The earlier diagnostic and baseline traces are `eb5f295a8a179ac85a8c9c7ff5c1b11f` and `4bfd08275b8403c4e9be74545fbda803`.
- Grafana Loki startup record — latest `Structured logging configuration initialized` entry reports `recode_telemetry_global_level_source=dotenv` and `recode_telemetry_component_levels_source=dotenv`, confirming TRACE configuration was active for runtime evidence. It also reports one unknown component override; this did not affect the decompilation trace.
- `git diff --check` and `git diff --cached --check` — passed.
- No full backend suite was run, per the focused-validation requirement.

## Performance and Process Reflection

Total elapsed wall time from report creation to final trace inspection was about 51 minutes (00:19–01:10 UTC). The recorded, focused validation durations were 94.47 s for the runtime target, 39.44 s for the decompiler targets, 152.67 s for the final RPC build, and about 36.2 s for the final extension launch. A previous RPC build attempt failed immediately because the task-owned backend locked the executable; stopping it avoided repeated link retries. The diagnostic and before/after decompilation tasks each took roughly 10–11 s before the fix and 0.796 s after it.

The work used focused tests only; no full backend suite was run. The same decompilation was repeated four times across baseline, disproven cache hypothesis, diagnostic capture, and final validation. The early cache hypothesis cost one rebuild/relaunch and was rejected based on identical object-read counts. The bounded scope diagnostic then exposed the exact cause; future investigations should inspect range bounds and scope counts before changing cache policy. The final RPC build was unusually broad because changing a core query contract invalidated dependent modules (343 actions). The frontend launcher was rerun after backend builds to ensure the extension loaded the final executable. No parallel-agent/worktree conflicts occurred.

## Final Outcome

The repeated GTA5 function decompilation bottleneck was traced to a 1 MiB overlap look-behind across listing scopes for exact function-body ranges. Exact body requests now disable only that unnecessary look-behind; ordinary listing semantics remain unchanged. The same function now completes in 796 ms, reading 30.6 MB instead of 1.99 GB across 5 object reads instead of 331. Focused runtime/decompiler tests and the RPC build pass, and the real migration development session launches successfully against the persisted GTA5 project.

The user's historical operations could not be inspected because their telemetry was no longer retained. This task did not perform a fresh GTA5 archive migration. The remaining 281 ms type/enum snapshot lookup is measurable but separate from the fixed decompilation regression. No commit was made.
