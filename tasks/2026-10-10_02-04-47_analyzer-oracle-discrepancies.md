# Ghidra Oracle vs Native Function Report Findings

## Scope and Baseline

This comparison uses reports for `services/analyzers/tests/data/test_analyzers_integration.exe`:

- Oracle: [`tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md), generated with Ghidra 12.1.3 on 2026-10-10. It records 356 local functions and input SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- Current native baseline: [`runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md), generated through `function/reports/generate` with `pdb-universal.pdbPath` set to the adjacent fixture PDB. It records 356 local functions after preserving duplicate CodeView procedure records and treating imports as external thunk targets.
- The PDB sidecar exists beside the executable. The report-generation test omits `pdb-msdia` because it requires machine-registered DIA COM and has separate tests.

The current comparison has 356 Ghidra functions, 356 native functions, 356 shared entry addresses, and no oracle-only or native-only entries. Across shared reports, 5 entries differ in both body-range strings and instruction counts. Names differ at 104 entries; none remain address-generated `FUN_*` names. All 356 native reports contain non-empty Decompiled C sections after comments and includes are removed. The latest scan found `halt_missing()` placeholders in 2 reports (20 call sites total); those two freshly regenerated CRT bodies remain review signals for incomplete control flow, not counts of confirmed behavioral failures. All six previously differing no-return flags now match the oracle.

The report treats `int4` and `uint8` spellings as intentional project choices, per the user instruction. Signature text differences and namespace qualification differences are not defects by themselves.

## Input Alignment Correction

The initial native report-generation test selected pdb-universal without a `pdbPath`, so the analyzer exited with `path_missing` while Ghidra found the adjacent PDB automatically. That first corpus recorded 340 native functions, 18 oracle-only entries, and 295 name differences among shared addresses. Passing the adjacent PDB explicitly produced 351 functions and 7 oracle-only entries, including all four highlighted virtual `kind()` implementations. The chained-unwind fix removed two qsort fragments, leaving 349 functions. The PDB parser correction prevents `S_PUB32` aliases from replacing same-address `S_GPROC32` records during deduplication; four formerly missing CRT procedures are now created/named from their procedure records, and native `FUN_*` names have dropped from 65 to zero. The import-thunk fix now creates the remaining three procedures from PDB symbols without trying to decode their non-executable IAT slots, bringing the native count to 356.

## Prioritized Findings

### Critical - C1 (resolved): Chained unwind rows split qsort and hid its implementation

Before the fix, native analysis split qsort at 0x140002200 into a 37-instruction root and two spurious entries at 0x140002292 and 0x140002578. The report-generation decompilation for the root was empty, even though Ghidra identified one 263-instruction function across 0x140002200-0x14000244B and 0x140002450-0x140002597. The split dropped a tested sorting implementation from its owning report.

The PE exception table has a normal runtime row at RVA 0x2200 followed by rows at 0x2292-0x2578 and 0x2578-0x2598. Both chained rows name the exact 0x2200-0x2292 parent row. The native PE parser previously ignored UNW_FLAG_CHAININFO and seeded each row independently. Ghidra source confirms chained rows are fragments: GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java skips them as function starts, and PEx64UnwindInfo.java reads their parent tuple.

The fix decodes aligned AMD64 chain tuples, folds exact parent-linked rows into the root function, and retains the root traversal bound. Post-fix report generation now gives native qsort the exact two oracle body ranges and all 263 instructions; both spurious native-only reports are gone. Native C now reconstructs a substantive sorting routine. Some edges still render generated out-of-bounds warnings and halt_missing() placeholders, so the root ownership and function-count defect is resolved while full C-level parity remains open.

Compare the [oracle qsort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002200.md) with the [post-fix native qsort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002200.md).

### Critical - C2 (resolved): `abort` was truncated before its terminating behavior

