# Task Statement

Validate the recently merged namespace feature against a full migration-profile materialization. Launch `dev:extension:migration`, decompile every eligible function, and compile all generated `.cpp` and `.h` artifacts selected by `sdk/patch/materialized_sources.json.in` into the expected executable. Identify and fix compile errors caused by the merged feature or exposed by this run, favoring general and targeted changes. Verify fixes by rerunning focused compilation for affected artifacts and maintain an accurate record of any remaining errors.

## Execution Timeline

- 2026-11-20 00:30:43 UTC — Began by checking the worktree, current branch, artifact selection manifest, and migration-profile entry point.
- 2026-11-20 00:45–01:05 UTC (approx.) — Launched the migration extension profile, ran full decompilation for all 356 eligible functions, then built the complete materialized source target. First build exposed several namespace and source-shape issues.
- 2026-11-20 01:05–01:20 UTC (approx.) — Corrected repeated namespace qualification in split-line calls, stale CRT enum namespace mappings, `re` helper namespace handling, and qualified globals in raw `SUBPIECE` rewriting. Focused source-materialization tests passed.
- 2026-11-20 01:20–01:30 UTC (approx.) — Found that SLEIGH user-op names were supplied when generating built-ins but omitted when materializing function bodies. Passed the project’s active SLEIGH operation names into function materialization, so erased indirect `LOCK`/`UNLOCK` calls are restored as ordinary calls when the operation is known.
- 2026-11-20 01:30–01:34 UTC — Repeated migration-profile launch and full 356-function decompilation. Rebuilt all manifest-selected C++ artifacts; the latest compile still reports 24 errors in 18 function implementations, so the requested clean executable has not been achieved.
- 2026-11-20 01:34 UTC — Compared remaining failures with the Ghidra oracle and inspected generated type headers. Most remaining failures are caused by type projection/import retaining byte arrays where the function/type information expects structures, plus a smaller set of mismatched recovered call prototypes and unresolved special symbols.

## Implementation Details

Changes in the current worktree:

- [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm) now collapses a repeated namespace component only in the recognized generated call/operator form, protects `re::...` helpers from namespace remapping, preserves qualified names when rewriting raw `SUBPIECE` expressions, and restores direct calls to known SLEIGH user operations when the decompiler emitted an erased function-pointer cast.
- [materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm) contains the related focused materialization rules.
- [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm) has regressions for the qualified-call, `re` namespace, qualified-global `SUBPIECE`, and known-versus-unknown SLEIGH operation cases.
- [backend_source_rpc_function_artifacts.cppm](../runtime/rpc/backend_source_rpc_function_artifacts.cppm) now passes the project’s active SLEIGH user-operation names into function materialization, not just built-in generation.

The remaining failures are not fixed yet. The generated type projection includes fields such as `_LocaleUpdate::_locale_pointers` and `cached_ptd_host::_locale_pointers` as `uint8_t[16]`, even though Ghidra’s function output treats them as `__crt_locale_pointers` / `crt::locale::pointers`. Similar byte-array fields hold `PMD` data, which makes taking their address produce `uint8_t (*)[12]` instead of `PMD*`. This points to missing imported type/member recovery; a broad cast or per-function replacement would hide the incorrect type model. Other remaining errors include invalid array assignment, a bad `Misc.PhysicalAddress` member type, a std exception vftable spelling, `halt_missing`, a `free_stream` wrapper mismatch, and a `LARGE::INTEGER` mismatch at `SetFilePointerEx`.

## Problems and Resolutions

- The first full compile was noisy because the new namespace adaptation exposed repeated namespace components in calls split across lines. A token-aware, narrow rewrite and a regression test fixed the syntax problem.
- Generated CRT enum spellings still used old namespace locations. Updating the generic source-name mappings removed those namespace lookup errors.
- Raw `SUBPIECE` rewriting consumed the leading namespace from qualified global expressions. The parser now preserves qualified C++ identifiers; the behavior is covered by a focused test.
- Known SLEIGH user operations could remain as calls through erased function pointers because their names were not passed to function materialization. The function artifact RPC now supplies the same operation-name set used by built-in generation. The focused suite passed after this change.
- The latest compile still fails with 24 diagnostics. Oracle comparisons show that several corresponding Ghidra expressions are ordinary member accesses or typed pointer parameters. The materialized type headers instead contain opaque byte arrays. This is a type import/recovery defect, not something that should be papered over with a blanket `reinterpret_cast` or unrelated headers. No final resolution is recorded for these failures.
- An attempted PowerShell oracle-scan command had a quoting/parser error; it was immediately corrected. A broad first source-inspection command was truncated, so subsequent inspections were limited to relevant lines.

