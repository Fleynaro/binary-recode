# Reduce Ghidra Report Gaps for Priority Functions

## Task Statement

Continue the Ghidra-oracle comparison for `services/analyzers/tests/data/test_analyzers_integration.exe` and reduce the remaining differences as much as practical. Start with the user's prioritized cases:

1. In `FUN_140001C30` (`fixture_entry`), Ghidra embeds string literals directly in C, including `"GTA-like native analysis integration fixture"`; the generated native report should do the same.
2. In `FUN_140001C30`, investigate the native calls to `FUN_5368714688` and `FUN_5368713872`, which appear unresolved or synthetic, while Ghidra identifies meaningful callees.
3. In `FUN_140003C30`, investigate the generated `func_0x00014000b3e0` call; Ghidra renders the indirect function-pointer call as `(*pcVar2)`.
4. Continue with the remaining prioritized findings in [the existing oracle discrepancy report](2026-10-10_02-04-47_analyzer-oracle-discrepancies.md).

Use original Ghidra sources from `GHIDRA_SOURCE_DIR` where they clarify behavior. Preserve the intentional `int4` and `uint8` typedefs. Give each completed fix its own commit, add or strengthen focused decompiler unit tests when they cover the behavior, regenerate selected reports through `function/reports/generate`, compare those Markdown reports with Ghidra, and run focused tests only. Do not run the full test suite.

## Execution Timeline

- 2026-10-11 01:37:54 UTC - Started the prioritized report-reduction pass in the paired worktree after the user selected three concrete function-level discrepancies and directed continuation through the existing findings report.
- 2026-10-11 01:39-01:46 UTC - Compared `fixture_entry` with its oracle report and traced its string arguments through PDB-derived `int1 *` prototypes and the C printer's character-pointer constant path. Confirmed the focused regression failed before the implementation change.
- 2026-10-11 01:46-01:49 UTC - Added signed-byte pointer string rendering and a decompiler regression fixture. The first post-change attempt exposed incomplete read-only memory setup in the fixture; expanded it to cover StringManager's bounded reads, then the focused case passed.
- 2026-10-11 01:49-01:53 UTC - Started the paired real-ready Extension Development Host, confirmed its backend used this worktree and TRACE settings from dotenv, and called `function/reports/generate` for all local functions. The full RPC took about 46 seconds and returned 356 reports.
- 2026-10-11 01:54 UTC - Wrote all 356 RPC reports to the native report directory and verified each file against its returned Markdown (normalizing Windows line endings). All 356 headers contain the current function name and entry address; six report bodies changed, including the fixture string and literal returns for four `kind` functions plus `std::exception::what`.
- 2026-10-11 01:55-02:06 UTC (approximate) - Traced the two synthetic fixture callees to local direct calls whose persisted listing flow omitted a target. Added a narrowly scoped decoded-P-code fallback that accepts only `CALL` targets in the image code space and resolves only exact local function entries. The first focused build exposed an `optional<Address>`/`Address` call mismatch; corrected it before rerunning the focused suite.
- 2026-10-11 02:06-02:09 UTC - Focused decompiler tests passed after the correction. The initial RPC build was blocked by this worktree's old backend holding its executable; verified the executable path, stopped that exact backend, then rebuilt the RPC target successfully.
- 2026-10-11 02:09-02:20 UTC (approximate) - Runtime attempts exposed two environment issues: an all-functions report RPC disconnected and exited its backend, and a first selected report fell back after native range recovery reported `bad allocation`. An unrelated `source/map` request in another workspace was using about 12.7 GB of memory. Left that process untouched, closed only two stale ready hosts started for this task, and retried with one fresh host.
- 2026-10-11 02:20-02:27 UTC (approximate) - Candidate decompilation returned both desired names. Regenerated only `fixture_entry` via `function/reports/generate`, inspected its OTel trace, and replaced only the C section in the complete stored report. Verified that all 356 function Markdown files have a function-name title and address.

## Implementation Details

