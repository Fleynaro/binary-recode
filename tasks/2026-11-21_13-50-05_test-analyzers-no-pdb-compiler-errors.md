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

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>): 1 occurrence(s); locations 13:20
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>): 1 occurrence(s); locations 12:20

#### C2660 (1 occurrence(s)): `'KERNEL32_DLL::GetModuleHandleExW': function does not take 5 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:22>): 1 occurrence(s); locations 22:25

#### C2660 (1 occurrence(s)): `'FUN_140003104': function does not take 2 arguments`

- [FUN_14000327C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000327C/FUN_14000327C.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (4 occurrence(s)): `'FUN_14000b3e0': function does not take 1 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:24>): 1 occurrence(s); locations 24:5
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:142>): 1 occurrence(s); locations 142:7
- [FUN_1400050C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400050C4/FUN_1400050C4.cpp:49>): 1 occurrence(s); locations 49:11
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>): 1 occurrence(s); locations 18:13

#### C2660 (5 occurrence(s)): `'_NLG_Notify': function does not take 3 arguments`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:71>): 1 occurrence(s); locations 71:9
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:16>): 1 occurrence(s); locations 16:3
- [FUN_140008B50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B50/FUN_140008B50.cpp:9>): 1 occurrence(s); locations 9:3
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>): 2 occurrence(s); locations 13:20, 16:3

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 3 arguments`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:29>): 1 occurrence(s); locations 29:7

#### C2660 (1 occurrence(s)): `'FUN_140009cac': function does not take 1 arguments`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:27>): 1 occurrence(s); locations 27:3

#### C2660 (2 occurrence(s)): `'FUN_140003218': function does not take 1 arguments`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:43>): 1 occurrence(s); locations 43:5
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:20>): 1 occurrence(s); locations 20:3

#### C2660 (1 occurrence(s)): `'FUN_1400090d0': function does not take 0 arguments`

- [FUN_1400090B4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (3 occurrence(s)): `'FUN_14000b3e0': function does not take 2 arguments`

- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:139>): 1 occurrence(s); locations 139:7
- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>): 1 occurrence(s); locations 29:11
- [FUN_140003DA4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp:30>): 1 occurrence(s); locations 30:5

#### C2660 (1 occurrence(s)): `'__vcrt_FlsSetValue': function does not take 1 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:38>): 1 occurrence(s); locations 38:17

#### C2660 (2 occurrence(s)): `'acrt::LCMapStringA': function does not take 4 arguments`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:103>): 2 occurrence(s); locations 103:11, 104:11

#### C2660 (1 occurrence(s)): `'FUN_1400072e8': function does not take 1 arguments`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:26>): 1 occurrence(s); locations 26:11

#### C2660 (3 occurrence(s)): `'FUN_140003cb0': function does not take 4 arguments`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:103>): 3 occurrence(s); locations 103:13, 143:19, 186:17

#### C2660 (1 occurrence(s)): `'FUN_140006690': function does not take 4 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:213>): 1 occurrence(s); locations 213:11

#### C2660 (3 occurrence(s)): `'FUN_1400090ac': function does not take 2 arguments`

- [FUN_140008204](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008204/FUN_140008204.cpp:14>): 1 occurrence(s); locations 14:5
- [FUN_140008248](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008248/FUN_140008248.cpp:14>): 1 occurrence(s); locations 14:5
- [FUN_140008FB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008FB0/FUN_140008FB0.cpp:12>): 1 occurrence(s); locations 12:5

#### C2660 (2 occurrence(s)): `'_CallSettingFrame': function does not take 3 arguments`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>): 1 occurrence(s); locations 50:21
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:58>): 1 occurrence(s); locations 58:7

#### C2660 (1 occurrence(s)): `'__std_exception_copy': function does not take 1 arguments`

- [FUN_140008160](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008160/FUN_140008160.cpp:13>): 1 occurrence(s); locations 13:3

#### C2660 (1 occurrence(s)): `'acrt::locale::free_time': function does not take 0 arguments`

- [FUN_140003864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003864/FUN_140003864.cpp:13>): 1 occurrence(s); locations 13:19

