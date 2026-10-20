# Analyzer Phase Cache and AIF Parallel Scan

## Task Statement

Implement an opt-in analyzer invocation-phase cache. When enabled, run callbacks for a configured cacheable analyzer set first and drain that preferred queue before running ordinary callbacks. Persist the complete analysis context and scheduler continuation at the boundary. If an ordinary analyzer later emits work for a cacheable analyzer, execute that callback normally rather than treating the earlier phase as complete. When the feature is disabled, retain the existing scheduler behavior. Use the vcpkg `glaze:x64-windows` package for fast checkpoint serialization.

Validate on the user-provided GTA5 executable with exactly these eight analyzers: `ascii_strings`, `call_fixup_installer`, `create_address_tables`, `disassemble_entry_points`, `function_start_search`, `reference`, `subroutine_references`, and `aggressive_instruction_finder`. First cache the three-analyzer set Disassemble Entry Points, Subroutine References, and Function Start Search, then cache all seven listed analyzers other than Aggressive Instruction Finder. Compare uncached, cold-cache, and warm-cache outputs and record entity counts and timings.

After verifying cache parity, remove obsolete cache checkpoints and old run `.jsonl` artifacts to reclaim disk space. Then continue AIF optimization, considering safe multi-threaded signature scanning. Validate the optimized analyzer on a small fixture first and on GTA5, and preserve the previous analysis results.

## Execution Timeline

- 2026-10-20 10:09:46 UTC — Started the task and created this report.
- 2026-10-20 10:10–11:10 UTC (approx.) — Installed and integrated Glaze, implemented the preferred callback phase, checkpoint codecs, cache identity, progress/summary reporting, and the focused scheduler restoration fixture. Kept Glaze serialization in implementation units to avoid exposing its stream headers through exported C++ modules.
- 2026-10-20 11:17:56 UTC — Started the uncached eight-analyzer GTA5 baseline; it completed in 378.972 seconds.
- 2026-10-20 11:25:16–11:54:09 UTC — Ran three-analyzer cold/warm and seven-analyzer cold/warm cache checks. All completed with zero errors and identical entity counts.
- 2026-10-20 11:54–12:05 UTC (approx.) — Attempted the requested cleanup. Automatic approval review rejected recursive cache-directory removal and a separate removal of one verified `.beve` file. No cache or trace files were deleted.
- 2026-10-20 12:07–12:16 UTC (approx.) — Inspected the AIF scan and Sleigh runtime locking. Added isolated worker decoder runtimes, bounded parallel signature prefetch, deterministic serial candidate acceptance, progress metrics, and a serial-versus-parallel fixture test.
- 2026-10-20 12:16 UTC (approx.) — The first focused build failed after about 50 seconds on two AIF compile errors: the telemetry severity enumerator was named `warning`, and a signature helper call had one extra argument. Corrected both.
- 2026-10-20 12:17 UTC (approx.) — The focused analyzer build and filtered CTest run passed after about 97 seconds. The direct AIF fixture executable then passed all 11 tests in 5.901 seconds.
- 2026-10-20 12:21:13 UTC — Started a fresh uncached eight-analyzer GTA5 run through `build.bat analyzer_cli --start`, with the parallel AIF implementation. It completed with identical entity counts. Summary analysis time was 488.995 seconds; the CLI printed an overall elapsed time of 8:47.502.
- 2026-10-20 12:34:11 UTC — Reviewed the final diff and synchronized the port evidence with GTA5 AIF timing, focused test results, and the blocked cleanup outcome.

## Implementation Details

