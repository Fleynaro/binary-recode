# Migration Materialized-Source Compile Error Analysis

## Task Statement

Produce a detailed English Markdown report for the latest migration-profile materialized-source build failure. Identify the affected functions, group every compiler diagnostic by root cause, show the failing generated C++ expressions, compare them with available Ghidra oracle output, and propose evidence-based fixes. The request referred to 18 errors; verify the count against the compiler log. This is a diagnostic report and does not apply code fixes.

## Execution Timeline

- 2026-11-20 01:40:37 UTC -- Started by locating the latest migration build log and generated source tree.
- 2026-11-20 01:41-01:43 UTC -- Extracted every MSVC diagnostic from the final build log, enumerated distinct function translation units, and inspected each generated expression and relevant type declaration.
- 2026-11-20 01:43-01:44 UTC -- Compared all affected function reports with the checked-in Ghidra oracle and recorded likely root causes and fix locations.

## Implementation Details

This is a diagnostic report; no source code was modified. The analyzed build is the latest full migration-profile build from the prior task. Its log is `%TEMP%\recode-materialized-sources-migration-nHosCq.log`; generated C++ and headers are under `%TEMP%\re-real-migration-nHosCq\recode`. The build selected 1,309 artifacts and emitted 24 compiler diagnostics.

The earlier run summary described "18 functions," but extracting the actual latest log shows **24 diagnostics in 19 distinct function translation units**. The report uses the compiler log's count. One diagnostic is two messages for the same invalid expression (`std::exception::vftable`), which is why compiler-message count and root-cause count differ.

### Group 1 -- Imported structure members degraded to byte arrays (11 diagnostics, 11 functions)

The generated type headers retain byte storage where the generated C++ and Ghidra oracle require typed structure members. The problem is visible in the projection itself, before considering the uses:

- `acrt::ptd::_setloc_data` is emitted as `uint8_t[776]`; the access in `construct_ptd_array` expects the `qualified_locale_data` structure, whose `_cachein` and `_cacheout` members are emitted elsewhere and whose layout is 776 bytes.
- `_LocaleUpdate__::_locale_pointers` and `cached_ptd_host_::_locale_pointers` are emitted as `uint8_t[16]`; the oracle accesses them as `__crt_locale_pointers` (`crt::locale::pointers`) with `.locinfo` and `.mbcinfo` members.

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `_invalid_parameter` (`FUN_140002828`) | 29 | `cStack_48._locale_pointers = acrt::initial_locale_pointers;` | Oracle copies `__acrt_initial_locale_pointers` into `_Stack_48._locale_pointers`. The generated destination field is byte array `[16]`, so C++ forbids aggregate array assignment. |
| `construct_ptd_array` (`FUN_140002C18`) | 42 | `(param_1->_setloc_data)._cachein[0] = 0x43;` | Oracle uses the same `_setloc_data._cachein[0]` expression. Generated `acrt::ptd::_setloc_data` is `uint8_t[776]`, not a structure with `_cachein`. |
| `_LocaleUpdate` (`FUN_140003FD8`) | 29 | `pcVar6 = &this_->_locale_pointers;` | Oracle declares `p_Var1` as `__crt_locale_pointers*` and assigns `&this->_locale_pointers`. Generated `_LocaleUpdate__::_locale_pointers` is byte array `[16]`, so its address has the wrong pointer-to-array type. |
| `getSystemCP` (`FUN_140004074`) | 30 | `((_Stack_28._locale_pointers.locinfo)->_public)._locale_lc_codepage` | Oracle accesses `_Stack_28._locale_pointers.locinfo`; generated `_locale_pointers` is an array. |
| `GetStringTypeA` (`FUN_140004D44`) | 44 | `((_Stack_50._locale_pointers.locinfo)->_public)._locale_lc_codepage` | Same oracle member access; same byte-array projection defect. |
| `LCMapStringA` (`FUN_140005834`) | 20 | `acrt::LCMapStringA_stat(&_Stack_28._locale_pointers, ...)` | Oracle passes `&_Stack_28._locale_pointers` as `__crt_locale_pointers*`. Current type makes it `uint8_t (*)[16]`, which cannot convert to `crt::locale::pointers*`. |
| `_mbtowc_internal` (`FUN_140009170`) | 32 | `pcVar4 = (param_4->_locale_pointers).locinfo;` | Oracle reads `(param_4->_locale_pointers).locinfo`; generated `cached_ptd_host_::_locale_pointers` is `uint8_t[16]`. |
| `_fflush_nolock` (`FUN_140009BD8`) | 33 | `cStack_48._locale_pointers = acrt::initial_locale_pointers;` | Oracle assigns `__acrt_initial_locale_pointers` to the same field; generated field is a byte array. |
| `fclose` (`FUN_14000A004`) | 30 | `cStack_48._locale_pointers = acrt::initial_locale_pointers;` | Same typed locale-pointer aggregate copy as `_invalid_parameter`; current member is an array. |
| `write_double_translated_ansi_nolock` (`FUN_14000A1BC`) | 85 | `(((pcStack_b0->_locale_pointers).locinfo)->_public)._locale_lc_codepage` | Oracle uses the same `.locinfo` path. The field should have the recovered locale-pointer structure type. |
| `_write_nolock` (`FUN_14000AB08`) | 103 | `(((param_4->_locale_pointers).locinfo)->locale_name[2] == 0)` | Oracle uses `_locale_pointers.locinfo.locale_name`; the generated locale-pointer storage is an array. |

