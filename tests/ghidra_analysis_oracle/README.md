# Ghidra Analysis Oracle

This test area runs Ghidra's analyzer set against a Windows executable and
exports function-level artifacts for comparison with ReCode's analysis. It can
be run against the default analyzer integration executable or any other `.exe`.
Generated reports are local artifacts: Git ignores the complete
[`data/report`](data/report/) directory so each run can start from fresh output.

## Files and defaults

- [`data/run_ghidra.py`](data/run_ghidra.py) imports the executable, enables the
  selected Ghidra analyzers, waits for analysis, and writes the summary and
  function reports. The default selection matches the explicit analyzer list
  used by the existing analyzer integration fixture; it does **not** enable
  every analyzer in Ghidra.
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
that environment and must be used to launch the script. For a long invocation,
put one argument per line in a UTF-8 response file and pass it as `@<file>`;
this preserves all options through the Windows batch wrapper.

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

## Compare generated source with Ghidra reports

## Probe Listing state for Shared Return Calls

Use `--listing-probe-addresses` with `--analysis-only` to inspect exact
instructions, references, containing functions, and the fall-through evidence
that Ghidra checks before creating a candidate function. The probe exports the
target instruction's `getFallFrom()` address, the predecessor instruction and
its fall-through destination, and a `java_guard_could_fall_through` value that
reproduces `SharedReturnAnalysisCmd.checkIfCouldHaveFallThruTo()`.

For a Windows command, put the comma-separated probe list in a response file so
`cmd.exe` does not split the argument while forwarding it through the wrapper:

```powershell
$argsFile = 'build\listing-probe.args'
[System.IO.File]::WriteAllLines($argsFile, [string[]]@(
  '--input', 'services\analyzers\shared_return_calls\tests\data\test_shared_return_calls.exe',
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Reference,Create Address Tables,Shared Return Calls',
  '--analysis-only',
  '--listing-probe-addresses', '0x140009000,0x140007000',
  '--listing-probes-json', 'build\listing-probes.json',
  '--shared-return-trace-source', '0x14000100E',
  '--shared-return-trace-target', '0x140002010',
  '--differential-trace', 'build\shared-return-trace.jsonl'
), [System.Text.UTF8Encoding]::new($false))
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$argsFile"
```

The JSON distinguishes a missing instruction from an address in the middle of
another instruction. `java_guard_could_fall_through` is diagnostic evidence
after analysis; it does not claim which analyzer originally created a function.
Data CodeUnit probes also include the datatype length and up to 16 top-level
field names, datatypes, lengths, and scalar values. This bounded structure view
helps explain when Ghidra's loader-owned data blocks a native analyzer candidate.
Every listing probe also records whether Ghidra treats the loaded program as
relocatable, the relocation count, and whether a relocation begins at the exact
probe address. This separates a PE's mere possession of base-relocation rows
from the relocation-table guard that `AddressTable.getEntry()` actually uses.

The `--shared-return-trace-owner`, `--shared-return-trace-source`, and
`--shared-return-trace-target` flags set the corresponding properties read by
the instrumented Java analyzers. Their `[RECODE_SHARED_RETURN_TRACE]` log
records show callback-set membership, command scan-set membership, candidate
boundary decisions, and function-creation guard results for the selected
addresses. Ghidra writes these lines to
`%APPDATA%\ghidra\<version>\application.log`. `--differential-trace` writes
an additional structured JSONL stream containing analyzer lifecycle and
filtered function mutation events; use `--differential-address-filter` with a
small functions inventory when tracing a large executable.

For a detailed per-invocation trace that can be compared with the native
analyzer CLI, set `RECODE_ANALYZER_JSONL_TRACE_DIR` before starting PyGhidra.
The script initializes Ghidra's `AnalyzerJsonlTrace` immediately before
`project.analyze()` and closes it after analysis. Ghidra creates a unique
`run-*` directory with `analyzer-invocations.jsonl` and one detail JSONL file
per analyzer callback. This option requires a Ghidra 12.3 runtime that contains
the trace writer; the comparator pairs start/finish rows by invocation ID so
nested callbacks retain their true start order. Use the repository wrapper to
select the intended runtime:

```powershell
$env:GHIDRA_INSTALL_DIR = 'C:\path\to\ghidra-12.3-runtime'
$env:RECODE_ANALYZER_JSONL_TRACE_DIR = 'C:\analysis\traces\ghidra'
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py `
  --analyzers default `
  --exclude-analyzers 'Apply Data Archives,Call Convention ID,Decompiler Parameter ID,Function Start Search After Code,Function Start Search After Data,PDB MSDIA,PDB Universal,Variadic Function Signature Override' `
  --max-functions 0 --skip-function-reports
