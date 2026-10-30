# Analyzer Benchmark CLI

Defined-string oracle comparison includes fields inside composite Listing data through indexed
`defined_string_at()` lookups and explicit full-inventory enumeration. Top-level data counts remain distinct from
virtual MZ/PE/section-name fields; the summary's legacy `strings` producer count can be smaller than
`string_oracle.final_inventory.native_defined_strings`. Complete range/type/value/membership parity is checked in
`final_inventory`, not inferred from producer totals. The generated 12.3 fixture comparison at
[`ascii_native/summary.json`](../../../../build/analyzer_parity_audit_20261027/ascii_native/summary.json) records 21
defined strings, 21 matched rows, seven matched additions and zero mismatches. This transient report is not a test
dependency or a claim of general whole-pipeline equivalence.

The analyzer benchmark CLI runs the native analyzer pipeline directly against a Windows executable. It is intended for
repeatable correctness checks and timing runs while developing analyzers. Each pass creates a fresh analysis context,
reports aggregate entity counts, and discards the context when that pass ends.

The tool does not publish analyzer artifacts to the normal runtime storage path. It does not write analyzer results to
SQLite or events.log; it writes only live progress and compact benchmark summaries. Its short-lived context keeps exact
function body ranges and instruction starts but omits the duplicate expanded byte-address tree and full candidate
proposal evidence. It retains compact duplicate-aware proposal counts, which reduces memory on large images without
changing oracle membership checks or selected function bodies. It also keeps unique candidate entry addresses grouped
by producer for aggregate missing-function diagnosis; proposal bodies and instruction bytes are still discarded. Normal
project contexts retain expanded bytes and exact proposal evidence.

## Build and run

The target is excluded from the normal CMake all target. Build just this executable from the repository root:

~~~powershell
.\build.bat analyzer_cli
~~~

Build and launch in one command. The arguments after --start are passed to the CLI:

~~~powershell
.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal
~~~

Run the binary directly after the build:

~~~powershell
.\build\analyzer_cli.exe --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal
~~~

The target fixture has a matching default Ghidra oracle at
[the functions.json report](../../../../tests/ghidra_analysis_oracle/data/report/ghidra_mcp/functions.json). When
omitted, that report is discovered from the working directory or the executable's parent directories.

Positional invocation is also supported:

~~~powershell
.\build\analyzer_cli.exe services\analyzers\tests\data\test_analyzers_integration.exe minimal
~~~

## Arguments

| Argument | Meaning |
|---|---|
| --exe, -e | Required target .exe. The same target is reloaded for every pass. |
| --config, --profile, -c | Profile alias or JSON file. Accepts all, default, minimal, and names without .json. Defaults to default. |
| --oracle path | Oracle functions.json path. Defaults to the repository oracle above. |
| --oracle none, --no-oracle | Disable oracle checks. |
| --strings-oracle path | Ghidra `strings.json` inventory used for live string range and value-preview checks. |
| --repeat count | Run that many fresh-context passes sequentially. The valid range is 1 through 1000. |
| --allowed-errors count | Number of confirmed oracle mismatches tolerated per pass. Unexpected entries can exceed the limit immediately; body-range candidates are confirmed after the analyzer queue drains. |
| --progress-json path | Detailed live progress report. Defaults to analyzer_progress.json in the current directory. |
| --summary-json path | Final per-pass and averaged report. Defaults to summary.json in the current directory. |
| --native-bookmarks-json path | Export final native bookmark addresses, categories, and comments for row-level comparison with Ghidra's `--bookmarks-json` output. |
| --stack-variables-json path | Opt in to a final per-function stack-variable inventory for focused comparison with Ghidra's `--stack-variables-json`; repeated runs write one file per pass. |
| --stack-references-json path | Opt in to a final per-instruction Stack-reference inventory with source addresses and stack offsets for focused comparison with Ghidra's `--stack-references-json`; repeated runs write one file per pass. |
| --differential-report dir | Write function and string indexes with one detailed Markdown dossier per sampled mismatch, plus native-trace.jsonl. Requires the function oracle. |
| --strings-differential-report dir | Write per-string mismatch Markdown reports without requiring a function oracle; requires --strings-oracle. |
| --ghidra-trace path | Optional Ghidra JSONL trace to merge into the per-function dossiers. |
| --ghidra-string-context path | Optional targeted Ghidra Listing probe JSON merged into per-string dossiers; requires a string differential report and --strings-oracle. |
| --no-dashboard | Disable terminal progress rendering. JSON progress is still written. |
| --no-time-limit | Disable the normal 50-minute watchdog for a full correctness pass. Progress reporting remains active. |
| --no-telemetry | Skip OTLP span, log, and metric providers for isolated runs; progress and summary files remain active. |
| --help, -h | Print command usage. |

Every pass has a 50-minute analysis limit by default. `--no-time-limit` disables that watchdog for correctness-focused
runs that must reach completion; the progress JSON records `analysis_time_limit_milliseconds: 0` and the dashboard shows
`unbounded`. If the manager has
already reported that analyzer stages are complete when this limit expires, it gets a separate two-second window to
return the aggregate result; this prevents slow final progress serialization from turning a completed analysis into a
false timeout. Active analyzer work does not receive this completion grace. At expiry the CLI requests cooperative
cancellation; it allows at most two seconds for cleanup, then writes a failed summary before forcefully exiting if an
analyzer does not return. The watchdog does not wait for the progress monitor lock, because a non-cooperative analyzer
may be holding it while publishing a callback. The last detailed progress JSON remains available; the emergency
summary contains the timeout diagnostic and marks live analyzer, entity, and oracle measurements as unavailable rather
than reading them unsafely.
Long entry-point and no-return scans poll cancellation inside their work loops.

## Native analyzer JSONL traces

Set `RECODE_ANALYZER_JSONL_TRACE_DIR` to opt in. Each analysis pass creates a unique `run-*` folder containing the shared
`analyzer-invocations.jsonl` start/finish stream, `deferred-function-creations.jsonl`, and one detail JSONL file for
every scheduler and `analysis_ended` callback. The deferred-command stream links each function-creation request and its
per-target result back to the analyzer invocation that queued it, including the output events and artifact counts after
the manager executes it. The final `summary.json` records each trace directory and total invocation count; the CLI
prints these paths at completion. Unset the environment variable to keep tracing disabled.

~~~powershell
$env:RECODE_ANALYZER_JSONL_TRACE_DIR = 'build\analyzer-traces'
.\build\analyzer_cli.exe --exe services\analyzers\tests\data\test_analyzers_integration.exe `
  --config minimal --no-oracle --summary-json build\analyzer-trace-summary.json
~~~

The shared runtime README documents the schema, record types, and current granularity in
[`../../shared/README.md#jsonl-execution-traces`](../../shared/README.md#jsonl-execution-traces). Full traces preserve
per-event addresses and grow with callback, mutation, and progress volume. Set
`RECODE_ANALYZER_JSONL_TRACE_DETAIL=decisions` to keep invocation inputs/outputs and causal decisions, or
`RECODE_ANALYZER_JSONL_TRACE_DETAIL=commands` to keep only callback boundaries in per-callback files; both modes
retain shared invocation/deferred-command streams while skipping high-volume mutation, progress, and instruction rows.

