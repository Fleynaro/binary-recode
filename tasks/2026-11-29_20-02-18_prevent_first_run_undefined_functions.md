# Prevent Undefined Functions in the First Analysis

## Task Statement

The user reported that a first run of `dev:extension:analysis` still created Undefined Functions, despite the new default-on requirement for a reference to the function entry selected by the block model. Confirm the setting is enabled by default, fix the first-run path, run the exact profile on a fresh temporary project, and verify that the resulting project contains no Undefined Functions.

The user attached a screenshot showing Global Search with 359 functions and 3 Undefined results: `FUN_14000B6DF` at `0x14000B6DF`, `FUN_140008683` at `0x140008683`, and `FUN_1400046AB` at `0x1400046AB`. The Listing shows the first orange Undefined header over a NOP at `0x14000B6DF`, immediately before code at `0x14000B6E0`.

## Execution Timeline

- 2026-11-29 20:02:18 UTC: Created this report and began investigating the default setting and first-run analysis path.
- 2026-11-29 20:08?20:26 UTC (approx.): Confirmed the option default, corrected candidate handling so every model-selected entry is checked, added bounded persisted-reference paging, and updated module documentation. Focused builds included MSVC C3474 BMI-generation failures; serial retries passed. One profile retry initially failed because an earlier task-created Extension Development Host held the backend executable open; that exact temporary host was stopped.
- 2026-11-29 21:3x UTC (approx.): Tightened data-reference evidence to reject references from executable addresses or decoded instruction addresses, including when PE execute metadata is incomplete. The first serial test run built but two tests failed because the fixture had no decoded Listing instructions; added `prepare_fixture_listing(context)` to those tests.
- 2026-11-29 21:35 UTC (approx.): Re-ran the focused analyzer suite. All 23 Google Tests passed; CTest took 0.31 seconds and the full command took 9.28 seconds.
- 2026-11-29 21:41?21:46 UTC (approx.): Ran the exact `pnpm dev:extension:analysis` profile against a new temporary ready workspace. Frontend and the serial 411-step backend build completed, then the profile launched and completed.
- 2026-11-29 21:47 UTC (approx.): Queried the fresh SQLite projection and analyzer JSONL trace. Both persisted Undefined indicators were zero. Three regular coverage-owner functions were still added by final reconciliation; each had `undefined=false` and was outside the Undefined search category.
- 2026-11-29 21:48 UTC (approx.): Queried Grafana Tempo and Loki for the profile time window. Tempo had no matching analyzer spans and Loki had no backend log streams for that window.
- 2026-11-29 21:49 UTC: Updated this report with the final verification and remaining limitations.

## Implementation Details

The default-on `requireEntryReference` setting is declared in [analyzer_types.cppm](../services/analyzers/shared/src/analyzer_types.cppm), returned as `true` by the RPC catalog and option parser in [analysis.cppm](../runtime/rpc/service/analysis.cppm), and explicitly enabled by the ready-profile request in [readyAnalysisProfile.ts](../re-vscode/extension/src/readyAnalysisProfile.ts).

In [undefined_function_coverage.cppm](../services/analyzers/undefined_function/src/undefined_function_coverage.cppm), the confidence filter is applied after the simple or isolated block model selects the final entry, including when the selected entry equals its discovery seed. Computed call/jump references qualify. A data reference qualifies only when its source is outside executable memory and is not a decoded instruction; this retains pointer-table evidence while rejecting code-derived next-PC references. Fallthrough, direct-flow, and scalar relations do not independently prove a function boundary. Persisted references are checked through pinned SQLite pages of at most 64 rows for batches of at most 32 candidate entries.

The analyzer still creates ordinary `coverage-fallback` owners for residual decoded instructions to preserve the project?s one-owner-per-instruction invariant. It persists those owners with `undefined=false`; they do not belong to the Undefined category or use the orange Undefined listing treatment. The analyzer README and Ghidra port note explain this distinction. Focused tests in [undefined_function_coverage_tests.cppm](../services/analyzers/undefined_function/tests/undefined_function_coverage_tests.cppm) cover both block models, decoded-code data rejection, pointer acceptance from non-executable memory, and pagination past non-qualifying references.

## Problems and Resolutions

