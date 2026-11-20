# Refreshed Migration Comparison: 356 Functions vs. Ghidra

## Task Statement

In worktree `C:\RE\wt\imported-api-runtime`, freshly launch `dev:extension:migration`, use `rpc-agent.bat` to decompile all 356 functions, and carefully compare every regenerated `.cpp` with its matching Ghidra oracle report. Produce an English Markdown report in this worktree listing every function with substantive differences and describing them. Separately quantify which discrepancies in the previous Downloads report were fixed. Do not change implementation code; only perform the requested launch/decompilation and create or update analysis reports.

## Scope and Evidence

- Fresh materialized source: `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-k2b6L6\recode\functions`.
- Ghidra oracle: `C:\RE\re\tests\ghidra_analysis_oracle\data\report\analyzers_integration`. This read-only directory is in the main checkout, not this worktree.
- Previous comparison: `C:\Users\Fleynaro\Downloads\2026-11-19_23-53-01_migration-ghidra-function-comparison.md`.
- Coverage: 356 generated function directories, 356 `.cpp` files, and 356 matching oracle reports; no function or report was missing.
- The previous migration workspace in Downloads has been removed. The before/after count below checks each discrepancy enumerated by the previous report against the fresh output; it is not a raw diff against the former generated workspace.
- Namespaces, aliases, compiler temporaries, ABI-lowered spellings, and equivalent control-flow structuring are not substantive by themselves. Whole-set token, statement, control-flow, unresolved-flow, and call-site scans screened the sources; candidate differences were checked directly in the matching function and oracle bodies.

## Summary

Fresh decompilation completed for all 356 functions with zero RPC task failures. Direct comparison confirmed **11 substantive differences** across 11 generated functions: seven omitted indirect callback invocations, one missing resolved-function branch in `FlsGetValue`, and three functions whose generated bodies stop at `re::halt_missing()`. Three related guard-thunk artifacts expose unknown indirect control flow in Ghidra but materialize as empty compile-only fallbacks; they are reported separately as unresolved differences.

Of the 13 substantive discrepancies recorded in the previous Downloads report, **10 are fixed and 3 remain**. The five hidden-return declaration forms in that report were classified there as surface/ABI spelling differences, not substantive failures, and are excluded from this count.

## Findings

### 1. Indirect callback calls are omitted at guarded call sites

In the following seven functions, Ghidra invokes a function pointer. Fresh migration output emits only `guard::dispatch_icall_()` (and in four cases reads an `extraout_RAX` temporary afterward). The generated dispatch support resolves to an empty compile-only `dispatch_icall_nop` fallback, so the visible callback invocation and its arguments are absent.

| Function | Fresh migration output | Ghidra oracle call | Difference |
|---|---|---|---|
| [FUN_1400028C4](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400028C4/FUN_1400028C4.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400028C4.md>) — `_invalid_parameter_internal` | `guard::dispatch_icall_();` | `(*p_Var4)(param_1,param_2,param_3,param_4,param_5);` | Omits the configured invalid-parameter handler and its five arguments. |
| [FUN_140003218](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003218/FUN_140003218.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003218.md>) — `try_cor_exit_process` | `guard::dispatch_icall_();` | `(*pFVar2)((ulonglong)param_1);` | Does not call `CorExitProcess` returned by `GetProcAddress`. |
| [FUN_140003300](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003300/FUN_140003300.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003300.md>) — `raise` | `guard::dispatch_icall_();` in both branches | `(*p_Var7)(8);` or `(*p_Var7)(param_1);` | Omits the signal handler in both paths. |
| [FUN_140003C30](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003C30/FUN_140003C30.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C30.md>) — `AppPolicyGetProcessTerminationMethodInternal` | `guard::dispatch_icall_(); return extraout_RAX;` | `(*pcVar2)(0xfffffffffffffffa,param_1);` | Omits the resolved API call and reads the return from an extra-output temporary. |
| [FUN_140003CB0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CB0.md>) — `LCMapStringEx` | `guard::dispatch_icall_(); iVar1 = extraout_RAX;` | `(*pcVar2)(param_1,param_2,param_3,param_4,param_5,param_6,param_7,param_8,param_9);` | Omits the dynamic call and all nine arguments. |
| [FUN_140003DA4](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003DA4.md>) — `LocaleNameToLCID` | `guard::dispatch_icall_(); uVar1 = extraout_RAX;` | `(*pcVar2)(param_1,param_2);` | Omits the resolved API call and both arguments. |
| [FUN_1400052B0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400052B0.md>) — `_callnewh` | `guard::dispatch_icall_(); uVar2 = (uint4)(extraout_RAX != 0);` | `iVar1 = (*p_Var2)(param_1);` | Does not call the configured new-handler callback, then tests its result as an extra output. |