Before the fix, `0x140002B38` stopped after two instructions because no-return inference treated an undecoded fallthrough in executable memory as conclusive boundary evidence. The analyzer now defers that evidence until executable code has been decoded. The PDB procedure flag for `_exit` is also preserved, so the regenerated native `abort` body now has the same 20 instructions and body range as Ghidra, and includes the handler, processor-support, fault-reporting, and `_exit(3)` paths. Its no-return flag is false, matching the oracle. Compare the [oracle abort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002B38.md) and [regenerated native abort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002B38.md).

### High - H1 (resolved): Three PDB-named import wrappers were rejected during function creation

The three PDB procedures at `0x140003C8C`, `0x140003CA0`, and `0x140003CA8` were parsed and mapped correctly, but `AnalysisContext::create_function` recognized each `JMP [IAT]` as a thunk and recursively required a local function at the IAT slot. Since that slot contains external import data rather than executable code, creation failed. Function creation now recognizes a resolved imported-symbol slot as an external target, avoids recursing into it, and keeps these wrappers as ordinary functions, matching Ghidra's `thunk=false` classification. The analyzer unit test, full PDB-backed integration test, and selected `function/reports/generate` assertions cover the three seven-byte bodies.

All three reports now exist with the exact oracle entry address, function name, one-instruction count, body range, ordinary kind, and `thunk=false`. Their ABI signatures are carried from the adjacent PDB; H6 below records the completed decompiler-side import-call recovery.

### High - H2 (resolved): `update_entity` preserves its indirect-call arguments after PDB signature import

The regenerated native C now passes `param_1` and the `param_2`-derived damage value to the first virtual call, then passes `param_1` to the second `kind()` call. Its first argument expression is `CONCAT44(in_RDX,param_2)`; Ghidra renders the same low dword and unknown high dword as `CONCAT44(in_register_00000014,param_2)`. The placeholder names differ, but the caller-provided receiver and damage value are present in both bodies. The earlier report described a pre-signature-import output; carrying the PDB prototype into the canonical project view resolved that gap. The report-generation integration test now selects `update_entity` through `function/reports/generate` and asserts both call argument lists. Compare [oracle update_entity](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400012B0.md) with [native update_entity](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400012B0.md).

### High - H3: Highlighted CRT memory helpers still have incomplete bodies (partially resolved)

The fresh selected report generation revealed that the comment-only C output was caused in part by an invalid flow override. `QueryFlowProvider` recognized any mnemonic beginning with `J` as a direct tail jump, so a conditional `Jcc` whose target happened to be a known function entry received `CALL_RETURN`. Ghidra's `Override::CallReturn::performOverride` rejects a `CBRANCH` with `Do not currently support CBRANCH overrides`; this stopped native flow recovery for both functions. The provider now limits this direct override to `FlowKind::branch`, and a focused regression test protects conditional branches from the rewrite. The regenerated C for both functions now reconstructs the small-size switches, bulk vector paths, and large-size dispatch loops instead of falling back to instruction comments.

Remaining H3 gaps are substantial. Fresh native `memset` covers 138 instructions versus 150 in Ghidra, with its `0x140005E70` block stopping at `0x140005ED6` instead of Ghidra's `0x140005F25`. Native `memcpy` covers 284 versus 303 and its `0x140006D70` block stops at `0x140006E14` instead of `0x140006EA0`. Each generated C body still contains 10 `halt_missing()` paths around its large-dispatch jump table and a `Function flows out of bounds` warning. A case-label comparison found every oracle case value in each native body, plus 32 additional native labels; this does not prove that the blocks behind the 10 halt sites are represented. The OTel report trace recorded 12 artificial halts and 258 out-of-bounds edges for each function. The refreshed report set contains two files with `halt_missing()` (20 calls total). See the [oracle memset](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md), [native memset](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140005C80.md), [oracle memcpy](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md), and [native memcpy](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006A70.md).

### High - H4 (resolved): Six Ghidra no-return functions were native-returning