```

The trace writer is imported only when this environment variable is set. It
records scheduler inputs, detail events, progress, and analyzer completion;
normal oracle runs retain their existing output and overhead.

Compare two `run-*` directories with
[`data/compare_analyzer_jsonl.py`](data/compare_analyzer_jsonl.py). The default
mode stops at the first callback or raw detail-record divergence. To inspect
one analyzer despite earlier differences, pass `--only-analyzer` with its exact
display name; the optional `--reference-edge-diff` and `--code-range-diff`
flags compare those semantic sets while ignoring edge order and code-range
coalescing. A matching semantic set does not imply raw callback or mutation
order parity, and a zero oracle-error count only validates the final oracle
state.

## Compare GTA V generated source with the Ghidra reports

[`data/compare_decompilation.py`](data/compare_decompilation.py) is a
binary-agnostic comparator for generated C++ functions and Ghidra's
`FUN_<address>.md` reports. It extracts the fenced C body, strips comments and
preprocessor boilerplate, and normalizes common type aliases such as `uint1`,
`int4`, and Ghidra's sized types. Parameter and compiler-temporary names are
normalized for structural scoring; a separate name-identity score preserves
visibility into renaming differences. Additional field-layout, vector-lane,
aggregate-copy, and thunk normalizations are conservative and run only when
their evidence is present in both sources.

The primary percentage combines normalized token-order similarity (80%) and
control-flow/operator similarity (20%). A fast shingle-based full scan finds
large mismatches; `--precise` runs full token alignment for a single function
or bounded address list. Missing sources and oracle failures are statuses,
not ordinary scores. Similarity is a source-shape signal rather than proof of
equivalent behavior, so use the token diff and secondary scores to triage low
results before changing the decompiler.

The report root is explicitly supplied and may contain report files in nested
directories. The generated-source root follows ReCode's publication layout:
`functions/FUN_<address>/FUN_<address>.cpp`. The scanner indexes generated
basenames and reads one report/source pair at a time, rather than retaining all
function bodies in memory. Full documentation and commands are in
[`data/README.md`](data/README.md).

Compare one function:

```bat
python tests\ghidra_analysis_oracle\data\compare_decompilation.py --reports-root C:\analysis\sample\reports --source-root C:\analysis\sample\generated --address 0x140001938
```

For a bounded candidate list, use `--addresses-file` and optionally `--precise`;
for a full scan, add `--output-jsonl` to stream per-function scores to a file.

## Export from an already-open Ghidra MCP program

Use this path when the executable is already open and analyzed in the Ghidra
GUI. The Python `run_ghidra.py` requires PyGhidra, which a normal GUI instance
does not load; trying to run that Python file through MCP fails with “Python is
not available.” The companion
[`data/RunGhidraMcpReportExport.java`](data/RunGhidraMcpReportExport.java) is a
native Ghidra script for this case. It reads the selected open program and its
executable path, writes the same report types, and never starts auto-analysis.

Call Ghidra MCP's `run_ghidra_script` with the Java script path and the exact
open program name. Its `args` value is `<output-directory> [max-functions]
[shuffle] [--skip-existing]`; the default limit is 10, `0` exports every local
function, and `true` randomizes a limited sample. Quote the output path if it
contains spaces.

For a long full-program export, pass `0` and `--skip-existing`. The script
creates `export_progress.json` in the destination and refreshes it during
enumeration, metadata collection, report generation, and final JSON/summary
writing. The exporter checks at function and phase boundaries and persists
progress when five seconds have elapsed; the first report and functions with
at least 1,000 instructions or 5,000 p-code operations force a checkpoint
before processing. It records the
phase, total and completed counts, the current function, elapsed time, and any
failure. The progress file is replaced atomically and remains in the directory
with a `completed` status after a successful run. A single slow report can
leave the last checkpoint unchanged until its decompilation returns or reaches
the 120-second per-function timeout.

`--skip-existing` preserves any existing `FUN_<ADDRESS>.md` report instead of
decompiling and rewriting it. Each new report is first written to a sibling
temporary file and renamed into place only after the complete Markdown has
been produced. If the script stops, run the same command again with
`--skip-existing`; completed reports will be retained and unfinished reports
will be generated. `functions.json` and `SUMMARY.md` are regenerated after the
function report pass so their inventory reflects the current open program.
Timing entries in `SUMMARY.md` describe only that invocation; a resume pass
reports its own file checks and JSON generation and does not include time from
an earlier attempt.

For example, to export every function from an already-open GTA5 program and
resume safely if a previous attempt stopped:

```text
script_name = C:\RE\re\tests\ghidra_analysis_oracle\data\RunGhidraMcpReportExport.java
program     = GTA5.exe
args        = C:\RE\re\tests\ghidra_analysis_oracle\data\report\gta5 0 false --skip-existing
```

Select the intended program explicitly when several are open. The executable
path is taken from that program, and its file must still be accessible so the
script can record the SHA-256 in `functions.json`. This report-only route does
not change the program, analyzer settings, or analysis state. Analyzer
selection options apply only to the headless `run_ghidra.py` import-and-analysis
route.

## Choose Ghidra analyzers

`--analyzers` selects which top-level analysis analyzers are enabled before
`project.analyze()` runs. If omitted, it is `default`, the same named set used
by the repository's analyzer integration fixture. The available choices are:

| Selection | Behavior |
| --- | --- |
| `default` | Use the oracle's existing curated analyzer set. This is the default. |
| `all` | Enable every top-level analyzer toggle Ghidra exposes for the imported executable. |
| `Name 1,Name 2` | Enable only the exact, comma-separated analyzer names supplied. Names are case-sensitive and may contain spaces. |

Examples:

```bat
REM The default set; this is also what happens when --analyzers is omitted.
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers default --max-functions 0