Changed [`interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm) so a pointer to a signed one-byte integer is also probed for a read-only string constant. This covers Windows/PDB prototypes normalized to `int1 *` while retaining their existing declaration spelling. The path still relies on `StringManager` to reject unterminated or invalid text before emitting a literal. Added [`decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm) coverage for an `int1 *` callee parameter and the exact `fixture_entry` literal.

Regenerated the complete 356-report native snapshot directory through the real backend's `function/reports/generate` RPC. All 356 returned reports matched their saved files, and every title was checked against the corresponding report name and entry address. Six reports had content changes: `FUN_140001C30.md` now includes the fixture string inline, four `kind` reports return their literal class names, and `FUN_1400088B8.md` returns `"Unknown exception"`. The other 350 reports already had current headings. `FUN_140001BF0.md` is headed `snapshot_eight_argument_caller`.

The direct-call symbol provider now uses listing flow when it contains an exact target and otherwise decodes only candidate direct `CALL` instructions to recover their constant P-Code target. Indirect calls remain excluded, targets in other address spaces are rejected, and only exact function-entry snapshots with nonempty names become C symbols. The provider exposes these symbols independently of whether child body discovery accepts the callee, so direct calls retain their project names without broadening imported-call matching. Added bounded telemetry for the number of captured direct-callee symbols.

Added provider tests for named direct callees, missing flow targets recovered from decoded `CALL` P-Code, and rejection of indirect, unresolved, unnamed, or unrelated-space targets. The focused runtime decompilation now renders `invoke_callback` and `snapshot_kernel_api_tail` in `fixture_entry`; the selected report's relevant call lines match the Ghidra oracle. Saved the generated C section in [the native fixture report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001C30.md) while preserving its full caller/callee links. OTel trace `1bd5a1fb8ada1641115ecec5875fa081` records 25 direct-callee symbols for the candidate decompilation; report-generation trace `ec0772b68c748ffd285a70b70cfc68f4` completed in 764 ms.

The next unresolved priority is the indirect call-fixup gap in `FUN_140003C30`; the later findings in the discrepancy report remain queued behind it.

References: [Ghidra fixture reports](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/), [native generated reports](../runtime/rpc/tests/reports/native-function-report-generation/), and [prioritized findings](2026-10-10_02-04-47_analyzer-oracle-discrepancies.md).

## Problems and Resolutions

- The initial signed-byte-pointer regression failed before the code change, showing a pointer cast instead of a string. After the change, one run still showed the cast because the fixture did not enable read-only propagation or provide the full range expected by StringManager. Enabling propagation and mapping a bounded NUL-terminated buffer produced the expected literal.
- `rpc-agent discover` was initially empty immediately after starting ready mode. A subsequent discovery showed the intended live backend and the RPC succeeded.
- The all-functions RPC exceeded the command runner's initial 30-second yield. The existing command continued; it was awaited once and completed successfully after about 46 seconds. No duplicate full generation was started.
- The first direct-callee implementation attempt failed compilation because a resolver expected `Address` but received `optional<Address>`; dereferenced the exact target only after checking it and the corrected focused build passed.
- One incremental RPC build could not replace the executable while PID 83236 from this worktree was still running. Verified its executable path, stopped only that backend, and the retry completed in about 85 seconds.
- The first attempt to regenerate all reports after the RPC rebuild disconnected. A subsequent selected `fixture_entry` generation returned fallback C after range recovery reported `bad allocation`; memory inspection found an unrelated 12.7 GB `source/map` request. Closing only this task's stale ready hosts raised free memory from about 1.8 GB to 4.7 GB. With a fresh host, candidate generation succeeded, and selected report generation completed.
- The first local report merge used PowerShell's default text encoding and changed em dashes in the report's relationship section. Restored that file and repeated the merge with explicit UTF-8 decoding; the final diff now changes only the two intended C call names.

## Validation