The earlier false-positive native flags have been removed. The six remaining oracle no-return functions now receive the explicit CodeView procedure attribute, and their repaired call flow agrees with Ghidra. The deduplication fix also prevents public symbol aliases from dropping procedure attributes and names. All six report headers now match:

| Address | Function | Ghidra no-return | Native no-return | Ghidra/native instructions | Reports |
|---|---|---:|---:|---:|---|
| `0x140001890` | shutdown_engine | true | true | 3/3 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001890.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001890.md) |
| `0x14000299C` | _invoke_watson | true | true | 16/16 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000299C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000299C.md) |
| `0x14000327C` | _exit | true | true | 3/3 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000327C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000327C.md) |
| `0x140006138` | __std_terminate | true | true | 2/2 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006138.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006138.md) |
| `0x140008CA8` | _CxxThrowException | true | true | 42/42 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008CA8.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008CA8.md) |
| `0x140008D50` | __report_gsfailure | true | true | 61/61 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008D50.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140008D50.md) |

This resolves metadata and caller-flow parity, but it does not finish C reconstruction: highlighted `shutdown_engine` still lowers to `halt_missing()` after an unresolved indirect call, while Ghidra resolves the target as `ExitProcess`. Track that residual under the decompilation/control-flow follow-up rather than treating the matching no-return flag as body parity.

### High - H5: `shutdown_engine` loses its `ExitProcess` call in native C

The function has the same three decoded instructions and body range in both reports, and its no-return metadata now matches. Ghidra resolves the indirect call at `0x140001890` to `ExitProcess(engine_state)`; native C emits a call through `DAT_14000c028`, then reports an out-of-bounds self-flow and substitutes `halt_missing()`. This remains a concrete behavior-recovery gap despite the corrected function flag. Compare the [oracle shutdown_engine report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001890.md) with the [native shutdown_engine report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001890.md).

### High - H6 (resolved for the highlighted wrappers): Imported one-instruction tail calls lost their identity and ABI arguments

The regression is fixed for exact one-instruction PE IAT wrappers. `SymbolStateChanged` schema v2 now preserves address space, external identity, kind, primary status, provenance, priority, and superseded identity across project replay; the reducer keeps v1 compatibility and recovers stable legacy import/PDB categories. The decompiler adapter resolves a target only when the root body has one recorded instruction, its unconditional `JMP` decodes to `BRANCHIND`, and that operand exactly matches an `external`/`import` project symbol. It gives the slot the imported export name, reuses the wrapper's PDB ABI, and applies `callreturn` flow so the call result reaches the wrapper return. The body-size limit prevents a larger routine's own unrelated ABI from being assigned to a tail-called API.

Regenerated reports now show `FlsGetValue(param_1)`, `FlsSetValue(param_1,param_2)`, and `InitializeCriticalSectionEx(param_1,param_2,param_3)`, with each returned value preserved. The highlighted `snapshot_kernel_api_tail` also resolves to `GetCurrentProcessId()` and returns its result. These four generated C bodies no longer contain the unresolved indirect-jump warning. The oracle's three CRT wrapper reports omit explicit call arguments, while the native reports preserve the available PDB wrapper arguments; this intentional output refinement retains the known ABI behavior. The project's `uint8` and `int4` aliases remain unchanged. The larger `_invoke_watson` body keeps its two `TerminateProcess` inputs instead of borrowing its own zero-parameter signature. General external API prototype discovery and imported branches inside multi-instruction functions remain outside this fix.

The `function/reports/generate` RPC regression checks all three CRT wrappers and `_invoke_watson`; the full report-generation test protects the same multi-instruction boundary. Runtime replay, exact-slot provider filtering, native decompiler output, and the full backend suite also cover the change. Compare [native FlsGetValue](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C8C.md), [oracle FlsGetValue](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C8C.md), [native FlsSetValue](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA0.md), [oracle FlsSetValue](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA0.md), [native InitializeCriticalSectionEx](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA8.md), [oracle InitializeCriticalSectionEx](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA8.md), and the [native snapshot kernel API tail](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400015C0.md) beside its [oracle report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400015C0.md).