**Recommended fix:** repair the imported/migrated `DataTypeDescriptor` field identities so known structure references survive instead of being lowered to same-sized byte arrays. In particular, restore `qualified_locale_data` for `_setloc_data` and `crt::locale::pointers` for the two `_locale_pointers` fields. Keep the existing offsets, sizes, and packing, then validate emitted `sizeof`/`offsetof` assertions and the focused import/materialization tests. Do not infer a structure solely because another type happens to have the same size; use the migration/import type identity or explicit recovered member metadata. This one root-cause correction should remove all 11 errors in this group without per-function edits.

### Group 2 -- `update_multibyte_info` call-arity inconsistency (1 diagnostic, 1 function)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `_LocaleUpdate` (`FUN_140003FD8`) | 37 | `acrt::update_multibyte_info(this_->_ptd, &(this_->_locale_pointers).mbcinfo);` | Oracle makes the same two-argument call. Generated `FUN_140004FD0.h` also declares `update_multibyte_info(ptd*, multibyte_data**)`, yet MSVC reports C2660 at this call saying it does not take the reported number of arguments. |

**Recommended fix:** inspect the preprocessed translation unit and exact declaration visible at the call site before changing the expression. The oracle call and generated declaration both have two parameters, so the diagnostic conflicts with the visible source/header. Verify that the function artifact dependency/header is included exactly once and that the compiler is resolving the intended qualified function. If the preprocessed call has changed, fix the call-rewrite/tokenization layer; if the declaration is missing or shadowed, fix dependency/prototype materialization. Do not add a dummy argument or alter the recovered signature without finding the discrepancy.

### Group 3 -- `PMD` fields represented as `uint8_t[12]` (4 diagnostics, 2 functions)

| Function | Compiler locations | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `BuildCatchObjectHelperInternal___FrameHandler3` (`FUN_140007358`) | 67, 116 | `__AdjustPointer(..., &param_4->thisDisplacement);` | Both oracle calls pass `&param_4->thisDisplacement` to `__AdjustPointer(void*, PMD*)`. The generated `_s_CatchableType::thisDisplacement` is `uint8_t[12]`, so taking its address produces `uint8_t (*)[12]`. |
| `BuildCatchObjectInternal___FrameHandler3` (`FUN_140007558`) | 30, 38 | `__AdjustPointer(..., &param_4->thisDisplacement);` | Oracle uses the same `PMD*` argument at both call sites; generated field is again byte array `[12]`. |