- [`services/analyzers/shared/src/analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm) adds an opt-in preferred callback queue. It drains selected callback work before ordinary work, transitions once, and sends later events for selected analyzers through the ordinary queue.
- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm), [`analyzer_context_cache.cpp`](../services/analyzers/shared/src/analyzer_context_cache.cpp), and [`analyzer_manager_cache.cpp`](../services/analyzers/shared/src/analyzer_manager_cache.cpp) snapshot and restore the full context plus queued scheduler continuation. The context codec moves large collections through the serializer to avoid a second full-size copy. The two Glaze BEVE codecs are kept out of exported module interfaces.
- [`services/analyzers/shared/src/analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) and the CLI progress/summary modules expose cache phase, write, restore, and selected callback measurements. [`services/analyzers/tests/cli/gta5_phase_cache.json`](../services/analyzers/tests/cli/gta5_phase_cache.json) fixes the GTA5 benchmark to the exact requested eight analyzers.
- [`services/analyzers/shared/tests/function_body_tests.cppm`](../services/analyzers/shared/tests/function_body_tests.cppm) adds a focused manager regression for disabled ordering, cold preferred scheduling, late selected-analyzer events, warm restoration, and entity equality.
- [`vcpkg.json`](../vcpkg.json), the shared analyzer CMake target, and the analyzer documentation register Glaze and describe the environment gates, cache identity, and repeatable profile.
- [`services/sleigh/sleigh_runtime.cppm`](../services/sleigh/sleigh_runtime.cppm) and [`sleigh_runtime_adapter.cppm`](../services/sleigh/sleigh_runtime_adapter.cppm) add `RuntimeSharingPolicy`. Existing decoders still use the process-shared translator by default; AIF workers may request isolated translators so shape decodes do not serialize on one shared parser mutex.
- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) exposes a worker-owned decoder factory and shape-only decode overload over immutable PE bytes. The Listing and all context mutations remain owned by the analysis thread.
- [`services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm`](../services/analyzers/aggressive_instruction_finder/src/aggressive_instruction_finder.cppm) snapshots up to 16 KiB of undefined starts, dispatches large windows to at most four isolated Sleigh decoders, and consumes shape keys in ascending address order. The main thread rechecks current Listing ownership and remains responsible for flow proof, disassembly, bookmarks, and emitted events. Small windows and decoder initialization failures fall back to serial decoding. AIF spans and progress messages report worker count, windows, addresses, shape decodes, cache hits, and time spent in the parallel decode stage.
- [`services/analyzers/aggressive_instruction_finder/tests/aggressive_instruction_finder_tests.cppm`](../services/analyzers/aggressive_instruction_finder/tests/aggressive_instruction_finder_tests.cppm) compares the complete instruction-address/byte listing and AIF bookmarks between one-worker and four-worker runs on the existing small PE fixture.
- Module documentation was updated in [`services/sleigh/README.md`](../services/sleigh/README.md), [`services/sleigh/GHIDRA_PORT.md`](../services/sleigh/GHIDRA_PORT.md), [`services/analyzers/shared/README.md`](../services/analyzers/shared/README.md), and the AIF [`README.md`](../services/analyzers/aggressive_instruction_finder/README.md) and [`GHIDRA_PORT.md`](../services/analyzers/aggressive_instruction_finder/GHIDRA_PORT.md).

## Problems and Resolutions

- Including Glaze in an exported module interface caused MSVC standard-library module errors around incomplete stream sentry types. Moved Glaze encoding into implementation-only `.cpp` files and left declarations in the exported modules.
- Moving a large GTA5 context through a serializer temporarily invalidated pointer-based indexes. The checkpoint now moves canonical state and value indexes together, avoids rebuilding indexes during same-process write restoration, and rebuilds pointer-owned indexes after disk restore.
- Early shared-target builds hit MSVC C3474 output-file failures on different BMI files while another worktree was building. An isolated build directory avoided those compiler-output conflicts. A later AIF build first failed on the two source issues recorded in the timeline; the next build passed.
- AIF could not benefit from threads while all decoders shared one mutex-protected Sleigh translator. Isolated translator instances remove that contention. The fixture confirms exact serial/parallel output equality. The GTA5 run retained the exact same aggregate output counts as the uncached baseline.
- The cache improves warm replay compared with its cold write pass, but it does not beat the single uncached run in these measurements. Checkpoint serialization/restoration adds enough cost that its value is for repeated development iterations, not for a one-off full analysis.
- Cleanup is incomplete. Automatic approval review rejected `Remove-Item -Recurse` for verified workspace cache directories and also rejected removal of one exact `.beve` file. The roots and target files were checked first, and no analyzer process was using the files. The review still blocked the operation; no alternate deletion mechanism was used. The large cache checkpoints and old trace files remain on disk.
- The retained GTA5 cache directories include the three-analyzer checkpoint (about 11.8 GB), the seven-analyzer checkpoint (about 11.7 GB), and three smaller smoke-test checkpoints. Eight older `native-trace.jsonl` artifacts targeted for cleanup remain under `build/analyzer_cli_results/current_set_gta5/native/`: `batch64`, `batch64_cached`, `batch64_cached_iat_index`, `batch64_cached_iat_pointer_cursor`, `shape_decode`, `shape_decode_batch128`, `skip_defined_ranges`, and `direct_parser` (approximately 302–329 MB each). The more recent `known_undefined` trace was retained for AIF investigation.
- One PowerShell JSON inspection attempt used unsupported `ConvertFrom-Json -AsHashtable`, two read-only status commands had malformed quoting, and one `rg` command used an invalid PowerShell wildcard form. These were corrected on retry; they did not change repository files or analysis results.

