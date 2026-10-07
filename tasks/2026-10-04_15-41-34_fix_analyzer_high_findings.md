# Fix Serious Analyzer Audit Findings

## Task Statement

Fix two serious unresolved analyzer-port issues recorded in the analyzer audit report, prioritizing the most severe actionable findings. Add or strengthen focused regression tests for each fix. Run the relevant focused test suites first; only if all focused tests pass, run every registered backend test using the supported full-build wrapper. Record the selected findings, changes, failures, durations, and validation results.

## Execution Timeline

- 2026-10-04 15:41:34 UTC — Started in the existing analyzer audit worktree and created this report before investigating the open findings.
- 2026-10-04 15:41 UTC — Selected two open High findings whose errors can corrupt persistent analysis state: [`AUD-HIGH-004`](../services/analyzers/review/2026-10-03_15-21-17_analyzer-port-audit-plan.md) (calling-convention token search is not declaration-scoped) and [`AUD-HIGH-009`](../services/analyzers/review/2026-10-03_15-21-17_analyzer-port-audit-plan.md) (parameter analysis claims completion without committing recovered parameters).
- 2026-10-04 15:42–15:52 UTC — Read the original Ghidra convention and parameter commands plus the current native port notes and fixture oracles. Implemented declaration-only convention token recognition and separated parameter attempts from completion.
- 2026-10-04 15:53 UTC — The first call-convention focused run rejected a temporary test expectation of `__fastcall`: the native frontend emits no explicit convention for this fixture, unlike the PyGhidra oracle. Kept the analyzer evidence-based and asserted exact signature preservation when explicit declaration evidence is absent.
- 2026-10-04 15:54–16:02 UTC — Ran focused suites, found and corrected the global integration test's obsolete expectation that Parameter ID either completes or populates parameters, then passed all three focused targets.
- 2026-10-04 16:02–16:10 UTC (approx.) — The first complete backend run exposed that stale integration assertion; after updating it, a complete 58/58 backend run passed.
- 2026-10-04 16:10–16:18 UTC (approx.) — Reviewed final source and port documentation, added parameter-level comments required by repository rules, reformatted, and reran all three focused suites.
- 2026-10-04 16:18–16:26 UTC (approx.) — A final full-backend attempt first stopped during build on a file-in-use error. Retried after build processes had exited; the final full run passed all 58 tests.
- 2026-10-04 16:26–16:31 UTC — Reran analyzer clang-tidy check, reviewed the final worktree status and whitespace diff, and completed this report.

## Implementation Details

- `AUD-HIGH-004`: [`call_convention_id.cppm`](../services/analyzers/call_convention_id/src/call_convention_id.cppm) now masks comments and literals while preserving source positions, locates the exact target function declarator, and recognizes only standalone convention tokens in its declaration prefix. The test rejects misleading body strings, comments, callback parameter declarations, unrelated prototypes, and identifier substrings. The fixture integration test now requires the existing convention, commitment flag, and parameters to remain unchanged when the printer supplies no explicit token.
- `AUD-HIGH-009`: [`decompiler_parameter_id.cppm`](../services/analyzers/decompiler_parameter_id/src/decompiler_parameter_id.cppm) records a successful C-generation pass as a transient attempt, not recovered-parameter completion. [`analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) and [`analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) hold/reset that guard; changing a function signature invalidates both completion and attempt state. Tests assert that an empty signature stays incomplete and that signature changes clear cached state.
- Updated both analyzers' [`README.md`](../services/analyzers/call_convention_id/README.md) files and [`GHIDRA_PORT.md`](../services/analyzers/decompiler_parameter_id/GHIDRA_PORT.md) notes to state the actual compatibility boundary. The audit plan now distinguishes the false-state-write fixes from remaining Ghidra parity work.
- Residual scope: the native C printer still does not emit the fixture's Ghidra `__fastcall`, and the native frontend still exposes no structured high-variable/signature commit result. The fixes avoid false claims and false writes; they do not implement those missing recovery effects. Those follow-ups remain unchecked in the audit plan.

## Problems and Resolutions