### High - H7: `_fflush_nolock` no longer ties its callee argument to the checked stream pointer

The current regenerated native C checks `param_1` for null and reads a field at `param_1 + 0x14`, but passes `in_XMM0_Qa` as the first argument to `__acrt_stdio_flush_nolock`. The oracle passes the same `_iobuf * param_1` value to the callee and the later stream operations. The previous native snapshot passed `param_1` to that call, so the output changed when the three new function entries were added even though `_fflush_nolock`'s body range and instruction count did not change. Its return and argument types remain unresolved as well. Compare the [oracle `_fflush_nolock`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140009BD8.md) with the [current native report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140009BD8.md); source analysis must determine whether the register-based value reflects another valid call contract or a genuine decompiler regression before adjusting this output.

### High - H8: C++ member signatures lose the receiver and source return/parameter types (resolved)

**Resolved by the current PDB member-signature change.** `LF_MFUNCTION` receiver, explicit arguments, calling convention, and constructor state now reach canonical function prototypes. The regenerated [native add](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001070.md) reports `int4 __thiscall` with an explicit `Calculator * this` receiver and two `int4` arguments; the [Asset constructor](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001E90.md) returns `Asset *` and carries its receiver and `uint4` argument; [Entity::kind](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002090.md) returns a pointer and preserves the receiver. Their body ranges remain aligned with the [Ghidra reports](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001070.md), [constructor oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001E90.md), and [kind oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002090.md). TTD snapshot targets use matching PDB object extents for roots and resolved direct member calls; dynamically dispatched members retain a minimal synthetic receiver extent to support derived runtime objects. The `Global` namespace and `FUN_` C-body naming remain readability differences, and `int4`/`uint4` spellings follow the project's intentional alias policy.

### Medium - M1: Body ranges and instruction coverage differ at 5 shared entries

The appendix records the 5 shared entries whose body-range string and original-instruction count both differ. The largest losses are `memcpy` (303 vs 284) and `memset` (150 vs 138); `switch_mode` has 25 vs 9 instructions because native body ownership excludes the inline jump-table gap. The range/count differences for `_invalid_parameter_internal`, `abort`, `raise`, and `FindHandler<__FrameHandler3>` resolved after the PDB function names and no-return flow became available. Two remaining guard-dispatch entries still differ by one byte or one instruction.

### Medium - M2: Names still differ at 104 shared entries

The current native names differ from the oracle at 104 shared addresses, down from 165; none remain address-generated `FUN_*` names. Most remaining differences are qualified native names versus shorter oracle labels or different demangled spellings. Treat name differences as readability and navigation gaps only after verifying the body entry; do not infer a type defect from `int4` or `uint8`.

### Low - L1: `switch_mode` excludes the inline jump-table gap from its body

`switch_mode` has an oracle range of `0x1400011E0-0x140001230`, while native analysis reports code ranges `0x1400011E0-0x1400011FA` and `0x14000122B-0x140001230`; native C still reconstructs all eight cases and the default result. The gap contains the inline jump table, so this is a body ownership/listing convention discrepancy pending closer comparison, not evidence that the switch behavior is absent.

## Previously Oracle-Only Entries (Now Recovered)

All entries below are now present in the native corpus with matching addresses, names, body ranges, and instruction counts. Their native function metadata carries the PDB ABI signatures, and H6 now preserves their imported call names, arguments, and return flow in generated C.

| Address | Oracle name | Oracle body range | Oracle instructions | Report |
| --- | --- | --- | ---: | --- |
| `0x140003C8C` | `__acrt_FlsGetValue` | `0x140003C8C-0x140003C92` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C8C.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C8C.md) |
| `0x140003CA0` | `__acrt_FlsSetValue` | `0x140003CA0-0x140003CA6` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA0.md) |
| `0x140003CA8` | `__acrt_InitializeCriticalSectionEx` | `0x140003CA8-0x140003CAE` | 1 | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA8.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA8.md) |

