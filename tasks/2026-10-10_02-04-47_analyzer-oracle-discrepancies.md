# Ghidra Oracle vs Native Function Report Findings

## Scope and Baseline

This comparison uses reports for `services/analyzers/tests/data/test_analyzers_integration.exe`:

- Oracle: [`tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md), generated with Ghidra 12.1.3 on 2026-10-10. It records 356 local functions and input SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- Current native baseline: [`runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md), generated through `function/reports/generate` with `pdb-universal.pdbPath` set to the adjacent fixture PDB. It records 349 local functions after the chained-row fix.
- The PDB sidecar exists beside the executable. The report-generation test omits `pdb-msdia` because it requires machine-registered DIA COM and has separate tests.

The current comparison has 356 Ghidra functions, 349 native functions, 349 shared entry addresses, 7 oracle-only entries, and no native-only entries. Across shared reports, 37 entries differ in both body-range strings and instruction counts. Names differ at 166 entries, including 65 native names that remain address-generated FUN_* values. All 349 native reports contain non-empty Decompiled C sections after comments and includes are removed. A scan found halt_missing() placeholders in 22 reports; this is a review signal for incomplete control flow, not a count of confirmed behavioral failures. No-return metadata differs at 20 shared entries (6 Ghidra no-return functions are native-returning; 14 Ghidra-returning functions are marked no-return natively).

The report treats `int4` and `uint8` spellings as intentional project choices, per the user instruction. Signature text differences and namespace qualification differences are not defects by themselves.

## Input Alignment Correction

The initial native report-generation test selected pdb-universal without a pdbPath, so the analyzer exited with path_missing while Ghidra found the adjacent PDB automatically. That first corpus recorded 340 native functions, 18 oracle-only entries, and 295 name differences among shared addresses. The test now passes the adjacent PDB explicitly; regeneration produced 351 native functions, reduced oracle-only entries from 18 to 7, and reduced name differences from 295 to 166. Eleven formerly absent functions appeared, including all four highlighted virtual kind() implementations. This was a comparison-harness input mismatch, not a runtime behavior fix. The later chained-unwind fix removed two qsort fragments, yielding the current 349-function native corpus.

## Prioritized Findings

### Critical - C1 (resolved): Chained unwind rows split qsort and hid its implementation

Before the fix, native analysis split qsort at 0x140002200 into a 37-instruction root and two spurious entries at 0x140002292 and 0x140002578. The report-generation decompilation for the root was empty, even though Ghidra identified one 263-instruction function across 0x140002200-0x14000244B and 0x140002450-0x140002597. The split dropped a tested sorting implementation from its owning report.

The PE exception table has a normal runtime row at RVA 0x2200 followed by rows at 0x2292-0x2578 and 0x2578-0x2598. Both chained rows name the exact 0x2200-0x2292 parent row. The native PE parser previously ignored UNW_FLAG_CHAININFO and seeded each row independently. Ghidra source confirms chained rows are fragments: GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java skips them as function starts, and PEx64UnwindInfo.java reads their parent tuple.

The fix decodes aligned AMD64 chain tuples, folds exact parent-linked rows into the root function, and retains the root traversal bound. Post-fix report generation now gives native qsort the exact two oracle body ranges and all 263 instructions; both spurious native-only reports are gone. Native C now reconstructs a substantive sorting routine. Some edges still render generated out-of-bounds warnings and halt_missing() placeholders, so the root ownership and function-count defect is resolved while full C-level parity remains open.

Compare the [oracle qsort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002200.md) with the [post-fix native qsort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002200.md).

### Critical - C2 (core body recovery resolved; residual in H4): `abort` was truncated before its terminating behavior

Before the fix, `0x140002B38` stopped after two instructions because no-return inference treated an undecoded fallthrough in executable memory as conclusive boundary evidence. The new analyzer defers that evidence until executable code has been decoded. The regenerated native body now contains all 20 Ghidra instruction addresses and its handler, processor-support, fault-reporting, and `_exit(3)` paths. Native metadata has 21 instructions and ends at `0x140002B8D`, one `INT3` byte beyond Ghidra's `0x140002B8C`; `_exit` at `0x14000327C` is still not marked no-return, so the C output retains an extra unknown call/trap path. The remaining no-return flag differences are tracked under H4. Compare the [oracle abort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002B38.md) and [regenerated native abort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002B38.md).

### High - H1: Seven oracle functions remain absent after PDB inputs are aligned