Representative call-site contrast ([FUN_140003DA4](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003DA4.md>)):

```cpp
// Fresh migration
guard::dispatch_icall_();
uVar1 = extraout_RAX;
```

```c
// Ghidra oracle
uVar1 = (*pcVar2)(param_1,param_2);
```

### 2. Guard thunks become no-op compile-only fallbacks

| Function | Fresh migration body | Ghidra oracle body | Assessment |
|---|---|---|---|
| [FUN_14000B3E0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_14000B3E0/FUN_14000B3E0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B3E0.md>) — `dispatch_icall_` | Calls `guard::dispatch_icall_nop()` and returns. | Calls `(*UNRECOVERED_JUMPTABLE)()`. | Visible indirect dispatch becomes a no-op wrapper. The oracle does not recover its target. |
| [FUN_14000B400](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_14000B400/FUN_14000B400.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B400.md>) — `dispatch_icall_nop` | Empty body marked `Compile-only fallback: no imported function body is available.` | Calls `(*UNRECOVERED_JUMPTABLE)()`. | The fallback suppresses an oracle-indicated unknown indirect transfer. Exact target behavior is unknown. |
| [FUN_14000B420](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_14000B420/FUN_14000B420.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000B420.md>) — `xfg_dispatch_icall_nop` | Empty body marked `Compile-only fallback: no imported function body is available.` | Calls `(*UNRECOVERED_JUMPTABLE)()`. | Same limitation for the XFG thunk; exact target behavior is unknown. |

These are unresolved differences rather than proven runtime bugs: Ghidra itself marks the destination as an unrecovered jump table.

### 3. [FUN_140008A1C](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140008A1C/FUN_140008A1C.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008A1C.md>) — `FlsGetValue` loses the resolved-callback branch

The oracle stores the result of `try_get_function` and calls that pointer when non-null. Fresh migration output reaches `re::halt_missing()` on that branch and calls imported `TlsGetValue(param_1)` only on the other path.

```cpp
// Fresh migration
if (pvVar1 != 0) {
  ::re::halt_missing();
}
pvVar1 = /* call imported TlsGetValue(param_1) */;
```

```c
// Ghidra oracle
if (UNRECOVERED_JUMPTABLE == (code *)0x0) {
  pvVar1 = (void *)TlsGetValue(param_1);
  return pvVar1;
}
pvVar1 = (void *)(*UNRECOVERED_JUMPTABLE)();
return pvVar1;
```

Ghidra also warns that the indirect target cannot be recovered, but it retains a call on the non-null path. Migration drops that call. The previous report treated this function only as an import-call spelling difference; direct review of the fresh body shows that was incomplete.

### 4. Three previous out-of-bounds functions remain incomplete

| Function | Fresh migration artifact | Ghidra oracle behavior |
|---|---|---|
| [FUN_1400090AC](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090AC/FUN_1400090AC.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090AC.md>) — `operator_delete` | Warns that flow leaves the function, then calls `::re::halt_missing()`. | Checks null, calls `HeapFree`, and maps a failed free through `GetLastError`, `__acrt_errno_from_os_error`, and `_errno`. |
| [FUN_1400090B4](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090B4.md>) — `operator_delete_` | Warns that flow leaves the function, then calls `::re::halt_missing()`. | Shows the same `HeapFree` failure/error-mapping behavior as the corresponding Ghidra delete routine. |
| [FUN_140005BC0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005BC0/FUN_140005BC0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005BC0.md>) — `_msize` | Warns that flow leaves the function, then calls `::re::halt_missing()`. | On null, writes `EINVAL`, calls `_invalid_parameter_noinfo`, and returns `SIZE_MAX`; otherwise calls `HeapSize`. |

The fresh [FUN_140005BC0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005BC0/FUN_140005BC0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005BC0.md>) body is only:

```cpp
/* WARNING: Function flows out of bounds */
uint8 __cdecl _msize(void_t* param_1)
{
  /* Function flow out of bounds: ... */
  ::re::halt_missing();
}
```

The oracle contains both the null-validation path and the `HeapSize` call; neither is present in the generated body.

## Previous Report: Fixed vs. Still Present

The previous report listed nine wrapper-body reductions, three receiver-type losses, and one uninitialized loop-step discrepancy: 13 substantive discrepancies in total.

