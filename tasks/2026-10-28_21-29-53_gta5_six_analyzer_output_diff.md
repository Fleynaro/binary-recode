# GTA 5 Six-Analyzer Output Comparison

## Task Statement

Run the same six-analyzer profile used for the integration-fixture comparison on GTA 5 and compare the native output with Ghidra 12.3 output. Keep the scope to output differences for now; do not add unrelated analyzers or start a broader compatibility investigation. Work in the `analyzer-oracle-min` native worktree and use its paired Ghidra 12.3 worktree.

The profile selects `Disassemble Entry Points`, `Function Start Search`, `Subroutine References`, `Shared Return Calls`, `Non-Returning Functions - Known`, and `Non-Returning Functions - Discovered`.

## Execution Timeline

- **2026-10-28 21:29:53 UTC:** Started the task in `C:\RE\wt\analyzer-oracle-min\re` and created this report before running analysis.
- **2026-10-28 21:32 UTC (approx.):** Started a native run with full per-instruction JSONL tracing to gauge trace volume. The trace grew to 1,523,200,000 bytes in roughly one minute, so the run was stopped before completion to avoid filling the disk.
- **2026-10-28 21:34:22 UTC:** Started Ghidra 12.3 headless with exactly the six top-level analyzers. Disabled per-function decompilation, exported the complete function inventory, and did not enable JSONL tracing.
- **2026-10-28 21:42:39 UTC:** Ghidra completed auto-analysis and inventory export. It reported 148,523 functions.
- **2026-10-28 21:42:52 UTC:** Started native analysis with the fresh Ghidra `functions.json` as its live oracle, cache disabled, and a per-function differential report enabled.
- **2026-10-28 21:47:37 UTC:** Native analysis completed in 285.222 seconds wall time. The differential report found 32 unique function entries with at least one reported difference.
- **2026-10-28 21:49:24 UTC:** Reviewed the final summaries and representative body-range cases.

## Implementation Details

- No implementation source files were changed. The native profile was reused from [`differential_six_trace.json`](../services/analyzers/tests/cli/differential_six_trace.json).
- A run-local Ghidra profile at `build/analyzer_trace_gta5_six_20261029/ghidra-six-analyzers.json` uses `mode: only` and the same six Ghidra analyzer names. It matches the relevant profile options: executable-memory respect enabled; FSS data-block search and bookmarks disabled; shared-return contiguous-only enabled and conditional jumps disabled; discovered no-return threshold 3, flow repair enabled, and bookmarks enabled.
- Ghidra exported the full `functions.json` inventory with per-function decompilation disabled and one Markdown sample. Native used that fresh file as its function oracle with an allowance of 1,000,000 so the run could finish and report all differences.
- Phase caching was disabled. The final comparison checks function entries and their body ranges, function names, thunk status, instruction counts, no-return flags, and call-fixup metadata. The detailed AnalyzerJsonlTrace stream was disabled for these complete runs because of its measured size on GTA 5.
- Native scheduler subphases appear as separate callback labels in the report (including `Create Thunks Early`, `Shared Return Calls - Function/Instruction`, and `Function Start Search In Functions`). The configured top-level analyzer selection remains the six requested analyzers.

## Problems and Resolutions

- Full per-instruction tracing was too large for a GTA 5 run: the partial `Disassemble Entry Points` trace reached 1,523,200,000 bytes after about a minute. I stopped that attempt and used the final function inventory plus the CLI's compact oracle and discrepancy reporting instead.
- The incomplete trace remains at `build/analyzer_trace_gta5_six_20261029/native-trace/run-1793223134277-0/details/00000002_disassemble_entry_points.jsonl`. Attempts to remove this generated file were rejected by the command policy; I left it in place rather than using a different deletion mechanism.
- Ghidra reported that the temporary project's index files could not be flushed after the wrapper's `-deleteProject` cleanup. The headless process returned success, `progress.json` says `completed`, the report contains the complete 148,523-function inventory, and auto-analysis reported success. Treat the post-run flush message as a temporary-project cleanup warning, not as an incomplete analyzer run.
- The output comparison does not include a paired Ghidra/native event trace or a direct global reference-set comparison. Native reference totals are recorded, but there is no corresponding aggregate reference count in this Ghidra report.

## Validation

- Ghidra command, run from the Ghidra 12.3 worktree:
  ```powershell
  & 'Ghidra\Extensions\AnalyzerIntegrationReport\analyze.bat' --input 'C:\Users\Fleynaro\Downloads\GTA5.exe' --output 'C:\RE\wt\analyzer-oracle-min\re\build\analyzer_trace_gta5_six_20261029\ghidra-report' --config 'C:\RE\wt\analyzer-oracle-min\re\build\analyzer_trace_gta5_six_20261029\ghidra-six-analyzers.json' --ghidra 'C:\RE\wt\analyzer-oracle-min\ghidra-12.3-jsonl\build\ghidra_12.3_runtime\ghidra_12.3_DEV' --max-functions 1 --analysis-timeout 0
  ```
  Result: exit code 0; Ghidra 12.3; auto-analysis 408.435 seconds; report generation 39.792 seconds; full pipeline 496.905 seconds; 148,523 local functions; `functions.json` is 87.5 MiB.