REM Enable every analyzer available for this executable and Ghidra build.
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers all --max-functions 0

REM Enable only these exact names; quote the argument because names contain spaces.
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers "ASCII Strings,Function ID,Stack" --max-functions 0

REM Enable everything except the selected analyzers.
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers all --exclude-analyzers "PDB MSDIA,Embedded Media" --max-functions 0

REM Match the native Subroutine References pass without Ghidra's separate early-thunk companion.
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers "Disassemble Entry Points,Subroutine References,Function Start Search" --no-create-thunks-early --max-functions 0
```

`--exclude-analyzers` accepts a comma-separated list of exact names and can be
combined with any selection. For example, `--analyzers default
--exclude-analyzers "PDB MSDIA"` runs the default set without PDB analysis.
Exclusions that are not available for the current executable have no effect;
the summary records the requested selection, enabled analyzers, exclusions,
and default/explicit names that Ghidra did not expose. If an explicitly
requested name is unavailable, it is listed as unavailable rather than
silently treated as enabled. A selection that enables no analyzers is rejected.

The script selects analyzer toggles only. Dotted names such as
`ASCII Strings.Create Strings Containing References` are analyzer parameters,
not separate analyzers; selecting `all` does not force those parameters on.
Each analyzer's current parameter values remain visible in `SUMMARY.md`.

`--create-thunks-early` and `--no-create-thunks-early` explicitly override the
nested `Subroutine References.Create Thunks Early` option. Omitting this flag
preserves the Ghidra build's default. The negative form is useful when matching
the native Subroutine References pass, which does not have Ghidra's separate
early-only thunk companion analyzer.

### Analyzer catalog

The table lists every top-level Boolean analyzer toggle exposed for the
repository's default integration executable by the Ghidra 12.3 source build,
plus default-set analyzers that this particular executable/build does
not expose. Ghidra can expose a different analyzer set for another processor,
file format, or release. `Default` means the oracle's curated `default` preset,
not Ghidra's own installation defaults. `Available` describes this catalog
run against the reference executable.

| Ghidra analyzer | Default | Available for reference executable |
| --- | :---: | :---: |
| Aggressive Instruction Finder | Yes | Yes |
| Apply Data Archives | Yes | Yes |
| ASCII Strings | Yes | Yes |
| Call Convention ID | Yes | Yes |
| Call-Fixup Installer | Yes | Yes |
| Condense Filler Bytes | Yes | Yes |
| Create Address Tables | Yes | Yes |
| Data Reference | Yes | Yes |
| Decompiler Parameter ID | Yes | Yes |
| Decompiler Switch Analysis | Yes | Yes |
| Demangler Microsoft | Yes | Yes |
| Disassemble Entry Points | Yes | Yes |
| Embedded Media | Yes | Yes |
| External Entry References | Yes | Yes |
| Function ID | Yes | Yes |
| Function Start Search After Code | Yes | No |
| Function Start Search After Data | Yes | No |
| Function Start Search In Functions | Yes | No |
| Function Start Pre Search | Yes | No |
| Function Start Search | Yes | Yes |
| Non-Returning Functions - Discovered | Yes | Yes |
| Non-Returning Functions - Known | Yes | Yes |
| PDB MSDIA | Yes | Yes |
| PDB Universal | Yes | Yes |
| Reference | Yes | Yes |
| Scalar Operand References | Yes | Yes |
| Shared Return Calls | Yes | Yes |
| Stack | Yes | Yes |
| Subroutine References | Yes | Yes |
| Variadic Function Signature Override | Yes | Yes |
| Windows x86 PE Exception Handling | No | Yes |
| Windows x86 PE RTTI Analyzer | No | Yes |
| Windows x86 Thread Environment Block (TEB) Analyzer | No | Yes |
| WindowsPE x86 Propagate External Parameters | Yes | Yes |
| WindowsResourceReference | Yes | Yes |
| x86 Constant Reference Analyzer | Yes | Yes |

For a different `.exe`, the actual set is determined by that program's loader,
processor language, and installed Ghidra extensions. Check the generated
`SUMMARY.md` to see exactly which analyzers were enabled and which requested
names were unavailable for that run. On x86, Ghidra registers the
`ConstantPropagationAnalyzer` base implementation through `X86Analyzer`; its
toggle is `x86 Constant Reference Analyzer`. There is no separate
`Constant Propagation` toggle for this PE, so the oracle preset does not request
one.

## Select a function sample

`--max-functions X` limits individual Markdown reports; `0` means every local,
non-external function. With a positive limit, add `--shuffle` to choose a random
subset instead of taking functions from the lowest entry addresses. The chosen
subset is still written in entry-address order. The complete function inventory
and JSON are independent of this sample limit.

Use `--analysis-only` to run import and automatic analysis without writing the
summary, Markdown reports, or JSON inventory. In this mode `--max-functions`
does not control output because no function reports are exported. This is
useful for timing analyzer configurations without report-generation work:

```bat
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --max-functions 25 --shuffle --report-name random-sample
scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py --analyzers default --exclude-analyzers "Decompiler Parameter ID" --max-functions 0 --analysis-only
```

For one-address thunk and seed diagnostics, `--inspect-function-address`
prints the final exact-entry, containing-function, program-entry-point, thunk
candidate, thunk target, and body-range state after analysis. Pair it with
`--analysis-only` to avoid report generation. The
`--inspect-imported-function-address` variant prints the same probe immediately
after import and exits before analyzer configuration or automatic analysis;
this distinguishes loader-created functions and entry points from analyzer
results.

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
- `--bookmarks-json <path>` optionally exports every post-analysis bookmark
  address, category, bookmark type, and comment, along with category counts.
  This exposes analyzer products such as Aggressive Instruction Finder
  discoveries that do not necessarily create functions, so native and Ghidra
  runs can compare those outputs directly.
- `--entity-counts-json <path>` optionally captures compact before-analysis
  and after-analysis counts for instructions, local/external functions,
  references by kind and source, defined data by datatype, strings, symbols by
  type and source, stack variables, bookmarks by category, and external entry
  points. It also captures the Ghidra language, compiler specification, and
  source-language IDs used by Function ID database filters. Its `net_count_changes` section separates import-time state from
  aggregate analyzer output. These aggregate counts are diagnostic evidence;
  exact parity for a family requires comparing its row-level inventory when
  available. Native-only transient facts such as constant propagation values
  and function-candidate proposals have no matching persistent Ghidra table.
- `--instruction-addresses-json <path>` optionally exports every final Listing
  instruction start and decoded length. This can be compared with addresses
  captured in native analyzer JSONL when aggregate instruction totals differ.
- `--stack-variables-json <path>` optionally exports stack-variable rows by
  function entry, including stack offset, storage size, name, parameter flag,
  datatype, and Ghidra storage spelling. Use it for focused analyzer
  comparisons; the row-level file is opt-in because large programs can have
  many stack-variable records.
- `--stack-references-json <path>` optionally exports each final stack
  reference with its owning function and source instruction. This can identify
  the instruction-level evidence behind a stack variable and is also opt-in for
  large programs.

The JSON object also records `schema_version`, generation time, input path,
SHA-256, executable format, language ID, and total function count. Function
entries are in ascending entry-address order. Pass `--no-functions-json` to
skip JSON generation; if that file exists from an earlier run in the same
output folder, it is removed so stale data is not mistaken for current output.

`SUMMARY.md` and individual Markdown reports are written on every run. Existing
generated `FUN_<hex-address>.md` files that are not part of the current sample
are removed from the selected output folder. Files with unrelated names are
left untouched.