## Native-Only Entries

There are no native-only entry addresses after chained qsort rows were folded into their parent function. The two previous entries, 0x140002292 and 0x140002578, were fragments inside the oracle qsort body and are now absent from the regenerated native corpus.

There are also no current oracle-only entries: the native and Ghidra inventories now both contain 356 functions. The three addresses in the resolved-entry table above previously lacked native functions.

## Shared-Entry Range / Instruction Differences

Every row below differs in both the body-range string and the original-instruction count. The two largest losses remain `memset` and `memcpy`; small one-byte or two-byte differences need local instruction review before treating them as behavior defects.

| Address | Oracle name | Oracle range / instructions | Native range / instructions | Difference | Reports |
|---|---|---|---|---|---|
| `0x1400011E0` | switch_mode | 0x1400011E0-0x140001230 / 25 | 0x1400011E0-0x1400011FA, 0x14000122B-0x140001230 / 9 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400011E0.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400011E0.md) |
| `0x140005C80` | memset | 0x140005C80-0x140005CE0, 0x140005CF0-0x140005CFC, 0x140005D00-0x140005D2E, 0x140005D30-0x140005E16, 0x140005E70-0x140005F25, 0x140005F30-0x140005FCA / 150 | 0x140005C80-0x140005CE0, 0x140005CF0-0x140005CFC, 0x140005D00-0x140005D2E, 0x140005D30-0x140005E16, 0x140005E70-0x140005ED6, 0x140005F30-0x140005FCA / 138 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140005C80.md) |
| `0x140006A70` | memcpy | 0x140006A70-0x140006A9E, 0x140006AA0-0x140006ADE, 0x140006AE0-0x140006B1E, 0x140006B20-0x140006B8E, 0x140006B90-0x140006CE4, 0x140006D70-0x140006EA0, 0x140006EB0-0x140006F88, 0x140007000-0x140007042, 0x140007050-0x1400070E4 / 303 | 0x140006A70-0x140006A9E, 0x140006AA0-0x140006ADE, 0x140006AE0-0x140006B1E, 0x140006B20-0x140006B8E, 0x140006B90-0x140006CE4, 0x140006D70-0x140006E14, 0x140006EB0-0x140006F88, 0x140007000-0x140007042, 0x140007050-0x1400070E4 / 284 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006A70.md) |
| `0x14000B400` | _guard_dispatch_icall_nop | 0x14000B400-0x14000B400 / 0 | 0x14000B400-0x14000B401 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B400.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B400.md) |
| `0x14000B420` | _guard_xfg_dispatch_icall_nop | 0x14000B420-0x14000B420 / 0 | 0x14000B420-0x14000B425 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B420.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B420.md) |

## Detailed Comparison Notes

- Four highlighted filler functions (`filler_engine_a` through `filler_engine_d`) are Ghidra `NO_ADDRESS` stubs rather than native function entries; they are not part of the address-count mismatch.
- `snapshot_static_qsort` now has a non-empty body with the same range and instruction count as the oracle, and its validation/return behavior is substantively similar.
- qsort now has one root function with exact oracle ranges and instruction coverage; its C report still has unresolved out-of-bounds/halt_missing paths.
- `abort` now has the same 20-instruction range as the oracle after the `_exit` CodeView no-return flag was recovered. All six remaining Ghidra no-return flags now match natively; `shutdown_engine` still contains a `halt_missing()` decompilation path.
- `update_entity` now carries its receiver and `param_2`-derived damage value into both virtual calls; the unknown upper half of the 64-bit damage argument remains an equivalent oracle/native placeholder. `memset` and `memcpy` remain incomplete, and their refreshed reports contain 10 `halt_missing()` paths each.
- Names differ at 104 entries, with no address-generated FUN_* names remaining. The project's `int4` and `uint8` typedefs remain intentional and are excluded from the bug list.