## Validation

### Cache parity on GTA5

All five runs used the same eight-analyzer profile, disabled oracle comparison, telemetry, and the terminal dashboard, and completed with zero errors. The entity totals were identical in every run: 99,015 functions, 24,057 strings, 6,864,064 instructions, 2,903,542 references, 258,260 data items, 12,040 address tables, 57,432 bookmarks, and 19,060 function-candidate proposals.

The focused manager test was run with `build.bat shared_function_body --test --gtest_filter=AnalyzerPhaseCacheTest.*`; it passed 1/1 test in 0.22 seconds.

| Run | Preferred cache set | Result time | Cache phase | Write | Restore |
| --- | --- | ---: | ---: | ---: | ---: |
| Uncached baseline | None | 378.972 s (6:19) | 0 | 0 | 0 |
| Three-analyzer cold | Disassemble Entry Points, Subroutine References, Function Start Search | 567.393 s (9:27) | 151.342 s | 80.623 s | 0 |
| Three-analyzer warm | Same three | 394.670 s (6:35) | 151.342 s | 0 | 39.900 s |
| Seven-analyzer cold | The three above plus ASCII Strings, Call-Fixup Installer, Create Address Tables, Reference | 646.013 s (10:46) | 175.339 s | 110.004 s | 0 |
| Seven-analyzer warm | Same seven | 497.945 s (8:18) | 175.339 s | 0 | 63.072 s |

The three-analyzer warm pass saved 172.723 seconds against its cold pass; the seven-analyzer warm pass saved 148.068 seconds. The three-analyzer warm pass was still 15.698 seconds slower than the single uncached baseline, and the seven-analyzer warm pass was 118.973 seconds slower. Thus the checkpoint is output-equivalent, but these measurements do not show an end-to-end win over one uncached GTA5 pass.

Cache checkpoints were about 11.8 GB for the three-analyzer phase (`analysis-context.beve` 9,740,274,710 bytes; scheduler state 2,082,836,081 bytes) and 11.7 GB for the seven-analyzer phase (context 9,929,877,198 bytes; scheduler state 1,765,677,820 bytes). The three-analyzer warm restore took 39.900 seconds; the seven-analyzer restore took 63.072 seconds. These checkpoints remain because the requested deletion was rejected by automatic review.

### AIF fixture, build, and GTA5

- Focused build/test command, run twice with `RECODE_BUILD_DIR=build\phase-cache-isolated` and `CMAKE_BUILD_PARALLEL_LEVEL=1`:
  `build.bat analyzer --test --gtest_filter=AggressiveInstructionFinderIntegrationTest.ParallelShapeScanMatchesSerialFixtureResults`
  The first attempt failed after approximately 50 seconds on the two corrected AIF compile errors. The second attempt completed successfully after approximately 97 seconds. It reported 31/31 CTest executables passing with the filter active; only matching test cases were selected within those executables.
- Direct serial/parallel fixture command:
  `build\phase-cache-isolated\services\analyzers\aggressive_instruction_finder\analyzer_aggressive_instruction_finder_tests.exe --gtest_filter=AggressiveInstructionFinderIntegrationTest.ParallelShapeScanMatchesSerialFixtureResults`
  Result: 1/1 test passed in 0.737 seconds.
- Direct full AIF fixture command:
  `build\phase-cache-isolated\services\analyzers\aggressive_instruction_finder\analyzer_aggressive_instruction_finder_tests.exe`
  Result: 11/11 tests passed in 5.901 seconds.
- Final CLI build and GTA5 invocation used:
  `build.bat analyzer_cli --start "$env:GTA5_EXE" services\analyzers\tests\cli\gta5_phase_cache.json --no-oracle --progress-json build\analyzer_cache\gta5_aif_parallel_progress.json --summary-json build\analyzer_cache\gta5_aif_parallel_summary.json --no-telemetry --no-dashboard`
  `GTA5_EXE` was set to the executable supplied by the user. The analyzer CLI target built successfully. The run had zero errors, cache disabled, and exact equality with all baseline entity counts. The JSON analysis elapsed time was 488.995 seconds (8:09); the CLI printed 8:47.502 overall elapsed time.