- Native command, run from the native worktree:
  ```powershell
  $env:RECODE_ANALYZER_PHASE_CACHE = '0'
  $env:RECODE_DISABLE_TELEMETRY = '1'
  .\build\analyzer_cli.exe --exe 'C:\Users\Fleynaro\Downloads\GTA5.exe' --config 'services\analyzers\tests\cli\differential_six_trace.json' --oracle 'build\analyzer_trace_gta5_six_20261029\ghidra-report\functions.json' --allowed-errors 1000000 --progress-json 'build\analyzer_trace_gta5_six_20261029\native-progress.json' --summary-json 'build\analyzer_trace_gta5_six_20261029\native-summary.json' --differential-report 'build\analyzer_trace_gta5_six_20261029\native-differential' --no-dashboard
  ```
  Result: `completed_with_tolerated_errors`; analysis completed in 265.690 seconds and the CLI session took 285.222 seconds wall time. Native final artifacts: 148,518 functions, 6,187,452 instructions, 2,531,313 references, and 85,318 data items.
- Output comparison: [`native-differential/index.md`](../build/analyzer_trace_gta5_six_20261029/native-differential/index.md), [`native-summary.json`](../build/analyzer_trace_gta5_six_20261029/native-summary.json), [Ghidra `SUMMARY.md`](../build/analyzer_trace_gta5_six_20261029/ghidra-report/SUMMARY.md), and [Ghidra `functions.json`](../build/analyzer_trace_gta5_six_20261029/ghidra-report/functions.json).
- No build or tests were run because this task changed no implementation code; validation consisted of the paired analyzer runs and output comparison.

### Output Differences

| Output check | Result |
|---|---:|
| Ghidra functions | 148,523 |
| Native functions | 148,518 |
| Native functions with exact oracle body ranges | 148,511 |
| Body-range mismatches | 5 |
| Ghidra functions missing in native | 7 |
| Native-only functions | 2 |
| Unique function entries with any reported difference | 32 |
| Function name differences | 18 |
| Thunk-status differences | 5 |
| Original instruction-count differences | 5 |
| No-return differences | 0 |
| Call-fixup differences | 0 |

The 14 oracle errors are the 5 body mismatches, 7 missing Ghidra entries, and 2 native-only entries. The additional name, thunk, and instruction-count differences overlap these entries and are included in the 32-entry differential report.

All seven missing Ghidra entries were decoded executable addresses that ended up inside another native function body; six have incoming data references and one has an incoming unconditional jump. The largest visible body discrepancies are:

- Native function `0x1417CF864` extends to `0x1417CFC33`, while Ghidra ends it at `0x1417CF8A5`; six missing entries are inside the native body.
- Native function `0x142F8D3F8` also owns the Ghidra entry at `0x140CD3CB5`.
- The tail range `0x14141984D-0x141419851` is assigned to `0x14141976C` by native and to `0x140A60584` by Ghidra.
- Ghidra keeps `0x141013B34-0x141013B3D` in one function; native ends it at `0x141013B38` and creates a separate function at `0x141013B39`.

The per-function report contains all 32 entries and their final ranges. These are output observations only; this task did not investigate causes or change analyzer behavior.

## Performance and Process Reflection

- Total wall-clock task duration was **19 minutes 31 seconds**, from 21:29:53 UTC to 21:49:24 UTC.
- Initial investigation, profile checks, Ghidra configuration, and the aborted trace attempt took about **4 minutes 29 seconds** before the Ghidra run started.
- The Ghidra pipeline took **496.905 seconds** (about 8 minutes 17 seconds), including **408.435 seconds** of automatic analysis and **39.792 seconds** of report generation.
- The native CLI session took **285.222 seconds** (about 4 minutes 45 seconds), including **265.690 seconds** in its run record.
- The aborted full JSONL trial ran for about one minute and produced 1.52 GB. It was stopped once the measured growth made a full trace impractical.
- No builds, test suites, parallel agents, worktree changes, or retries of the completed analyzer runs were used. The sole strategy change was switching the GTA 5 comparison from per-instruction tracing to the complete function inventory and differential dossiers.

## Final Outcome

The six-analyzer GTA 5 runs completed in both implementations and produced a reviewable output comparison. There are 32 unique function entries with reported differences, including 5 body-range mismatches, 7 missing native functions, and 2 native-only functions. No-return and call-fixup outputs match. No analyzer fixes were attempted, as requested by the current output-comparison scope.