## Next Actions

1. Improve `memset` and `memcpy` control-flow recovery, then triage the remaining `halt_missing()` reports; include `shutdown_engine`'s unresolved indirect `ExitProcess` call (H3/H5).
2. Trace `_fflush_nolock`'s changed call argument through low P-code, parameter identity, and analyzer events; keep or revert the generated change based on that evidence (H7).
3. Investigate the remaining 5 range/count differences, prioritizing `memcpy` and `memset` before small guard-dispatch boundary deltas.
4. Review the 104 name-only differences without changing the intentional `int4`/`uint8` typedefs.

## Validation Performed for This Report

- Parsed the current generated corpus after the import-thunk fix: 356 oracle reports, 356 native reports, 356 shared entry addresses, and no oracle-only or native-only addresses. All seven prior missing entries now have native reports.
- Compared shared report headers after selected regeneration: 5 entries differ in body ranges and instruction counts; 104 names differ and no native names remain address-generated `FUN_*`; all no-return flags match. Empty native C bodies remain at 0; two refreshed reports contain `halt_missing()` (20 calls total).
- The latest complete RPC report-generation test regenerated all reports through `function/reports/generate`, selected all six PDB no-return functions, and selected the three recovered import wrappers by their fresh function IDs. The wrappers' Markdown names, ordinary kind, `thunk=false`, exact seven-byte bodies, PDB return types, parameter order, and calling convention match the available CodeView facts. H6 now also preserves all three imported API names, wrapper arguments, and result flow; `snapshot_kernel_api_tail` resolves to `GetCurrentProcessId()`. `_invoke_watson` retains its two indirect-call arguments because its larger body does not borrow its root ABI as an imported API prototype. `__vcrt_getptd` remains `No return: false`; native `abort` has the same range and 20 instructions as Ghidra. Native qsort still matches the oracle ranges and 263 original instructions; reports for its two chained fragments remain absent.
- The generated corpus also adds caller/callee links to six affected reports. `_fflush_nolock` retains its exact range and count but its C call argument changed from `param_1` to `in_XMM0_Qa`; this unclassified C-level difference is documented as H7 for follow-up.
- H2 was rechecked against the current native body after signature propagation. The first virtual call passes `param_1` and `CONCAT44(in_RDX,param_2)`, and the second passes `param_1`; these correspond to the oracle receiver and damage arguments, with only the architecture-specific placeholder spelling differing. A new selected RPC assertion protects the two indirect call argument lists.
- The execution report records the build/test commands and durations for PE, analyzer, project, and RPC validation.
- Post-signature report generation retained the 356/356 function inventory and produced the three explicit wrapper signatures. The `uint8` and `int4` alias differences from Oracle remain intentional and were not changed. The final regenerated corpus changes exactly four imported tail-call C bodies: the three H6 wrappers and `snapshot_kernel_api_tail`; the integration golden changes only the added symbol-event schema-v2 metadata.
- `$env:CTEST_PARALLEL_LEVEL='1'; .\build.bat all --test` passed all 59/59 CTest targets after H6, including all 145 RPC GoogleTests and the full Markdown report-generation test (RPC target: 343.29 seconds; full CTest: 426.46 seconds; command: 472.56 seconds).
- Added H8 after rechecking the highlighted reports: the `add`, `Asset` constructor, and `Entity::kind` ranges and instruction counts match, but native prototypes lose the receiver and/or source return and parameter types. This is separate from the 104 name-only differences.
- Regenerated the same member reports after the H8 implementation. All three native prototypes now preserve member calling convention and receiver, with the constructor pointer return and the `kind` pointer return restored. The intentional `int4`/`uint4` project type spellings and the namespace/C-body name differences remain documented.