#### C2660 (1 occurrence(s)): `'acrt::free_locale': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:25>): 1 occurrence(s); locations 25:13

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 5 arguments`

- [FUN_1400028C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400028C4/FUN_1400028C4.cpp:33>): 1 occurrence(s); locations 33:3

#### C2660 (1 occurrence(s)): `'FUN_140002828': function does not take 5 arguments`

- [FUN_14000297C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000297C/FUN_14000297C.cpp:9>): 1 occurrence(s); locations 9:3

#### C2660 (2 occurrence(s)): `'FUN_1400026b8': function does not take 2 arguments`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:31>): 1 occurrence(s); locations 31:3
- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:37>): 1 occurrence(s); locations 37:5

#### C2660 (1 occurrence(s)): `'FUN_1400028c4': function does not take 0 arguments`

- [FUN_140002828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002828/FUN_140002828.cpp:44>): 1 occurrence(s); locations 44:3

#### C2660 (1 occurrence(s)): `'FUN_140001fe0': function does not take 0 arguments`

- [FUN_140002050](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002050/FUN_140002050.cpp:11>): 1 occurrence(s); locations 11:3

#### C2660 (1 occurrence(s)): `'FUN_14000b3e0': function does not take 9 arguments`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:36>): 1 occurrence(s); locations 36:5

#### C2660 (1 occurrence(s)): `'FUN_140008f40': function does not take 1 arguments`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:72>): 1 occurrence(s); locations 72:5

#### C2660 (1 occurrence(s)): `'FUN_140002b20': function does not take 1 arguments`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:41>): 1 occurrence(s); locations 41:5

#### C2660 (1 occurrence(s)): `'acrt::release_locale_ref': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:22>): 1 occurrence(s); locations 22:11

#### C2660 (1 occurrence(s)): `'FUN_140009884': function does not take 0 arguments`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:23>): 1 occurrence(s); locations 23:7

#### C2660 (4 occurrence(s)): `'FUN_140003ca0': function does not take 2 arguments`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:29>): 4 occurrence(s); locations 29:11, 33:15, 35:9, 46:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::SetFilePointerEx(winnt_h::HANDLE,winnt_h::LARGE_INTEGER,winnt_h::PLARGE_INTEGER,WinDef_h::DWORD)': cannot convert argument 1 from 'int8' to 'winnt_h::HANDLE'`

- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:29>): 1 occurrence(s); locations 29:27

#### C2664 (1 occurrence(s)): `'void_t FUN_1400090d0(int8)': cannot convert argument 1 from 'WinDef_h::LPVOID' to 'int8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:50>): 1 occurrence(s); locations 50:11

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetConsoleMode(winnt_h::HANDLE,WinDef_h::LPDWORD)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:111>): 1 occurrence(s); locations 111:27

#### C2664 (1 occurrence(s)): `'void_t __vcrt_FlsSetValue(undefined4,undefined8)': cannot convert argument 2 from 'WinDef_h::LPVOID' to 'undefined8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:41>): 1 occurrence(s); locations 41:41

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 3 from 'void_t *' to 'winnt_h::PEXCEPTION_RECORD'`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:67>): 1 occurrence(s); locations 67:17

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::RtlUnwindEx(winnt_h::PVOID,winnt_h::PVOID,winnt_h::PEXCEPTION_RECORD,winnt_h::PVOID,winnt_h::PCONTEXT,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'uint8' to 'winnt_h::PVOID'`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:72>): 1 occurrence(s); locations 72:23

#### C2664 (1 occurrence(s)): `'void_t FUN_1400072e8(int8,uint8 *)': cannot convert argument 1 from '_s_FuncInfo *' to 'int8'`

- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:21>): 1 occurrence(s); locations 21:11

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from '__int64' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:66>): 1 occurrence(s); locations 66:17

