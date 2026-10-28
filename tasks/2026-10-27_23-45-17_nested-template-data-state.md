# Execution Report: Nested Template Data-Suffix Parsing

## Task Statement

Work exclusively in `C:\RE\wt\analyzer-oracle-min\re`. Main's last full `build.bat analyzer --test` took 64.435 seconds; 32/33 executables passed. The only failure was `MicrosoftDemanglerTest.ParsesGhidraNestedTemplateTypeVector` at line 175: `demangler.demangle("?Ti@@3V?$Tc@V?$Tb@H@@A")` returns valid, while the existing test expects invalid. This is an ordinary data symbol, not standalone `demangleType()` end-of-input mode. Verify exact-symbol behavior with Ghidra 12.3 `MDMangGhidra.demangle()` (not `demangleType()`), and inspect template/data-CV trailer state. Fix the true parser/state issue while preserving valid tagged/standalone EOI cases and all existing nested-template/output assertions. If Java accepts the symbol, do not invent a stricter guard; report evidence and correct the invalid fixture with a Java-rejected nested-data symbol while adding acceptance coverage.

Also fix `AppliesKnownMicrosoftInt64DataWidths` by selecting an untyped mapped span without clearing or overlapping legitimate loader-imported data. Work only in demangler module source/tests/docs/review/task reports. Do not edit shared files or run C++ builds, tests, formatters, or tidy; main owns C++ validation. Any PyGhidra diagnostic must use the repository wrapper and the selected Ghidra 12.3 runtime; generated artifacts must remain in the worktree. Final response must state source/runtime evidence and final filter.

## Execution Timeline

- 2026-10-27 23:45:17 UTC: Began investigating main's sole failing nested-template data-vector test.
- 2026-10-27 23:46-23:47 UTC: Queried the exact failing and complete control global-data symbols with Ghidra 12.3 `MDMangGhidra.demangle()` through the repository wrapper. The truncated input throws `BasicDataType: no data for type code`; the complete form returns `class Tc<class Tb<int> > Ti`. Notified main with this evidence.
- 2026-10-27 23:47-23:49 UTC: Changed nested type parsing to treat missing type operands as unknown and propagate that through references/pointers; kept the existing `EXPECT_FALSE` and all valid nested-template/output assertions. Added the error-path explanation and synchronized README, GHIDRA_PORT, review, and task report.
- 2026-10-27 23:49:42 UTC: Final source/test/docs/status review completed; no native tests/builds were run.

## Implementation Details

- The earlier standalone `demangleType()` EOI behavior is a separate contract and must remain unchanged.
- Current focus is the complete `MDObjectCPP`/`MDVariableInfo` sequence for `?Ti@@3V?$Tc@V?$Tb@H@@A`: nested `@@` argument/UDT terminators followed by the variable CV modifier `A`.
- Ghidra parses global variables through `MDObjectCPP.parseInternal()` -> `MDTypeInfoParser` -> `MDVariableInfo.parseInternal()`, which parses the complete data type before its `MDCVMod`. The truncated form leaves the outer `Tc` template open; `A` is then a reference-type argument with no referent, not a variable CV suffix. The native parser had substituted implicit `void` at EOI and formed `void &`.
- The parser now uses `unknown` for exhausted type input; pointer/reference productions propagate unknown rather than masking the missing operand. Explicit code `X` remains the representation of void.
- The `_J`/`_K` width test must allocate a 16-byte mapped range unoccupied by existing DataObjects, symbols, exports, or imports, without mutating imported state.

## Problems and Resolutions

- The worktree contains staged and unstaged main-owned demangler changes from prior validation. They are inspected and preserved; only this task's local source/test/docs/report hunks are to be changed.
- No C++ builds/tests/CLI/format/tidy will be run by this worker.
- Actual Java/runtime evidence: `?Ti@@3V?$Tc@V?$Tb@H@@A` throws `MDException: BasicDataType: no data for type code`; `?Ti@@3V?$Tc@V?$Tb@H@@@@A` succeeds as `class Tc<class Tb<int> > Ti`. The C++ test's original invalid/valid assertions were retained.

## Validation

- Ghidra 12.3 runtime checks ran through `scripts/run_ghidra_python.bat` with the explicit `ghidra_12.3_DEV` install. Source diff/status was reviewed; no shared or unrelated file was edited.
- Main's pre-fix full command `.\build.bat analyzer --test` was reported as 64.435 seconds with 32/33 executables passing. The sole failure was this test. No post-fix run is available; this worker ran no C++ tests/builds.
- Focused rerun filter for main: `MicrosoftDemanglerTest.ParsesGhidraNestedTemplateTypeVector`.

## Performance and Process Reflection

- Actual UTC start timestamp: 2026-10-27 23:45:17 UTC (user-message timestamp; first shell probe completed at 23:45:36 UTC).
- Total wall-clock duration was approximately 4 minutes 25 seconds (23:45:17-23:49:42 UTC). Estimated effort was about 2 minutes on Java/native grammar analysis, 1 minute on source/test comment and documentation updates, and 1 minute 25 seconds on runtime/status/report review. PyGhidra command duration was not separately measured. Native test/build command counts and durations for this worker are zero.
- No additional agent or worktree will be started. Main owns all C++ validation.

## Final Outcome

- The exact Java data parser failure is now represented by the native parser; the previously valid nested-template/data-CV control and standalone EOI behavior remain intact in source/tests. Main owns the rerun; this report does not claim the failing suite now passes.
