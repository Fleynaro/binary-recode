# CourierShift Ghidra Oracle Reports

## Task Statement

Generate Ghidra analysis oracle reports for `C:\RE\mini-gta\dist\CourierShift\CourierShift.exe`, following `tests/ghidra_analysis_oracle/README.md` and the layout of `tests/ghidra_analysis_oracle/data/report/analyzers_integration`. Run the documented Python exporter and obtain reports for every function supported by its all-functions mode.

## Execution Timeline

- **2026-11-21 12:57:01 UTC:** Started the task and created this report before inspecting the README or running the export.
- Read the oracle README and the data-tree README; checked the executable and available disk space. The documented wrapper is `scripts/run_ghidra_python.bat`; `--max-functions 0` exports all local functions. Chose a separate `courier_shift` output directory to preserve `analyzers_integration`.
- Ran the exporter. Ghidra imported and analyzed the executable, then wrote per-function reports, `functions.json`, and `SUMMARY.md`.
- Validated inventory/report parity and checked for decompiler failure markers. Updated this report at **2026-11-21 13:13:31 UTC**.

## Implementation Details

- No source code or exporter behavior was changed. Generated artifacts are in [`tests/ghidra_analysis_oracle/data/report/courier_shift`](../tests/ghidra_analysis_oracle/data/report/courier_shift).
- Export command (stdout and stderr were captured to a temporary local log):

  ```powershell
  scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input C:\RE\mini-gta\dist\CourierShift\CourierShift.exe --report-name courier_shift --max-functions 0
  ```

- The output contains one Markdown report per exported function, a complete `functions.json` inventory, and `SUMMARY.md`. The summary records executable SHA-256 `bdcb8508158d3df08e1ce146c99c8055e3a8b99357df579241b686687adbbf50` and Ghidra `12.1.3 PUBLIC`.
- Per the exporter documentation, all-functions mode covers local, non-external functions recognized after analysis, including thunks. External library functions are outside this report inventory.

## Problems and Resolutions

- Ghidra emitted Java reflection and `Unsafe` deprecation warnings during startup. They were non-fatal; the export completed with exit code 0.
- Two initial validation one-liners used incorrect assumptions about JSON properties and report filenames. After inspecting the JSON schema, the final comparison maps each `entry_address` to its `FUN_<address>.md` filename and reports zero missing or extra files. These validation mistakes did not alter generated artifacts.
- No decompilation failure markers were found in the function reports. The inventory reports zero P-Code extraction errors.

## Validation

- Export command above: **passed**, exit code `0`.
- Ghidra summary: `5,455` local functions after analysis; `5,455` exported; `0` omitted by the sample limit. Executable size: `2,865,664` bytes.
- Inventory/report parity: `functions.json` has `5,455` entries; the output directory has `5,455` `FUN_*.md` files; address-based comparison found `0` missing and `0` extra reports.
- Decompiler marker scan across `FUN_*.md`: `0` reports with a failed or empty decompilation marker. P-Code extraction error count: `0`.
- No backend tests or compilation were run; this task requested Ghidra report generation and completeness validation.

## Performance and Process Reflection

- Wall-clock task duration was approximately **16 minutes 30 seconds** (12:57:01-13:13:31 UTC). The Ghidra pipeline took **807.73 seconds** according to `SUMMARY.md`: executable import/setup `14.89s`, automatic analysis `333.22s`, report generation `459.08s` (including per-function Markdown `445.06s`), and analyzed database save `0.19s`.
- The exporter was run once using the documented synchronous wrapper and completed without retries. Additional inventory checks took a few seconds each; two early parity checks were invalid due to incorrect assumptions, then corrected. No builds, tests, parallel agents, worktrees, or code edits were involved.
- A future run could be faster if a completed Ghidra analysis database can be reused; this run followed the README's self-contained import-and-export workflow.

## Final Outcome

- Generated Ghidra oracle reports for all **5,455 local non-external functions** in CourierShift, plus a complete JSON inventory and summary in the separate `courier_shift` directory.
- Every inventory entry has exactly one corresponding Markdown report; no missing/extra reports or decompilation failure markers were found.
- External functions are not covered by the exporter's documented all-functions mode. No other task work remains.
