# Snapshot Schema Selection Execution Report

## Task Statement

Update the existing snapshot creation workflow in the paired backend and VS Code worktree. Keep one `ReCode: Create Snapshot` command. When invoked, it must show a native VS Code QuickPick with an automatic option that derives a schema from High P-code and the available schema JSON files from the selected function's `tests/snapshots/schemas` directory. Store automatically generated schemas under that directory, separate from snapshot documents. Repeated automatic generation must reuse an identical existing schema rather than produce duplicates. When a user selects a custom schema, parse it and pass it through the runtime RPC to the snapshot recorder so the resulting snapshot links to that schema by a relative path. Do not add a separate “Create Snapshot With Schema” command.

## Execution Timeline

- 2026-10-15 00:08:44 UTC — Started the task and created this report in the backend worktree.
- 2026-10-15 00:10 UTC — The user clarified that automatic generation and available schemas must be choices in one VS Code menu reached through the existing snapshot command.
- Investigated the existing VS Code command flow and the generated function snapshot directory layout. Added a schema picker after the function and trace are selected, with High-P-code generation first and regular `.json` files listed after it.
- Implemented frontend envelope parsing and backend structural/invariant parsing for selected custom schema files. Added RPC path, file type, size, target identity, and ABI validation.
- Moved generated schema artifacts into `snapshots/schemas`, changed snapshot `schemaPath` values to relative `schemas/<filename>` references, and moved the existing reviewed linked schema goldens with them.
- Added a runtime TTD integration case that records automatically twice, checks content-addressed schema reuse, then records from the selected schema file.
- 2026-10-15 00:34:10 UTC — Finished focused validation and updated the report. Total elapsed wall-clock time from report creation: 25 minutes 26 seconds.

## Implementation Details

- The single existing command contribution remains in the VS Code package manifest. Its one-function flow now calls the native schema QuickPick, whose first row is **Generate schema from High P-code** and whose remaining rows come from the selected function's `build/tests/snapshots/schemas` folder. The command code also checks for symlinks, validates the selected JSON envelope before starting replay, and sends only the selected filename to the backend. See [functionSnapshotCommands.ts](../../re-vscode/extension/src/functionSnapshotCommands.ts), [extension.ts](../../re-vscode/extension/src/extension.ts), and [functionSnapshotCommands.test.ts](../../re-vscode/extension/tests/functionSnapshotCommands.test.ts).
- The RPC contract accepts optional `schemaFile` for one function. Backend validation restricts it to a direct-child `.json` file, parses it through the snapshot service schema parser, and checks selected function identity and ABI. Bulk capture continues to use automatic High-P-code preparation. See [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts), [backend_service.cppm](../runtime/rpc/backend_service.cppm), and [API.md](../runtime/rpc/API.md).
- The snapshot service now parses the complete version-one recording schema JSON into its typed request and validates it before replay. Parser tests cover canonical round-trip, unknown keys, and unsupported versions. See [snapshot_json.cppm](../services/test_snapshots/snapshot_json.cppm) and [snapshot_recorder_tests.cppm](../services/test_snapshots/tests/snapshot_recorder_tests.cppm).
- Automatically generated schema documents use a stable content-derived filename and are written once under `snapshots/schemas`; repeated identical preparation reuses the file. Custom captures reference the selected existing file. Snapshot JSON points to it using a relative `schemas/<filename>` path. The checked-in RPC snapshot baselines were updated accordingly, and the content-addressed schema baselines were moved under [runtime/rpc/tests/snapshots/schemas](../runtime/rpc/tests/snapshots/schemas).
- Documentation now describes the user flow, storage paths, parser, and RPC behavior in [extension/README.md](../../re-vscode/extension/README.md), [services/test_snapshots/README.md](../services/test_snapshots/README.md), and [services/test_snapshots/schemas/README.md](../services/test_snapshots/schemas/README.md).

## Problems and Resolutions

