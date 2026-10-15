# Analyzer Benchmark CLI

The analyzer benchmark CLI runs the native analyzer pipeline directly against a Windows executable. It is intended for
repeatable correctness checks and timing runs while developing analyzers. Each pass creates a fresh analysis context,
reports aggregate entity counts, and discards the context when that pass ends.

The tool does not publish analyzer artifacts to the normal runtime storage path. It does not write analyzer results to
SQLite or events.log; it writes only live progress and compact benchmark summaries. Its short-lived context keeps exact
function body ranges and instruction starts but omits the duplicate expanded byte-address tree and full candidate
proposal evidence. It retains compact duplicate-aware proposal counts, which reduces memory on large images without
changing oracle membership checks or selected function bodies. Normal project contexts retain expanded bytes and exact
proposal evidence.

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
| --repeat count | Run that many fresh-context passes sequentially. The valid range is 1 through 1000. |
| --allowed-errors count | Number of confirmed oracle mismatches tolerated per pass. Unexpected entries can exceed the limit immediately; body-range candidates are confirmed after the analyzer queue drains. |
| --progress-json path | Detailed live progress report. Defaults to analyzer_progress.json in the current directory. |
| --summary-json path | Final per-pass and averaged report. Defaults to summary.json in the current directory. |
| --no-dashboard | Disable terminal progress rendering. JSON progress is still written. |
| --help, -h | Print command usage. |

Every pass has a fixed 15-minute analysis limit. At expiry the CLI requests cooperative cancellation; it allows at most
two seconds for cleanup, then writes a failed progress checkpoint and summary before forcefully exiting if an analyzer
does not return. Long entry-point and no-return scans poll cancellation inside their work loops.

During entry-point disassembly, the dashboard and progress JSON show completed and cached seeds, seeds that decoded new
instructions, flow addresses examined, the current seed address, pending worklist addresses, and the number of decoded
instructions and references already in the context. Long analyzer callbacks also publish their phase, item counts,
instructions examined, references examined, and functions examined. The progress file records the active checkpoint
under `active_work`; `analysis_time_limit_milliseconds` and `cancellation_grace_milliseconds` record the safety bounds.
For large Shared Return candidates, checkpoints also report body-walk and ordering time, normalization/fingerprint time,
proposal bookkeeping time, page-local exact overlap queries, overlap-owner planning, and function/CFG commit time.
These measurements are limited to bodies with at least 4,096 instruction starts so short candidates do not flood the
interactive progress history.
The terminal screen refreshes once per second while progress JSON keeps a finer live cadence.
The final summary includes the last disassembly checkpoint under each run's `disassembly_work` and marks timed-out runs
with `timed_out: true`.

The build wrapper supports analyzer_cli --start followed by any CLI arguments. Build configuration flags are not parsed
in this mode so names such as --config remain CLI arguments.

## Shipped profiles

The profile files and [JSON Schema](analyzer_config.schema.json) live beside this README and are copied beside the built
executable. Each profile explicitly records every analyzer gate and its non-selection option snapshot, so the effective
settings are reviewable in JSON instead of being inferred from C++ profile branches.

| Profile | Selection |
|---|---|
| all | Enables every registered analyzer and analyzer phase, including decompiler, PDB, and data-archive analyzers. Optional analyzers that need files remain inactive until their paths are configured. |
| default | Uses the native AnalysisOptions defaults, matching the ordinary Ghidra-like analysis profile. Deep stages such as decompiler_parameter_id and decompiler_switch_analysis remain disabled. |
| minimal | Enables entry-point disassembly, function-start search, reference, and subroutine_references, while disabling deep enrichment and optional analyzers. Provider function seeds remain available. |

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
.\build.bat analyzer_cli --start --exe "C:\Users\Fleynaro\Downloads\GTA5.exe" --config services\analyzers\tests\cli\gta5_minimal_smoke.json --oracle tests\ghidra_analysis_oracle\data\report\gta5\functions.json --no-dashboard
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
fields, repeat count, oracle tolerance, and output paths. Command-line options override the matching JSON settings.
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
all analyzer selection names, all 84 AnalysisOptions fields, JSON value types, defaults, and numeric limits. Analyzer
selection belongs under `analyzers`; analyzer parameters and non-selection behavior settings belong under `options` in
the shipped profiles. Custom configs may use any AnalysisOptions field in `options`.

Useful analyzer-specific option groups include:

