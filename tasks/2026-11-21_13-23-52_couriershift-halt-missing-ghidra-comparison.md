# CourierShift `halt_missing` Ghidra Comparison

## Task Statement

Inspect the CourierShift materialized function `.cpp` files for `re::halt_missing`, compare each affected function with its matching Ghidra oracle report, and document the differences with direct links to both sources so they can be reviewed function by function.

## Execution Timeline

- **2026-11-21 13:23:52 UTC:** Started comparison after locating `halt_missing` in the CourierShift source tree.
- Checked every matching `.cpp` and the same-address Ghidra Markdown report. Confirmed 11 affected functions and 18 generated calls to `re::halt_missing()`.
- Inspected the generated branch context and relevant Ghidra decompiled C for each function.

## Implementation Details

- This is a comparison report only. No source code or generated artifacts were changed.
- Generated sources are under `C:/RE/projects/courier-shift/recode/functions`; oracle reports are under `tests/ghidra_analysis_oracle/data/report/courier_shift`.
- Ghidra generally represents the same hard-to-recover indirect control flow as a warning followed by an indirect call (`WARNING: Could not recover jumptable ... Too many branches` / `Treating indirect jump as call`). The generated C++ instead emits `re::halt_missing()` after a `Function flow out of bounds` warning. Those are materially different: the halt is a generated placeholder and should not be mistaken for code Ghidra recovered.

## Findings by Function

| Function | Generated `halt_missing` | Ghidra comparison |
| --- | ---: | --- |
| [`FUN_140109010.cpp:27`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_140109/FUN_14010901/FUN_140109010/FUN_140109010.cpp:27>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_140109010.md) | 8 (lines 27, 31, 35, 39, 43, 47, 51, 55) | Ghidra could not recover the jump table at `0x14010909d`; it emits a computed indirect call using `LAB_1401098a8`. Generated code instead has eight switch cases whose out-of-bounds destinations each halt. This is the clearest control-flow recovery divergence. |
| [`FUN_1401FE7E0.cpp:52`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401FE/FUN_1401FE7E/FUN_1401FE7E0/FUN_1401FE7E0.cpp:52>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401FE7E0.md) | 1 | Ghidra's body has a path calling `FUN_14021b390` and returning the result. Generated code labels an out-of-bounds flow to `0x14021b390` and halts, so the target appears to be known by Ghidra but not represented as a normal call in this generated path. |
| [`FUN_1401F266C.cpp:26`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401F2/FUN_1401F266/FUN_1401F266C/FUN_1401F266C.cpp:26>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401F266C.md) | 1 | Ghidra identifies `__vcrt_FlsGetValue`, falls back to `TlsGetValue(param_1)`, and warns that its indirect jump table could not be recovered. Generated code halts at the out-of-bounds indirect-flow destination. |
| [`FUN_1401F2624.cpp:27`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401F2/FUN_1401F262/FUN_1401F2624/FUN_1401F2624.cpp:27>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401F2624.md) | 1 | Ghidra identifies `__vcrt_FlsFree`, uses `TlsFree(param_1)` as fallback, and warns about the unresolved indirect jump. Generated code halts instead of representing that fallback path. |
| [`FUN_1401F25DC.cpp:27`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401F2/FUN_1401F25D/FUN_1401F25DC/FUN_1401F25DC.cpp:27>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401F25DC.md) | 1 | Ghidra identifies `__vcrt_FlsAlloc`, uses `TlsAlloc()` as fallback, and warns about the unresolved indirect jump. Generated code halts instead of representing that fallback path. |
| [`FUN_1400F07B0.cpp:301`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1400/FUN_1400F0/FUN_1400F07B/FUN_1400F07B0/FUN_1400F07B0.cpp:301>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1400F07B0.md) | 1 | Ghidra decompiles the function body and reports that type propagation did not settle. Generated code has an out-of-bounds branch at `0x1400f0ca0` flowing to `0x1400f0ca2`, then halts. Inspect the report near the corresponding address before deciding whether this is an unmodeled indirect edge or a bad block boundary. |
| [`FUN_1400B8B00.cpp:39`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1400/FUN_1400B8/FUN_1400B8B0/FUN_1400B8B00/FUN_1400B8B00.cpp:39>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1400B8B00.md) | 1 | Ghidra updates the state and then emits an unresolved indirect call through `PTR_thunk_FUN_14020b810_140284148`, passing `param_1` and a global. Generated code halts at an out-of-bounds flow to `0x1401f8120`; likely a missed indirect call edge. |
| [`FUN_1400B82B0.cpp:72`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1400/FUN_1400B8/FUN_1400B82B/FUN_1400B82B0/FUN_1400B82B0.cpp:72>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1400B82B0.md) | 1 | Ghidra shows the file-read/error paths and call to `FUN_1400B8B00`; inspect its ending for the unresolved indirect edge corresponding to the generated out-of-bounds flow to `0x1401f8120`. Generated code uses a halt placeholder on that path. |
| [`FUN_1401EC240.cpp:25`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401EC/FUN_1401EC24/FUN_1401EC240/FUN_1401EC240.cpp:25>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401EC240.md) | 1 | Ghidra names `_Init_thread_wait`; its fallback releases a critical section, waits, then calls `EnterCriticalSection` after an unresolved indirect jump warning. Generated code halts on an out-of-bounds flow to `0x14021df50`. |
| [`FUN_1401EC1FC.cpp:25`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401EC/FUN_1401EC1F/FUN_1401EC1FC/FUN_1401EC1FC.cpp:25>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401EC1FC.md) | 1 | Ghidra names `_Init_thread_notify`; its fallback calls `SetEvent`, then `ResetEvent` after an unresolved indirect jump warning. Generated code halts on an out-of-bounds flow to `0x14021df50`. |
| [`FUN_1401EB4A8.cpp:23`](</C:/RE/projects/courier-shift/recode/functions/FUN_14/FUN_1401/FUN_1401EB/FUN_1401EB4A/FUN_1401EB4A8/FUN_1401EB4A8.cpp:23>) / [Ghidra](../tests/ghidra_analysis_oracle/data/report/courier_shift/FUN_1401EB4A8.md) | 1 | Ghidra names `__crtGetSystemTimePreciseAsFileTime`; its fallback calls `GetSystemTimeAsFileTime(param_1)` after an unresolved indirect jump warning. Generated code halts on an out-of-bounds flow to `0x14021df50`. |