- A PowerShell file move attempt used `New-Item -LiteralPath`, which that cmdlet does not support. The schema path edits had completed, but the move step failed for all 57 files. Retried with `New-Item -Path` and confirmed all 57 files were present in the new schema directory.
- Invoking `build.bat` without a `./` prefix from PowerShell failed because the current directory is not searched for scripts. Retried as `.\build.bat`.
- The first RPC test build rejected `JsonValue{std::string_view}`. Converted the selected schema filename to an owned `std::string`, which matches the JSON value constructor and makes its lifetime explicit.
- An initial filtered integration run did not load the fixture with the required `snapshot_kernel_api` function because the test name did not select the fixture suite's full setup. Renamed the case to the `SnapshotCreation...` pattern used by the suite and reran it successfully.
- The RPC build emitted CMake dyndep “Disagreement of the location” diagnostics for existing analyzer module BMI paths during its initial module graph rebuild. Ninja continued, linked the targets, and the focused RPC test passed. This was a non-fatal build configuration warning, not a snapshot test failure.
- Git reported LF-to-CRLF normalization warnings for edited snapshot and source files under this Windows checkout. `git diff --check` reported no whitespace errors.
- Two read-only inspections initially used paths relative to the other worktree, and the first final-link-check PowerShell expression failed to parse. Correcting the worktree paths and simplifying the script resolved both; each failed immediately (under one second, estimated) and neither changed files.

## Validation

- `pnpm --filter @recode/contracts build` — passed (about 1.3 seconds on the final run; an earlier run also passed).
- `pnpm exec tsx --test tests/functionSnapshotCommands.test.ts` from `re-vscode/extension` — passed, 11/11 tests (0.94 seconds final run). Covers the combined menu rows, custom schema envelope validation and RPC parameter, malformed JSON rejection, cancellation, and existing command behavior.
- `pnpm --filter recode-vscode typecheck` — passed (2.45 seconds final run).
- `services/test_snapshots/build.bat --test` from `services/test_snapshots` — passed, both CTest entries (`schema_snapshot_tests` and `test_snapshot_fixture`), 1.52 seconds final run.
- `build.bat rpc --test --gtest_filter=SchemaSnapshotIntegrationTest.SnapshotCreationReusesAutomaticSchemaAndAcceptsCustomSchema` — passed. The real TTD replay integration test recorded an automatic snapshot, repeated automatic recording without adding another schema file, and then recorded using that schema file. CTest passed all 3 registered entries (RPC plus patch SDK unit/runtime tests); 14.97 seconds total including wrapper work, 7.13 seconds CTest time.
- A PowerShell JSON/link audit — checked all 150 root snapshot JSON documents; all 75 with `schemaPath` use a relative `schemas/...` path resolving to an existing recording-schema version-one document. It found 57 distinct schema files and zero invalid references.
- `git diff --check` — passed in both worktrees. Git printed only line-ending normalization warnings for modified files.
- The complete frontend test suite and the full RPC snapshot golden suite were not run; this change was validated with the focused command/service tests and the runtime TTD integration case. No formatters or static-analysis tools were run.

## Performance and Process Reflection

- Total wall-clock duration: 25 minutes 26 seconds, measured from the report's UTC start timestamp to final validation at 00:34:10 UTC.
- Approximate work split: 6 minutes investigation, 8 minutes implementation and golden relocation, 3 minutes focused build/test execution, and 6 minutes tool/setup/retry/diff review. These are estimates from the work sequence; command durations are reported separately where measured.
- Final validation commands ran once each in this final pass: contracts build (~1.3 s), frontend command tests (~0.94 s), extension typecheck (~2.45 s), snapshot service tests (~3.86 s wrapper / 1.52 s CTest), and filtered RPC TTD integration (~14.97 s wrapper / 7.13 s CTest). The RPC integration was also run successfully earlier after fixing fixture selection. The initial RPC module graph rebuild took about 77 seconds; the failed compile/test attempts and retry added roughly 1–2 minutes, estimated from the build sequence.
- The three file/build command issues above consumed about 1–2 minutes in aggregate (estimate). No parallel agents, competing worktrees, rebase conflicts, or blocked files occurred.
- The fastest useful loop was to run frontend tests, typecheck, and service tests together after the final FE guard change, then rerun only the focused RPC TTD integration for the stored schema path and reuse behavior. A static audit covered every checked-in schema link without paying the cost of replaying all snapshot scenarios.
- For a similar task, verify PowerShell cmdlet parameter support before scripting bulk file moves and use `./build.bat` from the first attempt. Select fixture-backed integration tests by the suite's established test-name pattern before compiling a long native target.

## Final Outcome

- Completed the single-command schema choice flow with automatic High-P-code generation and selectable schemas in one VS Code QuickPick. No separate schema command was added.
- Generated schema files are separated under `build/tests/snapshots/schemas`; snapshots contain relative links. Identical automatic schemas are reused, and selected schemas are parsed and validated before TTD recording.
- Added frontend, service-parser, and real TTD RPC coverage; updated API and module documentation and relocated reviewed schema goldens.
- Remaining validation scope: the full frontend suite and all TTD golden capture cases were not run. Focused tests, one real TTD reuse/custom-schema case, and a complete audit of checked-in snapshot links passed.
