# GTA5 Analyzer CLI Trial

## Task Statement

Carefully begin analyzing `C:\Users\Fleynaro\Downloads\GTA5.exe` with the analyzer test CLI and the oracle at `tests/ghidra_analysis_oracle/data/report/gta5/functions.json`, which contains roughly 160,000 functions and is about 100 MB. Determine a safe invocation, use only the `default` or `minimal` profile (never `all`), apply conservative instruction and event limits where supported, inspect real-time oracle verification and resource behavior, and fix concrete problems found. Keep the run useful as an analyzer test and benchmark without saving full analyzer results.

## Execution Timeline

- 2026-10-13 23:17:54 UTC — Started the task and created this report before investigating or running the CLI.
- 2026-10-13 23:19 UTC — Verified the executable is 60,339,200 bytes and the oracle is 99,738,362 bytes with 169,485 function entries. The executable SHA-256 matches the oracle metadata. Host memory showed approximately 9.5 GiB free. Added an explicit minimal smoke configuration.
- 2026-10-13 23:20–23:22 UTC (approx.) — The first focused `analyzer_cli` build passed. Initial bounded run failed in PE loading before opening the oracle because rounded section padding exceeded `SizeOfImage`.
- 2026-10-13 23:23 UTC (approx.) — Compared the PE bounds with the original Ghidra loader, changed the native PE validation boundary, added a regression, and updated port documentation.
- 2026-10-13 23:23–23:24 UTC (approx.) — `build.bat pe --test` passed. A subsequent oracle-backed run indexed the full oracle and exposed quadratic progress-monitor work while seeding provider functions.
- 2026-10-13 23:24–23:30 UTC (approx.) — Stopped the slow run after about 80 seconds and 56,806 seeded functions, before analyzer work began. Reworked progress accounting and bounded-history eviction to avoid repeated full scans and vector shifts. Raised the event limit to 300,000 because provider seeds are populated before manager event limits apply.
- 2026-10-13 23:30–23:39 UTC (approx.) — Rebuilt and tried strict and incrementally larger oracle-error allowances. These runs exposed unexpected provider entries. One tolerated run completed analyzer work but incorrectly treated incomplete one-byte provider seeds as final mismatches and reset live counters on early reconciliation return.
- 2026-10-13 23:39:56 UTC — Started the final bounded minimal pass with `--allowed-errors 100`. It completed in 101.374 seconds and wrote progress and summary JSON.
- 2026-10-13 23:44:51 UTC — Reviewed implementation and documentation diffs, verified JSON parsing and whitespace checks, documented the diagnostic allowance, and finalized this report. Total elapsed wall time was approximately 26 minutes 57 seconds.

## Implementation Details

- Added [gta5_minimal_smoke.json](../services/analyzers/tests/cli/gta5_minimal_smoke.json), derived from the explicit `minimal` profile. It enables minimal analyzers, limits disassembly to 10,000 instructions and manager events to 300,000, defaults to zero tolerated oracle errors, and allows a bounded partial pass. It writes only aggregate progress and summary files under `build/analyzer_cli_results`.
- Updated the [CLI README](../services/analyzers/tests/cli/README.md) with strict and diagnostic invocations, seed-limit behavior, and the partial-pass contract. The profile remains strict by default; `--allowed-errors 100` is a per-run override that retains all observed mismatches in JSON.
- Updated [PE section validation](../services/pe_loader/src/pe_loader.cppm) to bound actual mapped bytes by `SizeOfImage` while retaining rounded extents for overlap checks. Added `AcceptsFinalSectionEndingAtUnalignedSizeOfImage` in [pe_loader_tests.cpp](../services/pe_loader/tests/pe_loader_tests.cpp), and updated the PE README and [Ghidra port evidence](../services/pe_loader/GHIDRA_PORT.md). Ghidra source comparison showed its loader maps aligned section sizes; native loading still omits the unused 0xC00 tail beyond the declared image size.
- Updated [analyzer_cli_oracle.cppm](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm) to cache per-entry exact/provisional/mismatch state and maintain counts incrementally. At pass end, a bounded partial pass leaves unseen entries and safe body subsets provisional, but reports unexpected entries and bodies outside oracle coverage.
- Updated [analyzer_cli_progress.cppm](../services/analyzers/tests/cli/analyzer_cli_progress.cppm) to avoid rescanning all functions or stack-variable maps on every function event, evict capped history in constant time, and refresh progress JSON at least once per second even with `--no-dashboard`. Updated [analyzer_cli_runner.cppm](../services/analyzers/tests/cli/analyzer_cli_runner.cppm) to consume cached counts.
- The final run used one pass of the minimal profile, processed 10,000 instructions, retained 85,279 functions, 4,113 references, and 64 function-candidate proposals, and invoked 45 analyzer executions. The seven active analyzer timing totals were approximately: Function Start Search 65.082 s, Function Start Pre Search 7.807 s, Reference 7.057 s, Disassemble Entry Points 0.946 s, Subroutine References 1.628 s, Function Start Search In Functions 0.002 s, and Microsoft Demangler 0.0001 s.