#### C2664 (1 occurrence(s)): `'winnt_h::PRUNTIME_FUNCTION KERNEL32_DLL::RtlLookupFunctionEntry(basetsd_h::DWORD64,basetsd_h::PDWORD64,winnt_h::PUNWIND_HISTORY_TABLE)': cannot convert argument 2 from 'int8 *' to 'basetsd_h::PDWORD64'`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:36>): 1 occurrence(s); locations 36:37

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::CloseHandle(winnt_h::HANDLE)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_14000B270](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B270/FUN_14000B270.cpp:20>): 1 occurrence(s); locations 20:19

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TlsSetValue(WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 2 from 'undefined8' to 'WinDef_h::LPVOID'`

- [FUN_140008A64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008A64/FUN_140008A64.cpp:27>): 1 occurrence(s); locations 27:19

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FlushFileBuffers(winnt_h::HANDLE)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:32>): 1 occurrence(s); locations 32:27

#### C2664 (1 occurrence(s)): `'winnt_h::PVOID KERNEL32_DLL::RtlPcToFileHeader(winnt_h::PVOID,winnt_h::PVOID *)': cannot convert argument 2 from 'int8 *' to 'winnt_h::PVOID *'`

- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:34>): 1 occurrence(s); locations 34:29

#### C2664 (1 occurrence(s)): `'void_t FUN_14000996c(undefined8,undefined8 *,undefined8 *,undefined8 *)': cannot convert argument 2 from 'int8 *' to 'undefined8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:45>): 1 occurrence(s); locations 45:9

#### C2664 (1 occurrence(s)): `'void_t FUN_140009890(int8)': cannot convert argument 1 from 'int4 *' to 'int8'`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:25>): 1 occurrence(s); locations 25:7

#### C2664 (5 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'void_t *' to 'WinDef_h::LPDWORD'`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:230>): 2 occurrence(s); locations 230:27, 245:29
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:61>): 1 occurrence(s); locations 61:27
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:61>): 1 occurrence(s); locations 61:27
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:76>): 1 occurrence(s); locations 76:31

#### C2664 (1 occurrence(s)): `'void FUN_140006690(void_t **,undefined8,undefined8,undefined8,undefined8,undefined8,int4,undefined8,undefined8,void_t **,uint1)': cannot convert argument 1 from '__uint64 *' to 'void_t **'`

- [FUN_140007618](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007618/FUN_140007618.cpp:33>): 1 occurrence(s); locations 33:3

#### C2664 (1 occurrence(s)): `'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 1 from 'void_t *' to 'undefined8'`

- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:35>): 1 occurrence(s); locations 35:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::WriteFile(winnt_h::HANDLE,WinDef_h::LPCVOID,WinDef_h::DWORD,WinDef_h::LPDWORD,winbase_h::LPOVERLAPPED)': cannot convert argument 4 from 'int8' to 'WinDef_h::LPDWORD'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:78>): 1 occurrence(s); locations 78:29

#### C2664 (2 occurrence(s)): `'void_t KERNEL32_DLL::DeleteCriticalSection(winbase_h::LPCRITICAL_SECTION)': cannot convert argument 1 from 'int8' to 'winbase_h::LPCRITICAL_SECTION'`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:32>): 1 occurrence(s); locations 32:19
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:40>): 1 occurrence(s); locations 40:21

#### C2664 (1 occurrence(s)): `'void_t __except_validate_context_record(int8)': cannot convert argument 1 from 'excpt_h::_CONTEXT *' to 'int8'`

- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:36>): 1 occurrence(s); locations 36:3

#### C2664 (1 occurrence(s)): `'void_t FUN_140003044(undefined8 *)': cannot convert argument 1 from 'undefined8' to 'undefined8 *'`

- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:12>): 1 occurrence(s); locations 12:3

#### C2664 (2 occurrence(s)): `'void_t FUN_140005050(int8 *,int8 *)': cannot convert argument 1 from '__int64' to 'int8 *'`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:40>): 2 occurrence(s); locations 40:5, 42:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400035e0(int8)': cannot convert argument 1 from 'Demangler::acrt::ptd *' to 'int8'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:36>): 1 occurrence(s); locations 36:9

#### C2664 (1 occurrence(s)): `'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'Demangler::__crt_locale_data *' to 'int8'`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:30>): 1 occurrence(s); locations 30:11

#### C2664 (3 occurrence(s)): `'WinDef_h::FARPROC KERNEL32_DLL::GetProcAddress(WinDef_h::HMODULE,winnt_h::LPCSTR)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:23>): 1 occurrence(s); locations 23:46
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:81>): 1 occurrence(s); locations 81:49
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:59>): 1 occurrence(s); locations 59:51

#### C2664 (2 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapAlloc(winnt_h::HANDLE,WinDef_h::DWORD,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:38>): 1 occurrence(s); locations 38:48
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:36>): 1 occurrence(s); locations 36:48

#### C2664 (1 occurrence(s)): `'void_t operator__2(undefined8,undefined4 *,undefined8,undefined4 *)': cannot convert argument 3 from 'undefined4 **' to 'undefined8'`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:51>): 1 occurrence(s); locations 51:3

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::TerminateProcess(winnt_h::HANDLE,WinDef_h::UINT)': cannot convert argument 1 from 'undefined8' to 'winnt_h::HANDLE'`

- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:18>): 1 occurrence(s); locations 18:19
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:68>): 1 occurrence(s); locations 68:17

#### C2664 (1 occurrence(s)): `'void_t FUN_140002080(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:74>): 1 occurrence(s); locations 74:3

#### C2664 (1 occurrence(s)): `'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:92>): 1 occurrence(s); locations 92:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020d0(int8,int4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:71>): 1 occurrence(s); locations 71:3

#### C2664 (1 occurrence(s)): `'void_t FUN_1400020e0(int8,undefined4)': cannot convert argument 1 from 'undefined8`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:72>): 1 occurrence(s); locations 72:3

#### C2664 (1 occurrence(s)): `'void_t operator_(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:38>): 1 occurrence(s); locations 38:3

#### C2664 (1 occurrence(s)): `'void_t operator__(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140002C18](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002C18/FUN_140002C18.cpp:39>): 1 occurrence(s); locations 39:3

#### C2664 (2 occurrence(s)): `'winnt_h::PEXCEPTION_ROUTINE KERNEL32_DLL::RtlVirtualUnwind(WinDef_h::DWORD,basetsd_h::DWORD64,basetsd_h::DWORD64,winnt_h::PRUNTIME_FUNCTION,winnt_h::PCONTEXT,winnt_h::PVOID *,basetsd_h::PDWORD64,winnt_h::PKNONVOLATILE_CONTEXT_POINTERS)': cannot convert argument 4 from 'int8' to 'winnt_h::PRUNTIME_FUNCTION'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:60>): 1 occurrence(s); locations 60:19
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:53>): 1 occurrence(s); locations 53:19

#### C2664 (1 occurrence(s)): `'winnt_h::LONG KERNEL32_DLL::UnhandledExceptionFilter(excpt_h::EXCEPTION::POINTERS *)': cannot convert argument 1 from 'undefined4 **' to 'excpt_h::EXCEPTION::POINTERS *'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:70>): 1 occurrence(s); locations 70:25

#### C2664 (10 occurrence(s)): `'void_t FUN_140004b68(int8 *,int8)': cannot convert argument 1 from 'int8' to 'int8 *'`

- [FUN_140004B9C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004B9C/FUN_140004B9C.cpp:13>): 10 occurrence(s); locations 13:5, 14:5, 15:5, 16:5, 17:5, 21:5, 22:5, 23:5, 24:5, 25:5

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::GetStringTypeW(WinDef_h::DWORD,winnt_h::LPCWSTR,int4,WinDef_h::LPWORD)': cannot convert argument 2 from 're::array<undefined1,32> *' to 'winnt_h::LPCWSTR'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:102>): 1 occurrence(s); locations 102:27

#### C2664 (2 occurrence(s)): `'re::array<undefined1,32> *FUN_140005c80(re::array<undefined1,32> *,uint1,uint8)': cannot convert argument 1 from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:41>): 2 occurrence(s); locations 41:7, 114:5

#### C2664 (1 occurrence(s)): `'void_t FUN_140003e08(undefined8,undefined4 *,undefined8 *,undefined4 *)': cannot convert argument 3 from 'Demangler::acrt::ptd ***' to 'undefined8 *'`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:194>): 1 occurrence(s); locations 194:11

#### C2664 (1 occurrence(s)): `'WinDef_h::LPVOID KERNEL32_DLL::HeapReAlloc(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID,basetsd_h::SIZE_T)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:43>): 1 occurrence(s); locations 43:52

#### C2664 (1 occurrence(s)): `'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'`

- [FUN_140006008](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006008/FUN_140006008.cpp:25>): 1 occurrence(s); locations 25:7

#### C2664 (2 occurrence(s)): `'void_t FUN_140005a98(uint4,uint4,undefined8,undefined4)': cannot convert argument 3 from 'undefined4 *' to 'undefined8'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:155>): 2 occurrence(s); locations 155:23, 161:21

#### C2664 (1 occurrence(s)): `'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'`

- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:23>): 1 occurrence(s); locations 23:15