- Focused unit test, baseline (expected failure): `build.bat decompiler --test --gtest_filter=DecompilerDatatests.SignedBytePointerConstantsRenderReadOnlyStrings`; it showed the pointer cast. Its initial build/bootstrap took about 77 seconds.
- Focused unit test, first implementation attempt (fixture setup failure): same command; it still showed the pointer cast because the fixture did not expose read-only memory to string propagation. Build/test took about 53 seconds.
- Focused unit test, corrected fixture: same command; passed. The incremental build/test run took about 12 seconds; the selected GoogleTest case passed, and the feature's six registered CTest entries completed.
- Backend compile: the real-ready launch built the RPC backend in `RelWithDebInfo` successfully. The paired frontend build and launch took roughly three minutes; no complete backend test suite was invoked.
- Runtime report generation: `runtime/rpc/rpc-agent.bat call-base64 op_b7945042e62108155ec9f57ab68fdc9a function/reports/generate e30=` completed with 356 of 356 local functions. A verifier compared every saved file with its RPC Markdown after newline normalization and checked each title; 356 passed, zero mismatches. Backend startup telemetry in Grafana reported `dotenv` as the global and component logging configuration source with minimum severity `TRACE`.
- Compared the regenerated `fixture_entry` Markdown with the Ghidra oracle: the fixture string now appears inline at both `engine_tick` and `engine::Ped::Ped` call sites.
- Focused provider tests: `.uild.bat decompiler --test --gtest_filter=DecompilerServiceSymbolProvider.*` passed; all 6 registered decompiler CTest entries completed. The focused command ran twice for this case: the first was a compile failure, and the corrected run took 24.1 seconds.
- RPC target build: `.uild.bat rpc` was run twice: the first failed immediately because this worktree's backend held the output executable; after stopping that exact process, the second passed in about 85 seconds.
- Selected native report generation: `function/reports/generate` was attempted once before memory recovery and returned fallback C with a `bad allocation`, then succeeded for `function-5368716336`. It generated 1 of 356 local reports in about 1.5 seconds. The stored `FUN_140001C30.md` retains its full relationship section and now has the regenerated C section; the two decimal-derived names are absent and both named calls are present.
- OTel candidate trace `1bd5a1fb8ada1641115ecec5875fa081` shows `direct_callee_symbol_count=25` and source completion; the graph publish was unavailable with a telemetry mismatch, but it did not prevent complete C source or report generation. OTel report trace `ec0772b68c748ffd285a70b70cfc68f4` records 356 local functions, 1 generated report, 26,212 Markdown bytes, and a completed result.
- Scanned the native report directory: 356 `FUN_*.md` function reports, 0 missing or malformed function-name/address headings. `FUN_140001BF0.md` is titled `snapshot_eight_argument_caller`.
- No full backend or repository test suite was run, per the user's instruction.

## Performance and Process Reflection

At the 2026-10-11 02:27 UTC update, elapsed wall time is about 49 minutes 26 seconds. Estimated breakdown so far: oracle/source investigation and diagnosis about 19 minutes; implementation and focused test edits about 12 minutes; builds and tests about 3 minutes; backend startup, report RPC retries, memory recovery, and report verification about 13 minutes; execution-report updates about 2 minutes. Case 2's focused provider command ran twice (one compile failure, one pass at 24.1 seconds); the RPC build ran twice (one immediate executable-lock failure, one pass at about 85 seconds). The full-report RPC disconnected once, but its exact duration was not retained. One selected report RPC returned fallback after `bad allocation`; the successful selected generation took about 1.5 seconds. No full test suite, formatting, or static analysis was run. The most significant lost time came from backend process contention and low available memory; a quicker repeat would build before starting ready mode, check physical memory before a broad report RPC, and keep selected report calls scoped to functions under active comparison. No agents or parallel worktrees were used.

## Final Outcome

The first requested discrepancy is implemented and has a passing focused decompiler test; all 356 native reports have been regenerated and verified, including name-bearing headings. The second discrepancy is implemented, has focused provider coverage, and `fixture_entry`'s selected report has been regenerated with both callees named. Case 2 is ready for its separate commit. This task remains in progress: the indirect call-fixup in `FUN_140003C30` and subsequent priority items from the oracle findings report still need implementation, separate commits, focused validation, and selected report regeneration.