## Optional analyzer phase cache

The phase cache is opt-in. With `RECODE_ANALYZER_PHASE_CACHE` unset or set to `0`, the manager uses its legacy
priority queue. Set it to `1` to place selected callbacks in a preferred queue. The manager preserves priority order
inside both the selected and ordinary groups, but drains the selected group first even when an ordinary callback has a
numerically earlier priority. When that group is empty, it checkpoints the analysis context and deferred ordinary
queue, then continues with ordinary work. If ordinary work later emits an event for a selected analyzer, that callback
runs again through the ordinary queue; it is not covered by the saved checkpoint. This ordering implements the
cacheable-calls-first policy and is intentionally different from the legacy queue order. Compare final results against
an uncached run before relying on a profile. Set the selected names in
`RECODE_ANALYZER_PHASE_CACHE_ANALYZERS`; provide a persistent root directory in
`RECODE_ANALYZER_PHASE_CACHE_DIRECTORY`. Analyzer names are case-sensitive runtime descriptor labels, separated by
commas. `*` selects every enabled analyzer, while `-Name` or `!Name` excludes one from the preferred phase. An
option-disabled descriptor is also included by `*` because its option gate makes it a no-op; an exact name can include
one while option-disabled even without a wildcard. An explicit exclusion still wins.

The manager stores the context and deferred task queue at the phase boundary. If no selected callback runs, it skips
checkpoint serialization. A warm run restores the context and deferred queue, skips the cached callbacks, and continues
with ordinary work. The cache key includes the executable bytes,
resolved JSON profile, selected callback names/priorities and source files, and shared manager/context/codec sources.
A code or profile change therefore selects a new cache directory automatically. Checkpoints use Glaze BEVE and are
not SQLite or `events.log` output.

[`gta5_phase_cache.json`](gta5_phase_cache.json) enables exactly the eight analyzers requested for the GTA5 benchmark:
ASCII Strings, Call-Fixup Installer, Create Address Tables, Disassemble Entry Points, Function Start Search, Reference,
Subroutine References, and Aggressive Instruction Finder. Decompiler Parameter ID and Decompiler Switch Analysis are
disabled. Keep all eight enabled for every comparison run; only the preferred cache set changes between phases.

~~~powershell
$exe = 'C:\Users\Fleynaro\Downloads\GTA5.exe'
$config = 'services\analyzers\tests\cli\gta5_phase_cache.json'
$cache = 'build\analyzer_cache\phase_cache'
$env:RECODE_ANALYZER_PHASE_CACHE = '0'
Remove-Item -Recurse -Force $cache -ErrorAction SilentlyContinue
& .\build\analyzer_cli.exe --exe $exe --config $config --no-oracle `
  --progress-json build\analyzer_cache\gta5_uncached_progress.json `
  --summary-json build\analyzer_cache\gta5_uncached_summary.json

# Phase 1: cache the three foundational analyzers, then repeat the same command to restore the warm checkpoint.
$env:RECODE_ANALYZER_PHASE_CACHE = '1'
$env:RECODE_ANALYZER_PHASE_CACHE_DIRECTORY = $cache
$env:RECODE_ANALYZER_PHASE_CACHE_ANALYZERS = 'Disassemble Entry Points,Subroutine References,Function Start Search'
& .\build\analyzer_cli.exe --exe $exe --config $config --no-oracle `
  --summary-json build\analyzer_cache\gta5_three_cached_cold.json
& .\build\analyzer_cli.exe --exe $exe --config $config --no-oracle `
  --summary-json build\analyzer_cache\gta5_three_cached_warm.json

# Phase 2: cache every requested analyzer except AIF, then repeat to exercise the larger warm checkpoint.
$env:RECODE_ANALYZER_PHASE_CACHE_ANALYZERS = 'ASCII Strings,Call-Fixup Installer,Create Address Tables,Disassemble Entry Points,Function Start Search,Reference,Subroutine References'
& .\build\analyzer_cli.exe --exe $exe --config $config --no-oracle `
  --summary-json build\analyzer_cache\gta5_seven_cached_cold.json
& .\build\analyzer_cli.exe --exe $exe --config $config --no-oracle `
  --summary-json build\analyzer_cache\gta5_seven_cached_warm.json
~~~

The final summary JSON records `functions`, `instructions`, `references`, `data_items`, strings, and other entity counts
for each pass, plus the cache key, restored/stored state, invocation count, and serialization time. Compare those totals
across the uncached, cold, and warm summaries. The phase cache accelerates repeated development runs; keep the selected
analyzer list and profile identical when measuring one phase.

Native summaries also break references down by kind and source, defined data by native type name, symbols by kind and
source priority, and stack variables into parameter/local totals. These bounded category counts help locate drift
against Ghidra's `--entity-counts-json` output without retaining large per-row payloads.

During entry-point disassembly, the dashboard and progress JSON show completed and cached seeds, seeds that decoded new
instructions, flow addresses examined, the current seed address, pending worklist addresses, and the number of decoded
instructions and references already in the context. Long analyzer callbacks also publish their phase, item counts,
instructions examined, references examined, and functions examined. The progress file records the active checkpoint
under `active_work`; `analysis_time_limit_milliseconds`, `result_finalization_grace_milliseconds`, and `cancellation_grace_milliseconds` record the safety bounds.
For large Shared Return candidates, checkpoints also report body-walk and ordering time, normalization/fingerprint time,
proposal bookkeeping time, page-local exact overlap queries, overlap-owner planning, and function/CFG commit time.
These measurements are limited to bodies with at least 4,096 instruction starts so short candidates do not flood the
interactive progress history.
The terminal screen refreshes once per second; detailed progress JSON refreshes at most every five seconds, while urgent error-budget failures, configured address-trace events, and final completion are flushed immediately.
The final summary includes the last disassembly checkpoint under each run's `disassembly_work` and marks timed-out runs
with `timed_out: true`.

The build wrapper supports analyzer_cli --start followed by any CLI arguments. Build configuration flags are not parsed
in this mode so names such as --config remain CLI arguments.

## Three-analyzer differential reports

[`differential_minimal.json`](differential_minimal.json) explicitly enables only Disassemble Entry Points, Subroutine
References, and Function Start Search. Its parameters are recorded in the profile; the Ghidra runner records the
effective Ghidra defaults for those same analyzers in `SUMMARY.md`. The native CLI's index lists the native settings
and copies an adjacent Ghidra `SUMMARY.md` into the report directory as `ghidra-summary.md`, keeping the report link
valid even when the two runs are on separate Windows volumes. The paired GTA5 command points the native
`pattern_root` at the selected Ghidra installation's x86 pattern directory; this makes both runtimes consume the same
installed pattern corpus even when the portable feature corpus comes from a newer Ghidra source checkout.

