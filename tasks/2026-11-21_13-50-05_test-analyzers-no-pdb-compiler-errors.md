# Baseline Compiler Errors: test_analyzers_integration_no_pdb

## Scope and Result

The initial full materialized-source build used `mode: all` and `includeAllHeaders: true`. CMake selected 717 read-only `.cpp`/`.h` artifacts. MSVC reported 820 errors across 199 generated `.cpp` files plus generated headers. No implementation fix had been applied before this capture.

The artifact compiler validates compilation/linkage and does not establish runtime behavior. Warnings are excluded from the error count.

## Root-Cause Groups and Suggested Investigation

### Imported/API declarations are unavailable at call sites

- Diagnostics: **102**; affected artifacts: **52**.

**Potential general fix:** Generated sources call library functions without including or qualifying their generated imported-library declaration. Verify address-based import target propagation and generated header dependencies; do not add Windows SDK headers or resolve imports by identifier spelling.

**Affected functions/artifacts:** `FUN_1400013F0`, `FUN_140001470`, `FUN_1400014B0`, `FUN_1400014D0`, `FUN_140001500`, `FUN_140001550`, `FUN_140001890`, `FUN_140002598`, `FUN_140002600`, `FUN_14000266C`, `FUN_1400026B8`, `FUN_14000299C`, `FUN_140002B38`, `FUN_140002CE8`, `FUN_140002E68`, `FUN_140003104`, `FUN_1400031E8`, `FUN_140003218`, `FUN_140003560`, `FUN_1400035E0`, `FUN_140003A7C`, `FUN_140003CB0`, `FUN_140004074`, `FUN_14000418C`, `FUN_140004728`, `FUN_140004CB0`, `FUN_140004D44`, `FUN_140005400`, `FUN_140005BD0`, `FUN_140006144`, `FUN_140006484`, `FUN_140006690`, `FUN_140007104`, `FUN_140007BC4`, `FUN_1400088CC`, `FUN_140008A64`, `FUN_140008CA8`, `FUN_140008D50`, `FUN_140009828`, `FUN_1400098B8`, `FUN_140009DA8`, `FUN_14000A09C`, `FUN_14000A1BC`, `FUN_14000A650`, `FUN_14000A758`, `FUN_14000A874`, `FUN_14000AB08`, `FUN_14000AE38`, `FUN_14000B0F0`, `FUN_14000B21C`, `FUN_14000B270`, `FUN_14000B28C`

### Call signatures or argument lists disagree

- Diagnostics: **245**; affected artifacts: **127**.

**Potential general fix:** Compare call target address, imported/callee signature, and rendered declaration. Restore complete ABI parameter and return metadata at the source boundary; avoid name-based API special cases.

**Affected functions/artifacts:** `FUN_1400018B0`, `FUN_140001C30`, `FUN_140001FF0`, `FUN_140002010`, `FUN_140002050`, `FUN_140002200`, `FUN_140002598`, `FUN_140002600`, `FUN_1400026B8`, `FUN_1400028C4`, `FUN_14000297C`, `FUN_14000299C`, `FUN_140002B38`, `FUN_140002B90`, `FUN_140002BD0`, `FUN_140002CE8`, `FUN_140002DA0`, `FUN_140002F60`, `FUN_14000300C`, `FUN_140003044`, `FUN_140003104`, `FUN_1400031E8`, `FUN_140003218`, `FUN_14000327C`, `FUN_140003288`, `FUN_1400032D0`, `FUN_140003300`, `FUN_1400036C4`, `FUN_140003864`, `FUN_14000396C`, `FUN_1400039DC`, `FUN_140003A7C`, `FUN_140003C30`, `FUN_140003CB0`, `FUN_140003DA4`, `FUN_140003E08`, `FUN_140003FD8`, `FUN_140004074`, `FUN_14000418C`, `FUN_140004384`, `FUN_1400045F4`, `FUN_1400046AC`, `FUN_14000470C`, `FUN_140004728`, `FUN_140004B68`, `FUN_140004B9C`, `FUN_140004D44`, `FUN_140005088`, `FUN_1400050C4`, `FUN_140005274`, `FUN_1400052B0`, `FUN_140005300`, `FUN_140005340`, `FUN_140005500`, `FUN_140005834`, `FUN_1400058E0`, `FUN_1400059D0`, `FUN_140006008`, `FUN_140006144`, `FUN_140006484`, `FUN_1400069E8`, `FUN_140007104`, `FUN_140007358`, `FUN_140007558`, `FUN_140007618`, `FUN_1400076EC`, `FUN_140007BC4`, `FUN_140007F20`, `FUN_140008158`, `FUN_140008160`, `FUN_1400081BC`, `FUN_140008204`, `FUN_140008248`, `FUN_14000828C`, `FUN_140008500`, `FUN_14000868C`, `FUN_1400088CC`, `FUN_140008AD0`, `FUN_140008B20`, `FUN_140008B50`, `FUN_140008B80`, `FUN_140008FB0`, `FUN_1400090B4`, `FUN_1400090D0`, `FUN_140009170`, `FUN_1400094E0`, `FUN_140009528`, `FUN_140009828`, `FUN_1400098B8`, `FUN_14000996C`, `FUN_140009A08`, `FUN_140009AEC`, `FUN_140009B4C`, `FUN_140009BD8`, `FUN_140009CB4`, `FUN_140009EE0`, `FUN_140009F5C`, `FUN_14000A09C`, `FUN_14000A1BC`, `FUN_14000A874`, `FUN_14000A9E8`, `FUN_14000AB08`, `FUN_14000AE38`, `FUN_14000AFB4`, `FUN_14000B02C`, `FUN_14000B0F0`, `FUN_14000B440`, `FUN_14000B4F0`, `FUN_14000B50A`, `FUN_14000B524`, `FUN_14000B53E`, `FUN_14000B585`, `FUN_14000B59F`, `FUN_14000B5C0`, `FUN_14000B5D9`, `FUN_14000B5F3`, `FUN_14000B60C`, `FUN_14000B630`, `FUN_14000B646`, `FUN_14000B7BA`, `FUN_14000B8A0`, `FUN_14000B8B9`, `FUN_14000B8D4`, `FUN_14000B8F1`, `FUN_14000B909`, `FUN_14000B923`, `FUN_14000B93A`

### Undeclared local values and globals

- Diagnostics: **168**; affected artifacts: **40**.

**Potential general fix:** Separate missing function-local declarations from missing global declarations. Compare Ghidra oracle and native decompiler output, then repair symbol/type propagation or required generated-file dependency; do not synthesize arbitrary declarations.

**Affected functions/artifacts:** `FUN_140001500`, `FUN_140001550`, `FUN_1400015D0`, `FUN_1400018B0`, `FUN_140002100`, `FUN_140002120`, `FUN_140002200`, `FUN_140002F60`, `FUN_140003044`, `FUN_140003104`, `FUN_140003560`, `FUN_140003638`, `FUN_14000383C`, `FUN_14000389C`, `FUN_1400038C4`, `FUN_14000396C`, `FUN_1400039DC`, `FUN_140003E08`, `FUN_140004384`, `FUN_140004CB0`, `FUN_140004D44`, `FUN_140004F64`, `FUN_140004F98`, `FUN_140005340`, `FUN_140005400`, `FUN_140005BD0`, `FUN_140005C80`, `FUN_140006690`, `FUN_1400076EC`, `FUN_140008D50`, `FUN_140009030`, `FUN_140009708`, `FUN_14000A650`, `FUN_14000A758`, `FUN_14000A874`, `FUN_14000AB08`, `FUN_14000AF00`, `FUN_14000B1DC`, `FUN_14000B21C`, `FUN_14000B28C`

### Invalid conversions and return-value handling

- Diagnostics: **172**; affected artifacts: **86**.

**Potential general fix:** Inspect expression type, call return ABI, hidden return storage, and pointer conversions. Preserve concise native syntax; add only required C++ casts or ABI metadata when compiler evidence requires it.

