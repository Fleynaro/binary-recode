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

## Implementation Details

Changed [`interface_runtime.cppm`](../services/decompiler/src/interface_runtime.cppm) so a pointer to a signed one-byte integer is also probed for a read-only string constant. This covers Windows/PDB prototypes normalized to `int1 *` while retaining their existing declaration spelling. The path still relies on `StringManager` to reject unterminated or invalid text before emitting a literal. Added [`decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm) coverage for an `int1 *` callee parameter and the exact `fixture_entry` literal.

Regenerated the complete 356-report native snapshot directory through the real backend's `function/reports/generate` RPC. All 356 returned reports matched their saved files, and every title was checked against the corresponding report name and entry address. Six reports had content changes: `FUN_140001C30.md` now includes the fixture string inline, four `kind` reports return their literal class names, and `FUN_1400088B8.md` returns `"Unknown exception"`. The other 350 reports already had current headings. `FUN_140001BF0.md` is headed `snapshot_eight_argument_caller`.

These reports validate the current string-constant fix. The suspicious calls in `fixture_entry` and the `FUN_140003C30` call-fixup gap remain under investigation, as do later findings in the oracle discrepancy report.

References: [Ghidra fixture reports](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/), [native generated reports](../runtime/rpc/tests/reports/native-function-report-generation/), and [prioritized findings](2026-10-10_02-04-47_analyzer-oracle-discrepancies.md).

## Problems and Resolutions

- The initial signed-byte-pointer regression failed before the code change, showing a pointer cast instead of a string. After the change, one run still showed the cast because the fixture did not enable read-only propagation or provide the full range expected by StringManager. Enabling propagation and mapping a bounded NUL-terminated buffer produced the expected literal.
- `rpc-agent discover` was initially empty immediately after starting ready mode. A subsequent discovery showed the intended live backend and the RPC succeeded.
- The all-functions RPC exceeded the command runner's initial 30-second yield. The existing command continued; it was awaited once and completed successfully after about 46 seconds. No duplicate full generation was started.

## Validation

- Focused unit test, baseline (expected failure): `build.bat decompiler --test --gtest_filter=DecompilerDatatests.SignedBytePointerConstantsRenderReadOnlyStrings`; it showed the pointer cast. Its initial build/bootstrap took about 77 seconds.
- Focused unit test, first implementation attempt (fixture setup failure): same command; it still showed the pointer cast because the fixture did not expose read-only memory to string propagation. Build/test took about 53 seconds.
- Focused unit test, corrected fixture: same command; passed. The incremental build/test run took about 12 seconds; the selected GoogleTest case passed, and the feature's six registered CTest entries completed.
- Backend compile: the real-ready launch built the RPC backend in `RelWithDebInfo` successfully. The paired frontend build and launch took roughly three minutes; no complete backend test suite was invoked.
- Runtime report generation: `runtime/rpc/rpc-agent.bat call-base64 op_b7945042e62108155ec9f57ab68fdc9a function/reports/generate e30=` completed with 356 of 356 local functions. A verifier compared every saved file with its RPC Markdown after newline normalization and checked each title; 356 passed, zero mismatches. Backend startup telemetry in Grafana reported `dotenv` as the global and component logging configuration source with minimum severity `TRACE`.
- Compared the regenerated `fixture_entry` Markdown with the Ghidra oracle: the fixture string now appears inline at both `engine_tick` and `engine::Ped::Ped` call sites.
- No full backend or repository test suite was run, per the user's instruction.

## Performance and Process Reflection

The task has taken about 17 minutes of wall time so far. Investigation and environment setup consumed most of the initial interval; editing time was not measured separately. Focused decompiler validation ran three times: one expected baseline failure, one failed fixture setup, and one passing corrected case. Their respective build/test durations were about 77, 53, and 12 seconds. The paired real-ready launch and build took roughly three minutes. The all-functions RPC ran once and took about 46 seconds; the initial 30-second yield interrupted only the wait, and one finite wait retrieved its result. No full tests, formatting commands, static analysis, agents, or parallel worktrees were used. A faster repeat would retain the process/session identifier for the long RPC call so its result can be collected directly.

## Final Outcome

The first requested discrepancy is implemented and has a passing focused decompiler test; all 356 native reports have been regenerated and verified, including name-bearing headings. This task remains in progress: the named calls in `fixture_entry`, the indirect call-fixup in `FUN_140003C30`, and subsequent priority items from the oracle findings report still need implementation, separate commits, focused validation, and report regeneration.