First create a fresh Ghidra inventory from the same executable with only those exact analyzer names. The address filter
below uses the older all-analyzer GTA oracle only to bound noisy event tracing; it is not used as the comparison
oracle. `--skip-function-reports` avoids decompiling and writing one Ghidra Markdown file for each of the 160k functions.

~~~powershell
$result = 'build\analyzer_cli_results\gta5_three_analyzer_differential'
$exe = 'C:\path\to\GTA5.exe'
$oldOracle = 'tests\ghidra_analysis_oracle\data\report\gta5\functions.json'
$effectiveConfig = Get-Content services\analyzers\tests\cli\differential_minimal.json -Raw | ConvertFrom-Json
$effectiveConfig.options.pattern_root = Join-Path $env:GHIDRA_INSTALL_DIR 'Ghidra\Processors\x86\data\patterns'
$runConfig = Join-Path $result 'differential_minimal.json'
New-Item -ItemType Directory -Force $result | Out-Null
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($runConfig, ($effectiveConfig | ConvertTo-Json -Depth 30), $utf8NoBom)
New-Item -ItemType Directory -Force "$result\ghidra" | Out-Null
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py `
  --input $exe `
  --analyzers 'Disassemble Entry Points,Subroutine References,Function Start Search' `
  --no-create-thunks-early `
  --output-dir "$result\ghidra" --max-functions 0 --functions-json --skip-function-reports `
  --differential-trace "$result\ghidra\ghidra-trace.jsonl" `
  --differential-address-filter $oldOracle
~~~

Then use the new three-analyzer inventory as the native oracle. The report directory contains `index.md`, one
`functions/FUN_<address>.md` for every difference, and `native-trace.jsonl`; the per-function reports describe evidence
without asserting why a difference occurred. Function reports include exact expected/actual body ranges, instruction
coverage across expected body ranges, executable-memory and decode probes, current body ownership, incoming CALL/JUMP
counts and samples, thunk facts, candidate producers, and matching Java/native trace decisions.

~~~powershell
.\build.bat analyzer_cli --start `
  --exe $exe `
  --config "$result\differential_minimal.json" `
  --oracle "$result\ghidra\functions.json" `
  --differential-report "$result" `
  --ghidra-trace "$result\ghidra\ghidra-trace.jsonl" `
  --progress-json "$result\native-progress.json" `
  --summary-json "$result\native-summary.json" --no-dashboard
~~~

The Java event stream is available when the selected `GHIDRA_INSTALL_DIR` has the rebuilt `Base` and `BytePatterns`
classes from the Ghidra source checkout. A trace without `--ghidra-trace` still produces the native-only dossiers and
explicitly marks Java events as unavailable. Differential reports are written after the pass so every function
discrepancy can be listed; live oracle checking remains enabled during analysis.

Per-function `original_instruction_count` comparison counts actual native Listing records whose start addresses fall
inside the function's body ranges, matching Ghidra's `Listing.getInstructions(body, true)`. The diagnostic report shows
that Listing count separately from `Function::instruction_starts`, which is flow evidence used to construct the body
and may not include instructions added globally by a later analyzer inside an existing one-byte provider body.

## Incremental analyzer differential

[`differential_create_address_tables.json`](differential_create_address_tables.json) preserves the exact matched
three-analyzer baseline and adds only **Create Address Tables**. Its address-table options are written explicitly and
match the default profile; the shared bookmark gate also remains enabled so Ghidra's `Create Analysis Bookmarks=true`
setting is preserved. This stage therefore measures one analyzer's incremental effect under the default options. Start
with the dedicated small PE fixture, generate a fresh Ghidra inventory using the same four analyzers, then compare the
native run against it:

~~~powershell
$stage = 'build\analyzer_cli_results\create_address_tables_fixture'
$exe = 'services\analyzers\create_address_tables\tests\data\test_create_address_tables.exe'
New-Item -ItemType Directory -Force "$stage\ghidra" | Out-Null
$effectiveConfig = Get-Content services\analyzers\tests\cli\differential_create_address_tables.json -Raw | ConvertFrom-Json
$effectiveConfig.options.pattern_root = Join-Path $env:GHIDRA_INSTALL_DIR 'Ghidra\Processors\x86\data\patterns'
$runConfig = Join-Path $stage 'differential_create_address_tables.json'
$ghidraArguments = Join-Path $stage 'ghidra-arguments.txt'
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
[System.IO.File]::WriteAllText($runConfig, ($effectiveConfig | ConvertTo-Json -Depth 30), $utf8NoBom)
[System.IO.File]::WriteAllLines($ghidraArguments, [string[]]@(
  '--input', $exe,
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Create Address Tables',
  '--no-create-thunks-early',
  '--output-dir', "$stage\ghidra",
  '--max-functions', '0',
  '--functions-json',
  '--skip-function-reports'
), $utf8NoBom)
# The PyGhidra wrapper forwards at most nine command-line slots; the response file keeps this full invocation intact.
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$ghidraArguments"
.\build.bat analyzer_cli --start `
  --exe $exe `
  --config $runConfig `
  --oracle "$stage\ghidra\functions.json" `
  --differential-report "$stage\differential" `
  --progress-json "$stage\native-progress.json" `
  --summary-json "$stage\native-summary.json" --no-dashboard
~~~

Only after the fixture comparison is exact should the same profile be applied to GTA5. Keep each stage's Ghidra oracle,
native summary, progress record, and differential report in a separate directory so the incremental function changes
remain attributable to the newly enabled analyzer.

### Stage 3: Reference

[`differential_reference.json`](differential_reference.json) adds only **Reference** to the exact stage-2 set. The
profile keeps the shared and Create Address Tables options explicit. Ghidra's nested `Reference` options are left at
their Java defaults: ASCII and Unicode string references, pointer references, relocation guidance, subroutine checks,
and address-table creation enabled; string-end alignment and switch-table references disabled; minimum string length
5; address-table alignment 1; program-derived minimum table size; and execute-flag checks enabled. These defaults come
from `OperandReferenceAnalyzer.java` and are unchanged by the root-analyzer selector in `run_ghidra.py`.

The native [Reference port notes](../../reference/GHIDRA_PORT.md) document the implemented subset and current gaps. Run
the existing 3 KB fixture first; its Ghidra helper captures actual reference rows, the main runner below captures the
function inventory, and the native tests exercise bounded pointer-to-code validation. Then generate the same
five-analyzer inventory and compare functions:

The native Reference profile accepts `reference_ascii_strings`, `reference_unicode_strings`,
`reference_align_strings`, and `reference_minimum_string_length`. Their defaults are `true`, `true`, `false`, and `5`.
The minimum-length option applies to ASCII; Ghidra's Unicode probe has a fixed requirement of more than three visible
code units. `reference_align_strings` follows the target language's instruction alignment; supported PE x86/x64 targets
have alignment one, so enabling it does not add bytes to a referenced string.

This GTA5 profile sets `options.retain_decoded_pcode` to `false` to bound the benchmark context's memory use. The
listing keeps compact LOAD/STORE and indirect-flow flags; `Reference` and thunk validation re-decode full p-code only
for the current candidate. Normal backend contexts retain p-code by default. The CLI rejects this mode when Constant
Propagation, Variadic Function Signature Override, or X86 Constant Reference is selected because those analyzers still
read p-code directly from retained listing records.

~~~powershell
$stage = 'build\analyzer_cli_results\reference_fixture'
$exe = 'services\analyzers\reference\tests\data\test_reference.exe'
New-Item -ItemType Directory -Force "$stage\ghidra" | Out-Null
$effectiveConfig = Get-Content services\analyzers\tests\cli\differential_reference.json -Raw | ConvertFrom-Json
$effectiveConfig.options.pattern_root = Join-Path $env:GHIDRA_INSTALL_DIR 'Ghidra\Processors\x86\data\patterns'
$runConfig = Join-Path $stage 'differential_reference.json'
$ghidraArguments = Join-Path $stage 'ghidra-arguments.txt'
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
[System.IO.File]::WriteAllText($runConfig, ($effectiveConfig | ConvertTo-Json -Depth 30), $utf8NoBom)
[System.IO.File]::WriteAllLines($ghidraArguments, [string[]]@(
  '--input', $exe,
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Create Address Tables,Reference',
  '--no-create-thunks-early',
  '--output-dir', "$stage\ghidra",
  '--max-functions', '0',
  '--functions-json',
  '--skip-function-reports'
), $utf8NoBom)
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$ghidraArguments"
.\build.bat analyzer_cli --start --exe $exe `
  --config $runConfig `
  --oracle "$stage\ghidra\functions.json" `
  --differential-report "$stage\differential" `
  --progress-json "$stage\native-progress.json" `
  --summary-json "$stage\native-summary.json" --no-dashboard