The current native corpus still lacks seven oracle entries. They are small CRT helpers (one to two instructions each), but their absence leaves code ranges and call targets without function reports. The exact addresses, expected ranges, and report links are in the [oracle-only table](#oracle-only-entries). This remaining set is not explained by the report test's missing PDB path; trace whether the relevant entries come from function identification, external symbol knowledge, or discovery policy before adding address-specific rules.

### High - H2: `update_entity` loses indirect-call arguments

Both reports assign 19 instructions and matching body ranges to `update_entity` at `0x1400012B0`, but native C renders the first vtable call without the receiver or damage amount and the second call without its receiver. Oracle passes the receiver and second argument to the damage method and the receiver to `kind()`. The PDB correction supplies class and method names but does not repair the missing ABI arguments. Compare [oracle update_entity](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400012B0.md) with [native update_entity](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400012B0.md).

### High - H3: Highlighted CRT memory helpers still have incomplete bodies

All native reports have non-empty C bodies, but `memset` at `0x140005C80` and `memcpy` at `0x140006A70` remain materially incomplete. Native `memset` covers 110 instructions versus 150 in Ghidra, and native `memcpy` covers 204 versus 303; both omit oracle body regions and contain `halt_missing()` placeholders where control flow leaves the recovered graph. Across the corpus, 22 reports still contain `halt_missing()`. Their C output does not yet reproduce every fill/copy path. See the [oracle memset](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md), [native memset](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140005C80.md), [oracle memcpy](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md), and [native memcpy](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006A70.md).

### High - H4: No-return metadata still disagrees at 20 shared entries

The abort fix reduced the broader false-positive fallout, but 20 shared functions still have a different no-return flag. Six functions that Ghidra marks no-return remain returning natively, including highlighted `shutdown_engine`, `_exit`, and `__std_terminate`; fourteen Ghidra-returning functions are marked no-return natively, including several exception-runtime helpers whose recovered bodies are also substantially shorter. These flags affect caller reachability and can suppress real epilogues or continuation paths. The full address-level comparison is:

| Address | Function | Ghidra no-return | Native no-return | Ghidra/native instructions | Reports |
|---|---|---:|---:|---:|---|
| `0x140001890` | shutdown_engine | true | false | 3/3 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001890.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001890.md) |
| `0x14000299C` | _invoke_watson | true | false | 16/16 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000299C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000299C.md) |
| `0x14000327C` | _exit | true | false | 3/3 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000327C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000327C.md) |
| `0x14000607C` | _IsExceptionObjectToBeDestroyed | false | true | 17/4 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000607C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000607C.md) |
| `0x140006138` | __std_terminate | true | false | 2/2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006138.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006138.md) |
| `0x14000633C` | _CallSETranslator<__FrameHandler3> | false | true | 22/12 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000633C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000633C.md) |
| `0x140006420` | FrameUnwindToEmptyState | false | true | 29/24 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006420.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006420.md) |
| `0x140006794` | _CreateFrameInfo | false | true | 18/5 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006794.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006794.md) |
| `0x1400067D0` | _FindAndUnlinkFrame | false | true | 25/5 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400067D0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400067D0.md) |
| `0x140006824` | _GetImageBase | false | true | 5/2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006824.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006824.md) |
| `0x140006838` | _GetThrowImageBase | false | true | 5/2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006838.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006838.md) |
| `0x14000684C` | _SetImageBase | false | true | 8/4 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000684C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000684C.md) |
| `0x140006864` | _SetThrowImageBase | false | true | 8/4 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006864.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006864.md) |
| `0x14000687C` | __CxxFrameHandler3 | false | true | 36/12 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000687C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000687C.md) |
| `0x1400070E8` | __vcrt_getptd | false | true | 7/7 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400070E8.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400070E8.md) |
| `0x140007618` | CatchIt<__FrameHandler3> | false | true | 58/33 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007618.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007618.md) |
| `0x1400076EC` | FindHandler<__FrameHandler3> | false | true | 310/178 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400076EC.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400076EC.md) |
| `0x140008500` | FrameUnwindToState | false | true | 104/16 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008500.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008500.md) |
| `0x140008CA8` | _CxxThrowException | true | false | 42/42 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008CA8.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008CA8.md) |
| `0x140008D50` | __report_gsfailure | true | false | 61/61 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008D50.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008D50.md) |

### Medium - M1: Body ranges and instruction coverage differ at 37 shared entries

The appendix records every shared entry whose body-range string and original-instruction count both differ. Some gaps are padding or inline data conventions; others omit reachable blocks. Beyond the one-byte `abort` trap tail, the largest remaining count deltas include `0x1400076EC` (310 vs 178), `0x140007F20` (143 vs 14), `0x140007BC4` (143 vs 29), `0x140006A70` (303 vs 204), `0x140008500` (104 vs 16), and `0x14000828C` (93 vs 15). These exception-runtime bodies and memory helpers need control-flow/decompiler review; count differences alone do not prove behavioral failure.