**Affected functions/artifacts:** `FUN_1400018B0`, `FUN_140001C30`, `FUN_140002598`, `FUN_140002600`, `FUN_140002AD8`, `FUN_140002AFC`, `FUN_140002B38`, `FUN_140002CE8`, `FUN_140002E08`, `FUN_140002E24`, `FUN_140002E68`, `FUN_140002EF8`, `FUN_140003218`, `FUN_140003300`, `FUN_140003560`, `FUN_14000396C`, `FUN_140003C30`, `FUN_140003CB0`, `FUN_140003FD8`, `FUN_140004384`, `FUN_1400046AC`, `FUN_14000470C`, `FUN_140004728`, `FUN_140004CB0`, `FUN_140004D44`, `FUN_140004FD0`, `FUN_140005004`, `FUN_140005088`, `FUN_140005220`, `FUN_1400052B0`, `FUN_140005500`, `FUN_1400058CC`, `FUN_140005BD0`, `FUN_140005C80`, `FUN_14000607C`, `FUN_1400060D0`, `FUN_140006390`, `FUN_1400063F4`, `FUN_140006420`, `FUN_140006484`, `FUN_140006550`, `FUN_140006794`, `FUN_1400067D0`, `FUN_140006824`, `FUN_140006838`, `FUN_14000684C`, `FUN_140006864`, `FUN_14000687C`, `FUN_1400069E8`, `FUN_1400070E8`, `FUN_140007104`, `FUN_140007558`, `FUN_1400076EC`, `FUN_140007BC4`, `FUN_140007F20`, `FUN_140008158`, `FUN_14000819C`, `FUN_14000828C`, `FUN_140008478`, `FUN_140008500`, `FUN_14000868C`, `FUN_140008AD0`, `FUN_140008B20`, `FUN_140008B80`, `FUN_140008BC8`, `FUN_140009170`, `FUN_1400094E0`, `FUN_140009528`, `FUN_1400098B8`, `FUN_14000996C`, `FUN_140009A08`, `FUN_140009B4C`, `FUN_140009BD8`, `FUN_140009DA8`, `FUN_140009F5C`, `FUN_14000A09C`, `FUN_14000A1BC`, `FUN_14000A874`, `FUN_14000AB08`, `FUN_14000AE38`, `FUN_14000AFB4`, `FUN_14000B0F0`, `FUN_14000B65C`, `FUN_14000B6F2`, `FUN_14000B7BA`, `FUN_14000B856`

### Malformed emitted syntax/declarations

- Diagnostics: **102**; affected artifacts: **33**.

**Potential general fix:** Use the earliest parser diagnostic per function, compare decompiler C, generated text and Ghidra, and fix the narrow renderer/input rule. Later syntax diagnostics may be cascades.

**Affected functions/artifacts:** `FUN_140002100`, `FUN_140002120`, `FUN_140002200`, `FUN_1400026B8`, `FUN_140002F60`, `FUN_140003104`, `FUN_140003560`, `FUN_140003638`, `FUN_14000383C`, `FUN_14000389C`, `FUN_1400038C4`, `FUN_14000396C`, `FUN_1400039DC`, `FUN_140003E08`, `FUN_1400040F4`, `FUN_140004728`, `FUN_140004CB0`, `FUN_140004D44`, `FUN_140004F64`, `FUN_140004F98`, `FUN_1400059D0`, `FUN_140005BD0`, `FUN_140005C80`, `FUN_140009030`, `FUN_1400090E0`, `FUN_140009708`, `FUN_14000AB08`, `FUN_14000AEE8`, `FUN_14000B1DC`, `FUN_14000B28C`, `FUN_14000B400`, `winnt`

### Conflicting declarations or ambiguous overloads

- Diagnostics: **31**; affected artifacts: **17**.

**Potential general fix:** Check canonical function identity, namespace, return type, overload set, and generated-header ownership. Repair declaration merging and include/dependency modeling generally.

**Affected functions/artifacts:** `FUN_140002200`, `FUN_140002CE8`, `FUN_140002E68`, `FUN_140002FD0`, `FUN_14000396C`, `FUN_1400046AC`, `FUN_140005300`, `FUN_1400053B0`, `FUN_140007104`, `FUN_1400090E0`, `FUN_140009708`, `FUN_1400098B8`, `FUN_14000A1BC`, `FUN_14000AEE8`, `FUN_14000AEF0`, `FUN_14000B28C`, `winnt`

## Exact MSVC Diagnostic Groups

Every unique `(error code, diagnostic text)` group is listed with occurrence count and affected function or header artifacts.

### C2440 (64 occurrences, 28 artifacts)

`'=': cannot convert from 'void_t' to 'int8'`

- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:24>)
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:113>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:24>)
- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:34>)
- [FUN_140004FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004FD0/FUN_140004FD0.cpp:19>)
- [FUN_140005004](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005004/FUN_140005004.cpp:19>)
- [FUN_140005220](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005220/FUN_140005220.cpp:13>)
- [FUN_14000607C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000607C/FUN_14000607C.cpp:12>)
- [FUN_1400060D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400060D0/FUN_1400060D0.cpp:16>)
- [FUN_140006390](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006390/FUN_140006390.cpp:18>)
- [FUN_140006794](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006794/FUN_140006794.cpp:13>)
- [FUN_1400067D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400067D0/FUN_1400067D0.cpp:14>)
- [FUN_140006824](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006824/FUN_140006824.cpp:11>)
- [FUN_140006838](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006838/FUN_140006838.cpp:11>)
- [FUN_14000684C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000684C/FUN_14000684C.cpp:11>)
- [FUN_140006864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006864/FUN_140006864.cpp:11>)
- [FUN_14000687C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000687C/FUN_14000687C.cpp:21>)
- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:21>)
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:95>)
- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:46>)
- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:37>)
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:31>)
- [FUN_140008478](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008478/FUN_140008478.cpp:32>)
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:26>)
- [FUN_14000B65C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B65C/FUN_14000B65C.cpp:22>)
- [FUN_14000B6F2](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B6F2/FUN_14000B6F2.cpp:23>)
- [FUN_14000B7BA](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B7BA/FUN_14000B7BA.cpp:23>)
- [FUN_14000B856](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B856/FUN_14000B856.cpp:11>)

### C2065 (40 occurrences, 1 artifacts)

`'pauVar4': undeclared identifier`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:48>)

### C2059 (30 occurrences, 9 artifacts)

`syntax error: ')'`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:42>)
- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:39>)
- [FUN_1400040F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400040F4/FUN_1400040F4.cpp:14>)
- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:74>)
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:79>)
- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:28>)
- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:118>)
- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>)
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:18>)

### C2660 (30 occurrences, 29 artifacts)

`'acrt::unlock': function does not take 1 arguments`

- [FUN_140002B90](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B90/FUN_140002B90.cpp:14>)
- [FUN_140002BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002BD0/FUN_140002BD0.cpp:17>)
- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:23>)
- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:13>)
- [FUN_140003288](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003288/FUN_140003288.cpp:23>)
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:102>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:29>)
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:47>)
- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:139>)
- [FUN_1400045F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400045F4/FUN_1400045F4.cpp:43>)
- [FUN_140005088](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005088/FUN_140005088.cpp:15>)
- [FUN_140005300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005300/FUN_140005300.cpp:23>)
- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:25>)
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:42>)
- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:55>)
- [FUN_14000B4F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B4F0/FUN_14000B4F0.cpp:9>)
- [FUN_14000B50A](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B50A/FUN_14000B50A.cpp:9>)
- [FUN_14000B524](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B524/FUN_14000B524.cpp:9>)
- [FUN_14000B53E](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B53E/FUN_14000B53E.cpp:9>)
- [FUN_14000B585](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B585/FUN_14000B585.cpp:9>)
- [FUN_14000B59F](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B59F/FUN_14000B59F.cpp:10>)
- [FUN_14000B5C0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B5C0/FUN_14000B5C0.cpp:9>)
- [FUN_14000B5D9](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B5D9/FUN_14000B5D9.cpp:9>)
- [FUN_14000B5F3](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B5F3/FUN_14000B5F3.cpp:9>)
- [FUN_14000B60C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B60C/FUN_14000B60C.cpp:9>)
- [FUN_14000B630](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B630/FUN_14000B630.cpp:9>)
- [FUN_14000B646](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B646/FUN_14000B646.cpp:9>)
- [FUN_14000B8A0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B8A0/FUN_14000B8A0.cpp:9>)
- [FUN_14000B8D4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B8D4/FUN_14000B8D4.cpp:9>)

