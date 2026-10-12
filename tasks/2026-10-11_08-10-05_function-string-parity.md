# Restore Ghidra String Literals in Native Function Reports

## Task Statement

Find every string literal present in the Ghidra decompilation reports for `services/analyzers/tests/data/test_analyzers_integration.exe`, compare each with its native function report under `runtime/rpc/tests/reports/native-function-report-generation/`, and fix every material mismatch. Use a robust regular expression or equivalent C-literal extraction, including the reported example in `FUN_140003C30`, where Ghidra passes `"AppPolicyGetProcessTerminationMethod"` as an argument but the native report does not. Verify that the earlier `FUN_140001C30` fix applies across the corpus instead of addressing only that function. Add focused decompiler tests for newly covered behavior, regenerate affected reports through `function/reports/generate`, and compare them to the oracle. Preserve the intentional `int4` and `uint8` typedefs, create a separate commit for each distinct fix, and run focused tests only; do not run the full test suite.

## Execution Timeline

- 2026-10-11 08:10:05 UTC — Started the corpus-wide audit in the paired worktree and created this report.
- 08:12 UTC — The first C-literal parser accidentally skipped the opening C fence. Corrected the fence handling and rechecked the output against displayed reports.
- 08:14 UTC — Parsed 356 Ghidra and 356 native reports. The oracle had 27 literal occurrences across 19 functions; the native reports initially had 7 occurrences across 6 functions. Thirteen functions were missing literals.
- 08:16 UTC — Traced native literal rendering in `PrintC` and compared it with Ghidra's `PrintC::pushConstant` and `pushPtrCharConstant` behavior in the original `printc.cc` source under `GHIDRA_SOURCE_DIR`.
- Later in the focused implementation loop — Added inference for read-only pointer-sized constants, then tightened it after corpus checks exposed table bases, control bytes, empty call arguments, and short metadata as false positives. A wide-string regression initially failed because the fixture architecture reports four-byte `wchar_t` while the PE strings are UTF-16; the detector was adjusted to recognize two-byte UTF-16 directly.
- Before final verification — Generated all 33 functions containing any oracle or prior-native string literal through `function/reports/generate`, refreshed the 13 changed native reports, and compared all 356 checked-in reports again.
- 2026-10-11 09:02 UTC — Confirmed zero missing or extra literal occurrences in the 356-report comparison, reviewed the final diff, and recorded the failed attempt to regenerate all reports in one RPC call.

## Implementation Details

The rendering change is in [interface_runtime.cppm](../services/decompiler/src/interface_runtime.cppm). `PrintC` now resolves pointer-sized constants into read-only image data and infers narrow or UTF-16 text when the recovered pointee type is incomplete. Generic inference is limited to direct call arguments and pointer stores; it rejects control bytes and strings shorter than three visible bytes to avoid rendering lookup tables and metadata as literals. A byte-pointer value flowing through a copy or control-flow merge may render an empty string, which is needed for `FUN_140009320`'s empty fallback. Explicit symbol display formats remain authoritative, and the intentional `int4` and `uint8` typedefs are unchanged.

Focused regressions in [decompiler_datatests.cppm](../services/decompiler/tests/decompiler_datatests.cppm) cover signed byte pointers, generic data pointers, pointer-sized integers, UTF-16 strings, table-address rejection, control/empty call-argument rejection, stored strings, short metadata rejection, and an empty-string merge fallback.

The corpus scan now finds 27 oracle literal occurrences and 27 native occurrences, with zero missing and zero extra occurrences across all 356 reports. Thirteen checked-in native reports were refreshed from RPC output: `FUN_140001470`, `FUN_140003218`, `FUN_140003A7C`, `FUN_140003C30`, `FUN_140003CB0`, `FUN_140003DA4`, `FUN_14000819C`, `FUN_1400088CC`, `FUN_140008A1C`, `FUN_140008A64`, `FUN_140009320`, `FUN_14000B21C`, and `FUN_14000B28C`. `FUN_140003C30` now passes both `"AppPolicyGetProcessTerminationMethod"` literals, `FUN_14000819C` retains `"bad exception"`, and `FUN_140009320` now has a decompiled body with its empty literal. The earlier `FUN_140001C30` output already matched Ghidra and needed no further change.