~~~

After the fixture reaches zero function differences, repeat the same matched selection on GTA5 with a separate output
directory and a freshly generated Ghidra oracle. The Ghidra run intentionally keeps the analyzer's nested defaults;
the differential is not a claim that the partial native port already reproduces every string or pointer reference.

These staged baseline profiles explicitly set `options.create_thunks_early=false` and pass
`--no-create-thunks-early` to Ghidra, preserving their earlier narrow analyzer selection. The full default profiles set
`create_thunks_early=true`; the native manager runs the matching priority-202 callback before Shared Return Calls and
ordinary Subroutine References.

### Stage 4: ASCII Strings

[`differential_ascii_strings.json`](differential_ascii_strings.json) extends the exact five-analyzer Reference stage
with only **ASCII Strings**. It records the Java defaults for minimum length 5, null termination, start alignment 1,
end alignment 4, accessible-memory scanning, existing-substring and middle-reference handling, and the
`StringModel.sng` file. Native applies the Ghidra n-gram score when that model is available through the configured path
or `GHIDRA_INSTALL_DIR`; without it, the conservative legacy spelling filter is reported in telemetry. The focused ASCII
fixture checks that string creation in `.rdata` leaves an existing function body unchanged; its checked-in one-function
Ghidra inventory lives at [`test_ascii_strings_functions.json`](../../ascii_strings/tests/data/test_ascii_strings_functions.json).
`functions.json` does not describe strings, so add `--strings-json <path>` to a Ghidra run when validating analyzer
outputs. That file records `DefinedStringIterator` counts before and after analysis plus each string's start, end,
length, and datatype. `before_count` records strings already defined by the import pipeline and `added_count` records
only new analyzer-created strings. The native summary starts with no imported listing strings, so its raw
`artifact_counts.strings` may include candidates Ghidra already had in that baseline; use the exported before/after
addresses to identify and account for those overlapping baseline entries before interpreting count differences. Pass
the generated inventory as `--strings-oracle <strings.json>` to compare each committed string mutation while analysis
runs. At pass completion, the CLI also compares the complete native string-backed listing against Ghidra's full
post-analysis `after` inventory. The summary separates analyzer-output mismatches from literal final-inventory
differences and classifies pre-analysis rows as `ghidra_import_baseline`, so importer data-type mappings are not
confused with analyzer regressions. `analyzer_output_mismatch_count` covers final rows created or changed by the
selected analyzers; `literal_mismatch_count` also includes baseline-only differences. Progress JSON records live delta
counts and bounded mismatch samples; `summary.json` records final native and Ghidra string counts, membership and field
differences, exact addresses, inclusive ranges, datatypes, and bounded value previews, plus session-level mismatch
averages. The CLI retains only compact indexes, counters, and at most 256 samples; it does not export native string
results. Bounded mismatch samples also include `native_address_table_sources` when a discovered string address is a
target of a native Create Address Tables record; each row gives the table start, cell address, and entry index.
Comparing those cells with Ghidra's `Address Table` bookmarks helps identify whether a `Reference`-attributed string
came from a table callback or from a different reference source. An empty array means that no accepted native address
table directly points to that string; it does not mean the separate `Data Reference` analyzer ran. `--allowed-errors`
limits analyzer-delta and analyzer-output mismatch counts and stops the pass when the live delta budget is exceeded.

With --strings-differential-report, the CLI writes index.md and one per-address Markdown dossier for each retained
mismatch sample. When --differential-report is also enabled, the string reports are placed under its strings/
subdirectory. Each dossier includes both oracle rows, mapped PE region and bytes, native overlapping data and decoded
instructions, references targeting the compared byte range,
native function ownership, and any Create Address Tables source cell. Add --ghidra-string-context with the targeted
Listing-probe JSON to include Ghidra's pre/post callback code units and references. The Ghidra inventory runner in
[run_ghidra.py](../../../../tests/ghidra_analysis_oracle/data/run_ghidra.py) exports string inventory rows;
purpose-built targeted probes such as
[probe_gta5_unmatched_candidates.py](../../ascii_strings/tests/data/probe_gta5_unmatched_candidates.py)
capture the local Listing and callback decision for selected addresses. The index records effective native string
settings and the exact Ghidra prerequisite analyzer options; each dossier also names the original Java decision methods
for Reference and ASCII Strings, distinguishes first native mutation from Ghidra final-row provenance, and counts
Ghidra interior `READ` edges that have no exact native edge. For every Ghidra source instruction, it also records
exact code-unit boundaries, instruction bytes/flow, nearby Ghidra instructions, incoming references to that
instruction, its containing function, the native standalone decode result, native incoming references, and native
address-table cells that point to the source. This exposes both the
candidate decision and the code-discovery path that supplied its references. `READ` and `DATA` are reference types and
do not identify execution of the separate Data Reference analyzer.
When a candidate byte overlaps a Ghidra instruction, the dossier also records that owning instruction's exact range,
incoming references to every byte in that instruction, nearby Listing instructions, source instructions, and the
containing function. It compares each incoming source and edge with the native Listing, reference index, and function
owner. This shows the Listing conflict that prevents ASCII creation without assuming which analyzer in a combined
prerequisite phase first established the code unit.
The dossier marks evidence-backed interpretations as such; a final strings.json inventory by itself cannot explain why
Ghidra rejected a candidate.

Use --strings-differential-report when a matched function inventory was intentionally not exported; string
verification needs only --strings-oracle. For example:

