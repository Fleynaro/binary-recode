# Analyzer Benchmark CLI Task Report

## Task Statement

Create a CLI under `services/analyzers/tests` that runs analyzers against a target `.exe` for correctness checks and benchmarking. Accept a JSON configuration with per-analyzer selection and parameters, plus short `all`, `default`, and `minimal` profiles. The default profile should follow the ordinary Ghidra-like analyzer set while leaving deep decompiler stages such as `decompiler_parameter_id` disabled; minimal should find function boundaries with `subroutine_references` and a small set of supporting analyzers.

Accept the Ghidra `functions.json` report as an oracle, defaulting to `tests/ghidra_analysis_oracle/data/report/ghidra_mcp/functions.json`. Parse it into fast indexes and validate discovered function entries and body ranges synchronously during analysis through context callbacks. Report detailed mismatches, allow a configurable number of distinct errors, and stop with a failed result when the limit is exceeded.

Render detailed live progress in a refreshed terminal dashboard, write detailed progress and error state to JSON, and write a final human-readable and JSON summary with per-analyzer timings, entity counts, per-pass measurements, and averages. Support sequential repeated runs. Do not persist complete analyzer results or use the normal SQLite/event-log path.

Add `build.bat {name} --start {params}` support for building and launching this CLI without adding it to the `all` build. Add a detailed README with arguments and examples. Build and run against `services/analyzers/tests/data/test_analyzers_integration.exe`.

## Execution Timeline

- 2026-10-13 19:57 UTC: Started repository inspection and created this report before implementation.
- Inspected analyzer configuration, manager progress snapshots, context mutation events, PE loader, oracle JSON shape, and the referenced frontend progress/summary components. Confirmed the oracle uses inclusive ranges and the fixture is a PE executable.
- Implemented the opt-in CLI, config profiles and parser, indexed live oracle, terminal/JSON progress monitor, repeated-run runner, and context event observer. Added the `build.bat analyzer_cli --start` flow and CLI README.
- Built the target, corrected two compile errors, then tuned dashboard and JSON refresh rates after the first interactive run produced excessive redraw output.
- Ran the fixture using default and minimal profiles, a custom JSON profile, the interactive dashboard, repeated no-oracle passes, and live oracle/error-budget checks.
- 2026-10-13 20:37:41 UTC: Final source, documentation, generated summaries, and diff checks were reviewed. Elapsed time from report creation was 40 minutes 41 seconds.

## Implementation Details

- Added the CLI modules and profiles under [`services/analyzers/tests/cli`](../services/analyzers/tests/cli/README.md): configuration parsing, a hash-indexed oracle, progress dashboard/JSON, benchmark runner, executable entry point, and `all`, `default`, and `minimal` JSON profiles.
- Added a synchronous `AnalysisEventObserver` to [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm). It receives committed events before queued analyzer work is dispatched; an observer exception aborts the active analyzer callback so the runner can cancel on an oracle violation.
- Added an `EXCLUDE_FROM_ALL` CMake executable target and profile-copy step in [`tests/CMakeLists.txt`](../services/analyzers/tests/CMakeLists.txt). The executable is emitted to the build root.
- Added the `analyzer_cli` build mode and `--start` argument handoff in [`build.bat`](../build.bat). Build flags are bypassed in start mode so analyzer CLI options reach the executable intact.
- The runner creates a fresh PE image and analysis context for each pass, attaches synchronous oracle/progress callbacks, reports counts instead of full artifact payloads, writes per-run and averaged summaries, and emits benchmark/pass telemetry spans.
- The README documents CLI arguments, profile behavior, `AnalysisOptions` field families, config examples, oracle behavior, outputs, dependencies, directory navigation, and focused manual validation.

## Problems and Resolutions

- The first target build failed after about 60.3 seconds because `windows.h` macros expanded `std::min` calls in the progress module. Defining `NOMINMAX` before the Windows include resolved it.
- The next build failed after about 11.1 seconds because a `const LoadedPeImage` was passed to `make_unique`, which required a move from the non-copyable image. Removing the unnecessary `const` resolved it.
- The first interactive dashboard refreshed for every analyzer event and flooded the terminal capture. The monitor now redraws on a 350 ms timer, throttles progress JSON writes, caps retained history, and forces immediate rendering only for failures.
- The first `git diff --check` (~0.2 s) found an added blank line at the end of `tests/CMakeLists.txt`; the trailing blank line was removed. Subsequent checks passed.
- One PowerShell summary-extraction command (<1 s) failed to parse because a pipeline followed the loop statement instead of its result variable. Re-running it as `$results = foreach (...) { ... }; $results | ConvertTo-Json` worked. It did not affect the implementation or generated reports.
- Oracle validation exposed real analyzer/oracle disagreements. `abort_path_one` at `0x140001360` claims an end address `0x140001387`, while the oracle ends at `0x140001386`. With one allowed mismatch, the next distinct mismatch was `abort_path_two` at `0x140001390`: actual `0x1400013b8`, oracle `0x1400013b7`. The CLI correctly reported both and stopped when the allowance was exceeded. These analyzer ranges were not changed as part of the CLI task.

## Validation