## Problems and Resolutions

- The first parser result was zero literals because fence slicing began after the opening C fence. Fixed the parser and cross-checked it against the reports before using the counts.
- The first focused build invocation used an incorrect relative path and failed in about 0.09 seconds. Reran the command from the repository root.
- The first UTF-16 regression failed because the test architecture's `wchar_t` width did not match Windows PE UTF-16. Encoding detection now checks the two-byte pattern independently of the configured wide-character width; subsequent focused checks passed.
- Selected report generation adds “report not included in this sample” to caller/callee links outside the selected function set. Removed only those partial-sample annotations from the refreshed reports, using the successful UTF-8 RPC response as the source, so the complete existing relationship sections remain intact.
- A final request to regenerate all 356 reports failed before receiving a response after about 7 seconds. RPC reported operation ID `op_c2a355ad5ce541c7acf629c8bc5a16d3`; its trace ID was blank. A prior all-report request also lost its backend after about 37 seconds (`op_7ee248245e30418296bd3688c22d83b9`, blank trace ID). The cause was not established. The successful selected RPC output covered every function containing any oracle or prior-native string, and the final comparison scanned all 356 checked-in reports.

## Validation

- Focused command, run once in the final state:
  `build.bat decompiler --test --gtest_filter=DecompilerDatatests.SignedBytePointerConstantsRenderReadOnlyStrings:DecompilerDatatests.GenericPointerConstantsRenderReadOnlyStrings:DecompilerDatatests.PointerSizedIntegerConstantsRenderReadOnlyStrings:DecompilerDatatests.GenericPointerConstantsRenderReadOnlyWideStrings:DecompilerDatatests.GenericPointerConstantsKeepReadOnlyTableAddresses:DecompilerDatatests.GenericPointerConstantsFilterNonTextAndRenderStoredStrings:DecompilerDatatests.GenericBytePointerMergeRendersEmptyStringFallback`
  Result: passed. The decompiler-mode CTest entries completed successfully, with the decompiler GoogleTest executable restricted to the seven named cases. The final focused build/test took about 67 seconds; earlier focused iterations took about 58 to 81 seconds each.
- Runtime RPC: `function/reports/generate` completed successfully for the 33 string-relevant functions. A separate all-function request failed as described above.
- Corpus comparison: all 356 Ghidra reports were compared with all 356 checked-in native reports; 27/27 oracle literal occurrences matched, with no extra native occurrences.
- `git diff --check`: passed. No formatting or static-analysis command was run. No full-project build or test suite was run.

## Performance and Process Reflection

Total wall-clock duration was about 53 minutes from task start through final report and diff review. Estimated breakdown: 16 minutes for corpus parsing and source investigation, 18 minutes for implementation and regression construction, 10 minutes for focused builds/tests, and 9 minutes for RPC setup, generation, and failed-request diagnosis. The focused validation command was run once in the final state; several shorter focused iterations were used while developing the encoding and false-positive guards. The focused builds took about 58 to 81 seconds apiece. The incorrect build path failed in 0.09 seconds. The final all-report RPC request failed in about 7 seconds; a prior attempt failed after about 37 seconds. No full test suite was run, as explicitly required. No subagents or parallel worktrees were used; the task stayed in the paired backend/frontend worktree. Keeping a reusable corpus parser and a stable long-lived backend session would reduce setup and retry time on a similar task.

## Final Outcome

All string-literal discrepancies found across the 356-report corpus are fixed and covered by focused decompiler tests. The 13 affected native reports are refreshed and compare cleanly with Ghidra for literals. The full test suite remains intentionally unrun; the all-356 RPC regeneration endpoint was unstable, but every string-bearing function was regenerated successfully through RPC and all checked-in reports were scanned for final parity.
