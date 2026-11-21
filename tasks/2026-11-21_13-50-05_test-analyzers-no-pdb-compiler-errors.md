# Current Compiler Errors: test_analyzers_integration_no_pdb

## Scope and Result

This is the refreshed compiler inventory after the `dev:extension:test_analyzers_integration_no_pdb` profile was relaunched, all 343 internal functions were force-decompiled, and all 717 registered `.cpp`/`.h` source artifacts were regenerated through RPC. The full read-only CMake build selected all 717 artifacts. MSVC reported **328 error diagnostics** across **120 function translation units**, plus errors in generated type headers. Compared with the previous complete result of 417 diagnostics across 133 function units, this run has **89 fewer diagnostics (21.3%)** and **13 fewer affected function units**.

The project has no PDB. The no-PDB Ghidra reports at [`tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb`](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb) are comparison evidence, not a requirement that oracle output itself compile. The groups below are compiler symptom groups, not asserted root causes.

## Summary by Error Symptom

| Symptom group | Diagnostics | Affected artifacts | Suggested investigation |
| --- | ---: | ---: | --- |
| Call shape or argument types do not match the declaration | 129 | 77 | Compare each call site with the exact target declaration, ABI metadata, and argument expressions. Prefer correcting durable prototype/type propagation and call lowering; do not hide mismatches by adding or dropping arbitrary arguments. |
| Value, pointer, or return type cannot be converted | 122 | 65 | Trace source and destination types through the recovered signature and expression. Fix wrong type/return inference where the evidence supports it; use a localized C++ conversion only when the source is semantically a pointer/integer conversion. |
| Referenced symbol or member is not declared or visible | 49 | 21 | Resolve the semantic identity and namespace for the missing name, then repair global/type/import discovery or emitted declaration visibility. Do not add unrelated headers or synthesize project-specific symbols. |
| Generated syntax or declaration is invalid | 28 | 3 | Inspect the earliest syntax failure in each affected translation unit/header first; later diagnostics can cascade. Compare source artifacts to the no-PDB Ghidra report as a reference and fix the responsible signature/type/declarator emission rule. |

## Detailed Diagnostics and Affected Sources

### Call shape or argument types do not match the declaration (129 diagnostics, 77 artifacts)

Compare each call site with the exact target declaration, ABI metadata, and argument expressions. Prefer correcting durable prototype/type propagation and call lowering; do not hide mismatches by adding or dropping arbitrary arguments.

#### C2660 (2 occurrence(s)): `'_NLG_Notify': function does not take 2 arguments`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'KERNEL32_DLL::GetModuleHandleExW': function does not take 5 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140003104': function does not take 2 arguments`