- The full audit contains many broad parity gaps. This task deliberately selects two concrete state-corruption risks and does not claim to complete either analyzer's entire Ghidra port.
- The first strengthened call-convention fixture assertion expected `__fastcall` and failed because the native frontend emitted no explicit convention. Inferring that value from ABI/name information would exceed the analyzer's evidence contract; the final test checks unchanged signature state and separately tests declaration-token parsing.
- The first full backend test run surfaced the old `analyzer_global_integration_tests` assertion, which treated completion or any parameter as evidence of parameter recovery. Updated that test to assert the implemented contract: a successful decompiler attempt is cached, completion remains false, and no parameter is invented.
- A later full-backend build attempt stopped before CTest after Ninja reported a file was in use by another process. No CTest cases ran in that attempt. After the competing build activity had exited, the same full command built and passed. The specific process holding the file was not established.
- `tidy.bat analyzer --check` exits successfully, but the repository wrapper reports that clang-tidy cannot parse MSVC module consumers with `.ifc` files: 0 files processed and 171 skipped. The affected targets were instead compiled and exercised by the focused and full MSVC test builds.

## Validation

- `cmd /c format.bat analyzer` — passed 3 times (6.45 s, 5.97 s, and 6.19 s).
- `cmd /c services\analyzers\call_convention_id\build.bat --test` — 4 invocations: the first failed in 25.95 s after 2/3 GoogleTest cases because the temporary `__fastcall` expectation was unsupported; the next three passed. The final run passed 1/1 CTest target, all 3 cases, in 1.82 s CTest time and 25.89 s wrapper time.
- `cmd /c services\analyzers\decompiler_parameter_id\build.bat --test` — 3 invocations, all passed; the final run passed 1/1 CTest target in 1.71 s CTest time and 11.98 s wrapper time.
- `cmd /c build.bat analyzer_global_integration --test` — 2 invocations after correcting its old expectation; both passed 1/1 target. The final CTest time was 23.87 s (wrapper elapsed about 32.3 s).
- `cmd /c build.bat all --test` — 4 invocations in total. The first surfaced the obsolete global-integration assertion and was stopped after that failure; another run passed 58/58 in 408.83 s CTest time (RPC integration: 403.49 s). A post-comment final-build attempt failed before CTest on the file-in-use error (29.3 s). The final retry passed 58/58 in 445.71 s CTest time (RPC integration: 440.03 s). Thus the final focused suites passed before the final complete backend run.
- `cmd /c tidy.bat analyzer --check` — passed twice without applying fixes; each run processed 0 files and skipped 171 MSVC module consumers because `.ifc` consumers are unsupported by the configured clang-tidy workflow.
- `git diff --check` — passed twice. Git printed expected LF-to-CRLF working-copy warnings for edited Markdown files; no whitespace errors were reported.

## Performance and Process Reflection

- Total wall-clock duration: approximately 49 minutes 48 seconds, from the recorded start at 15:41:34 UTC through final validation/reporting at 16:31:22 UTC.
- Estimated work split: about 10 minutes inspecting Ghidra source, port docs, fixture oracles, and choosing findings; about 15 minutes implementing the changes, strengthening tests, updating docs, and reviewing; about 25 minutes running builds, tests, and final reporting. Two successful full CTest passes alone account for 854.54 seconds; the final full wrapper also spent roughly one minute building before CTest began.
- Validation counts: formatter 3; call-convention focused build/test 4 (one failed temporary expectation); parameter-ID focused build/test 3; global analyzer integration focus 2; full backend build/test 4 (two complete passes, one obsolete-assertion failure/stop, one pre-CTest file lock); analyzer tidy check 2; whitespace diff check 2.
- Repeated full testing was required by the user's explicit condition and by a final source-comment refinement after the first passing full run. The file-lock retry and lengthy RPC integration test were the largest avoidable delays. No files were blocked after the retry, and no agent coordination or duplicated implementation occurred.
- A similar task would be faster if the CTest launcher surfaced completed subtest failures immediately and if clang-tidy could consume the project's MSVC module IFC artifacts. No additional package or CMake configuration was needed.

## Final Outcome

- Implemented and regression-tested the two targeted safety corrections. All three final focused targets pass, the final full backend run passes 58/58, formatting passes, and `git diff --check` is clean.
- Remaining parity work is explicit: recover calling conventions through Ghidra-equivalent compiler-model analysis and expose/commit structured parameter facts before marking Parameter ID complete. The audit plan retains these pending items; no broader equivalence is claimed.
- Residual validation limit: clang-tidy cannot analyze the MSVC module consumers in this environment, and the current wrapper skipped all 171 consumers.