#### C2664 (1 occurrence(s)): `'undefined1 **_updatetlocinfoEx_nolock(int8 *,undefined1 **)': cannot convert argument 2 from 'uintptr_t' to 'undefined1 **'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:28>): 1 occurrence(s); locations 28:15

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::VirtualProtect(WinDef_h::LPVOID,basetsd_h::SIZE_T,WinDef_h::DWORD,WinDef_h::PDWORD)': cannot convert argument 1 from '__int64' to 'WinDef_h::LPVOID'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:37>): 2 occurrence(s); locations 37:29, 46:31

#### C2664 (1 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::HeapFree(winnt_h::HANDLE,WinDef_h::DWORD,WinDef_h::LPVOID)': cannot convert argument 1 from 'uintptr_t' to 'winnt_h::HANDLE'`

- [FUN_1400035E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400035E0/FUN_1400035E0.cpp:27>): 1 occurrence(s); locations 27:48

#### C2664 (1 occurrence(s)): `'void_t acrt::locale::free_numeric(int8 *)': cannot convert argument 1 from 'undefined8' to 'int8 *'`

- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:28>): 1 occurrence(s); locations 28:21

#### C2664 (1 occurrence(s)): `'int4 KERNEL32_DLL::LCMapStringW(winnt_h::LCID,WinDef_h::DWORD,winnt_h::LPCWSTR,int4,winnt_h::LPWSTR,int4)': cannot convert argument 3 from 'undefined8' to 'winnt_h::LPCWSTR'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:33>): 1 occurrence(s); locations 33:19

#### C2664 (1 occurrence(s)): `'void_t KERNEL32_DLL::GetSystemTimeAsFileTime(WinDef_h::LPFILETIME)': cannot convert argument 1 from 'void_t *' to 'WinDef_h::LPFILETIME'`

- [FUN_1400014D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400014D0/FUN_1400014D0.cpp:16>): 1 occurrence(s); locations 16:17

#### C2664 (2 occurrence(s)): `'WinDef_h::BOOL KERNEL32_DLL::FreeLibrary(WinDef_h::HMODULE)': cannot convert argument 1 from 'int8' to 'WinDef_h::HMODULE'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:71>): 1 occurrence(s); locations 71:25
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:49>): 1 occurrence(s); locations 49:27

#### C2664 (1 occurrence(s)): `'void_t FUN_140003da4(uint2 *,undefined4)': cannot convert argument 1 from 'undefined8' to 'uint2 *'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:32>): 1 occurrence(s); locations 32:13

### Value, pointer, or return type cannot be converted (122 diagnostics, 65 artifacts)

Trace source and destination types through the recovered signature and expression. Fix wrong type/return inference where the evidence supports it; use a localized C++ conversion only when the source is semantically a pointer/integer conversion.

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'winnt_h::PVOID' to 'int8'`

- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:48>): 1 occurrence(s); locations 48:42
- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:34>): 1 occurrence(s); locations 34:46

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'const char`

- [FUN_14000819C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000819C/FUN_14000819C.cpp:10>): 1 occurrence(s); locations 10:16

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'WinDef_h::LPVOID'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:34>): 1 occurrence(s); locations 34:14

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint8'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:100>): 1 occurrence(s); locations 100:26
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:55>): 3 occurrence(s); locations 55:24, 103:26, 186:30

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'void_t' to 'uint4'`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:155>): 2 occurrence(s); locations 155:36, 161:34

#### C2440 (1 occurrence(s)): `'reinterpret_cast': cannot convert from 'uint4' to 'uint8'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:167>): 1 occurrence(s); locations 167:38

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'undefined8' to 'void_t *'`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:38>): 1 occurrence(s); locations 38:28

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 'int8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:34>): 2 occurrence(s); locations 34:26, 35:17

#### C2440 (1 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'void_t *'`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>): 1 occurrence(s); locations 50:12

#### C2440 (3 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>): 1 occurrence(s); locations 13:12
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>): 1 occurrence(s); locations 12:12
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>): 1 occurrence(s); locations 13:12

#### C2440 (2 occurrence(s)): `'=': cannot convert from 'uintptr_t' to 're::array<undefined1,32> *'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:45>): 2 occurrence(s); locations 45:15, 81:15

#### C2440 (65 occurrence(s)): `'=': cannot convert from 'void_t' to 'int8'`

- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:27>): 1 occurrence(s); locations 27:36
- [FUN_140002E24](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E24/FUN_140002E24.cpp:25>): 1 occurrence(s); locations 25:26
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:113>): 4 occurrence(s); locations 113:28, 115:28, 138:28, 146:28
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:24>): 1 occurrence(s); locations 24:24
- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:34>): 1 occurrence(s); locations 34:28
- [FUN_140004FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004FD0/FUN_140004FD0.cpp:19>): 1 occurrence(s); locations 19:26
- [FUN_140005004](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005004/FUN_140005004.cpp:19>): 1 occurrence(s); locations 19:26
- [FUN_140005220](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005220/FUN_140005220.cpp:13>): 1 occurrence(s); locations 13:24
- [FUN_14000607C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000607C/FUN_14000607C.cpp:12>): 1 occurrence(s); locations 12:24
- [FUN_1400060D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400060D0/FUN_1400060D0.cpp:16>): 4 occurrence(s); locations 16:26, 18:28, 23:26, 26:26
- [FUN_140006390](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006390/FUN_140006390.cpp:18>): 1 occurrence(s); locations 18:26
- [FUN_140006794](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006794/FUN_140006794.cpp:13>): 3 occurrence(s); locations 13:24, 15:26, 22:24
- [FUN_1400067D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400067D0/FUN_1400067D0.cpp:14>): 3 occurrence(s); locations 14:24, 16:26, 23:30
- [FUN_140006824](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006824/FUN_140006824.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_140006838](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006838/FUN_140006838.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_14000684C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000684C/FUN_14000684C.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_140006864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006864/FUN_140006864.cpp:11>): 1 occurrence(s); locations 11:24
- [FUN_14000687C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000687C/FUN_14000687C.cpp:20>): 3 occurrence(s); locations 20:24, 23:24, 25:24
- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:20>): 2 occurrence(s); locations 20:26, 22:26
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:93>): 9 occurrence(s); locations 93:28, 97:28, 99:28, 106:28, 108:30, 110:30, 196:32, 198:32, 221:26
- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:46>): 2 occurrence(s); locations 46:26, 49:28
- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:37>): 1 occurrence(s); locations 37:24
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:31>): 7 occurrence(s); locations 31:24, 33:24, 41:24, 43:24, 45:24, 56:24, 58:24
- [FUN_140008478](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008478/FUN_140008478.cpp:34>): 1 occurrence(s); locations 34:28
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:26>): 3 occurrence(s); locations 26:24, 62:24, 64:26
- [FUN_14000B65C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B65C/FUN_14000B65C.cpp:22>): 2 occurrence(s); locations 22:28, 25:28
- [FUN_14000B6F2](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B6F2/FUN_14000B6F2.cpp:23>): 4 occurrence(s); locations 23:24, 27:24, 30:24, 35:24
- [FUN_14000B7BA](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B7BA/FUN_14000B7BA.cpp:23>): 2 occurrence(s); locations 23:24, 25:24
- [FUN_14000B856](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B856/FUN_14000B856.cpp:11>): 2 occurrence(s); locations 11:24, 13:26

#### C2440 (9 occurrence(s)): `'=': cannot convert from 'void_t' to 'int4'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:29>): 2 occurrence(s); locations 29:24, 33:28
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>): 1 occurrence(s); locations 18:26
- [FUN_1400063F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400063F4/FUN_1400063F4.cpp:14>): 1 occurrence(s); locations 14:24
- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:21>): 1 occurrence(s); locations 21:24
- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:26>): 1 occurrence(s); locations 26:24
- [FUN_140006550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006550/FUN_140006550.cpp:24>): 1 occurrence(s); locations 24:24
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:38>): 2 occurrence(s); locations 38:35, 41:59

#### C2440 (3 occurrence(s)): `'=': cannot convert from 'winnt_h::HANDLE' to 'undefined8'`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:32>): 1 occurrence(s); locations 32:42
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:17>): 1 occurrence(s); locations 17:44
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:67>): 1 occurrence(s); locations 67:42

#### C2440 (12 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined8'`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:93>): 1 occurrence(s); locations 93:36
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:57>): 1 occurrence(s); locations 57:24
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:96>): 2 occurrence(s); locations 96:26, 143:32
- [FUN_14000868C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000868C/FUN_14000868C.cpp:21>): 1 occurrence(s); locations 21:24
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:15>): 1 occurrence(s); locations 15:24
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:15>): 1 occurrence(s); locations 15:24
- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:33>): 3 occurrence(s); locations 33:30, 49:35, 55:30
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:223>): 1 occurrence(s); locations 223:26
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:63>): 1 occurrence(s); locations 63:26

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'winnt_h::PRUNTIME_FUNCTION' to 'int8'`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:58>): 1 occurrence(s); locations 58:55

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'`

- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>): 1 occurrence(s); locations 29:24

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'void_t' to 'undefined4'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:32>): 1 occurrence(s); locations 32:26

#### C2440 (4 occurrence(s)): `'=': cannot convert from 'WinDef_h::HMODULE' to 'int8'`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:59>): 2 occurrence(s); locations 59:43, 64:48
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:38>): 2 occurrence(s); locations 38:45, 42:50

#### C2440 (5 occurrence(s)): `'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:35>): 2 occurrence(s); locations 35:16, 50:16
- [FUN_140002EF8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002EF8/FUN_140002EF8.cpp:25>): 1 occurrence(s); locations 25:14
- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:28>): 1 occurrence(s); locations 28:14
- [FUN_14000470C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000470C/FUN_14000470C.cpp:14>): 1 occurrence(s); locations 14:12

#### C2440 (1 occurrence(s)): `'=': cannot convert from 'WinDef_h::FARPROC' to 'int8'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:23>): 1 occurrence(s); locations 23:60

### Referenced symbol or member is not declared or visible (49 diagnostics, 21 artifacts)

Resolve the semantic identity and namespace for the missing name, then repair global/type/import discovery or emitted declaration visibility. Do not add unrelated headers or synthesize project-specific symbols.

#### C2039 (1 occurrence(s)): `'ROUTINE': is not a member of 'winnt_h'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2065 (2 occurrence(s)): `'DAT_140010e40': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:55>): 2 occurrence(s); locations 55:36, 56:36

#### C2065 (5 occurrence(s)): `'DAT_140017a20': undeclared identifier`

- [FUN_14000B21C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B21C/FUN_14000B21C.cpp:16>): 3 occurrence(s); locations 16:7, 17:5, 19:10
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:19>): 2 occurrence(s); locations 19:39, 25:41

#### C2065 (1 occurrence(s)): `'DAT_140010e20': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:52>): 1 occurrence(s); locations 52:36

#### C2065 (2 occurrence(s)): `'DAT_140010e30': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:53>): 2 occurrence(s); locations 53:36, 54:36

#### C2065 (4 occurrence(s)): `'DAT_1400181a8': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:46>): 4 occurrence(s); locations 46:15, 47:56, 50:5, 57:19

#### C2065 (5 occurrence(s)): `'DAT_1400189b8': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:18>): 5 occurrence(s); locations 18:3, 24:7, 28:7, 31:8, 35:7

#### C2065 (3 occurrence(s)): `'DAT_1400189bc': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:19>): 3 occurrence(s); locations 19:3, 25:7, 34:7

#### C2065 (2 occurrence(s)): `'DAT_140018598': undeclared identifier`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:21>): 2 occurrence(s); locations 21:7, 22:5

#### C2065 (1 occurrence(s)): `'DAT_140018148': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:49>): 1 occurrence(s); locations 49:5

#### C2065 (1 occurrence(s)): `'DAT_140018130': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:58>): 1 occurrence(s); locations 58:3

#### C2065 (1 occurrence(s)): `'output_only_global': undeclared identifier`

- [FUN_1400015D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400015D0/FUN_1400015D0.cpp:10>): 1 occurrence(s); locations 10:3

#### C2065 (2 occurrence(s)): `'DAT_140017ac8': undeclared identifier`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:90>): 2 occurrence(s); locations 90:3, 90:19

#### C2065 (1 occurrence(s)): `'heap_graph_published': undeclared identifier`

- [FUN_140001550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001550/FUN_140001550.cpp:27>): 1 occurrence(s); locations 27:3

#### C2065 (2 occurrence(s)): `'DAT_140010dd0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:50>): 2 occurrence(s); locations 50:36, 51:36

#### C2065 (1 occurrence(s)): `'heap_published_object': undeclared identifier`

- [FUN_140001500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001500/FUN_140001500.cpp:24>): 1 occurrence(s); locations 24:3

#### C2065 (5 occurrence(s)): `'DAT_1400177e0': undeclared identifier`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:83>): 1 occurrence(s); locations 83:15
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:34>): 1 occurrence(s); locations 34:15
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:39>): 1 occurrence(s); locations 39:15