| Previous finding | Refreshed result |
|---|---|
| [FUN_140005A70](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005A70/FUN_140005A70.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005A70.md>) — `_recalloc` reduced to a helper wrapper | **Fixed:** fresh body includes size/overflow checks, reallocation, zero-fill, and error handling. |
| [FUN_1400090C0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090C0/FUN_1400090C0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090C0.md>) — `calloc` reduced to a helper wrapper | **Fixed:** fresh body includes size handling, heap allocation, retry/new-handler path, and error handling. |
| [FUN_1400090E0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090E0/FUN_1400090E0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090E0.md>) — `malloc` reduced to a helper wrapper | **Fixed:** fresh body includes zero-size handling, heap allocation, retry/new-handler path, and error handling. |
| [FUN_1400090D0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090D0/FUN_1400090D0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090D0.md>) — `free` reduced to a helper wrapper | **Fixed:** fresh body contains `HeapFree`, `GetLastError`, and errno mapping. |
| [FUN_1400090AC](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090AC/FUN_1400090AC.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090AC.md>) — delete operator | **Still present:** generated body ends at `re::halt_missing()`. |
| [FUN_1400090B4](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400090B4.md>) — delete operator wrapper | **Still present:** generated body ends at `re::halt_missing()`. |
| [FUN_140005BC0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005BC0/FUN_140005BC0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005BC0.md>) — `_msize` reduced to a helper wrapper | **Still present:** generated body ends at `re::halt_missing()`. |
| [FUN_14000AEE8](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_14000AEE8/FUN_14000AEE8.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000AEE8.md>) — `_lseeki64_nolock_internal` reduced to a helper wrapper | **Fixed:** fresh body includes handle validation, `SetFilePointerEx`, error mapping, and `__pioinfo` update. |
| [FUN_140008158](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140008158/FUN_140008158.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140008158.md>) — `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` reduced to forwarding | **Fixed:** fresh body contains wrapper validation and exception-state/control-flow logic. |
| [FUN_140002598](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140002598/FUN_140002598.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002598.md>) — cached PTD receiver typed as `void_t*` | **Fixed:** receiver is `::crt::cached_ptd_host_*`; body uses named fields. |
| [FUN_140002600](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140002600/FUN_140002600.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002600.md>) — cached PTD receiver typed as `void_t*` | **Fixed:** receiver is `::crt::cached_ptd_host_*`; body uses named fields. |
| [FUN_1400058E0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400058E0/FUN_1400058E0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400058E0.md>) — cached PTD receiver typed as `void_t*` | **Fixed:** receiver is `::crt::cached_ptd_host_*`; body uses named fields. |
| [FUN_140004728](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140004728/FUN_140004728.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140004728.md>) — loop increment used uninitialized `unaff_DF` | **Fixed:** the six-entry clear loop now advances `puVar10` by one element per iteration. |

**Count: 10/13 fixed (76.9%); 3/13 remain.** The guard-thunk outputs and newly confirmed callback-call omissions above were not part of the prior report's 13 substantive findings. The five hidden-return declaration forms in the prior report remain an ABI/presentation distinction; the lowered signature includes the hidden storage parameter, so they are not counted as substantive discrepancies.

## Reviewed Differences Not Classified as Substantive

- [FUN_1400013F0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_1400013F0/FUN_1400013F0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_1400013F0.md>): ReCode groups the first 64 `WCHAR` zeroes into sixteen 64-bit zero stores; Ghidra writes each character individually. Both initialize the same 128-byte region before the two `LoadStringW` calls.
- [FUN_140005C80](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005C80/FUN_140005C80.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005C80.md>) (`memset`) and [FUN_140006A70](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140006A70/FUN_140006A70.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006A70.md>) (`memcpy`): vector values use `re::array` types and some small-size cases use a switch table rather than Ghidra's expanded cases. Corresponding byte/vector loads, stores, bulk loops, and unresolved tail dispatch remain. Statement counts overstate the difference.
- [FUN_140002200](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140002200/FUN_140002200.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140002200.md>) (`qsort`), [FUN_140007358](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140007358/FUN_140007358.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007358.md>), and [FUN_140007DE0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140007DE0/FUN_140007DE0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140007DE0.md>): control-flow structuring and temporary variables differ, but the inspected comparator/partition, catch-object, and type-match paths align; no missing operation was confirmed.
- [FUN_140004D44](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140004D44/FUN_140004D44.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140004D44.md>), [FUN_140005500](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140005500/FUN_140005500.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140005500.md>), and [FUN_14000A1BC](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_14000A1BC.md>): namespaces, aliases, and stack/temporary representation differ; conversion, cleanup, and hidden-return operations remain.
- Import wrappers [FUN_140003C8C](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003C8C/FUN_140003C8C.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C8C.md>), [FUN_140003C94](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003C94/FUN_140003C94.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003C94.md>), [FUN_140003CA0](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003CA0/FUN_140003CA0.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA0.md>), and [FUN_140003CA8](<C:/Users/Fleynaro/Downloads/re-real-migration-k2b6L6/recode/functions/FUN_140003CA8/FUN_140003CA8.cpp>) | [Ghidra](<C:/RE/re/tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140003CA8.md>) have calls with no visible arguments in both ReCode and the oracle. Their unused source-level parameter declarations alone were not treated as a new divergence.
- Many raw call-name mismatches map names such as `__acrt_getptd` to `acrt::getptd`, imported calls to `__imp_...`, and sanitized operator/lambda names. These were excluded unless the call expression itself was missing, as in Finding 1.

