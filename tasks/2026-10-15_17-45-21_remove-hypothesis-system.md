# Task Execution Report: Full Hypothesis System Removal

## Task Statement

Remove the hypothesis system completely from both the backend and frontend. Inspect repository history for the commits that introduced the subsystem and manually reverse their effects where appropriate, including restoring older entities that had been removed because hypotheses were added. Remove all current hypothesis references from documentation and README files. The user clarified that support for importing hypothesis events from older projects must also be removed. Run the complete backend test suite and all frontend tests except end-to-end tests, and verify the results.

## Execution Timeline

- 2026-10-15 17:45:21 UTC - Started from clean backend and frontend branches and created this report before implementation.
- 17:45-17:50 UTC - Inspected history. Backend commits `ab6e3572`, `53c8e0f1`, and `1a46d35b` introduced or expanded durable hypothesis and candidate workflows; `c0140fd6` partially removed parts. Frontend commits `c6bcca8`, `5a7ee8f`, `91071a62`, and `ceacc2cd` covered UI removal/review and replay support. Chose manual dependency-aware removal instead of reverting whole commits.
- 17:50 UTC - User clarified that legacy hypothesis-event import support must also be removed.
- 17:50-18:31 UTC - Removed hypothesis-only backend/frontend entities, persistence and replay paths, RPC/UI features, tests, fixtures, plans, and documentation. Restored direct `FunctionSnapshot` and `Reference` event/persistence flows.
- 18:31-19:25 UTC - Ran the first complete backend test pass; 57/61 CTest executables passed. Investigated failures, fixed byte-count and schema snapshot expectations, normalized line endings in JSON snapshot comparisons, corrected runtime report expectations, repaired multiline signature recovery, and reviewed native report differences.
- 19:25-19:31 UTC - Rewrote reviewed native function-report baselines in snapshot `REWRITE` mode; the selected report-generation test passed. Returned CMake snapshot mode to `VERIFY`.
- After 19:31 UTC - A complete backend rerun passed 60/61 executables. Fixed the remaining RPC assertion, which assumed the function name and opening parenthesis could not be separated by whitespace/newlines. The focused RPC test passed, followed by the final complete backend run.
- Final validation - The full backend suite and frontend unit suite passed. Reviewed active references, whitespace checks, and the execution report.

## Implementation Details