~~~powershell
.\build\analyzer_cli.exe --exe $exe --config $profile --no-oracle --strings-oracle "$stage\ghidra\strings.json" --strings-differential-report "$stage\string-differential" --ghidra-string-context "$stage\ghidra-unmatched-candidates.json" --summary-json "$stage\summary.json" --no-dashboard
~~~

First compare the small PE fixture with the six exact analyzer names, then run GTA5 with the same profile and a freshly
generated matched Ghidra inventory:

~~~powershell
$stage = 'build\analyzer_cli_results\ascii_strings_stage4'
$fixture = 'services\analyzers\ascii_strings\tests\data\test_ascii_strings.exe'
$profile = 'services\analyzers\tests\cli\differential_ascii_strings.json'
$ghidraArguments = Join-Path $stage 'ghidra-arguments.txt'
New-Item -ItemType Directory -Force "$stage\ghidra" | Out-Null
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
[System.IO.File]::WriteAllLines($ghidraArguments, [string[]]@(
  '--input', $fixture,
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Create Address Tables,Reference,ASCII Strings',
  '--no-create-thunks-early',
  '--output-dir', "$stage\ghidra",
  '--max-functions', '0',
  '--functions-json',
  '--strings-json', "$stage\ghidra\strings.json",
  '--skip-function-reports'
), $utf8NoBom)
# The wrapper forwards at most nine command-line slots; the response file keeps this invocation intact.
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$ghidraArguments"
.\build\analyzer_cli.exe --exe $fixture --config $profile `
  --oracle "$stage\ghidra\functions.json" `
  --strings-oracle "$stage\ghidra\strings.json" `
  --differential-report "$stage\fixture-differential" `
  --progress-json "$stage\fixture-progress.json" `
  --summary-json "$stage\fixture-summary.json" --no-dashboard

$exe = 'C:\path\to\GTA5.exe'
$gtaStage = Join-Path $stage 'gta5'
New-Item -ItemType Directory -Force "$gtaStage\ghidra" | Out-Null
$gtaArguments = Join-Path $gtaStage 'ghidra-arguments.txt'
[System.IO.File]::WriteAllLines($gtaArguments, [string[]]@(
  '--input', $exe,
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Create Address Tables,Reference,ASCII Strings',
  '--no-create-thunks-early',
  '--output-dir', "$gtaStage\ghidra",
  '--max-functions', '0',
  '--functions-json',
  '--strings-json', "$gtaStage\ghidra\strings.json",
  '--skip-function-reports'
), $utf8NoBom)
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$gtaArguments"
.\build\analyzer_cli.exe --exe $exe --config $profile `
  --oracle "$gtaStage\ghidra\functions.json" `
  --strings-oracle "$gtaStage\ghidra\strings.json" `
  --differential-report "$gtaStage\differential" `
  --progress-json "$gtaStage\progress.json" `
  --summary-json "$gtaStage\summary.json"
~~~

### Stage 5: Call-Fixup Installer

[`differential_call_fixup_installer.json`](differential_call_fixup_installer.json) adds only **Call-Fixup Installer**
to the exact Stage 4 analyzer set. Ghidra reads mappings from the active compiler specification; the native adapter
does not load compiler-spec XML yet, so the profile provides all seven x86-64 Windows target-name mappings for its
three fixups from
[`x86-64-win.cspec`](../../../../Ghidra/Processors/x86/data/languages/x86-64-win.cspec) explicitly. The CLI schema
describes `options.call_fixup_rules`: each rule requires `target_name`, `fixup_name`, `no_return`, and `fallthrough`.
Other languages and compiler specifications need their own mappings. The fixture proves the target function receives
Ghidra's `security_check_cookie` fixup; live oracle verification and differential dossiers compare this metadata as
well as function bodies.

Run the fixture first with the matching seven-analyzer Ghidra pass, then run native against that freshly generated
inventory. Only advance to GTA5 after the fixture reaches zero differences:

~~~powershell
$stage = 'build\analyzer_cli_results\call_fixup_stage5'
$fixture = 'services\analyzers\call_fixup_installer\tests\data\test_call_fixup_installer.exe'
$profile = 'services\analyzers\tests\cli\differential_call_fixup_installer.json'
$arguments = Join-Path $stage 'fixture-ghidra-arguments.txt'
New-Item -ItemType Directory -Force (Join-Path $stage 'ghidra') | Out-Null
$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
[System.IO.File]::WriteAllLines($arguments, [string[]]@(
  '--input', $fixture,
  '--analyzers', 'Disassemble Entry Points,Subroutine References,Function Start Search,Create Address Tables,Reference,ASCII Strings,Call-Fixup Installer',
  '--no-create-thunks-early',
  '--output-dir', (Join-Path $stage 'ghidra'),
  '--max-functions', '0', '--functions-json',
  '--strings-json', (Join-Path $stage 'ghidra\strings.json'),
  '--skip-function-reports'
), $utf8NoBom)
.\scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py "@$arguments"
.\build\analyzer_cli.exe --exe $fixture --config $profile `
  --oracle (Join-Path $stage 'ghidra\functions.json') `
  --differential-report (Join-Path $stage 'fixture-differential') `
  --progress-json (Join-Path $stage 'fixture-progress.json') `
  --summary-json (Join-Path $stage 'fixture-summary.json') --no-dashboard
~~~

The same command shape applies to GTA5 after the fixture passes. Use the exact same analyzer list and nested-option
overrides in Ghidra, generate a new functions inventory, and point the native CLI at it. The report compares function
inventory and call-fixup metadata; it does not claim decompiler injection p-code parity.

### Stage 6: Aggressive Instruction Finder

[`differential_aggressive_instruction_finder.json`](differential_aggressive_instruction_finder.json) adds only
**Aggressive Instruction Finder** to the exact Stage 5 set. The analyzer's visible result is decoded Listing
instructions and, when enabled, a `Found code` bookmark; it does not need to create a function. The focused fixture
therefore records the candidate's exact Ghidra instruction addresses, mnemonics, lengths, and bytes, and the native
test asserts those same eight rows as well as the bookmark. The general Ghidra `SUMMARY.md` now includes Listing
instruction and defined-data counts plus bookmark totals. Compare instruction and bookmark totals with native
`average_artifact_counts`; the Listing defined-data count is contextual because Ghidra and native `data_items` use
different abstractions.

Run the isolated fixture and the AIF-focused suite before GTA5:

~~~powershell
$stage = 'build\analyzer_cli_results\aif_stage6_fixture'
New-Item -ItemType Directory -Force $stage | Out-Null
scripts\run_ghidra_python.bat services\analyzers\aggressive_instruction_finder\tests\data\run_ghidra.py `
  services\analyzers\aggressive_instruction_finder\tests\data\test_aggressive_instruction_finder.exe `
  "$stage\ghidra_fixture.md"
services\analyzers\aggressive_instruction_finder\build.bat --test
~~~

For GTA5, use the exact eight-analyzer set in both tools, generate fresh function and string oracles, and compare all
function and string differences, the global Listing instruction count, and the native bookmark total. The Ghidra
defined-data count remains contextual because its unit does not match native `data_items`. The
fixture's isolated report additionally verifies the AIF-specific bookmark and instruction bytes.

