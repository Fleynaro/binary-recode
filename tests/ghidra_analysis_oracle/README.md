# Ghidra Analysis Oracle

This test area runs Ghidra's analyzer set against a Windows executable and
exports function-level artifacts for comparison with ReCode's analysis. It can
be run against the default analyzer integration executable or any other `.exe`.
Generated reports are local artifacts: Git ignores the complete
[`data/report`](data/report/) directory so each run can start from fresh output.

## Files and defaults

- [`data/run_ghidra.py`](data/run_ghidra.py) imports the executable, enables the
  analyzer set used by
  [`services/analyzers/tests/run_ghidra.py`](../../services/analyzers/tests/run_ghidra.py),
  waits for Ghidra analysis, and writes the summary and function reports.
- The default executable is
  [`services/analyzers/tests/data/test_analyzers_integration.exe`](../../services/analyzers/tests/data/test_analyzers_integration.exe).
- The default output folder is
  [`data/report/analyzers_integration`](data/report/analyzers_integration/).
- The default report sample contains the first 10 local functions in entry
  address order. The complete function inventory JSON is enabled by default.

## Requirements

Set `GHIDRA_INSTALL_DIR` to the installed Ghidra directory and initialize its
PyGhidra virtual environment once if needed. The repository wrapper
[`scripts/run_ghidra_python.bat`](../../scripts/run_ghidra_python.bat) selects
that environment and must be used to launch the script.

## Run the default executable

From the repository root, generate reports for every discovered local function:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 0
```

To use the default 10-function sample, omit `--max-functions 0`. Every run
imports the executable into a temporary Ghidra project, performs analysis, and
refreshes the generated artifacts in the selected output folder.

## Analyze another executable

Pass an absolute path or a path relative to the current working directory with
`--input`. Give the run a folder name with `--report-name`; reports go to
`tests/ghidra_analysis_oracle/data/report/{name}`.

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input "C:\binaries\sample.exe" --report-name sample --max-functions 0
```

Use `--output-dir` to write to an explicit directory instead of a folder under
`data/report`:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input "C:\binaries\sample.exe" --output-dir "C:\analysis\sample" --max-functions 0
```

The input must exist and have the `.exe` extension. `--report-name` accepts one
valid Windows folder name, without a path. If neither destination option is
provided, the script uses `data/report/analyzers_integration`.

## Select a function sample

`--max-functions X` limits individual Markdown reports; `0` means every local,
non-external function. With a positive limit, add `--shuffle` to choose a random
subset instead of taking functions from the lowest entry addresses. The chosen
subset is still written in entry-address order. The complete function inventory
and JSON are independent of this sample limit.

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 25 --shuffle --report-name random-sample
```

## Generated artifacts

- `SUMMARY.md` records the input hash and format, Ghidra build, architecture,
  analyzer configuration, complete local-function inventory, selected sample,
  and sample-selection mode. Its timing section separates project setup/import,
  analyzer configuration, Ghidra's `project.analyze()` duration, function
  metadata and call-graph collection, Markdown report generation, JSON
  generation, database save, total artifact generation, total load/configure/
  analyze duration, and total pipeline time before the summary write. The
  automatic-analysis value measures only `project.analyze()`, making it the
  direct Ghidra analysis duration to compare with ReCode.
- `FUN_<hex-address>.md` contains function identity and prototype, call
  relationship counts outside the collapsible caller/callee lists, disassembly
  with low p-code, original instruction and p-code operation counts, and
  Ghidra's decompiled C. Caller/callee counts cover unique local functions;
  external functions are omitted from both counts and lists. The reports do
  not include a `Memory blocks` section.
- `functions.json` contains compact metadata for **every** local function,
  even when `--max-functions` limits the Markdown reports. It includes the
  Function information fields (entry address, name, namespace, signature, body
  ranges and size, function kind, thunk and no-return flags, calling
  convention), original instruction count, p-code operation count, and counts
  of unique local callees (`called_function_count`) and callers
  (`calling_function_count`). It does not include low p-code text or
  decompiled source. When p-code extraction fails for an instruction, the
  count includes readable operations and `pcode_extraction_error_count`
  records how many instructions could not be counted. If a call-graph query
  fails, its count is `null` and `call_relationship_errors` explains which
  direction could not be read; this is distinct from a confirmed zero.

The JSON object also records `schema_version`, generation time, input path,
SHA-256, executable format, language ID, and total function count. Function
entries are in ascending entry-address order. Pass `--no-functions-json` to
skip JSON generation; if that file exists from an earlier run in the same
output folder, it is removed so stale data is not mistaken for current output.

`SUMMARY.md` and individual Markdown reports are written on every run. Existing
generated `FUN_<hex-address>.md` files that are not part of the current sample
are removed from the selected output folder. Files with unrelated names are
left untouched.