- `.\build.bat analyzer_cli` ran four times: first build failed on the Windows macro issue (~60.3 s), second failed on the const image (~11.1 s), the corrected build passed (~11.9 s), and the post-dashboard-refinement build passed (~15.1 s). Builds were focused on the opt-in executable, not the full project.
- `.\build.bat analyzer_cli --start --help` passed once (~8.7 s) and printed the CLI arguments.
- Strict live-oracle run, once (command wall time 6.525 s; exit code 1 as intended):

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal --progress-json build\analyzer_cli_progress.json --summary-json build\analyzer_cli_summary.json

  It stopped during analysis on `abort_path_one` and wrote a failed summary with the mismatch.
- Two-pass no-oracle benchmark, once:

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal --no-oracle --repeat 2 --progress-json build\analyzer_cli_repeat_progress.json --summary-json build\analyzer_cli_repeat_summary.json --no-dashboard

  Both fresh-context passes completed with zero errors. The summary reports 3.568 s total, 1.819 s and 1.720 s per pass, and 333 functions, 11,077 instructions, 4,905 references, 71 external entries, and 197 function proposals per pass.
- Default-profile run, once (command wall time ~5.46 s; CLI session 3.463 s):

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config default --no-oracle --no-dashboard --progress-json build\analyzer_cli_default_progress.json --summary-json build\analyzer_cli_default_summary.json

  Completed with 341 functions, 11,077 instructions, 6,285 references, and 145 strings. The summary confirms both `Decompiler Parameter ID` and `Decompiler Switch Analysis` were disabled.
- Interactive dashboard run, once (command wall time 8.288 s; CLI session 1.788 s):

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal --no-oracle --progress-json build\analyzer_cli_dashboard_progress.json --summary-json build\analyzer_cli_dashboard_summary.json

  Completed successfully and displayed stage state, analyzer timings, artifact counts, and output paths.
- Error allowance run, once (command wall time 3.321 s; exit code 1 as intended):

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal --allowed-errors 1 --no-dashboard --progress-json build\analyzer_cli_allowance_progress.json --summary-json build\analyzer_cli_allowance_summary.json

  It returned failure when the second distinct live oracle mismatch arrived. The summary records `allowed_errors: 1`, `errors_detected: 2`, and `status: failed`.
- Custom JSON run, once (command wall time ~4.04 s; completed):

      .\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config build\analyzer_cli_custom.json --no-oracle --no-dashboard --progress-json build\analyzer_cli_custom_progress.json --summary-json build\analyzer_cli_custom_summary.json

  The temporary build/analyzer_cli_custom.json contained:

      { "profile": "minimal", "repeat_count": 1, "require_all_functions": false,
        "analyzers": { "ascii_strings": true },
        "options": { "ascii_minimum_length": 7, "maximum_events": 200000 } }

  It produced 134 strings and data items, verifying custom analyzer selection and option parsing.
- `git diff --check` ran three times: the first run found the trailing blank line described above; the two later runs passed.
- Profile aliases, progress JSON, and summary JSON were inspected. Generated reports are under ignored `build/` paths and contain counts, timings, and errors, not full analyzer result collections.
- No CTest/GoogleTest suite was run. The requested standalone CLI process was exercised directly against the fixture, including live-oracle fail-fast and threshold behavior. The `all` profile was not run against the fixture because it enables all optional and deep analyzers; no full-project build, formatter, or static-analysis command was run.

## Performance and Process Reflection

- Total elapsed time from report creation through final report update at 2026-10-13 20:38:25 UTC was 41 minutes 25 seconds (start 19:57:00 UTC). Investigation/source review took an estimated 8-10 minutes; implementation and README/report writing took an estimated 23-25 minutes; measured build and CLI command waits totaled roughly 2-3 minutes; the remainder was review and tool-output handling. Category times are estimates because they were not separately instrumented.
- Focused target builds were used throughout. The four direct `analyzer_cli` builds totaled approximately 98.4 seconds, including the two failed attempts. The help invocation took about 8.7 seconds. Six fixture analysis invocations covered strict oracle, two repeated no-oracle passes, default profile, interactive dashboard, configured error allowance, and custom JSON.
- The first interactive capture was unnecessarily large because rendering happened for every event. The timer-based redraw and throttling addressed this before final dashboard validation. One short PowerShell extraction parse error and the CMake EOF whitespace check were fixed immediately.
- No agents, worktrees, parallel edits, or rebase conflicts were involved. No long-running background process or repeated status polling was used for validation.
- A similar task could move faster by compiling the focused target once after the initial interface is stable, then using direct executable invocations for profile/oracle/dashboard iterations. Terminal output capture should be bounded while tuning redraw behavior.

## Final Outcome

- Delivered the requested opt-in analyzer CLI, built-in profiles, custom JSON configuration, fast live oracle checks with configurable error allowance, refreshed terminal dashboard, detailed progress JSON, per-pass and averaged summary JSON, repeated fresh-context runs, build-and-start wrapper mode, and CLI README.
- The CLI built and completed the fixture in default, minimal, and custom-config no-oracle runs; repeat mode produced consistent entity counts. Oracle-enabled runs correctly returned failure on the fixture's two one-byte function-range disagreements. This remains an analyzer/oracle compatibility issue for separate investigation.
- Full analyzer artifacts are not persisted to SQLite or `events.log`. No CTest target or broader project build was added for this diagnostic CLI.