#### C2065 (2 occurrence(s)): `'DAT_140017ea0': undeclared identifier`

- [FUN_140005400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005400/FUN_140005400.cpp:13>): 2 occurrence(s); locations 13:3, 14:10

#### C2065 (2 occurrence(s)): `'DAT_140010dc0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:48>): 2 occurrence(s); locations 48:36, 49:36

#### C2065 (2 occurrence(s)): `'DAT_140017e90': undeclared identifier`

- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:22>): 2 occurrence(s); locations 22:27, 24:3

#### C2065 (1 occurrence(s)): `'DAT_140017ae8': undeclared identifier`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:25>): 1 occurrence(s); locations 25:3

#### C2065 (1 occurrence(s)): `'DAT_1400171d0': undeclared identifier`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:196>): 1 occurrence(s); locations 196:13

#### C3861 (2 occurrence(s)): `'LoadStringW': identifier not found`

- [FUN_1400013F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400013F0/FUN_1400013F0.cpp:45>): 2 occurrence(s); locations 45:18, 46:11

### Generated syntax or declaration is invalid (28 diagnostics, 3 artifacts)

Inspect the earliest syntax failure in each affected translation unit/header first; later diagnostics can cascade. Compare source artifacts to the no-PDB Ghidra report as a reference and fix the responsible signature/type/declarator emission rule.

#### C2059 (1 occurrence(s)): `syntax error: 'return'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:53>): 1 occurrence(s); locations 53:3

#### C2059 (1 occurrence(s)): `syntax error: 'while'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:52>): 1 occurrence(s); locations 52:5

#### C2059 (2 occurrence(s)): `syntax error: '>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>): 1 occurrence(s); locations 43:36
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:66

#### C2059 (1 occurrence(s)): `syntax error: '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:54>): 1 occurrence(s); locations 54:1

#### C2059 (7 occurrence(s)): `syntax error: ')'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>): 6 occurrence(s); locations 24:29, 41:38, 43:40, 43:59, 44:53, 44:63
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:21>): 1 occurrence(s); locations 21:43

#### C2061 (1 occurrence(s)): `syntax error: identifier 'ROUTINE'`

- [C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>): 1 occurrence(s); locations 148:50

#### C2143 (6 occurrence(s)): `syntax error: missing ';' before '{'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>): 5 occurrence(s); locations 24:31, 29:27, 33:29, 40:6, 44:65
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:21>): 1 occurrence(s); locations 21:45

#### C2143 (5 occurrence(s)): `syntax error: missing ';' before '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:26>): 4 occurrence(s); locations 26:3, 35:5, 36:3, 54:1
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:23>): 1 occurrence(s); locations 23:5

#### C2628 (1 occurrence(s)): `'' followed by '__wchar_t' is illegal (did you forget a ';'?)`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:58

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '<'`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:24>): 1 occurrence(s); locations 24:57

#### C2947 (1 occurrence(s)): `expecting '>' to terminate template-argument-list, found '>>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>): 1 occurrence(s); locations 43:36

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
- Forced decompilation: `taskQueue/enqueueFunctions` accepted all 343 identities with `forceNativeDecompilation=true`; no unknown or external identities.
- Source regeneration: eight `taskQueue/enqueueSourceFilePage` requests accepted 717 source artifacts; no pending, running, retry-wait, or failed source-refresh tasks remained.
- Compiler command: `cmd.exe /d /c build_materialized_sources.bat` from the project `recode/build`; CMake selected mode `all` and all 717 files. Exit code 1; 328 MSVC diagnostics. Full output was captured at `%TEMP%\\recode-no-pdb-compile-20261121-refresh.log`, parsed into this inventory, and then removed as a temporary task output.

## Fix Priorities

1. Inspect the first parse/declaration errors per file before treating downstream diagnostics as independent.
2. Trace call mismatches to the exact function identity and recovered prototype/ABI; preserve the actual arguments and fix the shared type/signature source.
3. For conversion failures, identify the incorrect recovered source/destination type and keep any emitted cast local to the expression that needs it.
4. Resolve missing identifiers through indexed global/import/type identities and namespace/dependency emission, not name-specific hard-coding or extra unrelated headers.
5. Compare only relevant no-PDB oracle functions/types at `tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb` to distinguish a source-port issue from input/type-recovery or materialization behavior.