## Shipped profiles

The profile files and [JSON Schema](analyzer_config.schema.json) live beside this README and are copied beside the built
executable. Each profile explicitly records every analyzer gate and its non-selection option snapshot, so the effective
settings are reviewable in JSON instead of being inferred from C++ profile branches.

| Profile | Selection |
|---|---|
| all | Enables every registered analyzer and analyzer phase, including decompiler, PDB, and data-archive analyzers. Optional analyzers that need files remain inactive until their paths are configured. |
| default | Uses the Ghidra comparison set, including Create Address Tables, Aggressive Instruction Finder, and Decompiler Switch Analysis. Decompiler Parameter ID and the optional after-code/after-data function searches remain disabled. |
| [gta5_default_without_aif](gta5_default_without_aif.json) | GTA5 correctness profile based on `default`, with Aggressive Instruction Finder excluded; Decompiler Parameter ID and every analyzer disabled by `default` remain disabled. Instruction/event and oracle-error budgets are unbounded for a complete comparison. |
| minimal | Enables entry-point disassembly, function-start search, reference, and subroutine_references, while disabling deep enrichment and optional analyzers. Provider function seeds remain available. |
| [shared_return_calls](shared_return_calls.json) | Enables Create Address Tables, Disassemble Entry Points, Function Start Search, Reference, Subroutine References, and Shared Return Calls with explicit default-compatible parameters. |
| differential_minimal | Separate full-pass baseline profile enabling only Disassemble Entry Points, Subroutine References, and Function Start Search; uses a fresh matching oracle and allows all function differences to be reported. |
| differential_create_address_tables | Incremental baseline that adds only Create Address Tables to the exact three-analyzer differential set. |
| differential_reference | Incremental baseline that adds only Reference to the exact four-analyzer stage-2 set; records its Java nested option defaults in the profile description. |
| differential_ascii_strings | Incremental baseline that adds only ASCII Strings to the exact five-analyzer Reference stage; all Java string options are explicit in the profile. |
| differential_call_fixup_installer | Incremental baseline adding Call-Fixup Installer; explicit x86-64 Windows compiler-spec mappings are included because generic compiler-spec loading is pending. |
| differential_aggressive_instruction_finder | Incremental baseline adding Aggressive Instruction Finder; the profile preserves the exact Stage 5 set and records its twenty-function minimum. |

### Bounded GTA5 smoke pass

[gta5_minimal_smoke.json](gta5_minimal_smoke.json) copies the explicit `minimal` analyzer settings and caps a first GTA5
pass at 10,000 decoded instructions and 300,000 manager events. Provider-function seeds are loaded from PE metadata
before the instruction and manager-event limits apply, so this profile retains those seeds for useful function checks.
It verifies each discovered function against the oracle in real time. With `require_all_functions: false`, unseen entries
and body subsets that stay within oracle coverage remain provisional at pass end; unexpected entries and bodies outside
oracle coverage still count as errors. This is a feasibility run, not a claim that all 169,485 oracle
functions were analyzed. It writes its progress and summary under `build/analyzer_cli_results`.

Run it from the repository root:

~~~powershell
$exe = 'C:\path\to\GTA5.exe'
.\build.bat analyzer_cli --start --exe $exe --config services\analyzers\tests\cli\gta5_minimal_smoke.json --oracle tests\ghidra_analysis_oracle\data\report\gta5\functions.json --no-dashboard
~~~

The profile allows zero oracle errors, so this strict command stops on the first unexpected entry. For a bounded
diagnostic pass that continues while preserving every mismatch in the JSON outputs, add `--allowed-errors 100`.
This command-line override applies only to that invocation; the checked-in profile stays strict by default.

After reviewing the bounded report, increase `maximum_disassembly_instructions` and `maximum_events` in that JSON
configuration in measured steps. Enable `require_all_functions` only for a pass intended to cover the complete oracle.

Examples:

~~~powershell
# Run the full profile once.
.\build\analyzer_cli.exe target.exe all

# Run the default profile three times; each pass starts from a fresh PE image.
.\build\analyzer_cli.exe target.exe default --repeat 3

# Run a custom JSON configuration and allow at most two oracle mismatches per pass.
.\build\analyzer_cli.exe target.exe analyzer-smoke.json --allowed-errors 2
~~~

## JSON configuration

A configuration is a UTF-8 JSON object. It selects a profile, then may override analyzers, individual AnalysisOptions
fields, repeat count, oracle tolerance, output paths, and optional mutation-trace addresses. Command-line options
override the matching JSON settings.
Every shipped configuration declares the schema at the top with `$schema`; use the same property in custom files to get
editor completion and inline type/range hints.

~~~json
{
  "$schema": "./analyzer_config.schema.json",
  "profile": "default",
  "description": "Fast function and string smoke run",
  "repeat_count": 3,
  "allowed_oracle_errors": 0,
  "require_all_functions": true,
  "analyzers": {
    "disassemble_entry_points": true,
    "function_start_search": true,
    "reference": true,
    "subroutine_references": true,
    "ascii_strings": true,
    "decompiler_parameter_id": false,
    "decompiler_switch_analysis": false
  },
  "options": {
    "maximum_disassembly_instructions": 100000,
    "maximum_events": 300000,
    "ascii_minimum_length": 6,
    "ascii_alignment": 1,
    "ascii_require_null_termination": true,
    "function_id_minimum_instructions": 10,
    "decompiler_timeout_ms": 15000,
    "fid_database_paths": [],
    "data_archive_paths": [],
    "pdb_path": ""
  }
}
~~~

For a focused diagnosis, add `trace_addresses` with function entries, instruction boundaries, or reference destinations
of interest. The live progress file records matching `code_added`, `flow_changed`, `function_added`, and
`function_changed` events in `trace_events`, including instruction length/fallthrough and the function's body ranges
when available. `reference_added` events are selected when either their source event address or a committed destination
matches the configured list; selected reference events include bounded incoming and outgoing edge samples with source,
destination, kind, operand, analyzer provenance, and flow metadata. Selected data mutations include their owning data
CodeUnit metadata. Address-table additions include up to 16 pointer targets and the next cell's current data type when
available, which helps explain where a scanned table run stopped. A traced
`flow_changed` event also records a bounded sample of outgoing reference targets, kinds, current/original overrides,
fallthroughs, and any target function's no-return flag. This can show which analyzer changed a call into `CALL_RETURN`
and which target classification was visible at the time. Function snapshots also include `function_is_thunk` and,
when classified as a thunk, `thunk_target`, while code snapshots include compact p-code opcodes and output spaces.
Together these fields distinguish a one-instruction thunk body from an ordinary function whose flow walk stopped early
and show which side effects the decoder exposed to thunk classification.