## Problems and Resolutions

- The generated warning says “Function flow out of bounds,” which by itself does not prove that the destination is semantically unreachable. Ghidra's oracle demonstrates that several affected blocks correspond to indirect-call or jump-table paths. Therefore the report treats each halt as a discrepancy to investigate, not as a definitive correctness bug fix proposal.
- The static source tree is separate from this repository checkout, while the Ghidra reports are in this checkout. Links in the table point to both locations directly.

## Validation

- Searched `C:\RE\projects\courier-shift\recode\functions` recursively for `halt_missing` in `.cpp` files: **18 occurrences across 11 functions**.
- Opened the matching `FUN_<address>.md` oracle report for each of the 11 functions and compared the decompiled C around the corresponding control-flow behavior.
- This task made no code changes and ran no builds or tests.

## Performance and Process Reflection

- Comparison started at 13:23:52 UTC and took approximately 2 minutes. Time was spent locating the matching source/oracle pairs and reviewing the generated branch context and Ghidra decompilation. No builds, test runs, agents, or worktree operations were needed.
- A more automated follow-up could correlate generated out-of-bounds destinations to P-Code/call targets and extract equivalent Ghidra snippets, reducing manual review time for future batches.

## Final Outcome

- The report links all 11 affected generated `.cpp` files to their Ghidra oracle reports and records the visible behavioral/control-flow differences.
- The strongest pattern is generated halt placeholders where Ghidra emits unresolved indirect calls/jumps or a recoverable fallback. The report does not change the generated code; fixes should be made only after validating the underlying CFG/indirect-flow recovery.