## Execution Timeline

- 2026-11-20 16:11 UTC — Began the analysis in the specified worktree and created the task execution record.
- 2026-11-20 16:11–16:14 UTC — Ran `pnpm run dev:extension:migration` in the companion frontend checkout. The command built frontend/backend and launched the migration profile.
- 2026-11-20 16:14 UTC — Used `rpc-agent.bat discover` and selected the new live instance for `C:\RE\wt\imported-api-runtime\re`; project status reported 356 eligible functions.
- 2026-11-20 16:14 UTC — Started `taskQueue/startDecompileAll` through `rpc-agent.bat` (run ID 602). Final status reported 355/355 progress units completed, zero failures/pending, and `ready=true`.
- 2026-11-20 16:15–16:34 UTC — Verified all 356 generated `.cpp` files and oracle reports; screened the whole set; inspected high-divergence, indirect-call, and out-of-bounds cases; checked all 13 prior substantive findings.
- 2026-11-20 16:34 UTC — Completed this comparison report and updated the task record.

## Implementation Details

This was analysis-only. No implementation, generated source in the worktree, tests, or configuration were changed. The deliverables are this comparison and [`../tasks/2026-11-20_16-11-21_refresh-356-ghidra-comparison.md`](../tasks/2026-11-20_16-11-21_refresh-356-ghidra-comparison.md). Fresh generated files remained in the migration project's temporary directory. Oracle reports were read from the main checkout because they are absent from this worktree.

## Problems and Resolutions

- Immediately after launch, RPC discovery showed only the older checkout. The fresh migration backend registered shortly afterward; its manifest identified the requested worktree, and project status confirmed 356 eligible functions. The all-functions run started only after selecting that instance.
- The old migration workspace in Downloads is gone. Fixed-count comparison uses the previous report's explicit discrepancy list and checks those items against fresh output; a raw comparison to old source files is unavailable.
- Raw token/call-name comparison produces false positives from namespaces, aliases, indirect imports, generated identifiers, and P-Code lowering. Whole-set scans prioritized direct source/oracle inspection; only differences supported by the actual call/body evidence are reported as substantive.

## Validation

- `pnpm run dev:extension:migration` — succeeded; frontend/backend build and migration launch completed.
- `rpc-agent.bat discover` — selected the live backend for the requested worktree (instance ID `op_7c26bd239abaeca86d284cf70472ec94`; no credentials are recorded).
- `project/status` — confirmed a ready migration project with 356 eligible functions.
- `taskQueue/startDecompileAll` followed by `taskQueue/status` — fresh run 602 completed 355/355 progress units, zero failed, zero pending/running, `ready=true`.
- File inventory — 356 generated `.cpp` files and 356 matching `FUN_*.md` reports; no missing pairs.
- Focused comparison — checked every function listed in Findings, every one of the prior 13 substantive discrepancies, and all generated `halt_missing` and guarded-indirect-call cases.
- No backend test suite or source compilation was run; neither is part of this analysis-only request.
- No implementation code was changed.

## Performance and Process Reflection

- Total elapsed wall time was approximately 23 minutes (16:11–16:34 UTC).
- Profile build/launch took approximately 2 minutes 17 seconds. Fresh decompilation completed in the same startup window; its separate RPC runtime was not recorded.
- Whole-set inventory and structural/call scans each took under a few seconds. Direct review/classification took approximately 14 minutes; report writing and final verification took approximately 5 minutes. These are estimates from the task timeline.
- The profile launch and all-functions decompilation were each run once. No tests or full source build were run because the request was comparison-only.
- Initial RPC discovery required a short wait and another discovery/status check. Selecting by manifest worktree avoided accidentally operating on the pre-existing backend.
- The previous Downloads workspace was unavailable, so the fixed-count comparison is based on the prior report's documented list. Keeping a frozen source snapshot would make future change counts directly reproducible.
- No agents, worktree conflicts, build/decompilation retries, or code-edit churn occurred.

## Final Outcome

All 356 functions were freshly regenerated and each `.cpp` was compared to its matching Ghidra oracle report. This report documents 11 confirmed substantive differences across 11 functions plus three related guard-thunk artifacts whose indirect destinations remain unrecovered in Ghidra. It records 10 of 13 previous substantive discrepancies fixed and identifies the 3 that remain. No implementation code was changed.