For addresses visited by Shared Return Calls, the same progress history also includes `TRACE callback`, `TRACE scope`,
and `TRACE candidate` checkpoints. They record whether the callback selected the address, whether it entered the
jump-scan set, the decoded flow and target visibility, exact function/body ownership, scan ranges, candidate filter
decision, and deferred function-creation outcome. Identical callback snapshots are deduplicated by observable state,
ignoring scheduler sequence numbers that change during a replay. Candidate decisions are flushed immediately; scope and
callback-state snapshots follow the normal bounded progress-write interval to avoid rewriting the full progress
document for every selected address on large binaries. Corresponding structured debug
logs are emitted only when the callback state changes and telemetry is enabled. This makes a missing Shared Return
function diagnosable at the callback and candidate-filter stages without retaining full analyzer output.

~~~json
{
  "profile": "default",
  "trace_addresses": ["0x140351514", "0x14035151A"]
}
~~~

Analyzer selection can also be an array. An array disables all selectable analyzers first, then enables only the named
keys:

~~~json
{
  "profile": "default",
  "analyzers": [
    "disassemble_entry_points",
    "reference",
    "subroutine_references"
  ],
  "options": {
    "function_start_search": true
  }
}
~~~

analyzers: { "all": true } enables every selectable analyzer; analyzers: { "all": false } disables them before
individual object entries are applied. Unknown analyzer names, unknown options members, and values with the wrong JSON
type are rejected with a field-specific error.

The options object accepts every field of
[AnalysisOptions](../../shared/src/analyzer_types.cppm), using the exact C++ member spelling. Analyzer toggles can
appear either in analyzers or options; analyzers is the convenient selection surface, while options is useful for
profiles that set a complete option snapshot. When the same boolean appears in both places, options is applied last and
takes precedence.

The checked-in [analyzer_config.schema.json](analyzer_config.schema.json) documents the supported top-level properties,
all analyzer selection names, all 86 AnalysisOptions fields, JSON value types, defaults, and numeric limits. Analyzer
selection belongs under `analyzers`; analyzer parameters and non-selection behavior settings belong under `options` in
the shipped profiles. Custom configs may use any AnalysisOptions field in `options`.

Useful analyzer-specific option groups include:

| Analyzer family | Option fields |
|---|---|
| Function discovery | disassemble_entry_points, function_start_search, function_start_after_code, function_start_after_data, seed_provider_functions, allow_shared_function_body, create_only_thunks, create_thunks_early, create_stack_parameters |
| ASCII strings | ascii_minimum_length, ascii_alignment, ascii_end_alignment, ascii_require_null_termination, ascii_allow_middle_references, ascii_allow_existing_substrings, ascii_search_accessible_memory, ascii_model_file, ascii_force_model_reload, ascii_create_one_time |
| Address tables | address_table_minimum_entries, address_table_alignment, address_table_pointer_alignment, address_table_pointer_shift, address_table_minimum_pointer_address, address_table_maximum_distance, address_table_index_workers, address_table_create_bookmarks, address_table_auto_label, address_table_relocation_guide, address_table_allow_offcuts |
| Function ID | function_id_minimum_instructions, function_id_maximum_matches, function_id_always_apply_labels, fid_database_paths |
| PDB providers | pdb_path, pdb_function_rvas, pdb_msdia, pdb_universal |
| Data archives | data_archive_paths, apply_source_language_archives, source_language |
| Decompiler analyzers | decompiler_timeout_ms, decompiler_parameter_id, decompiler_switch_analysis |
| Global work limits | maximum_disassembly_instructions, maximum_events, non_return_threshold |
| Experimental no-return parallel scan | non_returning_evidence_workers (1 keeps the serial baseline; 2-64 enables the immutable evidence-scan worker pool) |
| Experimental address-table snapshot build | address_table_index_workers (1 keeps the serial baseline; 2 builds independent read-only reference and listing snapshots concurrently while preserving serial table processing) |
| Microsoft demangler | demangler_apply_function_signatures, demangler_apply_namespaces, demangler_error_on_remaining_chars, demangler_use_encoded_anonymous_namespace, demangler_apply_udt_argument_type_tag |

Path arrays such as fid_database_paths and data_archive_paths accept JSON string arrays. Scalar values such as pdb_path,
pattern_root, ascii_model_file, and no_return_names_file accept path strings. All integer options are non-negative and
are checked against their destination type.

`pdb_universal` is enabled in the `default` profile. If `pdb_path` is empty, the CLI checks for the CodeView PDB
basename and then the executable basename beside the input PE; the PDB identity must still match before import. Set
`pdb_path` explicitly to use a PDB from another directory.

## Matched no-return analyzer profile

[`non_returning_pair.json`](non_returning_pair.json) selects exactly the five requested foundation analyzers plus
`Non-Returning Functions - Known` and `Non-Returning Functions - Discovered`. It records the Ghidra discovered-phase
threshold (`3`), enables bookmarks, and keeps the native evidence scan serial for a deterministic baseline. The
profile uses the bundled Function Start pattern corpus when `pattern_root` is empty. If `GHIDRA_SOURCE_DIR` points to
the original source tree, the native Known phase reads the same `PEFunctionsThatDoNotReturn` catalog automatically.

Generate a matched Ghidra oracle for a small fixture (all PyGhidra runs must use the repository wrapper):