### C2660 (29 occurrences, 12 artifacts)

`'FUN_1400035e0': function does not take 1 arguments`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:34>)
- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:27>)
- [FUN_140003864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003864/FUN_140003864.cpp:14>)
- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:133>)
- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:60>)
- [FUN_140004B68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004B68/FUN_140004B68.cpp:13>)
- [FUN_140004B9C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004B9C/FUN_140004B9C.cpp:18>)
- [FUN_1400050C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400050C4/FUN_1400050C4.cpp:66>)
- [FUN_1400090D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090D0/FUN_1400090D0.cpp:9>)
- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:32>)
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:38>)
- [FUN_140009CB4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009CB4/FUN_140009CB4.cpp:12>)

### C3861 (19 occurrences, 18 artifacts)

`'GetLastError': identifier not found`

- [FUN_140002598](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002598/FUN_140002598.cpp:18>)
- [FUN_140002600](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002600/FUN_140002600.cpp:19>)
- [FUN_14000266C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000266C/FUN_14000266C.cpp:15>)
- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:26>)
- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:27>)
- [FUN_1400035E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400035E0/FUN_1400035E0.cpp:24>)
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:60>)
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:31>)
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:39>)
- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:31>)
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:230>)
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:60>)
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:60>)
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:64>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:81>)
- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:30>)
- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:36>)
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:17>)

### C2065 (18 occurrences, 9 artifacts)

`'extraout_RAX': undeclared identifier`

- [FUN_140002100](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002100/FUN_140002100.cpp:10>)
- [FUN_140002120](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002120/FUN_140002120.cpp:10>)
- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:19>)
- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:24>)
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:24>)
- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:28>)
- [FUN_140009030](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009030/FUN_140009030.cpp:17>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:28>)
- [FUN_14000B1DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B1DC/FUN_14000B1DC.cpp:14>)

### C2065 (17 occurrences, 4 artifacts)

`'ppgVar1': undeclared identifier`

- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:13>)
- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:11>)
- [FUN_140004F64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F64/FUN_140004F64.cpp:17>)
- [FUN_140004F98](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F98/FUN_140004F98.cpp:15>)

### C2660 (15 occurrences, 15 artifacts)

`'acrt::lock': function does not take 1 arguments`

- [FUN_140002B90](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B90/FUN_140002B90.cpp:10>)
- [FUN_140002BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002BD0/FUN_140002BD0.cpp:13>)
- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:16>)
- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:11>)
- [FUN_140003288](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003288/FUN_140003288.cpp:20>)
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:92>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:27>)
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:34>)
- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:34>)
- [FUN_1400045F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400045F4/FUN_1400045F4.cpp:25>)
- [FUN_140005088](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005088/FUN_140005088.cpp:13>)
- [FUN_140005300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005300/FUN_140005300.cpp:20>)
- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:20>)
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:28>)
- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:33>)

### C2440 (15 occurrences, 12 artifacts)

`'=': cannot convert from 'void' to 'int4'`

- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:39>)
- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:53>)
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:37>)
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:54>)
- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:44>)
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:36>)
- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:28>)
- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:52>)
- [FUN_14000996C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000996C/FUN_14000996C.cpp:19>)
- [FUN_140009BD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009BD8/FUN_140009BD8.cpp:52>)
- [FUN_140009DA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009DA8/FUN_140009DA8.cpp:31>)
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:195>)

### C2440 (14 occurrences, 9 artifacts)

`'=': cannot convert from 'void' to 'uint8'`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:165>)
- [FUN_140005088](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005088/FUN_140005088.cpp:14>)
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:15>)
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:62>)
- [FUN_1400094E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400094E0/FUN_1400094E0.cpp:13>)
- [FUN_140009528](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009528/FUN_140009528.cpp:30>)
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:34>)
- [FUN_140009F5C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009F5C/FUN_140009F5C.cpp:33>)
- [FUN_14000AFB4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AFB4/FUN_14000AFB4.cpp:25>)

### C2440 (13 occurrences, 10 artifacts)

`'=': cannot convert from 'void' to 'undefined8'`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:93>)
- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:27>)
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:103>)
- [FUN_1400058CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400058CC/FUN_1400058CC.cpp:11>)
- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:18>)
- [FUN_140008158](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008158/FUN_140008158.cpp:17>)
- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:48>)
- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:27>)
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:219>)
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:59>)

### C2143 (13 occurrences, 7 artifacts)

`syntax error: missing ')' before '*'`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:42>)
- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:39>)
- [FUN_1400040F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400040F4/FUN_1400040F4.cpp:14>)
- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:74>)
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:79>)
- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:28>)
- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:118>)

### C2065 (13 occurrences, 9 artifacts)

`'ghidra': undeclared identifier`

- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:13>)
- [FUN_140003638](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003638/FUN_140003638.cpp:57>)
- [FUN_14000383C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000383C/FUN_14000383C.cpp:13>)
- [FUN_14000389C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000389C/FUN_14000389C.cpp:13>)
- [FUN_1400038C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400038C4/FUN_1400038C4.cpp:58>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:22>)
- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:11>)
- [FUN_140004F64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F64/FUN_140004F64.cpp:17>)
- [FUN_140004F98](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F98/FUN_140004F98.cpp:15>)

### C2440 (11 occurrences, 1 artifacts)

`'return': cannot convert from 're::array<undefined1,32> *' to 'undefined1 (*)[32]'`

- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:53>)

### C2440 (10 occurrences, 9 artifacts)

`'=': cannot convert from 'void' to 'Demangler::acrt::ptd *'`

- [FUN_140002598](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002598/FUN_140002598.cpp:27>)
- [FUN_140002600](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002600/FUN_140002600.cpp:27>)
- [FUN_140002AD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002AD8/FUN_140002AD8.cpp:13>)
- [FUN_140002AFC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002AFC/FUN_140002AFC.cpp:13>)
- [FUN_140002E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E08/FUN_140002E08.cpp:13>)
- [FUN_140002E24](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E24/FUN_140002E24.cpp:27>)
- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:36>)
- [FUN_140002EF8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002EF8/FUN_140002EF8.cpp:28>)
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:69>)

### C2065 (10 occurrences, 1 artifacts)

`'pauVar5': undeclared identifier`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:62>)

### C2143 (10 occurrences, 6 artifacts)

`syntax error: missing ';' before '{'`

- [FUN_14000383C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000383C/FUN_14000383C.cpp:13>)
- [FUN_14000389C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000389C/FUN_14000389C.cpp:13>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:26>)
- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:23>)
- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:24>)
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:18>)

### C2146 (9 occurrences, 9 artifacts)

`syntax error: missing ';' before identifier 'extraout_RAX'`

- [FUN_140002100](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002100/FUN_140002100.cpp:10>)
- [FUN_140002120](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002120/FUN_140002120.cpp:10>)
- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:19>)
- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:24>)
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:24>)
- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:28>)
- [FUN_140009030](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009030/FUN_140009030.cpp:17>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:28>)
- [FUN_14000B1DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B1DC/FUN_14000B1DC.cpp:14>)

### C2065 (9 occurrences, 9 artifacts)

`'unkbyte7': undeclared identifier`

- [FUN_140002100](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002100/FUN_140002100.cpp:10>)
- [FUN_140002120](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002120/FUN_140002120.cpp:10>)
- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:19>)
- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:24>)
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:24>)
- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:28>)
- [FUN_140009030](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009030/FUN_140009030.cpp:17>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:28>)
- [FUN_14000B1DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B1DC/FUN_14000B1DC.cpp:14>)

### C2143 (8 occurrences, 2 artifacts)