## Problems and Resolutions

- The loader rejected GTA5 because the final `.text` section's SectionAlignment-rounded padding crossed `SizeOfImage` by 0xC00 even though its actual mapped content ended exactly at the declared image boundary. The parser now rejects mapped bytes outside the image while allowing unused rounded padding. The focused PE regression and PE tests pass.
- The first large-oracle attempt had quadratic monitor cost: each function event rescanned the growing context for oracle and artifact counts, and bounded history eviction shifted up to 5,000 strings. Replaced these operations with cached counts, direct function-count updates, and deque eviction. A rerun reached analyzer execution and completed in about 101 seconds.
- The original 50,000 event cap was lower than the provider seeds inserted before manager event dispatch. The GTA5 smoke configuration uses a 300,000 event cap while retaining a 10,000 instruction cap.
- A first tolerant pass counted untouched provisional provider seeds as final body errors and reported misleading partial totals when reconciliation exited early. Finalization now preserves cached live totals and keeps safe partial bodies provisional when `require_all_functions` is false.
- The final pass still found 42 oracle mismatches: 33 unexpected function entries and 9 body-range mismatches. Strict mode correctly fails on the first unexpected entry (`0x1417cf788`). The tolerated diagnostic run completed with status `completed_with_tolerated_errors`; the underlying reasons for the remaining entries and body differences are not conclusively established, so they are not described as fixed.

## Validation

- Target identity: `Get-FileHash -LiteralPath 'C:\Users\Fleynaro\Downloads\GTA5.exe' -Algorithm SHA256` matched the oracle `input.sha256`.
- Profile and schema parsing: PowerShell `ConvertFrom-Json` succeeded for both JSON files.
- `build.bat analyzer_cli` — passed once in approximately 75.5 seconds; this reconfigured CMake and built 161 targets because the preserved executable was stale.
- `build.bat pe --test` — passed once in approximately 15.98 seconds total; both `pe_loader_tests` and `pe_loader_service_tests` passed, with 0.41 seconds reported by CTest.
- CLI attempts — seven analysis attempts were made: the initial PE setup failure (0.44 s), one manually cancelled pre-optimization run (~80 s), strict and allowance-1/allowance-10 fast-fail probes (~2.877 s, 2.925 s, and 3.08 s), an earlier allowance-100 run that completed analysis but failed summary reconciliation (~105.226 s), and the final allowance-100 run (101.374 s, exit code 0 with tolerated mismatches). CLI source was rebuilt incrementally after implementation changes; the last build-and-start command compiled 11 CLI targets successfully.
- Final artifacts: [progress JSON](../build/analyzer_cli_results/gta5_minimal_smoke_progress.json) records live status and bounded function-event history; [summary JSON](../build/analyzer_cli_results/gta5_minimal_smoke_summary.json) records per-analyzer timings, entity totals, and all 42 oracle mismatches. No full analyzer result collections were saved.
- `git diff --check` — passed once. No full-project build or test suite was run.

## Performance and Process Reflection

- Total wall-clock duration was approximately 26 minutes 57 seconds (23:17:54–23:44:51 UTC). Investigation, including PE/Ghidra comparison and large-oracle behavior, took roughly 10–12 minutes; implementation and report/documentation edits took roughly 7–9 minutes. The initial focused build took 75.5 seconds, PE build/tests took 15.98 seconds, and the final bounded analyzer pass took 101.374 seconds. Intermediate incremental build time was not isolated consistently from command startup and is therefore not estimated separately.
- Seven CLI analysis attempts were made; two long attempts consumed about 80 seconds and 105.226 seconds before the final corrected 101.374-second run. The first long attempt was intentionally cancelled after progress showed quadratic overhead and no analyzer work. Strict and low-allowance probes were short and exposed the initial unexpected-entry behavior. The first full CLI build rebuilt 161 targets because the existing executable was stale; subsequent builds were incremental.
- One focused PE test command ran both directly relevant test executables. No broad suite or expensive repeated full build was run. The final source review found no whitespace errors. No parallel agents, worktrees, rebases, blocked files, or duplicated edits were involved.
- A faster workflow would inspect event-callback complexity before the first full oracle seed pass and use a bounded partial profile from the start. The CLI should eventually gain focused regression coverage for partial-mode reconciliation and cached progress totals; this task used the requested end-to-end GTA5 run plus existing PE tests, not a newly added analyzer-CLI test suite.

## Final Outcome

The bounded `minimal` GTA5 run completed and produced real-time progress and benchmark summaries without saving full analyzer results. The strict profile remains at zero tolerated oracle errors. The diagnostic run used a one-time allowance of 100 and finished with 42 recorded mismatches (33 unexpected entries and 9 function-body differences), so the analysis completed but did not fully match the oracle. The PE compatibility issue and large-oracle progress bottlenecks found during the run are fixed and covered/documented. Full-oracle analysis of all 169,485 functions was not attempted; increase the instruction/event limits gradually after reviewing the bounded report. The exact causes of the remaining oracle mismatches remain follow-up work.