### Medium - M2: Names still differ at 166 shared entries

The current native names differ from the oracle at 166 shared addresses. 65 remain address-generated `FUN_*` names; many of the remaining differences are qualified native names versus shorter oracle labels or different demangled spellings. Treat name differences as readability and navigation gaps only after verifying the body entry; do not infer a type defect from `int4` or `uint8`.

### Low - L1: `switch_mode` has a count mismatch but equivalent visible behavior

`switch_mode` has the same body range but oracle/native instruction counts of 25/9. Native C reconstructs all eight cases and the default result. Keep this as a decoder/listing-count discrepancy unless later evidence shows missing control flow or behavior.

## Oracle-Only Entries

| Address | Oracle name | Oracle body range | Oracle instructions | Report |
| --- | --- | --- | ---: | --- |
| `0x140003C8C` | `__acrt_FlsGetValue` | `0x140003C8C-0x140003C92` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C8C.md) |
| `0x140003CA0` | `__acrt_FlsSetValue` | `0x140003CA0-0x140003CA6` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA0.md) |
| `0x140003CA8` | `__acrt_InitializeCriticalSectionEx` | `0x140003CA8-0x140003CAE` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA8.md) |
| `0x1400052F0` | `__acrt_initialize_new_handler` | `0x1400052F0-0x1400052F7` | 2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400052F0.md) |
| `0x140005450` | `__acrt_getheap` | `0x140005450-0x140005457` | 2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005450.md) |
| `0x140005A70` | `_recalloc` | `0x140005A70-0x140005A74` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005A70.md) |
| `0x140005BC0` | `_msize` | `0x140005BC0-0x140005BC4` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005BC0.md) |

## Native-Only Entries

There are no native-only entry addresses after chained qsort rows were folded into their parent function. The two previous entries, 0x140002292 and 0x140002578, were fragments inside the oracle qsort body and are now absent from the regenerated native corpus.

## Shared-Entry Range / Instruction Differences

Every row below differs in both the body-range string and the original-instruction count. A mismatch can be a padding convention or a missing reachable block; inspect the linked reports before classifying it as a behavior defect.

