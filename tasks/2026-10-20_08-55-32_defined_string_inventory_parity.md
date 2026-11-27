# Defined String Inventory Parity

## Task Statement

Achieve native/Ghidra parity for analyzer outputs, beyond function inventories. Compare every entity type produced by the current matched analyzer set, including function entries and body ranges, string counts and ranges, references, tables, data, and analyzer-specific metadata where available. Resolve the ASCII Strings evidence gap by exporting and comparing Ghidra's defined-string inventory against native results, then continue adding analyzers from the default profile one at a time. For each suspected discrepancy, first add a small focused analyzer fixture that reproduces native/Ghidra behavior, compare it against Ghidra, and fix the native implementation until the fixture passes. Validate with focused analyzer builds and tests only; do not run the full backend suite. When a matched stage has zero relevant output discrepancies and its focused analyzer tests pass, commit that stage and proceed to the next default analyzer.

## Execution Timeline

- 2026-10-20 08:55 UTC — Resumed the analyzer parity objective in worktree `re/analyzer-oracle-min` at commit `34fa888c`. Confirmed the latest eight-analyzer GTA5 run has 99,008 exact functions out of 99,036, and its string summary separates exact analyzer deltas from full-inventory differences.
- 2026-10-20 08:55 UTC — Identified that the string oracle reports 23,667 exact analyzer-added/changed rows but the full final inventories are not equal: Ghidra has 24,103 rows, native has 24,057, and 436 baseline rows differ (46 missing native rows and 390 field mismatches). Began investigating the exporter's Ghidra datatype scope and the native baseline inventory representation.

## Implementation Details

- The current AIF optimization and eight-analyzer profile are documented in [the AIF performance report](2026-10-19_22-20-44_aif_scan_optimization.md) and [the CLI oracle guide](../services/analyzers/tests/cli/README.md).
- Ghidra's complete defined-string export is implemented by `string_inventory_rows()` in [the oracle runner](../tests/ghidra_analysis_oracle/data/run_ghidra.py). It uses `DefinedStringIterator.forProgram()` and records address, end address, length, datatype, and value preview.
- Native final inventory reconciliation is implemented in [the CLI oracle module](../services/analyzers/tests/cli/analyzer_cli_oracle.cppm). It compares every native row with the Ghidra post-analysis inventory, but currently exposes `exact` as analyzer-output exactness while the separate `literal_exact` flag is false for baseline differences.
- The focused ASCII Strings behavior and fixtures live in [the ASCII Strings tests](../services/analyzers/ascii_strings/tests/ascii_strings_tests.cppm) and its `tests/data` directory.

## Problems and Resolutions

- The top-level string `mismatch_count` was zero even though full-inventory comparison found 436 baseline differences. The current summary intentionally excludes differences attributed to imported baseline rows from `analyzer_output_mismatch_count`; the separate `literal_mismatch_count` is the relevant full-inventory signal. Resolution is pending: determine whether rows are outside the intended string-data scope, native import data is missing, or the analyzer changes differ.
- An initial PowerShell query used an incorrect property name for detailed final-inventory rows. The actual schema uses aggregate counters and bounded `mismatch_samples`; the query was corrected and revealed the 46 missing rows and 390 field mismatches.

## Validation

- Read-only inspection of the latest CLI artifacts at `build/analyzer_cli_results/current_set_gta5/native/eight_analyzer_aif_known_undefined/summary.json` confirmed: Ghidra inventory 24,103; native inventory 24,057; matched rows 23,667; missing native rows 46; native-only rows 0; field mismatches 390; literal mismatch count 436; analyzer-output mismatch count 0.
- The latest GTA5 run completed in 553,851 ms and reported 23,667/23,667 analyzer-added/changed string rows. This is not sufficient to claim full inventory parity.
- No focused test or build has yet been run for this resumed parity investigation. The full backend suite is intentionally excluded by the task.

## Performance and Process Reflection

- Elapsed wall time for this continuation is approximately 4 minutes as of report creation; almost all of it has been spent inspecting existing JSON artifacts and source. No build or test time has been incurred yet.
- The previous AIF optimization report records the repeated GTA5 run measurements and focused validations. For this parity pass, avoid another full GTA5 run until a focused fixture reproduces the classified discrepancy; full-binary runs are expensive and do not explain the import-baseline cause by themselves.
- No parallel agents, worktree conflicts, or rebases occurred during this continuation.
- A compact diagnostic that separately reports analyzer delta equality and literal full-inventory equality prevented a false zero-mismatch conclusion; future progress output should make both totals equally visible.

## Final Outcome

- Investigation is active. The run provides exact analyzer delta equality for ASCII Strings, but full defined-string inventory parity is not established: 436 baseline mismatches remain, and their cause has not yet been isolated.
- Remaining work: inspect Ghidra's iterator semantics and PE import data, classify representative missing/mismatched rows, add focused native/Ghidra fixtures for an in-scope discrepancy, fix the implementation or inventory scope based on source behavior, run focused analyzer checks, and continue the staged entity/analyzer parity audit.

## Ghidra Runtime and Oracle Path Clarification

- The active native worktree is `C:\RE\wt\analyzer-oracle-min\re`, branch `re/analyzer-oracle-min`, commit `34fa888c`.
- `GHIDRA_SOURCE_DIR` resolves to `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra`. The inspected checkout is currently at `04c4a202` on `master`.
- The separate linked Ghidra source worktree is `C:\RE\wt\analyzer-oracle-min\wt\analyzer-other-stages\ghidra`, branch `analyzer-other-stages`, commit `bcb56e4743`.
- The GTA5 oracle itself was generated with the installed runtime at `C:\Users\Fleynaro\Desktop\GTA-5-Android\ghidra_12.1.3_PUBLIC`, using `scripts/run_ghidra_python.bat` and `tests/ghidra_analysis_oracle/data/run_ghidra.py`. Its saved summary records Ghidra 12.1.3 PUBLIC, revision `8b4c91d4d5bd1549622bfbade0df199585b98365`, generated `2026-10-19T07:54:04Z`, and input `C:\Users\Fleynaro\Downloads\GTA5.exe`.
- The matched eight-analyzer oracle is `build/analyzer_cli_results/current_set_gta5/ghidra/eight_analyzer_aif/functions.json`, with adjacent `strings.json`, `SUMMARY.md`, and `ghidra-arguments.txt`. It is distinct from the broader `tests/ghidra_analysis_oracle/data/report/gta5/functions.json` oracle, which includes additional analyzers.
- The saved arguments selected Disassemble Entry Points, Subroutine References, Function Start Search, Create Address Tables, Reference, ASCII Strings, Call-Fixup Installer, and Aggressive Instruction Finder, with `--max-functions 0` and `--skip-function-reports`. The Ghidra analysis call took 929.73 seconds; setup through report artifacts took 1,065.38 seconds.
- The native report at `build/analyzer_cli_results/current_set_gta5/native/eight_analyzer_aif_known_undefined/diff/index.md` records 99,036 oracle functions, 99,015 native functions, 28 missing native entries, and 7 native-only entries. Analyzer-added/changed strings matched 23,667/23,667. The full native run took 553,851 ms; AIF took 184,924.62 ms. Its saved report has a native JSONL decision trace but no paired Ghidra differential trace.
- The runtime revision recorded in the oracle (`8b4c91d4`) differs from both the current source checkout (`04c4a202`) and the linked source worktree (`bcb56e47`). Source inspection and oracle execution therefore refer to distinct recorded source states; edits in the linked worktree are not automatically reflected in this existing oracle.