- Removed backend hypothesis event types and codecs, contracts, projections, persistence, resolvers, replay/import code, candidate decompilation paths, RPC methods, and their tests and fixtures. Removed the associated candidate-only ABI, field, and aggregate types and tests.
- Restored direct `FunctionSnapshot` and `Reference` handling in project persistence and event flows. Older project loading no longer translates hypothesis events into those entities, as requested.
- Removed frontend hypothesis viewers, routes, commands, message/DTO contracts, tests, fixtures, and package-facing references.
- Added shared digest support in [`core/domain/digest.cppm`](../core/domain/digest.cppm) for the retained paths that needed hashing after hypothesis-specific code was removed.
- Corrected multiline function signature recovery and C++ `operator()` name handling in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`runtime/rpc/service/source/text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm), and [`runtime/rpc/service/source/function_artifact_builder.cppm`). Updated schema and retained-blob snapshots for line-ending and byte-count expectations, and revised the RPC assertion to tolerate whitespace before the opening parenthesis.
- Updated active README, API, and architecture documentation and removed hypothesis-specific plans and feature docs. Reviewed generated native report changes and updated 119 affected snapshots. Changes were limited to declarations/headers and recovered operator signature metadata; function bodies and low/high P-code output did not change. Two stale unreachable-jump-table comments also disappeared.
- Current-source/documentation scans found no remaining hypothesis references outside historical task reports and this required execution report.

## Problems and Resolutions

- Initial CMake configuration/build attempts referenced stale module registrations and the deleted event-codec test. Removed the obsolete registrations and repaired the remaining affected test/build graph.
- Several intermediate builds exposed partial-removal errors: malformed read-set state, stale candidate-decompilation calls, tests coupled to a removed callback, a missing brace, and stale IFC/build references. Corrected each dependency before proceeding.
- A standalone test build lacked the MSVC Developer Prompt environment and failed to resolve `cstddef`; rerunning through the repository build workflow resolved the environment issue.
- Snapshot checks initially failed on retained-blob byte counts and CRLF/LF differences. Updated expected counts and schema golden comparators to normalize line endings, then reviewed the report changes before rewriting baselines.
- RPC runtime expectations failed on function signatures containing a line break before `(`. Repaired signature extraction and made the test check the canonical name while allowing whitespace; the focused RPC test and final complete backend run then passed.
- Frontend attempts exposed five Extension helper failures, a Webview timeout while backend builds were consuming resources, and a Vitest worker IPC timeout after the Webview assertions passed. Restored the needed helpers, reran the full script without competing backend work, and the final frontend run passed.
- CMake reconfiguration reported existing module-location disagreements for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`; configuration continued successfully. Decompiler tests emitted existing ignored-`nodiscard` compiler warnings, without test failures.
- The final report formatting edit briefly truncated this report. Detected the empty file during integrity checks and restored this report before completion; no source or test results were affected.

## Validation

- `cmd /c build.bat all --test` - Final run passed all 61/61 CTest executables with snapshot mode `VERIFY`. CTest total time was 316.30 seconds. The RPC integration executable ran 163 tests and took 310.12 seconds. The preceding full runs took 277.67 seconds (57/61 passed) and 308.44 seconds (60/61 passed); the final remaining assertion was corrected before the successful run.
- Snapshot baseline generation - Ran the selected report-generation test in `REWRITE` mode and reviewed the 119 changed reports; returned the build cache to `VERIFY` before final tests. `build/CMakeCache.txt` records `RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY`.
- Focused checks - Focused CTest runs took approximately 22.63, 30.82, 38.69, and 42.36 seconds. The final focused RPC check passed. One focused adapter compile attempt failed after 25.9 seconds due to read-set fingerprint scope; the scope was corrected before full validation.
- `pnpm test:unit` in the frontend checkout - Final run passed: contracts TypeScript build; preparation Node tests 20/20; Webview 31/31 files and 307/307 tests (183.84 seconds); Extension 167/167 tests (60.66 seconds); observability 21/21 tests (1.04 seconds). E2E tests were excluded as requested. Earlier complete script attempts took about 260 seconds (five Extension helper failures), 264.49 seconds (one Webview timeout under backend load), and 262.88 seconds (Webview assertions passed but worker IPC timed out).
- Active-reference scan - Ran `rg -n -i "hypothesis|hypotheses"` in both repositories, excluding `tasks/`, generated build output, `.git`, dependency trees, and lockfiles. No current source/documentation references were found. Historical task reports remain as execution history.
- `git diff --check` in `C:/RE/re` and `C:/RE/re-vscode` - Passed without whitespace errors. Git emitted line-ending normalization warnings only.

## Performance and Process Reflection

- Elapsed wall-clock time was approximately 128 minutes, from 17:45 UTC on 2026-10-15 until about 19:53 UTC. Estimated allocation: 12 minutes investigating history and dependencies, 58 minutes editing/removing code and docs, 51 minutes building and testing, and 7 minutes final review/reporting. Estimates are based on recorded tool timestamps.
- Full backend CTest ran three times: 277.67 seconds, 308.44 seconds, and 316.30 seconds. The final RPC test executable alone took 310.12 seconds. Snapshot rewrite validation used 32.13 seconds of CTest time; changing the CMake snapshot setting triggered about 160 seconds of rebuild work. Focused CTest runs took 22.63, 30.82, 38.69, and 42.36 seconds; the failed focused adapter compile took 25.9 seconds.
- Frontend `pnpm test:unit` ran four times: about 260 seconds, 264.49 seconds, 262.88 seconds, and one final successful run of roughly four minutes. Component durations for the final pass are listed above. Backend/frontend test failures consumed about 23 minutes; compile and setup retries added roughly 8 to 10 minutes.
- Seven early backend configure/compile failures took approximately 11.6, 32, 16.4, 60, 20, 18.3, and 30 seconds. A separate standalone test build failed in about 30 seconds because it was outside the MSVC Developer environment. The full suite was run because the user explicitly requested complete backend and frontend validation; frontend E2E was intentionally excluded. No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits were involved.
- For a similar removal, first inventory introduced commits and their current downstream dependencies across source registrations, storage schemas, RPC contracts, frontend message routes, and snapshots. This would reduce the number of compile-and-repair iterations. Keep snapshot verification enabled except during deliberate, reviewed baseline updates.

## Final Outcome

- The hypothesis subsystem has been removed from backend and frontend, including legacy hypothesis-event import support. Direct function and reference entities and their persistence/replay flows remain.
- Active README and documentation files contain no hypothesis references. Historical task reports are retained as records of completed tasks.
- The complete backend suite passed 61/61 CTest executables. All requested frontend tests passed; E2E tests were excluded.
- Snapshot mode is restored to `VERIFY`. No required implementation or validation work remains.