`syntax error: missing ';' before '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:26>)
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:20>)

### C2065 (8 occurrences, 1 artifacts)

`'pauVar1': undeclared identifier`

- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:118>)

### C2059 (8 occurrences, 7 artifacts)

`syntax error: 'constant'`

- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:19>)
- [FUN_140003638](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003638/FUN_140003638.cpp:57>)
- [FUN_14000383C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000383C/FUN_14000383C.cpp:13>)
- [FUN_14000389C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000389C/FUN_14000389C.cpp:13>)
- [FUN_1400038C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400038C4/FUN_1400038C4.cpp:58>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:26>)
- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:17>)

### C3861 (7 occurrences, 6 artifacts)

`'SetLastError': identifier not found`

- [FUN_140002598](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002598/FUN_140002598.cpp:29>)
- [FUN_140002600](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002600/FUN_140002600.cpp:29>)
- [FUN_14000266C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000266C/FUN_14000266C.cpp:18>)
- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:41>)
- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:40>)
- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:55>)

### C2440 (7 occurrences, 7 artifacts)

`'=': cannot convert from 'void_t' to 'undefined8'`

- [FUN_1400063F4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400063F4/FUN_1400063F4.cpp:14>)
- [FUN_140006420](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006420/FUN_140006420.cpp:22>)
- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:23>)
- [FUN_140006550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006550/FUN_140006550.cpp:25>)
- [FUN_14000868C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000868C/FUN_14000868C.cpp:21>)
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:15>)
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:15>)

### C2660 (6 occurrences, 3 artifacts)

`'FUN_140009e64': function does not take 1 arguments`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:27>)
- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:21>)
- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:25>)

### C2660 (6 occurrences, 6 artifacts)

`'FUN_140009d80': function does not take 1 arguments`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:39>)
- [FUN_14000A9E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A9E8/FUN_14000A9E8.cpp:49>)
- [FUN_14000AFB4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AFB4/FUN_14000AFB4.cpp:28>)
- [FUN_14000B909](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B909/FUN_14000B909.cpp:9>)
- [FUN_14000B923](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B923/FUN_14000B923.cpp:9>)
- [FUN_14000B93A](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B93A/FUN_14000B93A.cpp:9>)

### C3861 (6 occurrences, 5 artifacts)

`'WriteFile': identifier not found`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:226>)
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:57>)
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:57>)
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:72>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:75>)

### C2065 (5 occurrences, 1 artifacts)

`'DAT_1400189b8': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:18>)

### C2440 (5 occurrences, 3 artifacts)

`'=': cannot convert from 'void' to 'int8'`

- [FUN_140002E24](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E24/FUN_140002E24.cpp:25>)
- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:21>)
- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:25>)

### C2143 (5 occurrences, 5 artifacts)

`syntax error: missing ';' before 'constant'`

- [FUN_140002F60](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002F60/FUN_140002F60.cpp:13>)
- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:22>)
- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:11>)
- [FUN_140004F64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F64/FUN_140004F64.cpp:17>)
- [FUN_140004F98](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004F98/FUN_140004F98.cpp:15>)

### C2660 (5 occurrences, 4 artifacts)

`'_NLG_Notify': function does not take 3 arguments`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:69>)
- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:16>)
- [FUN_140008B50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B50/FUN_140008B50.cpp:9>)
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>)

### C2660 (5 occurrences, 5 artifacts)

`'FUN_1400028c4': function does not take 6 arguments`

- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:18>)
- [FUN_140009F5C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009F5C/FUN_140009F5C.cpp:22>)
- [FUN_14000A9E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A9E8/FUN_14000A9E8.cpp:57>)
- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:54>)
- [FUN_14000B02C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B02C/FUN_14000B02C.cpp:47>)

### C2065 (5 occurrences, 5 artifacts)

`'DAT_1400177e0': undeclared identifier`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:34>)
- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:85>)
- [FUN_14000A650](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A650/FUN_14000A650.cpp:30>)
- [FUN_14000A758](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A758/FUN_14000A758.cpp:30>)
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:35>)

### C2065 (5 occurrences, 1 artifacts)

`'ppgVar2': undeclared identifier`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:22>)

### C2660 (4 occurrences, 2 artifacts)

`'FUN_140004ed4': function does not take 4 arguments`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:54>)
- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:62>)

### C2660 (4 occurrences, 4 artifacts)

`'FUN_140009890': function does not take 1 arguments`

- [FUN_14000996C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000996C/FUN_14000996C.cpp:32>)
- [FUN_140009EE0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009EE0/FUN_140009EE0.cpp:25>)
- [FUN_14000B8B9](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B8B9/FUN_14000B8B9.cpp:9>)
- [FUN_14000B8F1](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B8F1/FUN_14000B8F1.cpp:9>)

### C2660 (4 occurrences, 1 artifacts)

`'FUN_140003ca0': function does not take 2 arguments`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:27>)

### C3861 (4 occurrences, 2 artifacts)

`'LoadLibraryExW': identifier not found`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:58>)
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:37>)

### C2440 (4 occurrences, 3 artifacts)

`'type cast': cannot convert from 'void' to 'Demangler::acrt::ptd *'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:32>)
- [FUN_140002EF8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002EF8/FUN_140002EF8.cpp:25>)
- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:28>)

### C2059 (4 occurrences, 3 artifacts)

`syntax error: '*'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:24>)
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:33>)
- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:21>)

### C2666 (4 occurrences, 1 artifacts)

`'re::array<uint8,62>::operator`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:197>)

### C2660 (4 occurrences, 4 artifacts)

`'FUN_14000b3e0': function does not take 1 arguments`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:18>)
- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:142>)
- [FUN_1400050C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400050C4/FUN_1400050C4.cpp:49>)
- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>)

### C2065 (4 occurrences, 2 artifacts)

`'DAT_140017a20': undeclared identifier`

- [FUN_14000B21C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B21C/FUN_14000B21C.cpp:12>)
- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:16>)

### C2065 (4 occurrences, 1 artifacts)

`'DAT_1400181a8': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:35>)

### C2660 (4 occurrences, 3 artifacts)

`'FUN_140005a98': function does not take 4 arguments`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:162>)
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:219>)
- [FUN_14000A874](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A874/FUN_14000A874.cpp:59>)

### C2760 (4 occurrences, 3 artifacts)

`syntax error: 'constant' was unexpected here; expected 'id-expression'`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:24>)
- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:33>)
- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:21>)

### C2660 (3 occurrences, 3 artifacts)

`'FUN_14000b3e0': function does not take 2 arguments`

- [FUN_140003300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003300/FUN_140003300.cpp:139>)
- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>)
- [FUN_140003DA4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003DA4/FUN_140003DA4.cpp:30>)

### C2664 (3 occurrences, 3 artifacts)

`'FARPROC GetProcAddress(HMODULE,const char *)': cannot convert argument 1 from 'int8' to 'HMODULE'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:17>)
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:80>)
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:58>)

### C2065 (3 occurrences, 1 artifacts)

`'pauVar3': undeclared identifier`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:71>)

### C2660 (3 occurrences, 3 artifacts)

`'FUN_140009d58': function does not take 1 arguments`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:23>)
- [FUN_14000A9E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A9E8/FUN_14000A9E8.cpp:37>)
- [FUN_14000AFB4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AFB4/FUN_14000AFB4.cpp:15>)

### C2660 (3 occurrences, 2 artifacts)

`'FUN_140009320': function does not take 5 arguments`

- [FUN_1400094E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400094E0/FUN_1400094E0.cpp:13>)
- [FUN_140009528](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009528/FUN_140009528.cpp:30>)

### C3861 (3 occurrences, 3 artifacts)

`'FreeLibrary': identifier not found`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:21>)
- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:70>)
- [FUN_1400088CC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400088CC/FUN_1400088CC.cpp:48>)

### C2660 (3 occurrences, 3 artifacts)

`'FUN_1400090ac': function does not take 2 arguments`

- [FUN_140008204](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008204/FUN_140008204.cpp:14>)
- [FUN_140008248](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008248/FUN_140008248.cpp:14>)
- [FUN_140008FB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008FB0/FUN_140008FB0.cpp:12>)

### C2660 (3 occurrences, 1 artifacts)

`'FUN_140003cb0': function does not take 4 arguments`

- [FUN_140005500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005500/FUN_140005500.cpp:110>)

### C3861 (3 occurrences, 2 artifacts)

`'LocalAlloc': identifier not found`

- [FUN_140001500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001500/FUN_140001500.cpp:14>)
- [FUN_140001550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001550/FUN_140001550.cpp:15>)