- [FUN_14000327C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000327C/FUN_14000327C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (4 occurrence(s)): `'FUN_14000b3e0': function does not take 1 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400050C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400050C4/FUN_1400050C4.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (5 occurrence(s)): `'_NLG_Notify': function does not take 3 arguments`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B50/FUN_140008B50.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 3 arguments`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140009cac': function does not take 1 arguments`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (2 occurrence(s)): `'FUN_140003218': function does not take 1 arguments`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_1400090d0': function does not take 0 arguments`

- [FUN_1400090B4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (3 occurrence(s)): `'FUN_14000b3e0': function does not take 2 arguments`

- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003DA4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'__vcrt_FlsSetValue': function does not take 1 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (2 occurrence(s)): `'acrt::LCMapStringA': function does not take 4 arguments`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2660 (1 occurrence(s)): `'FUN_1400072e8': function does not take 1 arguments`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (3 occurrence(s)): `'FUN_140003cb0': function does not take 4 arguments`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0

#### C2660 (1 occurrence(s)): `'FUN_140006690': function does not take 4 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (3 occurrence(s)): `'FUN_1400090ac': function does not take 2 arguments`

- [FUN_140008204](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008204/FUN_140008204.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008248](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008248/FUN_140008248.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008FB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008FB0/FUN_140008FB0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (2 occurrence(s)): `'_CallSettingFrame': function does not take 3 arguments`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'__std_exception_copy': function does not take 1 arguments`

- [FUN_140008160](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008160/FUN_140008160.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'acrt::locale::free_time': function does not take 0 arguments`

- [FUN_140003864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003864/FUN_140003864.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'acrt::free_locale': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 5 arguments`

- [FUN_1400028C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400028C4/FUN_1400028C4.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140002828': function does not take 5 arguments`

- [FUN_14000297C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000297C/FUN_14000297C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (2 occurrence(s)): `'FUN_1400026b8': function does not take 2 arguments`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_1400028c4': function does not take 0 arguments`

- [FUN_140002828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002828/FUN_140002828.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140001fe0': function does not take 0 arguments`

- [FUN_140002050](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002050/FUN_140002050.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 9 arguments`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140008f40': function does not take 1 arguments`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140002b20': function does not take 1 arguments`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'acrt::release_locale_ref': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (1 occurrence(s)): `'FUN_140009884': function does not take 0 arguments`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2660 (4 occurrence(s)): `'FUN_140003ca0': function does not take 2 arguments`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::SetFilePointerEx(winnt_h::HANDLE,winnt_h::LARGE_INTEGER,winnt_h::PLARGE_INTEGER,WinDef_h::DWORD)': cannot convert argument 1 from 'int8' to 'winnt_h::HANDLE'`

- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_1400090d0(int8)': cannot convert argument 1 from 'WinDef_h::LPVOID' to 'int8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetConsoleMode(winnt_h::HANDLE,WinDef_h::LPDWORD)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t __vcrt_FlsSetValue(undefined4,undefined8)': cannot convert argument 2 from 'WinDef_h::LPVOID' to 'undefined8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 3 from 'void_t *' to 'winnt_h::PEXCEPTION_RECORD'`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'uint8' to 'winnt_h::PVOID'`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_1400072e8(int8,uint8 *)': cannot convert argument 1 from '_s_FuncInfo *' to 'int8'`

- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from '__int64' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'winnt_h::PRUNTIME_FUNCTION KERNEL32_DLL::RtlLookupFunctionEntry(basetsd_h::DWORD64,basetsd_h::PDWORD64,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'int8 *' to 'basetsd_h::PDWORD64'`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_14000B270](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B270/FUN_14000B270.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TlsSetValue(WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 2 from 'undefined8' to 'WinDef_h::LPVOID'`

- [FUN_140008A64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008A64/FUN_140008A64.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FlushFileBuffers(winnt_h::HANDLE)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'winnt_h::PVOID KERNEL32_DLL::RtlPcToFileHeader(winnt_h::PVOID,winnt_h::PVOID *)': cannot convert argument 2 from 'int8 *' to 'winnt_h::PVOID *'`

- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140009890(int8)': cannot convert argument 1 from 'int4 *' to 'int8'`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (5 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'void_t *' to 'WinDef_h::LPDWORD'`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void FUN_140006690(void_t **,undefined8,undefined8,undefined8,undefined8,undefined8,int4,undefined8,undefined8,void_t **,uint1)': cannot convert argument 1 from '__uint64 *' to 'void_t **'`

- [FUN_140007618](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007618/FUN_140007618.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 1 from 'void_t *' to 'undefined8'`

- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'int8' to 'WinDef_h::LPDWORD'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'void_t KERNEL32_DLL::DeleteCriticalSection(winbase_h::LPCRITICAL_SECTION)': cannot convert argument 1 from 'int8' to 'winbase_h::LPCRITICAL_SECTION'`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t __except_validate_context_record(int8)': cannot convert argument 1 from 'excpt_h::_CONTEXT *' to 'int8'`

- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140003044(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'`

- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'void_t FUN_140005050(int8 *,int8 *)': cannot convert argument 1 from '__int64' to 'int8 *'`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_1400035e0(int8)': cannot convert argument 1 from 'Demangler::acrt::ptd *' to 'int8'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'Demangler::__crt_locale_data *' to 'int8'`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (3 occurrence(s)): `'WinDef_h::FARPROC KERNEL32_DLL::GetProcAddress(WinDef_h::HMODULE,winnt_h::LPCSTR)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t operator__2(undefined8,undefined4 *,undefined8,undefined4 *)': cannot convert argument 3 from 'undefined4 **' to 'undefined8'`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TerminateProcess(winnt_h::HANDLE,WinDef_h::UINT)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020d0(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020e0(int8,undefined4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t operator_(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t operator__(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'winnt_h::PEXCEPTION_ROUTINE KERNEL32_DLL::RtlVirtualUnwind(WinDef_h::DWORD,basetsd_h::DWORD64,basetsd_h::DWORD64,winnt_h::PRUNTIME_FUNCTION,winnt_h::PCONTEXT,winnt_h::PVOID *,basetsd_h::PDWORD64,winnt_h::PKNONVOLATILE_CONTEXT_POINTERS)': cannot convert argument 4 from 'int8' to 'winnt_h::PRUNTIME_FUNCTION'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from 'undefined4 **' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (10 occurrence(s)): `'void_t FUN_140004b68(int8 *,int8)': cannot convert argument 1 from 'int8' to 'int8 *'`

- [FUN_140004B9C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004B9C/FUN_140004B9C.cpp:0>): 10 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetStringTypeW(WinDef_h::DWORD,winnt_h::LPCWSTR,int4,WinDef_h::LPWORD)': cannot convert argument 2 from 're::array<undefined1,32> *' to 'winnt_h::LPCWSTR'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140003e08(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'`

- [FUN_140006008](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006008/FUN_140006008.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2664 (1 occurrence(s)): `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'`

- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::VirtualProtect(WinDef_h::LPVOID,basetsd_h::SIZE_T,WinDef_h::DWORD,WinDef_h::PDWORD)': cannot convert argument 1 from '__int64' to 'WinDef_h::LPVOID'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_1400035E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400035E0/FUN_1400035E0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t acrt::locale::free_numeric(int8 *)': cannot convert argument 1 from 'undefined8' to 'int8 *'`

- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'int4 KERNEL32_DLL::LCMapStringW(winnt_h::LCID,WinDef_h::DWORD,winnt_h::LPCWSTR,int4,winnt_h::LPWSTR,int4)': cannot convert argument 3 from 'undefined8' to 'winnt_h::LPCWSTR'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::GetSystemTimeAsFileTime(WinDef_h::LPFILETIME)': cannot convert argument 1 from 'void_t *' to 'WinDef_h::LPFILETIME'`

- [FUN_1400014D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400014D0/FUN_1400014D0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FreeLibrary(WinDef_h::HMODULE)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:0>): 1 occurrence(s); locations 0:0

#### C2664 (1 occurrence(s)): `'void_t FUN_140003da4(uint2 *,undefined4)': cannot convert argument 1 from 'undefined8' to 'uint2 *'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:0>): 1 occurrence(s); locations 0:0

### Value, pointer, or return type cannot be converted (122 diagnostics, 65 artifacts)

Trace source and destination types through the recovered signature and expression. Fix wrong type/return inference where the evidence supports it; use a localized C++ conversion only when the source is semantically a pointer/integer conversion.

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'winnt_h::PVOID' to 'int8'`

- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'const char`

- [FUN_14000819C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000819C/FUN_14000819C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint8'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint4'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (1 occurrence(s)): `'reinterpret_cast': cannot convert from 'uint4' to 'uint8'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'undefined8' to 'void_t *'`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 'int8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'void_t *'`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (3 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (65 occurrence(s)): `'=': cannot convert from 'void_t' to 'int8'`

- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140002E24](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E24/FUN_140002E24.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140004FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004FD0/FUN_140004FD0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140005004](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005004/FUN_140005004.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140005220](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005220/FUN_140005220.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000607C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000607C/FUN_14000607C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400060D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400060D0/FUN_1400060D0.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0
- [FUN_140006390](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006390/FUN_140006390.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006794](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006794/FUN_140006794.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_1400067D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400067D0/FUN_1400067D0.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_140006824](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006824/FUN_140006824.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006838](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006838/FUN_140006838.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000684C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000684C/FUN_14000684C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006864/FUN_140006864.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000687C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000687C/FUN_14000687C.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:0>): 9 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0
- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:0>): 7 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0, 0:0, 0:0
- [FUN_140008478](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008478/FUN_140008478.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_14000B65C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B65C/FUN_14000B65C.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_14000B6F2](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B6F2/FUN_14000B6F2.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0
- [FUN_14000B7BA](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B7BA/FUN_14000B7BA.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_14000B856](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B856/FUN_14000B856.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (9 occurrence(s)): `'=': cannot convert from 'void_t' to 'int4'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400063F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400063F4/FUN_1400063F4.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140006550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006550/FUN_140006550.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (3 occurrence(s)): `'=': cannot convert from 'winnt_h::HANDLE' to 'undefined8'`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (12 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined8'`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_14000868C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000868C/FUN_14000868C.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'winnt_h::PRUNTIME_FUNCTION' to 'int8'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'`

- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined4'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'WinDef_h::HMODULE' to 'int8'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2440 (5 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:0>): 2 occurrence(s); locations 0:0, 0:0
- [FUN_140002EF8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002EF8/FUN_140002EF8.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000470C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000470C/FUN_14000470C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'WinDef_h::FARPROC' to 'int8'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:0>): 1 occurrence(s); locations 0:0

### Referenced symbol or member is not declared or visible (49 diagnostics, 21 artifacts)

Resolve the semantic identity and namespace for the missing name, then repair global/type/import discovery or emitted declaration visibility. Do not add unrelated headers or synthesize project-specific symbols.

#### C2039 (1 occurrence(s)): `'ROUTINE': is not a member of 'winnt_h'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2065 (2 occurrence(s)): `'DAT_140010e40': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (5 occurrence(s)): `'DAT_140017a20': undeclared identifier`

- [FUN_14000B21C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B21C/FUN_14000B21C.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (1 occurrence(s)): `'DAT_140010e20': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (2 occurrence(s)): `'DAT_140010e30': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (4 occurrence(s)): `'DAT_1400181a8': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0

#### C2065 (5 occurrence(s)): `'DAT_1400189b8': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:0>): 5 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0

#### C2065 (3 occurrence(s)): `'DAT_1400189bc': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:0>): 3 occurrence(s); locations 0:0, 0:0, 0:0

#### C2065 (2 occurrence(s)): `'DAT_140018598': undeclared identifier`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (1 occurrence(s)): `'DAT_140018148': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (1 occurrence(s)): `'DAT_140018130': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (1 occurrence(s)): `'output_only_global': undeclared identifier`

- [FUN_1400015D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400015D0/FUN_1400015D0.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (2 occurrence(s)): `'DAT_140017ac8': undeclared identifier`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (1 occurrence(s)): `'heap_graph_published': undeclared identifier`

- [FUN_140001550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001550/FUN_140001550.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (2 occurrence(s)): `'DAT_140010dd0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (1 occurrence(s)): `'heap_published_object': undeclared identifier`

- [FUN_140001500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001500/FUN_140001500.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (5 occurrence(s)): `'DAT_1400177e0': undeclared identifier`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (2 occurrence(s)): `'DAT_140017ea0': undeclared identifier`

- [FUN_140005400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005400/FUN_140005400.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (2 occurrence(s)): `'DAT_140010dc0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (2 occurrence(s)): `'DAT_140017e90': undeclared identifier`

- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

#### C2065 (1 occurrence(s)): `'DAT_140017ae8': undeclared identifier`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:0>): 1 occurrence(s); locations 0:0

#### C2065 (1 occurrence(s)): `'DAT_1400171d0': undeclared identifier`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:0>): 1 occurrence(s); locations 0:0

#### C3861 (2 occurrence(s)): `'LoadStringW': identifier not found`

- [FUN_1400013F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400013F0/FUN_1400013F0.cpp:0>): 2 occurrence(s); locations 0:0, 0:0

### Generated syntax or declaration is invalid (28 diagnostics, 3 artifacts)

Inspect the earliest syntax failure in each affected translation unit/header first; later diagnostics can cascade. Compare source artifacts to the no-PDB Ghidra report as a reference and fix the responsible signature/type/declarator emission rule.

#### C2059 (1 occurrence(s)): `syntax error: 'return'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 1 occurrence(s); locations 0:0

#### C2059 (1 occurrence(s)): `syntax error: 'while'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 1 occurrence(s); locations 0:0

#### C2059 (2 occurrence(s)): `syntax error: '>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 1 occurrence(s); locations 0:0
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2059 (1 occurrence(s)): `syntax error: '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 1 occurrence(s); locations 0:0

#### C2059 (7 occurrence(s)): `syntax error: ')'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 6 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0, 0:0
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2061 (1 occurrence(s)): `syntax error: identifier 'ROUTINE'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2143 (6 occurrence(s)): `syntax error: missing ';' before '{'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 5 occurrence(s); locations 0:0, 0:0, 0:0, 0:0, 0:0
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2143 (5 occurrence(s)): `syntax error: missing ';' before '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 4 occurrence(s); locations 0:0, 0:0, 0:0, 0:0
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2628 (1 occurrence(s)): `'' followed by '__wchar_t' is illegal (did you forget a ';'?)`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '<'`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:0>): 1 occurrence(s); locations 0:0

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '>>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:0>): 1 occurrence(s); locations 0:0

#### C3083 (1 occurrence(s)): `'EXCEPTION': the symbol to the left of a '::' must be a type`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:39

## Error-Code Totals

| Code | Count |
| --- | ---: |
| C2039 | 1 |
| C2059 | 12 |
| C2061 | 1 |
| C2065 | 46 |
| C2143 | 11 |
| C2440 | 122 |
| C2628 | 1 |
| C2660 | 52 |
| C2664 | 77 |
| C2947 | 2 |
| C3083 | 1 |
| C3861 | 2 |

## Comparison with the Previous Complete Build

| Compiler code | Previous | Current | Fewer diagnostics |
| --- | ---: | ---: | ---: |
| C2039 | 1 | 1 | 0 |
| C2059 | 12 | 12 | 0 |
| C2061 | 1 | 1 | 0 |
| C2064 | 2 | 0 | 2 |
| C2065 | 52 | 46 | 6 |
| C2143 | 11 | 11 | 0 |
| C2146 | 3 | 0 | 3 |
| C2182 | 3 | 0 | 3 |
| C2275 | 3 | 0 | 3 |
| C2365 | 1 | 0 | 1 |
| C2440 | 134 | 122 | 12 |
| C2628 | 1 | 1 | 0 |
| C2660 | 97 | 52 | 45 |
| C2664 | 87 | 77 | 10 |
| C2860 | 2 | 0 | 2 |
| C2947 | 2 | 2 | 0 |
| C3083 | 1 | 1 | 0 |
| C3861 | 4 | 2 | 2 |

Across matching compiler-code categories, removed errors include 45 C2660, 10 C2664, 12 C2440, 6 C2065, and 2 C3861 diagnostics; all 2 C2064, 3 C2146, 3 C2182, 3 C2275, 1 C2365, and 2 C2860 diagnostics from the previous snapshot are absent. C2059, C2061, C2143, C2628, C2947, C3083, and C2039 remain at their previous counts.

## Evidence

- Profile: `pnpm run dev:extension:test_analyzers_integration_no_pdb`; existing project reused without migration.
- Target project confirmed through the profile-owned RPC instance: `C:\RE\projects\test_analyzers_integration_no_pdb`, binary `test_analyzers_integration.exe`, x86:LE:64, 343 indexed functions.
- Forced decompilation: `taskQueue/enqueueFunctions` accepted all 343 identities with `forceNativeDecompilation=true`; the recorded individual function-task reruns completed.
- Source regeneration: eight `taskQueue/enqueueSourceFilePage` requests accepted 717 source artifacts; queue status returned zero pending, running, retry-wait, or failed tasks.
- Compiler command: `cmd.exe /d /c build_materialized_sources.bat` from the project `recode/build`; CMake selected mode `all` and all 717 files. Exit code 1; 328 MSVC diagnostics. Full log was captured temporarily at `%TEMP%\recode-no-pdb-compile-20261121-refresh.log`.

## Fix Priorities

1. Inspect the first parse/declaration errors per file before treating downstream diagnostics as independent.
2. Trace call mismatches to the exact function identity and recovered prototype/ABI; preserve the actual arguments and fix the shared type/signature source.
3. For conversion failures, identify the incorrect recovered source/destination type and keep any emitted cast local to the expression that needs it.
4. Resolve missing identifiers through indexed global/import/type identities and namespace/dependency emission, not name-specific hard-coding or extra unrelated headers.
5. Compare only relevant no-PDB oracle functions/types at `tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb` to distinguish a source-port issue from input/type-recovery or materialization behavior.
