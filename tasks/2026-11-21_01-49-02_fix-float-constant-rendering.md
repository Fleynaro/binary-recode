# Float Constant Rendering Investigation

## Task Statement

Investigate why the generated native function report for `overloaded_sum_float` in `tests/integration/reports/native-function-report-generation/FUN_140001130.md` renders floating-point constants as `std::bit_cast<float>(std::uint32_t{0x3fc00000U})` instead of readable numeric literals such as `1.5` and `0.5`, as shown in the user's screenshots. Fix the underlying rendering behavior, add focused regression coverage, run the relevant backend end-to-end tests, and refresh Markdown reports if the output changes.

The user attached two screenshots. The first shows generated `FUN_140001130.cpp` returning `param_1 * std::bit_cast<float>(std::uint32_t{0x3fc00000U}) + param_2 * ...`; the second shows the desired output `param_1 * 1.5 + param_2 * 0.5`.

## Execution Timeline

- 2026-11-21 01:49:02 UTC — Started investigation and created this report.
- 2026-11-21 01:49–01:52 UTC — Compared the user's screenshots with the integration snapshot and native memory-provider path. Confirmed `FUN_140001130.md` contained `DAT_14000c398`/`DAT_14000c394`, while P-code marked those RAM values as operands to `FLOAT_MULT`; service readonly propagation was restricted to immutable values copied to stack storage.
- 2026-11-21 01:52–01:56 UTC — Added a bounded helper that selects exact immutable RAM operand ranges only when they feed floating-point P-code, merged those ranges with the existing stack-initializer ranges, added unit coverage, and added an end-to-end assertion for numeric `1.5` and `0.5` in the generated report.
- 2026-11-21 01:56 UTC — Initial decompiler build failed because `MemoryRangeDescription` has no equality operator; replaced implicit comparisons with explicit `(space, first, size)` comparisons.
- 2026-11-21 01:57 UTC — Focused readonly-float service and native constant-folding tests passed.
- 2026-11-21 01:58–02:02 UTC — The first focused E2E run generated the desired numeric expression and failed only because the old goldens had not yet been refreshed. Reviewed both changed functions: `overloaded_sum_float` became `param_1 * 1.5 + param_2 * 0.5`, and the neighboring float helper now uses `0.25`.
- 2026-11-21 02:02–02:05 UTC — Rewrote the two affected function-report snapshots and reran the same E2E test in verify mode. Both report-generation runs passed after rewrite; snapshot verification passed.

## Implementation Details

- [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm) now scans each function's available P-code for direct RAM operands to floating-point operations and selects an operand only when the memory provider confirms that the full operand range is immutable. It combines these exact ranges with the existing stack-initializer ranges and passes only that bounded set to native readonly propagation, avoiding broad folding of immutable dispatch tables.
- [decompiler_service_provider_tests.cppm](../services/decompiler/tests/decompiler_service_provider_tests.cppm) checks that direct immutable float operands are selected, unrelated integer operands are ignored, and duplicate references are deduplicated.
- [end_to_end_tests.cppm](../tests/integration/end_to_end_tests.cppm) asserts that `overloaded_sum_float` reports concrete `1.5` and `0.5` literals and no longer names the `DAT_14000c398`/`DAT_14000c394` globals.
- Refreshed [FUN_140001130.md](../tests/integration/reports/native-function-report-generation/FUN_140001130.md) to show `return param_1 * 1.5 + param_2 * 0.5;` and [FUN_1400010C0.md](../tests/integration/reports/native-function-report-generation/FUN_1400010C0.md) to show its immutable `0.25` float literal. Updated the decompiler module README to document the bounded behavior.

## Problems and Resolutions

- First decompiler compilation failed because the new deduplication and test assertions relied on an equality operator not defined for `MemoryRangeDescription`. Switched to explicit comparisons of its three fields; the focused build then passed.
- The initial E2E verification run failed against the old snapshots at line 81 of `FUN_140001130.md` and `FUN_1400010C0.md`. The generated output contained the expected numeric constants, so after reviewing both diffs, rewrote only those two function snapshots and reran verification successfully.

## Validation

- `cmd /c build.bat decompiler --test --gtest_filter=DecompilerServiceMemoryProvider.SelectsReadonlyFloatOperandsWithoutEnablingBroadPropagation:DecompilerDatatests.ReadonlyFloatMemoryPropagatesAsNumericConstant` — passed; 6/6 CTest targets, selected regression cases passed. Build plus CTest took about 62 seconds; CTest itself took 0.55 seconds.
- `cmd /c build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — first run compiled the integration target and executed 356 reports; test assertions for numeric constants passed, but snapshot comparison failed on the two stale reports after 54.84 seconds.
- `cmd /c build.bat integration --test --snapshot-mode=rewrite --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — passed 1/1 after regenerating the snapshots; test duration 49.19 seconds.
- `cmd /c build.bat integration --test --snapshot-mode=verify --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` — passed 1/1; test duration 49.25 seconds and CTest total 49.50 seconds. Build cache is back in `VERIFY` mode.
- `git diff --check` — passed; Git emitted only configured LF-to-CRLF working-copy notices for the two Markdown reports.

## Performance and Process Reflection

- Total wall-clock duration: about 16 minutes from 01:49:02 to 02:05 UTC. Investigation took about 3 minutes, implementation and test edits about 4 minutes, compilation/reconfiguration about 5 minutes, and test execution/report review about 4 minutes; estimates are derived from tool timestamps.
- The focused decompiler build was run twice: first failed after 8.1 seconds due to the compile-time equality issue, then passed after the fix. The integration E2E was run three times intentionally: a verify run to expose stale snapshots, a rewrite run to refresh exactly those snapshots, and a final verify run. Test durations were 54.84, 49.19, and 49.25 seconds respectively.
- Changing snapshot mode triggered broad CMake reconfiguration and 204-step integration rebuilds for both rewrite and verify transitions; this was required by the repository's documented snapshot-mode workflow. No parallel-agent or worktree conflicts occurred. Future report-only changes could avoid repeated full reconfiguration if the test workflow gains a mode-neutral baseline refresh command.

## Final Outcome

- Implemented and tested scoped readonly float constant propagation. The generated `overloaded_sum_float` Markdown now contains the concrete values `1.5` and `0.5`, and the neighboring float report contains `0.25`. The regression assertion, unit coverage, snapshot rewrite, and final E2E verification all pass. Snapshot mode remains `VERIFY`.