- The new AIF run recorded 118.189933 seconds across 357 callbacks, versus 169.563249 seconds in the prior uncached baseline: 51.373316 seconds (30.3%) less AIF callback time. Progress JSON recorded 2,956 parallel windows, 26,913,794 candidate starts, four workers, and 62.244 seconds summed parallel-stage wall time. The scan completed its 52,504,576-address executable residual set.
- The overall analysis was 110.023 seconds (29.0%) slower than the previous uncached run. Several unrelated analyzers also ran materially slower in this one run: Disassemble Entry Points 152.020 s vs 90.766 s, Reference 54.975 s vs 36.471 s, Subroutine References 27.094 s vs 16.825 s, and Create Address Tables 20.434 s vs 14.673 s. One run is not enough to establish why these other phases slowed, so no whole-run speedup is claimed. A controlled repeat on an idle system is still useful.
- The entire backend test suite was not run. The task required analyzer-focused validation, so validation stopped at the analyzer mode build/filtered CTest and all focused AIF fixtures.

Machine-generated validation artifacts are under the ignored `build/analyzer_cache/` tree: the five cache summaries/progress files, `gta5_aif_parallel_summary.json`, `gta5_aif_parallel_progress.json`, and `phase-cache-build-aif.log`.

## Performance and Process Reflection

- Wall time from task start (10:09:46 UTC) to this final report update (12:34:11 UTC) was 2 hours 24 minutes 25 seconds. The five cache GTA5 runs consumed 41 minutes 25 seconds of reported analysis time. The new parallel-AIF GTA5 run consumed 8 minutes 9 seconds in its summary (8 minutes 47.5 seconds as printed by the CLI).
- Estimated task effort: approximately 55 minutes on cache design/implementation and documentation; 41 minutes waiting for the five GTA5 cache runs; approximately 25 minutes on AIF source inspection, implementation, rebuilds, and fixture validation; about 9 minutes on the final GTA5 run; and the remainder on diagnostics, cleanup attempts, and reporting. Sub-step editing and reading time was not instrumented, so these categories are estimates.
- The first AIF build attempt failed after about 50 seconds; the corrected analyzer build/filtered CTest took about 97 seconds; the final `analyzer_cli` build reconfigured CMake and rebuilt the analyzer dependency graph before launching GTA5. The fixture test itself took 5.901 seconds for all 11 cases. Focused testing was used because this change affects AIF shape decoding and Sleigh runtime ownership; no full backend suite was requested.
- Running the five cache passes sequentially was intentionally expensive because the requested evidence required uncached, cold, and warm cases for both cache boundaries. Repeating a full-project test suite would not have added relevant coverage. The parallel AIF run kept telemetry disabled to match the earlier uncached baseline and used the progress JSON for detailed counters.
- The build initially shared a machine with another worktree build, so an isolated build directory and one build worker were used. No source conflict or rebase occurred. No work was delegated to other agents.
- A persistent worker pool could avoid launching four async tasks for each of 2,956 signature windows. A follow-up benchmark should compare a persistent pool and a larger window against the current bounded implementation, while retaining deterministic serial acceptance and the existing exact fixture test. Repeat the GTA5 AIF timing under a controlled idle load before claiming an overall-analysis speedup.

## Final Outcome

- Implemented the opt-in analyzer phase cache and validated exact entity-count parity for the uncached, three-analyzer cold/warm, and seven-analyzer cold/warm GTA5 runs.
- Implemented parallel AIF signature decoding with private Sleigh runtimes, sequential candidate validation, detailed progress/telemetry fields, and serial/parallel fixture parity. GTA5 entity counts remained exactly the same; measured AIF callback time improved 30.3% in one comparison.
- The complete one-off GTA5 analysis was not faster in the parallel run because other phases were substantially slower in that run. A controlled repeat is needed before deciding whether overall analysis speed changed.
- Disk cleanup remains incomplete because automatic approval review blocked removal. Existing large cache checkpoints and the eight identified older `.jsonl` runs remain present; no files were deleted.
- No commit was created. Follow-up work: run AIF with a persistent worker pool or tune the scan window if warranted, repeat the GTA5 timing on an idle system, and retry the requested cleanup only through an approved deletion path.
