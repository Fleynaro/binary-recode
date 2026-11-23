# Execution Report: Staged Snapshot Test Discovery

## Task Statement

Quick, read-only investigation (except for this AGENTS-required distinct execution report under `tasks/`): identify the exact native integration test names and build-wrapper invocation that cover both staged `FUN_1400088B8` and `FUN_14000819C` snapshot regressions, plus likely focused unit tests for string versus nearby-symbol printing. Inspect fixture details and explain whether and how golden reports can be verified without modifying the user's staged changes. Do not run builds or make code edits. Return concise commands and paths; conserve tokens.

## Execution Timeline

- 2026-11-23 12:10:12 UTC — Created this report before inspecting staged changes.
- 12:10–12:14 UTC — Read-only status, staged diff, test/CMake/build-wrapper, fixture, and snapshot-helper inspection; reported findings to the coordinating session.

## Implementation Details

- The sole native golden case covering both paths is `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` in [`tests/integration/end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm). It creates a fresh RPC-backed project from `services/analyzers/tests/data/test_analyzers_integration.exe` and its adjacent PDB, omits `pdb-msdia` (machine-registered DIA dependency), pages all function reports, and verifies the native report directory, including the two named reports.
- `architecture_end_to_end_tests` is the CTest executable; the wrapper's `integration` mode builds it and filters the registered CTest case. Suggested command: `build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles`.
- Candidate focused cases: `DecompilerDatatests.SignedBytePointerConstantsRenderReadOnlyStrings`, `DecompilerDatatests.GenericPointerConstantsRenderReadOnlyStrings`, `DecompilerDatatests.GenericPointerConstantsKeepReadOnlyTableAddresses`, `DecompilerDatatests.GenericPointerConstantsFilterNonTextAndRenderStoredStrings`; printer-level contrast: `DecompilerLowPcode.EmitsReadOnlyUntypedCStringSymbolsAsLiterals` and `DecompilerLowPcode.NamesDataSymbolUsedOnlyAsAddressConstant`. These are in [`services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm) and [`services/decompiler/tests/decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm), built into `decompiler_tests`. Suggested focused command: `build.bat decompiler --test --gtest_filter=DecompilerDatatests.SignedBytePointerConstantsRenderReadOnlyStrings:DecompilerDatatests.GenericPointerConstantsRenderReadOnlyStrings:DecompilerDatatests.GenericPointerConstantsKeepReadOnlyTableAddresses:DecompilerDatatests.GenericPointerConstantsFilterNonTextAndRenderStoredStrings:DecompilerLowPcode.EmitsReadOnlyUntypedCStringSymbolsAsLiterals:DecompilerLowPcode.NamesDataSymbolUsedOnlyAsAddressConstant`.
- [`tests/report_snapshots.cppm`](../tests/report_snapshots.cppm) documents the safety boundary: VERIFY compares existing baselines without rewriting them and snapshot-directory synchronization does not delete in VERIFY mode, but `verify_or_rewrite` creates any missing baseline even in VERIFY. Both staged files exist, so their contents are compared, not overwritten; strictly zero source-tree writes also requires that no other expected baseline is missing. Never use `--snapshot-mode=rewrite` for this check. Generated reports go under `build/test-reports/native-function-report-generation/`.

## Problems and Resolutions

- One initial broad grep used an invalid regex (`+` lacked escaping), so ripgrep reported a pattern parse error; narrowed subsequent searches to valid terms and test declarations. No repository changes resulted.

## Validation

- Read-only `git status --short`, `git diff --cached --stat/name-only`, and staged diff confirmed only `FUN_14000819C.md` and `FUN_1400088B8.md` are staged; both tracked staged changes remain untouched.
- Inspected `tests/integration/CMakeLists.txt`, native integration test source, fixture setup and report comparison calls, `build.bat` mode/filter logic, decompiler test target registration, and snapshot helper behavior.
- No builds or tests were run, as requested.

## Performance and Process Reflection

- Wall-clock duration: approximately 4 minutes from report creation to final findings (tool timestamps; estimate). All time was targeted investigation/reporting; build, test, and wait time: 0. No worktree conflicts or retries; one invalid search expression was corrected immediately. Focused source searches were preferred over broad suite discovery. A reusable ripgrep expression without unescaped regex metacharacters would avoid that minor retry.

## Final Outcome

- Identified exact native golden test, wrapper invocation, fixture, and likely focused unit tests. Verification protects the two existing staged baselines from overwrite, with the documented caveat that VERIFY initializes any other missing baselines. No builds or code edits occurred; this required execution report is the only new file.