| Analyzer family | Option fields |
|---|---|
| Function discovery | disassemble_entry_points, function_start_search, function_start_after_code, function_start_after_data, seed_provider_functions, allow_shared_function_body, create_only_thunks, create_stack_parameters |
| ASCII strings | ascii_minimum_length, ascii_alignment, ascii_end_alignment, ascii_require_null_termination, ascii_allow_middle_references, ascii_allow_existing_substrings, ascii_search_accessible_memory, ascii_model_file, ascii_force_model_reload, ascii_create_one_time |
| Address tables | address_table_minimum_entries, address_table_alignment, address_table_pointer_alignment, address_table_pointer_shift, address_table_minimum_pointer_address, address_table_maximum_distance, address_table_create_bookmarks, address_table_auto_label, address_table_relocation_guide, address_table_allow_offcuts |
| Function ID | function_id_minimum_instructions, function_id_maximum_matches, fid_database_paths |
| PDB providers | pdb_path, pdb_function_rvas, pdb_msdia, pdb_universal |
| Data archives | data_archive_paths, apply_source_language_archives, source_language |
| Decompiler analyzers | decompiler_timeout_ms, decompiler_parameter_id, decompiler_switch_analysis |
| Global work limits | maximum_disassembly_instructions, maximum_events, non_return_threshold |
| Microsoft demangler | demangler_apply_function_signatures, demangler_apply_namespaces, demangler_error_on_remaining_chars, demangler_use_encoded_anonymous_namespace, demangler_apply_udt_argument_type_tag |

Path arrays such as fid_database_paths and data_archive_paths accept JSON string arrays. Scalar values such as pdb_path,
pattern_root, ascii_model_file, and no_return_names_file accept path strings. All integer options are non-negative and
are checked against their destination type.

## Live oracle verification

The oracle is indexed once per pass by entry_address, so each function mutation performs a hash lookup rather than
scanning the full report. AnalysisContext synchronously notifies the CLI after a function add/change has committed and
before the manager dispatches the next queued analyzer events.

Each callback checks:

1. The function entry exists in the oracle.
2. Current body ranges match, remain provisional inside oracle coverage, or become a pending body mismatch.
3. The configured mismatch allowance has not been exceeded.

Growing ranges that remain inside expected oracle coverage are shown as provisional. Some analyzers temporarily extend
or carve a function body and a later pass can repair it, so body disagreements are recorded in real time as candidates
without spending the error budget. In complete mode (`require_all_functions: true`), unresolved function bodies are
confirmed at pass end and every missing oracle entry is checked. In bounded partial mode (`false`), safe body subsets
remain provisional while out-of-coverage bodies remain errors. Unexpected entries are reported immediately. Diagnostics
include addresses and expected/actual ranges, and the pass stops when confirmed mismatches exceed the allowance. The
allowance resets for each repeated pass.

Oracle exact/provisional/mismatch totals are maintained from function events, so progress updates do not rescan every
known function. Aggregate artifact counts are collected at analyzer checkpoints; function totals update directly on
each function event. Bounded event histories use constant-time eviction to keep large function tables from making the
progress monitor quadratic.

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
- Oracle expected/exact/provisional/body-mismatch/missing counts, allowance, and confirmed mismatches.
- A bounded progress-event history and a function-event audit for newly confirmed mismatches, body-mismatch
  candidates with expected/actual ranges, and later resolution events. Successful exact/provisional checks remain
  represented by the aggregate counters instead of one timestamped record per function.

summary.json is written when the session ends. It records the requested and completed pass counts, total duration,
per-pass status and measurements, per-analyzer elapsed time and invocation counts, analyzer timing averages with each
pass retained, per-pass entity counts and oracle exact/provisional/body-mismatch/missing totals, and average entity
counts. Per-analyzer summary time subtracts the measured
synchronous oracle/progress callback duration from the manager callback duration; both raw and adjusted values are kept
for review. If the hard-timeout watchdog must exit a non-cooperative analyzer, it writes a partial failed summary from the
latest synchronized progress snapshot. It does not contain full analyzer result collections.

Both files can be redirected independently:

~~~powershell
.\build\analyzer_cli.exe target.exe minimal --progress-json artifacts\minimal-progress.json --summary-json artifacts\minimal-summary.json
~~~

## Implementation map

### Directory layout, dependencies, and validation

This CLI directory is a child of the [analyzer test support directory](../). It currently has no child directories.
Its local configuration consists of [all.json](all.json), [default.json](default.json), and [minimal.json](minimal.json).
The five implementation files are listed below; [the test CMake file](../CMakeLists.txt) owns the opt-in target and
the root [build.bat](../../../../build.bat) selects it without adding it to the default `all` build.

The executable links to the analyzer library defined by the [parent analyzer CMake file](../../CMakeLists.txt) and uses
the existing [`nlohmann_json`](../../../../vcpkg.json) vcpkg dependency to parse profile and report JSON. The runner uses the shared
[OpenTelemetry C++ API](../../../../observability/cpp/telemetry.cppm) for benchmark and pass spans. The ordinary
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