**Recommended fix:** recover the declared `PMD` field type for `thisDisplacement` from the imported type/member information and preserve its 12-byte layout. If source metadata truly only exposes opaque bytes, a narrowly type-directed object-pointer conversion could use `static_cast<PMD*>(static_cast<void*>(address))` only after confirming size, offset, and alignment; correct field typing is preferable because it also makes the recovered source readable and preserves member access. The type fix is shared by all four sites.

### Group 4 -- `IMAGE::SECTION_HEADER::Misc` loses its union type (1 diagnostic, 1 function)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `_FindPESection` (`FUN_140008FE0`) | 21 | `(pIVar1->Misc).PhysicalAddress` | Oracle uses exactly `(p_Var2->Misc).PhysicalAddress`. The generated `SECTION_HEADER::Misc` is `uint8_t[4]`; it should retain the recovered union view that exposes `PhysicalAddress` (and the alternate size member). |

**Recommended fix:** preserve the nested `Misc` union/member type in import and type projection rather than flattening it to four bytes. Keep the union's original size and field offsets. This fixes all member views at their common type source; do not rewrite just this access to a hard-coded offset.

### Group 5 -- Single-member aggregate argument conversion is not applied (2 diagnostics, 2 functions)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `_fclose_internal_` (`FUN_140009EE0`) | 30 | `acrt::stdio::free_stream(static_cast<crt::stdio_stream_data*>(static_cast<void *>(param_1)));` | Oracle calls `__acrt_stdio_free_stream((__crt_stdio_stream)param_1)`. The materialized callee takes the one-member aggregate `crt::stdio_stream_` by value, but the emitted argument remains a pointer. |
| `_fclose_nolock_internal` (`FUN_140009F5C`) | 42 | Same `free_stream(...)` expression | Same oracle cast and same one-member wrapper mismatch. |

**Recommended fix:** make direct-call argument adaptation bind by resolved callee identity and formal parameter type, then wrap a verified pointer-to-member aggregate at the call boundary. The intended C++ shape is equivalent to `acrt::stdio::free_stream(crt::stdio_stream_{pointer_value});`. The materializer already has a one-member aggregate adapter and a focused unit test; investigate why the real imported-function alias/call is bypassing it (likely a missing callee snapshot/binding or source spelling mismatch). Avoid changing `free_stream` to accept a raw pointer: that would diverge from the recovered prototype and Ghidra's aggregate argument.

### Group 6 -- Integer-to-union conversion at `SetFilePointerEx` (2 diagnostics, 1 function)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `lseek_nolock___int64` (`FUN_14000AE38`) | 31 | `KERNEL32_DLL::SetFilePointerEx(hFile, (winnt_h::LARGE::INTEGER)param_2, awStack_18, param_3);` | Oracle calls `SetFilePointerEx(hFile, (LARGE_INTEGER)param_2, aLStack_18, param_3)`. The generated `LARGE::INTEGER` resolves to a union with a 64-bit `QuadPart`, so a C-style cast from `int8` to that union is not valid C++. The same call line also has an MSVC argument-conversion diagnostic involving the `[2]` local array. |

**Recommended fix:** use the target union descriptor to construct the aggregate through its 64-bit `QuadPart` member (for example, a type-directed designated aggregate initializer where supported), rather than casting an integer to a union. Then recheck the third parameter: the API prototype declares `PLARGE_INTEGER`, and an array local should decay to a pointer to its first element. If it does not after correcting the second argument, inspect the projected alias and exact preprocessed prototype for `PLARGE_INTEGER`; avoid rewriting valid array-to-pointer decay preemptively.

