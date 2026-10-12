# Ghidra Oracle vs Native Function Report Findings

## Scope and Baseline

This comparison uses reports for `services/analyzers/tests/data/test_analyzers_integration.exe`:

- Oracle: [`tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/SUMMARY.md), generated with Ghidra 12.1.3 on 2026-10-10. It records 356 local functions and input SHA-256 `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`.
- Current native baseline: [`runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md`](../runtime/rpc/tests/reports/native-function-report-generation/SUMMARY.md), generated through `function/reports/generate` with `pdb-universal.pdbPath` set to the adjacent fixture PDB. It records 356 local functions after preserving duplicate CodeView procedure records and treating imports as external thunk targets.
- The PDB sidecar exists beside the executable. The report-generation test omits `pdb-msdia` because it requires machine-registered DIA COM and has separate tests.

The latest full-corpus RPC regeneration produced 356 Ghidra functions and 356 native functions with 356 shared entry addresses and no missing or extra reports. Two Windows guard-dispatch stubs differ in body range and instruction count: native decoding captures the actual indirect `JMP` instructions at `0x14000B400` and `0x14000B420`, while Ghidra records one-byte bodies and emits unresolved-jump C. The PDB namespace/signature refresh changed 98 names and reduced the raw Name-line mismatch count from 101 to three scalar-deleting-destructor rows; those three contain malformed Ghidra Markdown code-span escaping, while function identity and namespace are otherwise the same. All 356 native report titles and C declarations now use readable names, including the screenshot example `__acrt_errno_map_os_error_ptd`. All six no-return flags match. A corpus scan found no native `halt_missing()` placeholders and no `Function flows out of bounds` warnings.

The report treats `int4` and `uint8` spellings as intentional project choices, per the user instruction. Signature text differences and namespace qualification differences are not defects by themselves.

## Input Alignment Correction

The initial native report-generation test selected pdb-universal without a `pdbPath`, so the analyzer exited with `path_missing` while Ghidra found the adjacent PDB automatically. That first corpus recorded 340 native functions, 18 oracle-only entries, and 295 name differences among shared addresses. Passing the adjacent PDB explicitly produced 351 functions and 7 oracle-only entries, including all four highlighted virtual `kind()` implementations. The chained-unwind fix removed two qsort fragments, leaving 349 functions. The PDB parser correction prevents `S_PUB32` aliases from replacing same-address `S_GPROC32` records during deduplication; four formerly missing CRT procedures are now created/named from their procedure records, and native `FUN_*` names have dropped from 65 to zero. The import-thunk fix now creates the remaining three procedures from PDB symbols without trying to decode their non-executable IAT slots, bringing the native count to 356.

## Prioritized Findings

### Critical - C1 (resolved): Chained unwind rows split qsort and hid its implementation

Before the fix, native analysis split qsort at 0x140002200 into a 37-instruction root and two spurious entries at 0x140002292 and 0x140002578. The report-generation decompilation for the root was empty, even though Ghidra identified one 263-instruction function across 0x140002200-0x14000244B and 0x140002450-0x140002597. The split dropped a tested sorting implementation from its owning report.

The PE exception table has a normal runtime row at RVA 0x2200 followed by rows at 0x2292-0x2578 and 0x2578-0x2598. Both chained rows name the exact 0x2200-0x2292 parent row. The native PE parser previously ignored UNW_FLAG_CHAININFO and seeded each row independently. Ghidra source confirms chained rows are fragments: GHIDRA_SOURCE_DIR/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/pe/ImageRuntimeFunctionEntries_X86.java skips them as function starts, and PEx64UnwindInfo.java reads their parent tuple.

The fix decodes aligned AMD64 chain tuples, folds exact parent-linked rows into the root function, and retains the root traversal bound. Post-fix report generation now gives native qsort the exact two oracle body ranges and all 263 instructions; both spurious native-only reports are gone. Native C reconstructs a substantive sorting routine, and the latest corpus has no out-of-bounds-flow warnings or `halt_missing()` placeholders.

Compare the [oracle qsort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002200.md) with the [post-fix native qsort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002200.md).

### Critical - C2 (resolved): `abort` was truncated before its terminating behavior

Before the fix, `0x140002B38` stopped after two instructions because no-return inference treated an undecoded fallthrough in executable memory as conclusive boundary evidence. The analyzer now defers that evidence until executable code has been decoded. The PDB procedure flag for `_exit` is also preserved, so the regenerated native `abort` body now has the same 20 instructions and body range as Ghidra, and includes the handler, processor-support, fault-reporting, and `_exit(3)` paths. Its no-return flag is false, matching the oracle. Compare the [oracle abort report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002B38.md) and [regenerated native abort report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002B38.md).

### High - H1 (resolved): Three PDB-named import wrappers were rejected during function creation

The three PDB procedures at `0x140003C8C`, `0x140003CA0`, and `0x140003CA8` were parsed and mapped correctly, but `AnalysisContext::create_function` recognized each `JMP [IAT]` as a thunk and recursively required a local function at the IAT slot. Since that slot contains external import data rather than executable code, creation failed. Function creation now recognizes a resolved imported-symbol slot as an external target, avoids recursing into it, and keeps these wrappers as ordinary functions, matching Ghidra's `thunk=false` classification. The analyzer unit test, full PDB-backed integration test, and selected `function/reports/generate` assertions cover the three seven-byte bodies.

All three reports now exist with the exact oracle entry address, function name, one-instruction count, body range, ordinary kind, and `thunk=false`. Their ABI signatures are carried from the adjacent PDB; H6 below records the completed decompiler-side import-call recovery.

### High - H2 (resolved): `update_entity` preserves its indirect-call arguments after PDB signature import

The regenerated native C now passes `param_1` and the `param_2`-derived damage value to the first virtual call, then passes `param_1` to the second `kind()` call. Its first argument expression is `CONCAT44(in_RDX,param_2)`; Ghidra renders the same low dword and unknown high dword as `CONCAT44(in_register_00000014,param_2)`. The placeholder names differ, but the caller-provided receiver and damage value are present in both bodies. The earlier report described a pre-signature-import output; carrying the PDB prototype into the canonical project view resolved that gap. The report-generation integration test now selects `update_entity` through `function/reports/generate` and asserts both call argument lists. Compare [oracle update_entity](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400012B0.md) with [native update_entity](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400012B0.md).

### High - H3 (resolved): Highlighted CRT memory helpers had incomplete bodies

The first H3 correction restricted `CALL_RETURN` to unconditional `FlowKind::branch`; the second recovered every eligible jump table, including `memset`'s second table; the third follows an exact child function body only when a direct branch targets that child's entry. Current reports now match Ghidra's body ranges for both helpers, retain their 240 switch labels, and decompile scalar fallback loops. The full native corpus has zero `halt_missing()` call sites and zero out-of-bounds-flow warnings. Focused analyzer and decompiler tests cover the three fixes. See the [oracle memset](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md), [native memset](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140005C80.md), [oracle memcpy](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md), and [native memcpy](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140006A70.md).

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

The regenerated `shutdown_engine` report now resolves the call as `ExitProcess(engine_state)`, matching Ghidra's target and argument. The C body has no `halt_missing()` or out-of-bounds warning, so both no-return metadata and the highlighted terminating behavior match.

### High - H5 (resolved): `shutdown_engine` loses its `ExitProcess` call in native C

The function has the same three decoded instructions and body range in both reports, and its no-return metadata matches. Current native C resolves `ExitProcess(engine_state)` and contains no halt or flow-bound warning. Compare the [oracle shutdown_engine report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001890.md) with the [native shutdown_engine report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001890.md).

### High - H6 (resolved for the highlighted wrappers): Imported one-instruction tail calls lost their identity and ABI arguments

The regression is fixed for exact one-instruction PE IAT wrappers. `SymbolStateChanged` schema v2 now preserves address space, external identity, kind, primary status, provenance, priority, and superseded identity across project replay; the reducer keeps v1 compatibility and recovers stable legacy import/PDB categories. The decompiler adapter resolves a target only when the root body has one recorded instruction, its unconditional `JMP` decodes to `BRANCHIND`, and that operand exactly matches an `external`/`import` project symbol. It gives the slot the imported export name, reuses the wrapper's PDB ABI, and applies `callreturn` flow so the call result reaches the wrapper return. The body-size limit prevents a larger routine's own unrelated ABI from being assigned to a tail-called API.

Regenerated reports now show `FlsGetValue(param_1)`, `FlsSetValue(param_1,param_2)`, and `InitializeCriticalSectionEx(param_1,param_2,param_3)`, with each returned value preserved. The highlighted `snapshot_kernel_api_tail` also resolves to `GetCurrentProcessId()` and returns its result. These four generated C bodies no longer contain the unresolved indirect-jump warning. The oracle's three CRT wrapper reports omit explicit call arguments, while the native reports preserve the available PDB wrapper arguments; this intentional output refinement retains the known ABI behavior. The project's `uint8` and `int4` aliases remain unchanged. The larger `_invoke_watson` body keeps its two `TerminateProcess` inputs instead of borrowing its own zero-parameter signature. General external API prototype discovery and imported branches inside multi-instruction functions remain outside this fix.

The `function/reports/generate` RPC regression checks all three CRT wrappers and `_invoke_watson`; the full report-generation test protects the same multi-instruction boundary. Runtime replay, exact-slot provider filtering, native decompiler output, and the full backend suite also cover the change. Compare [native FlsGetValue](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003C8C.md), [oracle FlsGetValue](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C8C.md), [native FlsSetValue](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA0.md), [oracle FlsSetValue](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA0.md), [native InitializeCriticalSectionEx](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140003CA8.md), [oracle InitializeCriticalSectionEx](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA8.md), and the [native snapshot kernel API tail](../runtime/rpc/tests/reports/native-function-report-generation/FUN_1400015C0.md) beside its [oracle report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400015C0.md).

### High - H7 (resolved): `_fflush_nolock` no longer ties its callee argument to the checked stream pointer

The latest native report passes the checked `param_1` stream pointer to `__acrt_stdio_flush_nolock`, matching Ghidra's data flow. The previous `in_XMM0_Qa` argument is absent. The function's source-level type recovery remains a readability difference, but the recorded callee argument is no longer a behavior discrepancy. Compare the [oracle `_fflush_nolock`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140009BD8.md) with the [current native report](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140009BD8.md).

### High - H8: C++ member signatures lose the receiver and source return/parameter types (resolved)

**Resolved by the current PDB member-signature change.** `LF_MFUNCTION` receiver, explicit arguments, calling convention, and constructor state now reach canonical function prototypes. The regenerated [native add](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001070.md) reports `int4 __thiscall` with an explicit `Calculator * this` receiver and two `int4` arguments; the [Asset constructor](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140001E90.md) returns `Asset *` and carries its receiver and `uint4` argument; [Entity::kind](../runtime/rpc/tests/reports/native-function-report-generation/FUN_140002090.md) returns a pointer and preserves the receiver. Their body ranges remain aligned with the [Ghidra reports](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001070.md), [constructor oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140001E90.md), and [kind oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002090.md). TTD snapshot targets use matching PDB object extents for roots and resolved direct member calls; dynamically dispatched members retain a minimal synthetic receiver extent to support derived runtime objects. The `Global` namespace and `FUN_` C-body naming remain readability differences, and `int4`/`uint4` spellings follow the project's intentional alias policy.

### Medium - M1 (closed: valid native instructions exceed Ghidra listing coverage)

The three former large differences (`switch_mode`, `memset`, and `memcpy`) now match Ghidra's ranges and instruction coverage. The only range/count differences are the guard stubs at `0x14000B400` and `0x14000B420`. Their bytes are valid x64 indirect jumps: `FF E0` (`JMP RAX`) and `FF 25 C2 0D 00 00` (`JMP qword ptr [RIP+0xDC2]`, through `0x14000C1E8`). The native low P-code records one `BRANCHIND` instruction at each entry and native C expresses the same unresolved indirect-jump behavior that Ghidra emits. Ghidra reports one-address bodies and zero listing instructions for both. Its report generator directly iterates listing instructions inside each function body, so this is not a report-export omission. Ghidra's `ControlFlowGuard.markupCfgFunction` only labels and marks the load-config check/dispatch pointer, and does not define special handling for the `_nop` aliases. There is no correctness reason to discard the two valid native instructions to copy Ghidra's empty listing; retain the more complete native bodies.

### Medium - M2 (resolved semantically): Three raw Name-line differences are Markdown escaping artifacts

The PDB namespace change separates the method basename from its namespace and reduces the raw report Name-line mismatch count from 101 to three. The remaining rows are the scalar-deleting destructors at `0x140008204`, `0x140008248`, and `0x140008FB0`: the native report safely escapes the leading backtick with a double-backtick code span, while Ghidra emits a malformed one. Both reports identify the same destructor in `std::bad_exception`, so changing the symbol name or deliberately emitting invalid Markdown would damage the report without improving function identity. No primary name falls back to `FUN_*` or remains in Microsoft decorated form, and all 356 generated C declarations carry their readable function identifiers. The intentional `int4` and `uint8` typedefs remain unchanged.

### Medium - M3 (resolved): `FUN_140003C30` omitted the guard-dispatch tail callee from report relationships

The direct `JMP` at `0x140003C7C` leaves `FUN_140003C30`'s body and targets the `_guard_dispatch_icall` function entry at `0x14000B3E0`. Ghidra's `FunctionDB.getCalledFunctions` follows references marked as calls, and its report includes that callee. Native report relationships now treat an unconditional branch to a different local function entry outside the caller's body as a tail call. The focused RPC regression confirms that cross-function tail branches are listed, while an overlapping/in-body branch is not. Fresh `function/reports/generate` output now lists both `try_get_function_slow` and `_guard_dispatch_icall`; the complete relationship section matches the oracle. The C body remains the correct `(*pcVar1)(...)` indirect call and contains no `func_0x00014000b3e0` call expression.

### Low - L1 (resolved): `switch_mode` excludes the inline jump-table gap from its body

The current oracle and native reports both use range `0x1400011E0-0x140001230` and 25 instructions. Native C reconstructs all eight cases and the default result.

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

The only rows below are the two guard-dispatch stubs whose native bytes decode as valid indirect jumps while Ghidra lists no instructions. Their body-size differences do not represent lost native code or different decompiled behavior.

| Address | Oracle name | Oracle range / instructions | Native range / instructions | Difference | Reports |
|---|---|---|---|---|---|
| `0x14000B400` | _guard_dispatch_icall_nop | 0x14000B400-0x14000B400 / 0 | 0x14000B400-0x14000B401 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B400.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B400.md) |
| `0x14000B420` | _guard_xfg_dispatch_icall_nop | 0x14000B420-0x14000B420 / 0 | 0x14000B420-0x14000B425 / 1 | body range, instruction count | [oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B420.md), [native](../runtime/rpc/tests/reports/native-function-report-generation/FUN_14000B420.md) |

## Detailed Comparison Notes

- Four highlighted filler functions (`filler_engine_a` through `filler_engine_d`) are Ghidra `NO_ADDRESS` stubs rather than native function entries; they are not part of the address-count mismatch.
- The two remaining body-range/count differences are valid x64 indirect jumps at `0x14000B400` and `0x14000B420`; keeping the decoded instructions improves native coverage over the current Ghidra listing.
- `snapshot_static_qsort` now has a non-empty body with the same range and instruction count as the oracle, and its validation/return behavior is substantively similar.
- qsort now has one root function with exact oracle ranges and instruction coverage. A full scan of current native reports finds no `halt_missing()` or out-of-bounds-flow warnings.
- `abort` now has the same 20-instruction range as the oracle after the `_exit` CodeView no-return flag was recovered. All six Ghidra no-return flags match natively; `shutdown_engine` resolves `ExitProcess(engine_state)`.
- `update_entity` carries its receiver and `param_2`-derived damage value into both virtual calls; the unknown upper half of the 64-bit damage argument remains an equivalent oracle/native placeholder. `memset` and `memcpy` now match Ghidra's ranges and reconstruct their scalar fallback loops.
- The three raw Name-line differences at the scalar-deleting destructors are malformed Ghidra Markdown escaping, not a function-identity difference. No function heading or C declaration falls back to a decorated or address name. The project's `int4` and `uint8` typedefs remain intentional and are excluded from the bug list.

## Remaining Differences

No material function inventory, boundary, no-return, name identity, or decompilation discrepancy remains in the prioritized corpus. The two guard-stub ranges are retained as valid native instructions where Ghidra has no listing coverage. Three raw destructor Name-line comparisons differ only because the Ghidra reports contain malformed Markdown code-span escaping; the symbol identity matches and native Markdown remains valid.

## Validation Performed for This Report

- Parsed the current generated corpus after the import-thunk fix: 356 oracle reports, 356 native reports, 356 shared entry addresses, and no oracle-only or native-only addresses. All seven prior missing entries now have native reports.
- A fresh full-corpus comparison found 356 shared entries, no missing/extra reports, two retained range/count differences (`0x14000B400` and `0x14000B420`), three raw Name-line differences caused by Ghidra destructor code-span escaping, all no-return flags equal, zero `halt_missing()` sites, and zero out-of-bounds-flow warnings. All 356 saved titles match their Name field and entry address; all 356 summary links exist, and no saved C declaration falls back to an address name for a named function. A PE section parser verified the native bytes at both guard entries; inspection of `run_ghidra.py::render_low_pcode` confirmed Ghidra counts only instructions returned by its listing iterator, and `ControlFlowGuard.java::markupCfgFunction` does not special-case the `_nop` aliases.
- The latest complete RPC report-generation test regenerated all reports through `function/reports/generate`, selected all six PDB no-return functions, and selected the three recovered import wrappers by their fresh function IDs. The wrappers' Markdown names, ordinary kind, `thunk=false`, exact seven-byte bodies, PDB return types, parameter order, and calling convention match the available CodeView facts. H6 now also preserves all three imported API names, wrapper arguments, and result flow; `snapshot_kernel_api_tail` resolves to `GetCurrentProcessId()`. `_invoke_watson` retains its two indirect-call arguments because its larger body does not borrow its root ABI as an imported API prototype. `__vcrt_getptd` remains `No return: false`; native `abort` has the same range and 20 instructions as Ghidra. Native qsort still matches the oracle ranges and 263 original instructions; reports for its two chained fragments remain absent.
- The generated corpus also adds caller/callee links to six affected reports. The current `_fflush_nolock` C call passes `param_1`, matching Ghidra; its earlier `in_XMM0_Qa` output was resolved under H7.
- H2 was rechecked against the current native body after signature propagation. The first virtual call passes `param_1` and `CONCAT44(in_RDX,param_2)`, and the second passes `param_1`; these correspond to the oracle receiver and damage arguments, with only the architecture-specific placeholder spelling differing. A new selected RPC assertion protects the two indirect call argument lists.
- The execution report records the build/test commands and durations for PE, analyzer, project, and RPC validation.
- Post-signature report generation retained the 356/356 function inventory and produced the three explicit wrapper signatures. The `uint8` and `int4` alias differences from Oracle remain intentional and were not changed. The final regenerated corpus changes exactly four imported tail-call C bodies: the three H6 wrappers and `snapshot_kernel_api_tail`; the integration golden changes only the added symbol-event schema-v2 metadata.
- `$env:CTEST_PARALLEL_LEVEL='1'; .\build.bat all --test` passed all 59/59 CTest targets after H6, including all 145 RPC GoogleTests and the full Markdown report-generation test (RPC target: 343.29 seconds; full CTest: 426.46 seconds; command: 472.56 seconds).
- Added H8 after rechecking the highlighted reports: the `add`, `Asset` constructor, and `Entity::kind` ranges and instruction counts match, but native prototypes lose the receiver and/or source return and parameter types. At that earlier snapshot, there were 104 name-only differences; the next complete comparison recorded 107 before the selected readable-PDB-label fix reduced the current count to 101.
- M3 was resolved after the full-corpus regeneration by recognizing cross-function tail branches and regenerating `FUN_140003C30` through `function/reports/generate`. RPC operation `op_ad55c25353514abfb856c65242cb8027`, trace `00446c0de0ec887289e997ca353b1f88`, generated 1/356 report. The complete stored relationship section matches Ghidra exactly; the fresh C section also matches the checked-in C output and continues to render `(*pcVar1)(...)` without the old synthetic function call.
- Regenerated the same member reports after the H8 implementation. All three native prototypes now preserve member calling convention and receiver, with the constructor pointer return and the `kind` pointer return restored. The intentional `int4`/`uint4` project type spellings and the namespace/C-body name differences remain documented.