### C2065 (3 occurrences, 1 artifacts)

`'DAT_1400189bc': undeclared identifier`

- [FUN_14000AF00](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AF00/FUN_14000AF00.cpp:19>)

### C2440 (3 occurrences, 3 artifacts)

`'=': cannot convert from 'void' to 'uint4'`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:52>)
- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:63>)
- [FUN_140009B4C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009B4C/FUN_140009B4C.cpp:21>)

### C2660 (3 occurrences, 3 artifacts)

`'__except_validate_context_record': function does not take 1 arguments`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:39>)
- [FUN_140007F20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007F20/FUN_140007F20.cpp:36>)
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:40>)

### C3861 (3 occurrences, 3 artifacts)

`'GetCurrentProcess': identifier not found`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:29>)
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:14>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:56>)

### C2660 (3 occurrences, 2 artifacts)

`'FUN_140006a70': function does not take 3 arguments`

- [FUN_140007358](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007358/FUN_140007358.cpp:74>)
- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:163>)

### C2660 (3 occurrences, 3 artifacts)

`'__DestructExceptionObject': function does not take 2 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:121>)
- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:54>)
- [FUN_14000B7BA](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B7BA/FUN_14000B7BA.cpp:21>)

### C2440 (3 occurrences, 3 artifacts)

`'type cast': cannot convert from 'void_t' to 'code (__cdecl *)'`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>)
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>)
- [FUN_140008B80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B80/FUN_140008B80.cpp:13>)

### C3861 (3 occurrences, 3 artifacts)

`'RtlLookupFunctionEntry': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:47>)
- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:33>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:36>)

### C3861 (2 occurrences, 2 artifacts)

`'RtlUnwindEx': identifier not found`

- [FUN_140006144](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006144/FUN_140006144.cpp:70>)
- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:65>)

### C2660 (2 occurrences, 1 artifacts)

`'__vcrt_FlsSetValue': function does not take 2 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:39>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140010e40': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:53>)

### C2660 (2 occurrences, 2 artifacts)

`'__std_exception_copy': function does not take 1 arguments`

- [FUN_140008160](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008160/FUN_140008160.cpp:13>)
- [FUN_1400081BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400081BC/FUN_1400081BC.cpp:15>)

### C3861 (2 occurrences, 1 artifacts)

`'VirtualProtect': identifier not found`

- [FUN_140003A7C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003A7C/FUN_140003A7C.cpp:36>)

### C2660 (2 occurrences, 2 artifacts)

`'FUN_1400072e8': function does not take 1 arguments`

- [FUN_140006484](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006484/FUN_140006484.cpp:23>)
- [FUN_14000868C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000868C/FUN_14000868C.cpp:21>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140010e30': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:51>)

### C3861 (2 occurrences, 2 artifacts)

`'DeleteCriticalSection': identifier not found`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:29>)
- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:37>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140010dd0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:48>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140010dc0': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:46>)

### C2660 (2 occurrences, 1 artifacts)

`'FUN_140005c80': function does not take 3 arguments`

- [FUN_140003E08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003E08/FUN_140003E08.cpp:44>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140017e90': undeclared identifier`

- [FUN_140005340](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005340/FUN_140005340.cpp:22>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140017ea0': undeclared identifier`

- [FUN_140005400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005400/FUN_140005400.cpp:11>)

### C2660 (2 occurrences, 2 artifacts)

`'_CallSettingFrame': function does not take 3 arguments`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>)
- [FUN_140008500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008500/FUN_140008500.cpp:58>)

### C2660 (2 occurrences, 2 artifacts)

`'_NLG_Notify': function does not take 2 arguments`

- [FUN_140008AD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008AD0/FUN_140008AD0.cpp:13>)
- [FUN_140008B20](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008B20/FUN_140008B20.cpp:12>)

### C4430 (2 occurrences, 1 artifacts)

`missing type specifier - int assumed. Note: C++ does not support default-int`

- [FUN_1400090E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090E0/FUN_1400090E0.h:7>)

### C2440 (2 occurrences, 2 artifacts)

`'=': cannot convert from 'void_t' to 'int4'`

- [FUN_1400052B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400052B0/FUN_1400052B0.cpp:18>)
- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:33>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140018598': undeclared identifier`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:21>)

### C2660 (2 occurrences, 2 artifacts)

`'getSystemCP': function does not take 1 arguments`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:53>)
- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:63>)

### C2660 (2 occurrences, 1 artifacts)

`'FUN_140004ed4': function does not take 6 arguments`

- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:48>)

### C2100 (2 occurrences, 1 artifacts)

`you cannot dereference an operand of type 'undefined8'`

- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:118>)

### C2398 (2 occurrences, 1 artifacts)

`Element '1': conversion from 'undefined8' to 'undefined1' requires a narrowing conversion`

- [FUN_140005C80](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005C80/FUN_140005C80.cpp:123>)

### C2660 (2 occurrences, 2 artifacts)

`'LocaleUpdate_ns::_LocaleUpdate': function does not take 2 arguments`

- [FUN_140004074](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004074/FUN_140004074.cpp:21>)
- [FUN_140005834](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005834/FUN_140005834.cpp:15>)

### C2660 (2 occurrences, 2 artifacts)

`'update_thread_multibyte_data_internal': function does not take 2 arguments`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:52>)
- [FUN_14000470C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000470C/FUN_14000470C.cpp:15>)

### C2660 (2 occurrences, 1 artifacts)

`'acrt::LCMapStringA': function does not take 4 arguments`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:101>)

### C3861 (2 occurrences, 2 artifacts)

`'GetCPInfo': identifier not found`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:56>)
- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:141>)

### C2660 (2 occurrences, 2 artifacts)

`'FUN_140003218': function does not take 1 arguments`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:40>)
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:17>)

### C3861 (2 occurrences, 2 artifacts)

`'SetUnhandledExceptionFilter': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:58>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:54>)

### C3861 (2 occurrences, 2 artifacts)

`'ExitProcess': identifier not found`

- [FUN_140001890](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001890/FUN_140001890.cpp:12>)
- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:19>)

### C2660 (2 occurrences, 2 artifacts)

`'FUN_140002ef8': function does not take 2 arguments`

- [FUN_140002598](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002598/FUN_140002598.cpp:27>)
- [FUN_140002600](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002600/FUN_140002600.cpp:27>)

### C3861 (2 occurrences, 2 artifacts)

`'TerminateProcess': identifier not found`

- [FUN_1400031E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400031E8/FUN_1400031E8.cpp:15>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:57>)

### C3861 (2 occurrences, 2 artifacts)

`'UnhandledExceptionFilter': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:59>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:55>)

### C2664 (2 occurrences, 1 artifacts)

`'void_t FUN_140005050(int8 *,int8 *)': cannot convert argument 1 from '__int64' to 'int8 *'`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:40>)

### C3861 (2 occurrences, 2 artifacts)

`'RtlVirtualUnwind': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:49>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:42>)

### C2660 (2 occurrences, 2 artifacts)

`'FUN_140001fe0': function does not take 0 arguments`

- [FUN_140001FF0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001FF0/FUN_140001FF0.cpp:11>)
- [FUN_140002050](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002050/FUN_140002050.cpp:11>)

### C3861 (2 occurrences, 2 artifacts)

`'RtlCaptureContext': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:46>)
- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:34>)

### C2065 (2 occurrences, 1 artifacts)

`'DAT_140017ac8': undeclared identifier`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:90>)

### C2660 (2 occurrences, 1 artifacts)

`'FUN_140009170': function does not take 4 arguments`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:195>)

### C3861 (2 occurrences, 2 artifacts)

`'CloseHandle': identifier not found`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:34>)
- [FUN_14000B270](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B270/FUN_14000B270.cpp:17>)

### C2860 (2 occurrences, 1 artifacts)

`'void' cannot be used as a function parameter except for '(void)'`

- [FUN_14000B400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B400/FUN_14000B400.h:7>)

### C3861 (2 occurrences, 2 artifacts)

`'GetTickCount': identifier not found`

- [FUN_140001470](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001470/FUN_140001470.cpp:14>)
- [FUN_1400014B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400014B0/FUN_1400014B0.cpp:13>)

