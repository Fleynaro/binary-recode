# Analyzer CLI Profiles and Schema Task Report

## Task Statement

Update the predefined analyzer profiles under `services/analyzers/tests/cli` so each JSON file explicitly lists its analyzers and detailed option values instead of relying on profile behavior hidden in C++ defaults. Add a JSON Schema for the CLI configuration that documents valid fields, value types, and constraints. Keep the profile files, schema, parser, README, and build packaging consistent.

## Execution Timeline

- 2026-10-13 20:42:16 UTC: Started the follow-up task and created this report before implementation.
- Inspected the CLI config parser and `AnalysisOptions` to enumerate the supported option keys, analyzer selection names, defaults, types, and numeric bounds.
- Replaced implicit profile defaults with explicit JSON snapshots, then added the Draft 2020-12 schema and connected it to the CLI build output.
- Updated the CLI README with schema usage and profile semantics; built the focused target and ran all three shipped profiles on the requested integration executable.
- Rechecked the schema's required fields to confirm custom configs can omit optional analyzer and option properties.
- 2026-10-13 20:54:16 UTC: Completed JSON parsing, profile/schema coverage checks, and final diff review.

## Implementation Details

- Expanded [`all.json`](../services/analyzers/tests/cli/all.json), [`default.json`](../services/analyzers/tests/cli/default.json), and [`minimal.json`](../services/analyzers/tests/cli/minimal.json) so each lists all 33 analyzer switches and all 51 non-selection `AnalysisOptions` settings. The resulting selections are 33/33, 22/33, and 4/33 enabled analyzers, respectively.
- Added [`analyzer_config.schema.json`](../services/analyzers/tests/cli/analyzer_config.schema.json), a Draft 2020-12 schema covering the profile enum, CLI config fields, both analyzer selection shapes, the 33 analyzer names, and all 84 parser-supported option keys with JSON types, defaults, and numeric bounds.
- Updated [`README.md`](../services/analyzers/tests/cli/README.md) with `$schema` guidance, shipped-profile organization, option precedence, and a schema reference. Updated [`CMakeLists.txt`](../services/analyzers/tests/CMakeLists.txt) to copy the schema alongside the executable and profiles.
- Kept the profile snapshots aligned with the current C++ defaults. `all` raises the instruction/event limits to its existing broad-analysis values; `minimal` enables only the four function-boundary discovery gates while keeping its other option values explicit.

## Problems and Resolutions

- The PowerShell schema generator tried `[uint8]::MaxValue` while deriving the `filler_byte` upper bound; PowerShell reported `Unable to find type [uint8]` and the script continued with a missing bound. This was a generator error rather than a failed process; the command took under one second by estimate. Set the schema maximum to 255, reparsed the schema, and verified the bound.
- The first PowerShell coverage-check expression used a collection expression ending in `...Properties.Name | Where-Object ... Count-1`; PowerShell treated the resulting `Object[]` as the left operand of subtraction. The check ended in under one second by estimate. Rewrote it to count explicit arrays; it then reported 84/84 option keys and 33/33 analyzer names.
- The first summary inspection queried fields from an older assumed shape; the current file nests per-run results under `runs`. Read the actual summary keys and confirmed each run's completion, elapsed time, and error array.
- The initial `default` CLI response exceeded the tool output window because it included the live terminal UI. Its progress and summary files were written successfully; later profile runs redirected the screen output to build-local logs.

## Validation

- `.\build.bat analyzer_cli` — passed; focused target built and the schema was copied into the executable output directory. Command duration reported by the runner: 7.125 seconds.
- `.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config default --no-oracle --no-dashboard --progress-json build\profiles_default_progress.json --summary-json build\profiles_default_summary.json` — summary status `completed`, one run, 3,644 ms analyzer-run elapsed time, and 34 analyzer summary entries.
- `.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config minimal --no-oracle --no-dashboard --progress-json build\profiles_minimal_progress.json --summary-json build\profiles_minimal_summary.json` — exit code 0, summary status `completed`, one run, 2,000 ms elapsed, 333 functions, and 11,077 instructions. Runner wall time: 4.115 seconds.
- `.\build.bat analyzer_cli --start --exe services\analyzers\tests\data\test_analyzers_integration.exe --config all --no-oracle --no-dashboard --progress-json build\profiles_all_progress.json --summary-json build\profiles_all_summary.json` — exit code 0, summary status `completed`, one run, 13,757 ms elapsed, zero run errors, 341 functions, and 11,269 instructions. The run recorded 392 analyzer executions. Runner wall time: 18.125 seconds.
- Parsed all three profile JSON files and the schema with PowerShell. Cross-checks found 84 parser option keys and 84 schema option definitions, 33 analyzer names, and no profile option or analyzer keys outside the schema. Each profile contains all 33 analyzer switches and 51 non-selection settings. The schema copy was present beside the built executable.
- `git diff --check` — passed. Git reported its usual LF-to-CRLF working-copy warning for the edited README; no whitespace errors were reported.
- No standalone JSON Schema validator or full analyzer test suite was run. The focused build and CLI executions exercise the profile parser and analysis path directly; the CLI runs above used `--no-oracle` to isolate profile loading and execution.

## Performance and Process Reflection

- Total wall-clock time was about 12 minutes, measured from the report start timestamp to final review. Estimated effort was about 3.5 minutes inspecting the parser/options, 4 minutes writing and reviewing profiles/schema/docs, and 1.5 minutes on cross-checks; the remaining time was report updates and tool interaction. These phase splits are estimates because the runner only reported timings for individual commands.
- The focused build took 7.125 seconds. The `minimal` and `all` profile command waits took 4.115 and 18.125 seconds. The `default` summary records 3.644 seconds of analyzer runtime, but its outer command duration was not retained when the terminal output exceeded the response window.
- Each profile was run once. Running `all` took longer than the smoke profiles because it enabled every analyzer, so it was reserved for the profile validation milestone. No broad C++ build, formatting, or static-analysis command was run.
- The schema generator's unsupported PowerShell type and the first collection-count expression required two short corrective passes. Generating the schema directly from the parser/options inventory and using explicit array counts from the start would make a similar task faster.

## Final Outcome

- Completed the explicit `all`, `default`, and `minimal` profiles, the configuration schema, README guidance, and build packaging. All three profiles completed on `test_analyzers_integration.exe`; no run-level errors were reported for `all`.
- The CLI-produced progress and summary artifacts are under the ignored build directory for inspection. No full analysis result database or event log was introduced by this profile/schema follow-up.
- The CLI profile runs in this validation disabled the oracle, and the schema was checked structurally and against parser keys rather than with a dedicated Draft 2020-12 validator. A future schema validator could add formal metaschema and instance validation.