## Validation

- Profile command: `pnpm run dev:extension:migration` from the sibling VS Code checkout (`C:\RE\re-vscode`). The latest run opened the migration project at `%TEMP%\re-real-migration-nHosCq`.
- Full project decompilation: RPC `taskQueue/startDecompileAll {}`. Latest task completed for 356 eligible functions (355/355 progress units; zero reported failures).
- Full generated-source compile: `cmd /c "recode\build\build_materialized_sources.bat"` from the latest migration project. It selected 1,309 `.cpp`/`.h` artifacts and failed with 24 compiler errors across 18 function `.cpp` files. The compiler log is `%TEMP%\recode-materialized-sources-migration-nHosCq.log`. No project executable was produced; the only `.exe` found under the build tree was CMake’s compiler-identification helper.
- Focused backend test: `cmd /c "build.bat source_materialization --test"` from the repository root. Passed all 295 tests in the `source_materialization_tests` executable after the fixes above. This was run once as the final focused suite; no full backend test suite was run, following the standing instruction to avoid full backend test runs.
- Ghidra oracle inspection: compared affected functions against `tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_*.md`. For example, `FUN_140003FD8` uses `__crt_locale_pointers` and accesses `.locinfo` / `.mbcinfo`; the materialized `_LocaleUpdate__` type declares `_locale_pointers` as a byte array. `FUN_140007358` passes `&param_4->thisDisplacement` to `__AdjustPointer`; the materialized field is a 12-byte array, while the recovered callee expects `PMD*`.
- Current unresolved compiler-error groups:
  - Array assignment / opaque embedded structure members: `FUN_140002828`, `FUN_140002C18`, `FUN_140003FD8`, `FUN_140004074`, `FUN_140004D44`, `FUN_140005834`, `FUN_140009170`, `FUN_140009BD8`, `FUN_14000A004`, `FUN_14000A1BC`, `FUN_14000AB08`.
  - Opaque `PMD` field passed by address: `FUN_140007358`, `FUN_140007558`.
  - Invalid/unknown type or symbol spellings: `FUN_140008160` (`std::exception::vftable`), `FUN_140008A1C` (`halt_missing`), `FUN_140008FE0` (`Misc.PhysicalAddress`).
  - Mismatched recovered wrapper/API signatures: `FUN_140009EE0`, `FUN_140009F5C` (`free_stream`), `FUN_14000AE38` (`LARGE::INTEGER` / `SetFilePointerEx`).
- The full compile was repeated during iteration as the namespace and SLEIGH-operation fixes landed. The exact elapsed duration for each profile/build invocation was not retained in the logs, so these durations are reported as approximate from the command timeline rather than asserted as exact measurements.

## Performance and Process Reflection

Wall-clock time from report start to this update was about 64 minutes. Investigation and implementation took roughly 45 minutes; full decompilation and full materialized-source builds took roughly 15 minutes combined across repeated migration-profile runs; test execution and environment/tooling overhead accounted for the remainder. Exact command durations were not captured, which reduced the accuracy of this report. The full-source compile was intentionally run at milestone points rather than after each tiny rewrite. The focused 295-test materialization suite was used instead of a full backend test run, per the standing project instruction. A future run would be faster and more informative if compiler diagnostics were grouped automatically by type/member root cause and if migration-imported type descriptors could be compared against oracle signatures before launching the full build.

## Final Outcome

The migration profile and full decompilation completed successfully for all 356 eligible functions. Namespace and SLEIGH operation fixes are covered by a passing focused test suite. However, the full materialized artifact compile is **not clean**: 24 errors remain, and the expected executable was not produced. The main remaining work is to repair imported type/member recovery so byte-array storage that represents known structures is emitted and referenced with the correct C++ types; the remaining symbol and call-signature defects should then be handled individually with oracle evidence. Do not treat this validation task as complete until the full manifest-selected artifact build succeeds.
