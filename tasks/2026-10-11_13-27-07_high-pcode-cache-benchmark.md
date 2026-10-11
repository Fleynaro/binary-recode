# High-Pcode Cache Performance Benchmark

## Task Statement

Measure decompilation performance by repeatedly running the complex cached-High-Pcode scenario with and without cache reuse. Compare the timings, inspect the results, and report whether the cache appears worthwhile.

## Execution Timeline

- 2026-10-11 13:27:07 UTC — Started the benchmark task; confirmed the active isolated worktree has no uncommitted changes and located the complex integration fixture.
- 2026-10-11 13:27–13:28 UTC — Added temporary `steady_clock` measurements around full decompilation, portable-cache serialization/deserialization, and direct/JSON-backed cached re-rendering in the existing fixture.
- 2026-10-11 13:28–13:30 UTC — Built the decompiler target and test executable in `RelWithDebInfo`, then ran the selected GoogleTest case 110 times. The repeated test command took 7.397 seconds and produced 110 timing rows.
- 2026-10-11 13:30–13:32 UTC — Discarded the first 10 rows as warm-up, calculated statistics from the remaining 100, restored the fixture from its pre-instrumentation copy, and rebuilt/reran the focused test against the restored source.

## Implementation Details

- Used the existing two-function synthetic fixture in [`services/decompiler/tests/decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm). It exercises branches, a loop, globals, structure fields, a helper call, repeated direct cache renders, and JSON restoration into a fresh `Decompiler`.
- Temporarily measured `Decompiler::decompile`, `serialize_high_pcode_cache`, two `redecompile_from_high_pcode` calls against the same in-memory cache, `deserialize_high_pcode_cache`, and a render from the restored JSON cache. The timer encloses only each API call, so fixture setup and golden comparisons do not inflate per-operation numbers.
- No product code or test changes remain. The temporary instrumentation was removed, the restored test source hash matched its pre-instrumentation copy, and the final focused build compiled the restored source.
- Median results (100 samples after warm-up):

  | Operation | Median | P10–P90 |
  |---|---:|---:|
  | Full decompilation | 3.751 ms | 3.688–3.936 ms |
  | Direct cached render, first call | 0.748 ms | 0.722–0.819 ms |
  | Direct cached render, repeated call | 0.323 ms | 0.310–0.348 ms |
  | JSON deserialization | 2.767 ms | 2.691–2.969 ms |
  | JSON-restored cached render | 0.752 ms | 0.713–0.808 ms |
  | JSON serialization | 1.374 ms | 1.335–1.497 ms |

- The first direct cached render was about 5.02x faster than full analysis; the repeated direct render was about 11.62x faster. Deserialization plus one render took 3.519 ms, about 1.07x faster than the 3.751 ms full-decompile median. That JSON comparison excludes file reads/writes and the one-time 1.374 ms serialization needed to create the artifact, so it is effectively near break-even for this small fixture.

## Problems and Resolutions

- The first repeated-test command used a path with one extra `..` component and failed immediately because PowerShell could not find the executable. Correcting the path to `..\..\build\services\decompiler\tests\decompiler_tests.exe` resolved it; the failed attempt took about 0.2 seconds and produced no benchmark data.
- Copying the saved source back preserved a timestamp older than the instrumented object file, so the first post-cleanup build reported no work. The source contents were verified against the backup; its timestamp was advanced and the focused build was rerun. That final build recompiled the restored module and passed.
- The build emitted CMake's existing unused `CMAKE_TOOLCHAIN_FILE` warning on the first configuration and existing MSVC C4834 warnings in unrelated test lines. Neither caused a build or test failure.

## Validation

- `.\build.bat decompiler` — passed; configured and built the decompiler target in `RelWithDebInfo`. Elapsed time: 65.9 seconds.
- `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` — passed during instrumentation; 6/6 registered decompiler CTest executables passed. Elapsed time including configuration/build: 39.3 seconds.
- From `services/decompiler`, `..\..\build\services\decompiler\tests\decompiler_tests.exe --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange --gtest_repeat=110 --gtest_brief=1` — passed all 110 repetitions in 7.397 seconds; 10 initial rows were excluded and 100 were analyzed.
- After restoring the source, `.\build.bat decompiler --test --gtest_filter=DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` — rebuilt the source and passed 6/6 registered CTest executables. The final rebuild-and-test command took 15.7 seconds.
- The full decompiler suite was not run because this task measures one fixture repeatedly; the focused fixture and dependent test target were sufficient for this benchmark.
- `git diff --check`, `git diff --cached --check`, and a search for temporary instrumentation — passed; the only working-tree change is this report.

## Performance and Process Reflection

- Wall-clock duration from report creation through final review: approximately 6 minutes 35 seconds.
- The two required builds took 65.9 and 39.3 seconds; the repeated benchmark took 7.397 seconds; the final restored-source rebuild/test took 15.7 seconds. The initial no-op post-restore command took 2.0 seconds and the incorrect executable-path attempt took about 0.2 seconds. Investigation, instrumentation, statistics, and report work used the remaining roughly 3 minutes.
- The focused repeated test was appropriate because each repetition reconstructs the same synthetic function and runs all relevant direct and JSON cache paths. A full decompiler suite would not improve the timing comparison. No formatters or static-analysis tools were run.
- The fixture is small and synthetic; these measurements establish relative overhead for this scenario, not an end-to-end speedup across production binaries. JSON file I/O and a separate OS process launch were not timed.
- A future benchmark could save time by keeping an opt-in benchmark harness instead of rebuilding a temporary instrumentation edit. To judge production value, add representative real functions with larger High-Pcode graphs and include file/database I/O, architecture setup, and process startup in the JSON-path measurement.
- No agent, worktree, rebase, or source-conflict delays occurred.

## Final Outcome

- In-memory High-Pcode reuse is worthwhile when a function needs to be re-rendered after type or prototype changes: this fixture measured a 5.0x improvement on the first reuse and 11.6x on a repeated render.
- Portable JSON reuse is close to break-even for a single restore-and-render of this small function (about 6% faster before file I/O). JSON graph reconstruction costs most of the original analysis time, and serialization adds a 1.37 ms one-time cost. For multiple renders after one import, later direct renders are much cheaper; larger production functions may also have a better payoff, but that needs measurement on representative binaries.
- No source changes remain beyond this execution report. Runtime code was not modified.
