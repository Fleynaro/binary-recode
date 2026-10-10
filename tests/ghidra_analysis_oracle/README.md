# Ghidra Analysis Oracle

This test area records a global Ghidra analysis snapshot for the backend's
all-analyzers integration executable. It complements the focused analyzer
fixtures by exporting each local function after the aggregate analyzer set has
finished.

## Files

- [`data/run_ghidra.py`](data/run_ghidra.py) imports the integration executable,
  enables the analyzer set from [`services/analyzers/tests/run_ghidra.py`](../../services/analyzers/tests/run_ghidra.py),
  waits for Ghidra analysis, and writes the summary and per-function reports.
- The default input is
  [`services/analyzers/tests/data/test_analyzers_integration.exe`](../../services/analyzers/tests/data/test_analyzers_integration.exe).
- Generated artifacts are written to
  [`data/report/analyzers_integration`](data/report/analyzers_integration/).

## Reproduction

From the repository root, run the PyGhidra script through the required wrapper:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 10
```

The default limit is ten local functions, ordered by entry address. Pass
`--max-functions 0` to export every non-external function. An optional
`--input PATH` selects a different executable. The script refreshes only its
own `FUN_<hex-address>.md` files in the generated output directory and leaves
other files there untouched.

Each function report contains function and memory-block metadata, a collapsible
call-relationship section linking callers and callees by address-based report
filename, instruction disassembly with formatted low p-code inside a collapsible
section, counts for machine instructions and p-code operations, and the result
from Ghidra's C decompiler. Callers and callees outside the current sample keep
their expected report link and are marked as not exported in this sample.
`SUMMARY.md` records the full discovered function count, selected
sample count, an address/name/body-range inventory of every local function,
executable hash and format, architecture, Ghidra build identity, enabled
analyzers, their recorded options, and requested analyzers unavailable in the
installed Ghidra distribution.