The reported candidates had data references produced by decoded code, including next-PC address materialization. Treating every data reference as proof was too broad because legitimate vtable and pointer-table entries also use data references. The final filter checks both reference kind and source: code addresses/instructions are not independent data-pointer evidence, while data references from non-executable, non-instruction memory remain valid. It also checks the exact entry selected by the block model rather than assuming the discovery seed is the final entry.

The latest trace still records three `function_added` events at the screenshot addresses during final coverage reconciliation. The projection distinguishes these from semantic Undefined Functions: `functions.undefined=0` for all three and `function_current_by_name.is_undefined=0`. These regular coverage owners remain to preserve decoded instruction ownership; they are not Undefined results. The implementation therefore satisfies the requested zero-Undefined acceptance while retaining the separate coverage invariant.

Two tests initially failed after adding the decoded-instruction-source check because their fixture had not prepared any instructions. The failure was in test setup; preparing the fixture Listing made the intended source-classification cases execute. An earlier cleanup command for old task-generated trace directories was rejected by command policy, so those untracked trace outputs remain in `tasks/`.

## Validation

- `git diff --check`: passed.
- Focused command: `$env:CMAKE_BUILD_PARALLEL_LEVEL='1'; .\build.bat undefined_function_coverage --test`. The first latest attempt built successfully but failed 2 of 23 tests because the test fixture had no decoded instructions. After adding fixture preparation, the same command passed 1/1 CTest executable, 23/23 Google Tests (CTest 0.31 seconds; full command 9.28 seconds).
- End-to-end command: `pnpm dev:extension:analysis`, run with serial native build and analyzer JSONL tracing, in a fresh temporary project. Frontend and all 411 backend build steps succeeded; the project reached `analysisComplete=true`. The command took about 4 minutes 54 seconds, mostly native compilation. Vite emitted its existing warning for a JavaScript chunk larger than 500 kB.
- Fresh `projection.sqlite`: 359 function rows; `COALESCE(SUM(functions.undefined), 0)=0`; zero rows with `function_current_by_name.is_undefined=1`. The three analyzer-produced rows at the screenshot addresses had `undefined=0`.
- The latest analyzer trace shows `Undefined Function Coverage` completed its finalization and emitted the three regular ownership mutations. See [analyzer-invocations.jsonl](undefined-function-first-run-final-trace/run-1795988802692-0/analyzer-invocations.jsonl).
- Grafana Tempo returned no spans for `analyzer.undefined_function_coverage.candidate_graphs` during the run interval. Loki reported zero backend streams, chunks, and bytes for that interval. The JSONL trace and SQLite projection supplied the run evidence.
- Earlier validation attempts recorded in the timeline included MSVC C3474 BMI failures and one backend file-lock failure. Serial compilation and stopping only the identified task-created host resolved them.

## Performance and Process Reflection

Elapsed time from report creation at 20:02:18 UTC through final verification at approximately 21:49 UTC was about 1 hour 47 minutes. Estimated allocation from the timeline: about 70 minutes investigation and diagnosis, 16 minutes editing/review, 19 minutes build/test/profile waits, and 2 minutes reporting/cleanup. The largest command was the final profile build at about 4 minutes 54 seconds. The final focused suite took 9.28 seconds; its preceding broad serial attempt took about 90 seconds and exposed the missing fixture setup. Across the task, the focused suite was executed four times: three passing CTest runs and one run with two setup-related test failures; two earlier native builds failed before CTest during BMI generation. The full profile was run again only after the final focused tests passed.

No agent or worktree conflicts occurred. Grafana had no data for the verification window, so local JSONL was the useful trace source. A future run would be faster with a standalone ready-fixture runner that avoids extension packaging/startup and a narrower native build target that limits dependency rebuilds after shared analyzer-context changes. Cleanup of earlier task-generated traces was attempted but blocked by command policy; those files remain as untracked task outputs.

## Final Outcome

The first-run profile completed successfully with zero Undefined Functions in the SQLite snapshot and the indexed Global Search classification. The three reported addresses still receive ordinary, non-undefined coverage owners so decoded instructions have a function owner; all three have `undefined=false`. The default-on entry-reference filter rejects the code-derived data references that previously caused semantic undefined candidates. Grafana had no matching trace/log data for this run; SQLite and the analyzer JSONL trace confirmed the result. No implementation requirement remains open.