| Address | Oracle name | Oracle range / instructions | Native range / instructions | Difference | Reports |
|---|---|---|---|---|---|
| `0x1400011E0` | switch_mode | 0x1400011E0-0x140001230 / 25 | 0x1400011E0-0x1400011FA, 0x14000122B-0x140001230 / 9 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400011E0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400011E0.md) |
| `0x1400028C4` | _invalid_parameter_internal | 0x1400028C4-0x140002979 / 49 | 0x1400028C4-0x14000297A / 50 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400028C4.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400028C4.md) |
| `0x140002B38` | abort | 0x140002B38-0x140002B8C / 20 | 0x140002B38-0x140002B8D / 21 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002B38.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002B38.md) |
| `0x140003300` | raise | 0x140003300-0x140003559 / 173 | 0x140003300-0x14000355B / 175 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003300.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003300.md) |
| `0x140005C80` | memset | 0x140005C80-0x140005CE0, 0x140005CF0-0x140005CFC, 0x140005D00-0x140005D2E, 0x140005D30-0x140005E16, 0x140005E70-0x140005F25, 0x140005F30-0x140005FCA / 150 | 0x140005C80-0x140005CC0, 0x140005D30-0x140005E16, 0x140005E70-0x140005ED6, 0x140005F30-0x140005FCA / 110 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140005C80.md) |
| `0x14000607C` | _IsExceptionObjectToBeDestroyed | 0x14000607C-0x1400060AA / 17 | 0x14000607C-0x140006089 / 4 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000607C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000607C.md) |
| `0x1400060D0` | __FrameUnwindFilter | 0x1400060D0-0x140006134 / 28 | 0x1400060D0-0x1400060FE, 0x14000610D-0x14000611E / 19 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400060D0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400060D0.md) |
| `0x14000633C` | _CallSETranslator<__FrameHandler3> | 0x14000633C-0x14000638C / 22 | 0x14000633C-0x140006367 / 12 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000633C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000633C.md) |
| `0x140006390` | CatchTryBlock | 0x140006390-0x1400063F1 / 31 | 0x140006390-0x1400063B9, 0x1400063DB-0x1400063F1 / 20 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006390.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006390.md) |
| `0x140006420` | FrameUnwindToEmptyState | 0x140006420-0x140006483 / 29 | 0x140006420-0x140006473 / 24 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006420.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006420.md) |
| `0x140006794` | _CreateFrameInfo | 0x140006794-0x1400067CD / 18 | 0x140006794-0x1400067A4 / 5 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006794.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006794.md) |
| `0x1400067D0` | _FindAndUnlinkFrame | 0x1400067D0-0x140006821 / 25 | 0x1400067D0-0x1400067E1 / 5 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400067D0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400067D0.md) |
| `0x140006824` | _GetImageBase | 0x140006824-0x140006835 / 5 | 0x140006824-0x14000682C / 2 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006824.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006824.md) |
| `0x140006838` | _GetThrowImageBase | 0x140006838-0x140006849 / 5 | 0x140006838-0x140006840 / 2 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006838.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006838.md) |
| `0x14000684C` | _SetImageBase | 0x14000684C-0x140006863 / 8 | 0x14000684C-0x140006859 / 4 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000684C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000684C.md) |
| `0x140006864` | _SetThrowImageBase | 0x140006864-0x14000687B / 8 | 0x140006864-0x140006871 / 4 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006864.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006864.md) |
| `0x14000687C` | __CxxFrameHandler3 | 0x14000687C-0x140006901 / 36 | 0x14000687C-0x1400068A5 / 12 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000687C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000687C.md) |
| `0x1400069E8` | __C_specific_handler_noexcept | 0x1400069E8-0x140006A31 / 21 | 0x1400069E8-0x140006A1F / 17 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400069E8.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400069E8.md) |
| `0x140006A70` | memcpy | 0x140006A70-0x140006A9E, 0x140006AA0-0x140006ADE, 0x140006AE0-0x140006B1E, 0x140006B20-0x140006B8E, 0x140006B90-0x140006CE4, 0x140006D70-0x140006EA0, 0x140006EB0-0x140006F88, 0x140007000-0x140007042, 0x140007050-0x1400070E4 / 303 | 0x140006A70-0x140006A9D, 0x140006B90-0x140006CE4, 0x140006D70-0x140006E14, 0x140006EB0-0x140006F88, 0x140007000-0x140007042, 0x140007050-0x1400070E4 / 204 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006A70.md) |
| `0x140007358` | BuildCatchObjectHelperInternal<__FrameHandler3> | 0x140007358-0x14000754E / 145 | 0x140007358-0x14000738D, 0x140007394-0x1400073AC, 0x1400073B9-0x140007496, 0x14000749D-0x1400074EE, 0x1400074FB-0x14000754E / 133 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007358.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007358.md) |
| `0x140007558` | BuildCatchObjectInternal<__FrameHandler3> | 0x140007558-0x140007611 / 54 | 0x140007558-0x1400075AE, 0x1400075B6-0x1400075E5, 0x1400075ED-0x140007611 / 50 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007558.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007558.md) |
| `0x140007618` | CatchIt<__FrameHandler3> | 0x140007618-0x1400076E8 / 58 | 0x140007618-0x14000768C / 33 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007618.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007618.md) |
| `0x1400076EC` | FindHandler<__FrameHandler3> | 0x1400076EC-0x140007B96, 0x140007B98-0x140007B9C, 0x140007B9E-0x140007BB9, 0x140007BBB-0x140007BBF / 310 | 0x1400076EC-0x140007799, 0x140007838-0x140007943, 0x140007A1C-0x140007A22, 0x140007A2C-0x140007A58, 0x140007A62-0x140007A9B, 0x140007AA8-0x140007B4C, 0x140007B9E-0x140007BA2, 0x140007BBB-0x140007BBF / 178 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400076EC.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400076EC.md) |
| `0x140007BC4` | FindHandlerForForeignException<__FrameHandler3> | 0x140007BC4-0x140007DDB / 143 | 0x140007BC4-0x140007BFE, 0x140007C68-0x140007C82 / 29 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007BC4.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007BC4.md) |
| `0x140007DE0` | TypeMatchHelper<__FrameHandler3> | 0x140007DE0-0x140007F1C / 99 | 0x140007DE0-0x140007E15, 0x140007EFD-0x140007F1C / 23 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007DE0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007DE0.md) |
| `0x140007F20` | __InternalCxxFrameHandler<__FrameHandler3> | 0x140007F20-0x140008155 / 143 | 0x140007F20-0x140007F51 / 14 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007F20.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140007F20.md) |
| `0x14000828C` | CxxCallCatchBlock | 0x14000828C-0x140008385, 0x1400083FE-0x140008475 / 93 | 0x14000828C-0x1400082C0 / 15 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000828C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000828C.md) |
| `0x140008478` | ExFilterRethrow | 0x140008478-0x1400084FD / 42 | 0x140008478-0x1400084E7, 0x1400084F1-0x1400084FD / 38 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008478.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008478.md) |
| `0x140008500` | FrameUnwindToState | 0x140008500-0x14000861B, 0x14000863A-0x140008682, 0x140008684-0x140008688 / 104 | 0x140008500-0x14000852E / 16 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008500.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008500.md) |
| `0x140008724` | IsInExceptionSpec | 0x140008724-0x14000880F / 69 | 0x140008724-0x140008760, 0x1400087EB-0x14000880F / 30 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008724.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008724.md) |
| `0x140008814` | Is_bad_exception_allowed | 0x140008814-0x14000889B / 41 | 0x140008814-0x140008837, 0x140008881-0x140008897 / 18 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008814.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008814.md) |
| `0x14000B400` | _guard_dispatch_icall_nop | 0x14000B400-0x14000B400 / 0 | 0x14000B400-0x14000B401 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B400.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B400.md) |
| `0x14000B420` | _guard_xfg_dispatch_icall_nop | 0x14000B420-0x14000B420 / 0 | 0x14000B420-0x14000B425 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B420.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B420.md) |
| `0x14000B65C` | __DestructExceptionObject$filt$0 | 0x14000B65C-0x14000B6DE, 0x14000B6E0-0x14000B6F0 / 40 | 0x14000B65C-0x14000B6C0, 0x14000B6E0-0x14000B6F0 / 33 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B65C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B65C.md) |
| `0x14000B6F2` | filt$0 | 0x14000B6F2-0x14000B793 / 39 | 0x14000B6F2-0x14000B709 / 8 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B6F2.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B6F2.md) |
| `0x14000B7BA` | fin$1 | 0x14000B7BA-0x14000B83E / 37 | 0x14000B7BA-0x14000B7CC / 6 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B7BA.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B7BA.md) |
| `0x14000B856` | fin$1 | 0x14000B856-0x14000B877 / 11 | 0x14000B856-0x14000B863 / 4 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B856.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B856.md) |

