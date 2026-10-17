# Shared Function Body Fixtures

These PE fixtures belong to the shared `AnalysisContext` infrastructure rather
than to an individual analyzer.

- [`test_function_body.cpp`](test_function_body.cpp) contains straight-line,
  loop/switch, call, and data cases. [`build.bat`](build.bat) builds its PE and
  [`run_ghidra.py`](run_ghidra.py) produces the compact manual oracle.
- [`test_body_ranges.asm`](test_body_ranges.asm) and
  [`test_body_ranges_cold.asm`](test_body_ranges_cold.asm) contain a direct jump
  from a function covered by `.pdata` into an executable code subsection beyond
  that row, a second provider function whose tail-jump begins immediately after
  its row, and a call-discovered wrapper with no unwind row. The wrapper stores
  ECX through a RIP-relative global reference before its tail jump, matching the
  six-byte fall-through boundary in GTA5 function `0x140351514`. The latter cases
  distinguish provider seeding from flow-based discovery and protect the exact
  body shape missing from the initial fixture.
  [`build_body_ranges.bat`](build_body_ranges.bat) creates the deterministic
  `test_body_ranges.exe` used to reproduce these provider and call-flow cases.

Build the first fixture with `build.bat` or the provider-bound fixture with
`build_body_ranges.bat`. Generate a complete Ghidra report for the latter from
the repository root with:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --input services\analyzers\shared\tests\data\test_body_ranges.exe --output-dir build\analyzer_cli_results\body_ranges_oracle --exclude-analyzers "Aggressive Instruction Finder,Decompiler Switch Analysis" --max-functions 0
```

Native body tests load these PE files through
[`analyzer_test_support.cppm`](../test_support/analyzer_test_support.cppm), so
the decoder and loaded memory use the same fixture bytes that Ghidra analyzes.