### C2440 (2 occurrences, 1 artifacts)

`'=': cannot convert from 'uintptr_t' to 'int8 *'`

- [FUN_140009A08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009A08/FUN_140009A08.cpp:34>)

### C2660 (2 occurrences, 2 artifacts)

`'FUN_1400026b8': function does not take 2 arguments`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:28>)
- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:34>)

### C3861 (2 occurrences, 2 artifacts)

`'IsProcessorFeaturePresent': identifier not found`

- [FUN_14000299C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000299C/FUN_14000299C.cpp:23>)
- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:29>)

### C3861 (2 occurrences, 2 artifacts)

`'HeapAlloc': identifier not found`

- [FUN_140003560](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003560/FUN_140003560.cpp:35>)
- [FUN_140004CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004CB0/FUN_140004CB0.cpp:33>)

### C3861 (2 occurrences, 1 artifacts)

`'LoadStringW': identifier not found`

- [FUN_1400013F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400013F0/FUN_1400013F0.cpp:45>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009a08': function does not take 4 arguments`

- [FUN_140009AEC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009AEC/FUN_140009AEC.cpp:28>)

### C3861 (1 occurrences, 1 artifacts)

`'TlsSetValue': identifier not found`

- [FUN_140008A64](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008A64/FUN_140008A64.cpp:25>)

### C3083 (1 occurrences, 1 artifacts)

`'EXCEPTION': the symbol to the left of a '::' must be a type`

- [winnt](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>)

### C2039 (1 occurrences, 1 artifacts)

`'ROUTINE': is not a member of 'winnt_h'`

- [winnt](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>)

### C2556 (1 occurrences, 1 artifacts)

`'undefined4 FUN_14000aef0(void)': overloaded function differs only by return type from 'void FUN_14000aef0(void)'`

- [FUN_14000AEF0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AEF0/FUN_14000AEF0.cpp:11>)

### C2440 (1 occurrences, 1 artifacts)

`'type cast': cannot convert from 'void_t' to 'void_t *'`

- [FUN_14000828C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000828C/FUN_14000828C.cpp:50>)

### C3861 (1 occurrences, 1 artifacts)

`'SetFilePointerEx': identifier not found`

- [FUN_14000AE38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AE38/FUN_14000AE38.cpp:28>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'const char`

- [FUN_14000819C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000819C/FUN_14000819C.cpp:10>)

### C2371 (1 occurrences, 1 artifacts)

`'FUN_14000aef0': redefinition; different basic types`

- [FUN_14000AEF0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AEF0/FUN_14000AEF0.cpp:11>)

### C2061 (1 occurrences, 1 artifacts)

`syntax error: identifier 'ROUTINE'`

- [winnt](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/types/ghidra/winnt/winnt.h:148>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140006690': function does not take 4 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:215>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140007bc4': function does not take 4 arguments`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:221>)

### C3861 (1 occurrences, 1 artifacts)

`'EncodePointer': identifier not found`

- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:48>)

### C2665 (1 occurrences, 1 artifacts)

`'_CxxThrowException': no overloaded function could convert all the argument types`

- [FUN_1400076EC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400076EC/FUN_1400076EC.cpp:124>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t FUN_14000889c(undefined8,code (__cdecl *),undefined8)': cannot convert argument 2 from 'void_t *' to 'code (__cdecl *)'`

- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:35>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140008d50': function does not take 1 arguments`

- [FUN_14000B440](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B440/FUN_14000B440.cpp:21>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140006690': function does not take 11 arguments`

- [FUN_140007618](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007618/FUN_140007618.cpp:33>)

### C2660 (1 occurrences, 1 artifacts)

`'_CallSETranslator': function does not take 3 arguments`

- [FUN_140007BC4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007BC4/FUN_140007BC4.cpp:52>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009da8': function does not take 1 arguments`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:43>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void' to 'void_t *'`

- [FUN_14000B0F0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B0F0/FUN_14000B0F0.cpp:33>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000b0f0': function does not take 2 arguments`

- [FUN_14000AFB4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AFB4/FUN_14000AFB4.cpp:25>)

### C3861 (1 occurrences, 1 artifacts)

`'CreateFileW': identifier not found`

- [FUN_14000B21C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B21C/FUN_14000B21C.cpp:13>)

### C1004 (1 occurrences, 1 artifacts)

`unexpected end-of-file found`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:28>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140007f20': function does not take 8 arguments`

- [FUN_140008158](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008158/FUN_140008158.cpp:17>)

### C3861 (1 occurrences, 1 artifacts)

`'WriteConsoleW': identifier not found`

- [FUN_14000B28C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000B28C/FUN_14000B28C.cpp:16>)

### C2059 (1 occurrences, 1 artifacts)

`syntax error: 'return'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:53>)

### C2059 (1 occurrences, 1 artifacts)

`syntax error: 'while'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:52>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000b02c': function does not take 2 arguments`

- [FUN_140009F5C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009F5C/FUN_140009F5C.cpp:33>)

### C2059 (1 occurrences, 1 artifacts)

`syntax error: '}'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:54>)

### C2059 (1 occurrences, 1 artifacts)

`syntax error: '>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>)

### C3861 (1 occurrences, 1 artifacts)

`'GetConsoleOutputCP': identifier not found`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:77>)

### C2666 (1 occurrences, 1 artifacts)

`'re::array<undefined1,8>::operator`

- [FUN_14000A1BC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A1BC/FUN_14000A1BC.cpp:158>)

### C2947 (1 occurrences, 1 artifacts)

`expecting '>' to terminate template-argument-list, found '>>'`

- [FUN_140009708](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009708/FUN_140009708.cpp:43>)

### C3861 (1 occurrences, 1 artifacts)

`'FlushFileBuffers': identifier not found`

- [FUN_14000A09C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000A09C/FUN_14000A09C.cpp:28>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000a004': function does not take 1 arguments`

- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:34>)

### C2371 (1 occurrences, 1 artifacts)

`'FUN_1400098b8': redefinition; different basic types`

- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:18>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009884': function does not take 1 arguments`

- [FUN_14000996C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000996C/FUN_14000996C.cpp:14>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009bd8': function does not take 1 arguments`

- [FUN_14000996C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000996C/FUN_14000996C.cpp:19>)

### C2556 (1 occurrences, 1 artifacts)

`'int4 FUN_1400098b8(void)': overloaded function differs only by return type from 'void FUN_1400098b8(void)'`

- [FUN_1400098B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400098B8/FUN_1400098B8.cpp:18>)

### C2660 (1 occurrences, 1 artifacts)

`'_commit': function does not take 1 arguments`

- [FUN_140009BD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009BD8/FUN_140009BD8.cpp:52>)

### C3861 (1 occurrences, 1 artifacts)

`'SetStdHandle': identifier not found`

- [FUN_140009DA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009DA8/FUN_140009DA8.cpp:43>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009cac': function does not take 1 arguments`

- [FUN_140009828](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009828/FUN_140009828.cpp:23>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000a9e8': function does not take 4 arguments`

- [FUN_140009B4C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009B4C/FUN_140009B4C.cpp:21>)

### C3861 (1 occurrences, 1 artifacts)

`'RtlPcToFileHeader': identifier not found`

- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:29>)

### C2440 (1 occurrences, 1 artifacts)

`'static_cast': cannot convert from 'int' to 'int1 *'`

- [FUN_140008BC8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008BC8/FUN_140008BC8.cpp:25>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void' to 'uint1'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:67>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_1400058e0': function does not take 0 arguments`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:102>)

### C3861 (1 occurrences, 1 artifacts)

`'GetConsoleMode': identifier not found`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:108>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000a1bc': function does not take 5 arguments`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:146>)

### C2440 (1 occurrences, 1 artifacts)

`'type cast': cannot convert from 'void' to 'uint8 *'`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:146>)

### C2143 (1 occurrences, 1 artifacts)

`syntax error: missing ';' before '__cdecl'`

- [FUN_1400090E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090E0/FUN_1400090E0.h:7>)

### C2653 (1 occurrences, 1 artifacts)

`'WinDef_h': is not a class or namespace name`

- [FUN_1400090E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090E0/FUN_1400090E0.h:7>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000aee8': function does not take 4 arguments`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:64>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t FUN_1400094e0(undefined2 *,uint1 *,uint8,uint4 *,int8)': cannot convert argument 4 from '__int64' to 'uint4 *'`

- [FUN_140009170](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140009170/FUN_140009170.cpp:33>)

### C2653 (1 occurrences, 1 artifacts)

`'winnt_h': is not a class or namespace name`

- [FUN_14000AEE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AEE8/FUN_14000AEE8.h:7>)

### C2061 (1 occurrences, 1 artifacts)

`syntax error: identifier 'LARGE_INTEGER'`

- [FUN_14000AEE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AEE8/FUN_14000AEE8.h:7>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_1400090d0': function does not take 0 arguments`

- [FUN_1400090B4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400090B4/FUN_1400090B4.cpp:9>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140009cf8': function does not take 1 arguments`

- [FUN_14000AB08](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000AB08/FUN_14000AB08.cpp:67>)

### C3861 (1 occurrences, 1 artifacts)

`'RaiseException': identifier not found`

- [FUN_140008CA8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008CA8/FUN_140008CA8.cpp:38>)

### C2065 (1 occurrences, 1 artifacts)

`'DAT_140018130': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:47>)

### C2065 (1 occurrences, 1 artifacts)

`'DAT_140018148': undeclared identifier`

- [FUN_140008D50](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140008D50/FUN_140008D50.cpp:38>)

### C2660 (1 occurrences, 1 artifacts)

`'BuildCatchObjectHelperInternal___FrameHandler3': function does not take 4 arguments`

- [FUN_140007558](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007558/FUN_140007558.cpp:28>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000b3e0': function does not take 3 arguments`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:29>)

### C2065 (1 occurrences, 1 artifacts)

`'DAT_140017ae8': undeclared identifier`

- [FUN_140003044](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003044/FUN_140003044.cpp:25>)

### C3861 (1 occurrences, 1 artifacts)

`'GetModuleHandleW': identifier not found`

- [FUN_140003104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003104/FUN_140003104.cpp:36>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'FARPROC' to 'int8'`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:17>)

### C3861 (1 occurrences, 1 artifacts)

`'GetModuleHandleExW': identifier not found`

- [FUN_140003218](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003218/FUN_140003218.cpp:16>)

### C2040 (1 occurrences, 1 artifacts)

`'FUN_140002e68': 'Demangler::acrt::ptd *(void)' differs in levels of indirection from 'void (void)'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:18>)

### C2556 (1 occurrences, 1 artifacts)

`'Demangler::acrt::ptd *FUN_140002e68(void)': overloaded function differs only by return type from 'void FUN_140002e68(void)'`

- [FUN_140002E68](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002E68/FUN_140002E68.cpp:18>)

### C2556 (1 occurrences, 1 artifacts)

`'undefined4 FUN_140002fd0(void)': overloaded function differs only by return type from 'void FUN_140002fd0(void)'`

- [FUN_140002FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002FD0/FUN_140002FD0.cpp:11>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003044': function does not take 1 arguments`

- [FUN_14000300C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000300C/FUN_14000300C.cpp:12>)

### C2371 (1 occurrences, 1 artifacts)

`'FUN_140002fd0': redefinition; different basic types`

- [FUN_140002FD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002FD0/FUN_140002FD0.cpp:11>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003104': function does not take 2 arguments`

- [FUN_14000327C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000327C/FUN_14000327C.cpp:9>)

### C2040 (1 occurrences, 1 artifacts)

`'acrt::update_thread_locale_data': 'uint8_t **(void)' differs in levels of indirection from 'void (void)'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:18>)

### C2556 (1 occurrences, 1 artifacts)

`'uint8_t **acrt::update_thread_locale_data(void)': overloaded function differs only by return type from 'void acrt::update_thread_locale_data(void)'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:18>)

### C2664 (1 occurrences, 1 artifacts)

`'uint8_t **_updatetlocinfoEx_nolock(int8 *,uint8_t **)': cannot convert argument 2 from 'uintptr_t' to 'uint8_t **'`

- [FUN_14000396C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000396C/FUN_14000396C.cpp:28>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void_t' to 'basetsd_h::INT_PTR'`

- [FUN_140003C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003C30/FUN_140003C30.cpp:29>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'uint8_t **' to 'int8'`

- [FUN_1400039DC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400039DC/FUN_1400039DC.cpp:20>)

### C3861 (1 occurrences, 1 artifacts)

`'HeapFree': identifier not found`

- [FUN_1400035E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400035E0/FUN_1400035E0.cpp:23>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003288': function does not take 4 arguments`

- [FUN_1400032D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400032D0/FUN_1400032D0.cpp:16>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::locale::free_monetary': function does not take 1 arguments`

- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:21>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::locale::free_time': function does not take 0 arguments`

- [FUN_140003864](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003864/FUN_140003864.cpp:13>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::locale::free_numeric': function does not take 1 arguments`

- [FUN_1400036C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400036C4/FUN_1400036C4.cpp:25>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t acrt::add_locale_ref(int8)': cannot convert argument 1 from 'Demangler::__crt_locale_data *' to 'int8'`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:30>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void' to 'float4'`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:85>)

### C2660 (1 occurrences, 1 artifacts)

`'overloaded_sum_float': function does not take 2 arguments`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:85>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t FUN_140002030(undefined8 *)': cannot convert argument 1 from 'undefined8 **' to 'undefined8 *'`

- [FUN_1400018B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400018B0/FUN_1400018B0.cpp:92>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140001ff0': function does not take 0 arguments`

- [FUN_140002010](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002010/FUN_140002010.cpp:11>)

### C2660 (1 occurrences, 1 artifacts)

`'engine_tick': function does not take 2 arguments`

- [FUN_140001C30](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001C30/FUN_140001C30.cpp:52>)

### C3861 (1 occurrences, 1 artifacts)

`'GetSystemTimeAsFileTime': identifier not found`

- [FUN_1400014D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400014D0/FUN_1400014D0.cpp:15>)

### C3861 (1 occurrences, 1 artifacts)

`'OutputDebugStringA': identifier not found`

- [FUN_140001470](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001470/FUN_140001470.cpp:13>)

### C2065 (1 occurrences, 1 artifacts)

`'heap_published_object': undeclared identifier`

- [FUN_140001500](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001500/FUN_140001500.cpp:20>)

### C2065 (1 occurrences, 1 artifacts)

`'output_only_global': undeclared identifier`

- [FUN_1400015D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400015D0/FUN_1400015D0.cpp:10>)

### C2065 (1 occurrences, 1 artifacts)

`'heap_graph_published': undeclared identifier`

- [FUN_140001550](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140001550/FUN_140001550.cpp:23>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140002b20': function does not take 1 arguments`

- [FUN_140002200](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002200/FUN_140002200.cpp:41>)

### C2556 (1 occurrences, 1 artifacts)

`'Demangler::acrt::ptd *FUN_140002ce8(void)': overloaded function differs only by return type from 'void FUN_140002ce8(void)'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:19>)

### C2660 (1 occurrences, 1 artifacts)

`'replace_current_thread_locale_nolock': function does not take 2 arguments`

- [FUN_140002BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002BD0/FUN_140002BD0.cpp:14>)

### C2040 (1 occurrences, 1 artifacts)

`'FUN_140002ce8': 'Demangler::acrt::ptd *(void)' differs in levels of indirection from 'void (void)'`

- [FUN_140002CE8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002CE8/FUN_140002CE8.cpp:19>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::free_locale': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:25>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::release_locale_ref': function does not take 0 arguments`

- [FUN_140002DA0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002DA0/FUN_140002DA0.cpp:22>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140008f40': function does not take 1 arguments`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:61>)

### C3861 (1 occurrences, 1 artifacts)

`'IsDebuggerPresent': identifier not found`

- [FUN_1400026B8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400026B8/FUN_1400026B8.cpp:57>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000b3e0': function does not take 5 arguments`

- [FUN_1400028C4](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400028C4/FUN_1400028C4.cpp:34>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003300': function does not take 1 arguments`

- [FUN_140002B38](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140002B38/FUN_140002B38.cpp:26>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140002828': function does not take 5 arguments`

- [FUN_14000297C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000297C/FUN_14000297C.cpp:9>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003da4': function does not take 2 arguments`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:30>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140005500': function does not take 9 arguments`

- [FUN_140005834](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005834/FUN_140005834.cpp:16>)

### C3861 (1 occurrences, 1 artifacts)

`'GetProcessHeap': identifier not found`

- [FUN_140005400](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005400/FUN_140005400.cpp:11>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140004f98': function does not take 3 arguments`

- [FUN_1400058E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400058E0/FUN_1400058E0.cpp:16>)

### C2664 (1 occurrences, 1 artifacts)

`'size_t _msize_base(void *) noexcept': cannot convert argument 1 from 'int8' to 'void *'`

- [FUN_1400059D0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400059D0/FUN_1400059D0.cpp:23>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140005004': function does not take 3 arguments`

- [FUN_1400058E0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400058E0/FUN_1400058E0.cpp:17>)

### C2556 (1 occurrences, 1 artifacts)

`'uint8 FUN_140005300(void)': overloaded function differs only by return type from 'void FUN_140005300(void)'`

- [FUN_140005300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005300/FUN_140005300.cpp:14>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003c30': function does not take 1 arguments`

- [FUN_140005274](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005274/FUN_140005274.cpp:18>)

### C2371 (1 occurrences, 1 artifacts)

`'FUN_140005300': redefinition; different basic types`

- [FUN_140005300](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005300/FUN_140005300.cpp:14>)

### C2371 (1 occurrences, 1 artifacts)

`'FUN_1400053b0': redefinition; different basic types`

- [FUN_1400053B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400053B0/FUN_1400053B0.cpp:11>)

### C2556 (1 occurrences, 1 artifacts)

`'undefined4 FUN_1400053b0(void)': overloaded function differs only by return type from 'void FUN_1400053b0(void)'`

- [FUN_1400053B0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400053B0/FUN_1400053B0.cpp:11>)

### C3861 (1 occurrences, 1 artifacts)

`'HeapReAlloc': identifier not found`

- [FUN_140005BD0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005BD0/FUN_140005BD0.cpp:40>)

### C2660 (1 occurrences, 1 artifacts)

`'__vcrt_FlsGetValue': function does not take 1 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:32>)

### C2040 (1 occurrences, 1 artifacts)

`'__vcrt_getptd_noexit': 'WinDef_h::LPVOID (void)' differs in levels of indirection from 'void (void)'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:18>)

### C2440 (1 occurrences, 1 artifacts)

`'type cast': cannot convert from 'void' to 'WinDef_h::LPVOID'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:32>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t FUN_1400090d0(int8)': cannot convert argument 1 from 'WinDef_h::LPVOID' to 'int8'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:48>)

### C2660 (1 occurrences, 1 artifacts)

`'__vcrt_FlsSetValue': function does not take 1 arguments`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:36>)

### C2065 (1 occurrences, 1 artifacts)

`'DAT_140010e20': undeclared identifier`

- [FUN_140006690](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006690/FUN_140006690.cpp:50>)

### C2664 (1 occurrences, 1 artifacts)

`'void_t FUN_140006078(undefined8,code (__cdecl *))': cannot convert argument 2 from 'int8' to 'code (__cdecl *)'`

- [FUN_140006008](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140006008/FUN_140006008.cpp:25>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140006144': function does not take 4 arguments`

- [FUN_1400069E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400069E8/FUN_1400069E8.cpp:18>)

### C2556 (1 occurrences, 1 artifacts)

`'WinDef_h::LPVOID __vcrt_getptd_noexit(void)': overloaded function differs only by return type from 'void __vcrt_getptd_noexit(void)'`

- [FUN_140007104](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140007104/FUN_140007104.cpp:18>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void' to 'WinDef_h::LPVOID'`

- [FUN_1400070E8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400070E8/FUN_1400070E8.cpp:13>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_1400050c4': function does not take 1 arguments`

- [FUN_140005088](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140005088/FUN_140005088.cpp:14>)

### C3861 (1 occurrences, 1 artifacts)

`'GetACP': identifier not found`

- [FUN_140004074](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004074/FUN_140004074.cpp:29>)

### C3861 (1 occurrences, 1 artifacts)

`'GetOEMCP': identifier not found`

- [FUN_140004074](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004074/FUN_140004074.cpp:25>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140004d44': function does not take 7 arguments`

- [FUN_14000418C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000418C/FUN_14000418C.cpp:98>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140003e08': function does not take 4 arguments`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:192>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140004728': function does not take 2 arguments`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:165>)

### C3861 (1 occurrences, 1 artifacts)

`'LCMapStringW': identifier not found`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:31>)

### C2440 (1 occurrences, 1 artifacts)

`'=': cannot convert from 'void' to 'undefined4'`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:30>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000b3e0': function does not take 9 arguments`

- [FUN_140003CB0](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003CB0/FUN_140003CB0.cpp:34>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140004fd0': function does not take 2 arguments`

- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:39>)

### C2660 (1 occurrences, 1 artifacts)

`'acrt::update_locale_info': function does not take 2 arguments`

- [FUN_140003FD8](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140003FD8/FUN_140003FD8.cpp:38>)

### C2065 (1 occurrences, 1 artifacts)

`'DAT_1400171d0': undeclared identifier`

- [FUN_140004384](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004384/FUN_140004384.cpp:194>)

### C2660 (1 occurrences, 1 artifacts)

`'LocaleUpdate_ns::_LocaleUpdate': function does not take 1 arguments`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:48>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_14000418c': function does not take 1 arguments`

- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:205>)

### C2398 (1 occurrences, 1 artifacts)

`Element '1': conversion from 'undefined4' to 'undefined1' requires a narrowing conversion`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:79>)

### C3861 (1 occurrences, 1 artifacts)

`'GetStringTypeW': identifier not found`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:98>)

### C2100 (1 occurrences, 1 artifacts)

`you cannot dereference an operand of type 'undefined1'`

- [FUN_140004D44](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004D44/FUN_140004D44.cpp:95>)

### C2371 (1 occurrences, 1 artifacts)

`'acrt::initialize_multibyte': redefinition; different basic types`

- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:19>)

### C2556 (1 occurrences, 1 artifacts)

`'undefined8 acrt::initialize_multibyte(void)': overloaded function differs only by return type from 'void acrt::initialize_multibyte(void)'`

- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:19>)

### C2660 (1 occurrences, 1 artifacts)

`'FUN_140004384': function does not take 4 arguments`

- [FUN_1400046AC](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_1400046AC/FUN_1400046AC.cpp:29>)

### C3861 (1 occurrences, 1 artifacts)

`'IsValidCodePage': identifier not found`

- [FUN_140004728](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_140004728/FUN_140004728.cpp:131>)

### C2440 (1 occurrences, 1 artifacts)

`'type cast': cannot convert from 'void_t' to 'Demangler::acrt::ptd *'`

- [FUN_14000470C](<C:/RE/projects/test_analyzers_integration_no_pdb/recode/functions/FUN_14000470C/FUN_14000470C.cpp:14>)

## Error-Code Totals

| Code | Count |
| --- | ---: |
| C2660 | 230 |
| C2065 | 168 |
| C2440 | 166 |
| C3861 | 102 |
| C2059 | 46 |
| C2143 | 37 |
| C2664 | 14 |
| C2556 | 10 |
| C2146 | 9 |
| C2371 | 6 |
| C2666 | 5 |
| C2760 | 4 |
| C2040 | 4 |
| C2100 | 3 |
| C2398 | 3 |
| C2061 | 2 |
| C2653 | 2 |
| C4430 | 2 |
| C2860 | 2 |
| C1004 | 1 |
| C3083 | 1 |
| C2947 | 1 |
| C2039 | 1 |
| C2665 | 1 |

## Evidence

- Build command: `cmd.exe /d /c build_materialized_sources.bat` from `recode/build` in the target project.
- Full output was captured to a temporary local log and parsed for MSVC `error Cxxxx` diagnostics.
- Clusters are compiler-symptom groups and proposed investigation directions, not a claim that each cluster has one proven root cause.