## Detailed Comparison Notes

- Four highlighted filler functions (`filler_engine_a` through `filler_engine_d`) are Ghidra `NO_ADDRESS` stubs rather than native function entries; they are not part of the address-count mismatch.
- `snapshot_static_qsort` now has a non-empty body with the same range and instruction count as the oracle, and its validation/return behavior is substantively similar.
- qsort now has one root function with exact oracle ranges and instruction coverage; its C report still has unresolved out-of-bounds/halt_missing paths.
- `abort` now recovers its 20 oracle instructions, with one extra `INT3` byte because `_exit` is still marked returning. Fourteen native false no-return flags still truncate exception-runtime bodies; six Ghidra no-return functions remain returning natively.
- `update_entity` still loses indirect-call arguments. `memset` and `memcpy` remain incomplete, and 22 reports still contain `halt_missing()` paths.
- Names differ at 166 entries, including 65 address-generated FUN_* names. The project's `int4` and `uint8` typedefs remain intentional and are excluded from the bug list.

## Next Actions

1. Reduce the remaining no-return mismatches, starting with native false positives that truncate exception-runtime bodies and missing Ghidra no-return knowledge for `shutdown_engine` and `_exit`.
2. Repair ABI argument recovery for the indirect calls in `update_entity` and compare the regenerated decompilation with Ghidra.
3. Trace the seven oracle-only CRT helpers to function identification, external-symbol knowledge, or discovery policy; avoid address-specific rules without a general cause.
4. Improve `memset` and `memcpy` control-flow recovery, then triage the remaining `halt_missing()` reports.
5. Investigate the largest of the 37 range/count differences, prioritizing exception-runtime bodies with large instruction losses.
6. Review the 166 name-only differences without changing the intentional `int4`/`uint8` typedefs.

## Validation Performed for This Report

- Parsed the current generated corpus after the qsort fix: 356 oracle reports, 349 native reports, 349 shared entry addresses, 7 oracle-only addresses, and no native-only addresses.
- Compared shared report headers: 37 entries differ in both body-range strings and original-instruction counts; 166 names differ, including 65 native FUN_* names. No-return metadata differs at 20 entries.
- Scanned all native Decompiled C sections after removing comments and includes: 0 empty bodies; 22 reports contain halt_missing() placeholders.
- The post-fix report-generation integration test called function/reports/generate. Native qsort now matches the oracle body ranges and 263 original instructions; report files for the two qsort fragments are absent.
- The execution report records the build/test commands and durations for PE, analyzer, project, and RPC validation.