~~~powershell
$exe = 'services\analyzers\non_returning_functions_discovered\tests\data\test_non_returning_functions_discovered.exe'
$oracleDir = 'build\non_returning_oracle\discovered\ghidra'
cmd /c scripts\run_ghidra_python.bat tests\ghidra_analysis_oracle\data\run_ghidra.py `
  --input $exe `
  --analyzers 'Create Address Tables,Disassemble Entry Points,Function Start Search,Reference,Subroutine References,Non-Returning Functions - Known,Non-Returning Functions - Discovered' `
  --max-functions 0 --skip-function-reports --output-dir $oracleDir
~~~

Compare the native implementation against the generated function inventory with phase caching explicitly disabled:

~~~powershell
$env:RECODE_ANALYZER_PHASE_CACHE = '0'
cmd /c build.bat analyzer_cli
build\analyzer_cli.exe --exe $exe --config services\analyzers\tests\cli\non_returning_pair.json `
  --oracle "$oracleDir\functions.json" --allowed-errors 0 `
  --differential-report build\non_returning_oracle\discovered\native-diff
~~~

Use the same commands with the Known fixture executable and a separate output directory to isolate catalog behavior.
Only escalate to a GTA5 matched run after a fixture comparison identifies a mismatch. Ghidra uses its registered
defaults, including threshold `3`, bookmarks enabled, and `Repair Flow Damage` enabled. The native port currently
rebuilds affected caller bodies but does not yet implement Ghidra's full optional `ClearFlowAndRepairCmd` behavior;
this remaining difference is documented in each analyzer's `GHIDRA_PORT.md`.

## Live oracle verification

The oracle is indexed once per pass by entry_address, so each function mutation performs a hash lookup rather than
scanning the full report. AnalysisContext synchronously notifies the CLI after a function add/change has committed and
before the manager dispatches the next queued analyzer events.

Each callback checks:

1. The function entry exists in the oracle.
2. Current body ranges match, remain provisional inside oracle coverage, or become a pending body mismatch.
3. Optional oracle metadata such as `no_return` and `call_fixup` agrees with the current function state.
4. The configured mismatch allowance has not been exceeded.

Growing ranges that remain inside expected oracle coverage are shown as provisional. Some analyzers temporarily extend
or carve a function body and a later pass can repair it, so body disagreements are recorded in real time as candidates
without spending the error budget. In complete mode (`require_all_functions: true`), unresolved function bodies are
confirmed at pass end and every missing oracle entry is checked. In bounded partial mode (`false`), safe body subsets
remain provisional while out-of-coverage bodies remain errors. Unexpected entries are reported immediately. Diagnostics
include addresses and expected/actual body ranges or `no_return` flags. No-return disagreements are also tracked during
function-change callbacks and confirmed after analyzers finish, since the discovered no-return analyzer can later retract
heuristic flags. Call-fixup metadata is checked as soon as functions change and reconciled at pass end because its
analyzer runs after initial function creation. The pass stops when confirmed mismatches exceed the allowance. The
allowance resets for each repeated pass.

Oracle exact/provisional/mismatch totals are maintained from function events, so progress updates do not rescan every
known function. Aggregate artifact counts are collected at analyzer checkpoints; function totals update directly on
each function event. Bounded event histories use constant-time eviction to keep large function tables from making the
progress monitor quadratic.

At final summary time, `oracle.missing_evidence` classifies undiscovered oracle entries by executable mapping,
instruction availability, Function Start candidate state, native body ownership, incoming call/jump/data/external
references, and rejected function-candidate entries grouped by analyzer. It also includes the first 32 missing entries in
address order, with their oracle body ranges, decode/candidate state, current body owner, proposal flag, incoming call
and jump totals, and up to four incoming reference sources. The sample is bounded so a large oracle does not expand the
summary into a second full result file. Unexpected function-event records and immediate mismatch messages identify the
active analyzer that caused the synchronous mutation. The CLI still does not write complete analyzer result sets or
function bodies. Each final body-range mismatch also reports the first oracle byte absent from the selected body, the
nearest preceding decoded instruction, any defined-data or current-body owner evidence, and whether a standalone decode
at that boundary succeeds. These bounded probes run only after analysis has finished, so real-time oracle callbacks stay
lightweight.

## Progress and output files

When stdout is an interactive terminal, the progress monitor clears and redraws a single dashboard. It shows the pass,
elapsed time, stage, analyzer status ledger, invocation counts, analyzer timings, aggregate entity counts, and live
oracle match totals, including body mismatches under live reconciliation. Redirected output uses concise progress lines.

analyzer_progress.json is rewritten as progress changes and at least once per second during long callbacks, including
when `--no-dashboard` is set. Internal work snapshots are coalesced to the dashboard cadence: the latest counters stay
live while expensive message/history formatting is limited to once per second per active callback. Function mutations
are still checked synchronously against the oracle before analysis continues. The file contains:

- Current pass, status, target, profile, stage, message, and elapsed time.
- One row per registered analyzer with state, invocation/event counts, manager callback microseconds, net artifact
  deltas, and bounded details.
- Aggregate entity counts; artifact payloads and function bodies are not included.
- Oracle expected/exact/provisional/body-mismatch/no-return-mismatch/call-fixup-mismatch/missing counts, allowance, and confirmed mismatches.
- A bounded progress-event history and a function-event audit for newly confirmed mismatches, body-mismatch
  candidates with expected/actual ranges, no-return and call-fixup candidates, later resolution events, and the active analyzer for
  each recorded function mutation. Successful exact/provisional checks remain represented by aggregate counters instead
  of one timestamped record per function.

summary.json is written when the session ends. It records the requested and completed pass counts, total duration,
per-pass status and measurements, per-analyzer elapsed time and invocation counts, analyzer timing averages with each
pass retained, per-pass entity counts and oracle exact/provisional/body-mismatch/no-return-mismatch/call-fixup-mismatch/missing totals, and
average entity counts. Per-analyzer summary time subtracts the measured
synchronous oracle/progress callback duration from the manager callback duration; both raw and adjusted values are kept
for review. If the hard-timeout watchdog must exit a non-cooperative analyzer, it writes a compact failed summary using
only run metadata that is stable while analysis is active, then terminates the process. The summary includes the input
identity, time limit, timeout diagnostic, and explicit null values for live measurements that cannot be read safely;
the progress JSON retains the latest detailed analyzer, artifact, and oracle checkpoint.

Both files can be redirected independently:

~~~powershell
.\build\analyzer_cli.exe target.exe minimal --progress-json artifacts\minimal-progress.json --summary-json artifacts\minimal-summary.json
~~~

## Implementation map

### Directory layout, dependencies, and validation

This CLI directory is a child of the [analyzer test support directory](../). It currently has no child directories.
Its local configuration includes [all.json](all.json), [default.json](default.json), [minimal.json](minimal.json), and the staged `differential_*.json` profiles.
The five implementation files are listed below; [the test CMake file](../CMakeLists.txt) owns the opt-in target and
the root [build.bat](../../../../build.bat) selects it without adding it to the default `all` build.

The executable links to the analyzer library defined by the [parent analyzer CMake file](../../CMakeLists.txt) and uses
the existing [`nlohmann_json`](../../../../vcpkg.json) vcpkg dependency to parse profile and report JSON. The process
entry point initializes the shared [OpenTelemetry C++ API](../../../../observability/cpp/telemetry.cppm) before the
runner creates benchmark and pass spans, then flushes providers on exit. Set `OTEL_EXPORTER_OTLP_ENDPOINT` when the
collector is not at the SDK default. The ordinary
analyzer integration coverage remains in [analyzer_global_integration_tests.cppm](../analyzer_global_integration_tests.cppm);
the CLI is verified as a standalone process because its primary contract includes terminal rendering, file output, and
real-time oracle entry checks against direct function records.

The focused manual validation command is:

~~~powershell
.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal
~~~

Add `--no-oracle` to benchmark the full run independently of the checked-in oracle. The default oracle run checks
function mutations as they occur, reports direct function totals in progress JSON, and exits non-zero when confirmed
mismatches exceed the configured allowance.

- [analyzer_cli_config.cppm](analyzer_cli_config.cppm) validates arguments, profiles, analyzer switches, and detailed
  options.
- [analyzer_cli_oracle.cppm](analyzer_cli_oracle.cppm) parses and indexes oracle function entries and body ranges.
- [analyzer_cli_progress.cppm](analyzer_cli_progress.cppm) draws the terminal monitor and writes progress JSON.
- [analyzer_cli_runner.cppm](analyzer_cli_runner.cppm) owns repeated fresh-context runs and summary aggregation.
- [main.cpp](main.cpp) is the executable entry point.
- [analyzer_config.schema.json](analyzer_config.schema.json) describes profile fields, analyzer keys, option types, and constraints for editors.
- [analyzer_context.cppm](../../shared/src/analyzer_context.cppm) provides the optional synchronous analysis-event
  observer used for real-time verification.
- [CMakeLists.txt](../CMakeLists.txt) defines the opt-in analyzer_cli target.
- [build.bat](../../../../build.bat) supports analyzer_cli --start ....