### Group 7 -- Recovered vftable name is not a materialized C++ name (2 diagnostics, 1 function)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `std_::bad::exception::exception` (`FUN_140008160`) | 12 | `*(void_t* **)this_ = std::exception::vftable;` | Oracle writes `*(undefined ***)this = &exception::_vftable_;`. The emitted `std::exception::vftable` has no declaration under that C++ spelling; the two MSVC messages are a namespace/type lookup error and a missing `vftable` member error for the same name. |

**Recommended fix:** resolve the referenced vftable/global by imported symbol identity or address and render its actual materialized declaration, including the namespace-safe generated spelling. The fix belongs in symbol/name mapping or native-symbol materialization, not as a hard-coded `std::exception` replacement. Preserve address identity across migrations.

### Group 8 -- Decompiler-generated `halt_missing` has no C++ support declaration (1 diagnostic, 1 function)

| Function | Compiler location | Generated failing C++ | Ghidra evidence |
|---|---:|---|---|
| `vcrt::FlsGetValue` (`FUN_140008A1C`) | 25 | `halt_missing();` | The migration source contains the decompiler's unresolved-flow sentinel. The oracle report does not show a recovered user function declaration for this synthetic token. |

**Recommended fix:** treat `halt_missing` as a decompiler intrinsic, not a project function. Either emit a shared built-in `[[noreturn]]` support implementation/declaration for recognized halt intrinsics or normalize the sentinel to a shared trap helper during source materialization. Keep it distinct from a normal imported/user call and test both the supported intrinsic and an unknown call name.

## Problems and Resolutions

- The prior run's summary said 18 affected functions. Recounting the authoritative compiler log finds 24 diagnostic messages across 19 `.cpp` files. This discrepancy is explicitly corrected above.
- The C2660 report at `_LocaleUpdate` appears inconsistent with the visible two-argument call and the two-parameter generated declaration. The recommended resolution is to inspect the preprocessed compiler input instead of guessing at the call signature.
- All 19 functions have corresponding oracle report files. For the groups above, the oracle's relevant expressions match the intended typed source shapes; the generated type projection or call adaptation is where the visible discrepancy appears.
- No code changes were made while preparing this report. No source change or test run was needed for this read-only diagnostic task.

## Validation

- Read and parsed `%TEMP%\recode-materialized-sources-migration-nHosCq.log`: **24** MSVC errors.
- Parsed source paths from those diagnostics and counted **19 unique affected function translation units**.
- Inspected the generated source at every compiler-reported line and inspected the type declarations implicated by the errors (`acrt::ptd`, `_LocaleUpdate__`, `cached_ptd_host_`, `_s_CatchableType`, `IMAGE::SECTION_HEADER`, `LARGE::INTEGER`, and `stdio_stream_`).
- Compared all affected function IDs against `tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_*.md`; all 19 oracle report files are present.
- Ran `git diff --check` after writing this report; it passed. No builds or tests were run for this report-only task. The underlying full build result remains the failed build documented above; the focused suite result from the preceding implementation task was 295/295 passing.

## Performance and Process Reflection

This report took about 4 minutes wall-clock from start through final checks. Work was read-only: roughly 3 minutes inspecting and cross-referencing the build log, generated files, and oracle reports, and under 1 minute writing and checking the report. No build, decompilation, test, retry, or wait time was incurred in this task. Two initial PowerShell inspection snippets failed to parse because interpolated variable names were followed by colons; both were corrected immediately. A safer pattern for future PowerShell scripts is `${variable}` in interpolated strings and avoiding `$Matches` as a user variable name because it is PowerShell's automatic regex variable.

## Final Outcome

The detailed error inventory and proposed general fixes are recorded in this report. The latest compile has 24 diagnostics in 19 functions; no fixes were applied as part of this report task. Highest-leverage next action is to repair imported nested/member type identity for locale data, `_LocaleUpdate` pointers, and `PMD`, then rerun the focused source-materialization tests and migration-profile compile. Remaining call adaptation, vftable symbol resolution, union conversion, and decompiler intrinsic support should be addressed as separate evidence-backed causes. The full artifact build is still not clean, so this analysis does not claim validation success.

