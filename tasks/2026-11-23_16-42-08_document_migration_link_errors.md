# Final Migration Build: Linker Error Inventory

## Task Statement

Create a detailed English Markdown report of the linker failures from the final manual `dev:extension:migration` materialized-source build. Enumerate all 59 unresolved linker symbols with linker diagnostics, object consumers, requester context where available, and evidence about observed name mismatches. Use the final build performed after removing all `alternatename` directive generation. Do not modify implementation code for this reporting task.

## Scope and Build Context

This report records the final manual materialized-source build run after removing all MASM `alternatename` and `.drectve` generation. It documents the link failures only; it does not claim that every unresolved symbol has a single confirmed root cause.

- Migration profile: `pnpm run dev:extension:migration -- --project-dir <migration-project>`.
- Manual build command: `build_materialized_sources.bat`, run from the migration project's `recode/build` directory.
- Manifest: `recode/build/materialized_sources.json`, mode `all`, all headers enabled, `functions/*.cpp` excluded, and `functions/*.asm` included.
- Generated MSBuild project: `ReCodeMaterializedSources.vcxproj`.
- Project items observed in the generated project: 959 C++ compile items and 360 MASM items.
- Function sidecars refreshed before this build: 356.
- MASM sidecars contained no `.drectve` or `alternatename` directive.
- Final log: `%TEMP%\masm-materialized-build-no-alternatename.log`.
- Final target: `ReCodeMaterializedSources.exe`.

## Result

C++ and MASM compilation reached the final link stage. The linker failed with `LNK1120: 59 unresolved externals`; no successful executable was produced.

The log contains **113 symbol-level diagnostics** across **59 unique unresolved names**:

- `LNK2019`: 54 records.
- `LNK2001`: 59 records.
- `LNK1120`: one summary diagnostic reporting 59 unresolved externals.

Some `LNK2001` entries repeat symbols that also have a `LNK2019` primary diagnostic in another object; other symbols appear only as `LNK2001`. Therefore the 113 record count is not the unique-symbol count.

## Symbol Families

The categories below are inferred from the emitted symbol spelling and MSVC's diagnostic text. They organize the inventory; they are not definitive root-cause diagnoses.

| Inferred symbol family | Unique symbols | Linker records |
|---|---:|---:|
| Runtime / metadata data symbol | 15 | 43 |
| Section / switch-table data | 6 | 10 |
| Function / runtime symbol | 20 | 39 |
| Recovered engine constructor | 7 | 10 |
| Hashed MASM identifier | 11 | 11 |

## Complete Inventory: 59 Unique Symbols

The unresolved linker name and quoted external description below are taken from the MSBuild/link.exe diagnostics. Object filenames identify the generated translation units that contain the unresolved reference. Where link.exe supplied a `referenced in function` context, that function is included verbatim in the final column. A row with only object filenames represents `LNK2001` records without a direct requester context.

| # | Unresolved symbol (decorated) | Linker text for unresolved external | Records | Object files / requester context |
|---:|---|---|---:|---|
| 1 | `?___acrt_use_tls2_apis_3_NA@@3_NA` | `"bool ___acrt_use_tls2_apis_3_NA" (?___acrt_use_tls2_apis_3_NA@@3_NA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002E68.obj — "struct acrt::ptd * __cdecl acrt::getptd_noexit(void)" (?getptd_noexit@acrt@@YAPEAUptd@1@XZ)` |
| 2 | `?___WinRTOutOfMemoryExceptionCallback_3P6APEAXXZEA@@3P6APEAXXZEA` | `"void * (__cdecl* ___WinRTOutOfMemoryExceptionCallback_3P6APEAXXZEA)(void)" (?___WinRTOutOfMemoryExceptionCallback_3P6APEAXXZEA@@3P6APEAXXZEA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140007358.obj — "int __cdecl BuildCatchObjectHelperInternal___FrameHandler3(struct EHExceptionRecord_ *,void *,struct _s_HandlerType *,struct _s_CatchableType *)" (?BuildCatchObjectHelperInternal___FrameHandler3@@YAHPEAUEHExceptionRecord_@@PEAXPEAU_s_HandlerType@@PEAU_s_CatchableType@@@Z)` |
| 3 | `?__7bad_exception_std_6B@@3PAPEAXA` | `"void * * __7bad_exception_std_6B" (?__7bad_exception_std_6B@@3PAPEAXA)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140008160.obj — "?exception@exception@bad@std_@@YAPEAUexception_@23@0PEA1@Z" (?exception@exception@bad@std_@@YAPEAUexception_@23@0PEA1@Z)` |
| 4 | `?__7exception_std_6B@@3PAPEAXA` | `"void * * __7exception_std_6B" (?__7exception_std_6B@@3PAPEAXA)` | LNK2019 × 1; LNK2001 × 4 | `FUN_140008248.obj — "void * __cdecl std_::exception::scalar_deleting_destructor(struct std_::exception_ *,unsigned int)" (?scalar_deleting_destructor@exception@std_@@YAPEAXPEAUexception_@2@I@Z)` |
| 5 | `?__7type_info_6B@@3PAPEAXA` | `"void * * __7type_info_6B" (?__7type_info_6B@@3PAPEAXA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140008FB0.obj — "void * __cdecl type::info::scalar_deleting_destructor(struct type::info_ *,unsigned int)" (?scalar_deleting_destructor@info@type@@YAPEAXPEAUinfo_@2@I@Z)` |
| 6 | `?__security_cookie@@3_KA` | `"unsigned __int64 __security_cookie" (?__security_cookie@@3_KA)` | LNK2019 × 1; LNK2001 × 22 | `FUN_14000A758.obj — "?write_text_utf16le_nolock@@YAPEAUwrite_result@n_17268360@anon@@0HPEACI@Z" (?write_text_utf16le_nolock@@YAPEAUwrite_result@n_17268360@anon@@0HPEACI@Z)` |
| 7 | `?_00cfg@@3PEAXEA` | `"void * _00cfg" (?_00cfg@@3PEAXEA)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140002B20.obj — "void __cdecl guard::check_icall(unsigned __int64)" (?check_icall@guard@@YAX_K@Z)` |
| 8 | `?_bss@@3PEAUSnapshotFileTime@@EA` | `"struct SnapshotFileTime * _bss" (?_bss@@3PEAUSnapshotFileTime@@EA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140001500.obj — "unsigned int __cdecl snapshot::kernel_heap_publish(void)" (?kernel_heap_publish@snapshot@@YAIXZ)` |
| 9 | `?_CreateFrameInfo@@YAPEAUFrameInfo@@PEA0PEAX@Z` | `"struct FrameInfo * __cdecl _CreateFrameInfo( ?? :: ?? ::Z::PEAX *, ?? )" (?_CreateFrameInfo@@YAPEAUFrameInfo@@PEA0PEAX@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000828C.obj — "void * __cdecl FrameHandler3_ns::CxxCallCatchBlock_(struct EXCEPTION::RECORD_ *)" (?CxxCallCatchBlock_@FrameHandler3_ns@@YAPEAXPEAURECORD_@EXCEPTION@@@Z)` |
| 10 | `?_CRTXPA@@3PAP6AXXZA` | `"void (__cdecl** _CRTXPA)(void)" (?_CRTXPA@@3PAP6AXXZA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003044.obj — "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)` |
| 11 | `?_CRTXPZ@@3PAP6AXXZA` | `"void (__cdecl** _CRTXPZ)(void)" (?_CRTXPZ@@3PAP6AXXZA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003044.obj — "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)` |
| 12 | `?_CRTXTA@@3PAP6AXXZA` | `"void (__cdecl** _CRTXTA)(void)" (?_CRTXTA@@3PAP6AXXZA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003044.obj — "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)` |
| 13 | `?_CRTXTZ@@3PAP6AXXZA` | `"void (__cdecl** _CRTXTZ)(void)" (?_CRTXTZ@@3PAP6AXXZA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003044.obj — "void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void *)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXPEAX@Z)` |
| 14 | `?_data@@3HA` | `"int _data" (?_data@@3HA)` | LNK2019 × 1; LNK2001 × 4 | `FUN_140001C30.obj — "void __cdecl fixture_entry(void)" (?fixture_entry@@YAXXZ)` |
| 15 | `?_fptable@@3PAPEAXA` | `"void * * _fptable" (?_fptable@@3PAPEAXA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003A7C.obj — "void * " (?try_get_function_slow@@YAPEAXW4function_id@n_391CF84C@anon@@PEACPEAW4module_id@n_391CF84C@anon@@PEA3@Z)` |
| 16 | `?_LocaleUpdate@LocaleUpdate_ns@@YAPEAU_LocaleUpdate_@@PEAUpointers@locale@crt@@@Z` | `"struct _LocaleUpdate_ * __cdecl LocaleUpdate_ns::_LocaleUpdate(struct crt::locale::pointers *)" (?_LocaleUpdate@LocaleUpdate_ns@@YAPEAU_LocaleUpdate_@@PEAUpointers@locale@crt@@@Z)` | LNK2019 × 1; LNK2001 × 2 | `FUN_140004074.obj — "int __cdecl getSystemCP(int)" (?getSystemCP@@YAHH@Z)` |
| 17 | `?_malloc_base@@YAPEAX_K@Z` | `"void * __cdecl _malloc_base(unsigned __int64)" (?_malloc_base@@YAPEAX_K@Z)` | LNK2019 × 0; LNK2001 × 5 | `FUN_140004384.obj`<br>`FUN_140004D44.obj`<br>`FUN_140005500.obj`<br>`FUN_140005BD0.obj`<br>`FUN_1400090E0.obj` |
| 18 | `?_query_new_handler@@YAP6AH_K@ZXZ` | `"int (__cdecl*__cdecl _query_new_handler(void))(unsigned __int64)" (?_query_new_handler@@YAP6AH_K@ZXZ)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400052B0.obj — "int __cdecl _callnewh(unsigned __int64)" (?_callnewh@@YAH_K@Z)` |
| 19 | `?_RDATA@@3KA` | `"unsigned long _RDATA" (?_RDATA@@3KA)` | LNK2019 × 0; LNK2001 × 1 | `FUN_140005C80.obj` |
| 20 | `?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z` | `"int (__cdecl*__cdecl _set_new_handler(int (__cdecl*)(unsigned __int64)))(unsigned __int64)" (?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400053A0.obj — "struct func::__cdecl_int_ulong64 * __cdecl _set_new_handler_(int)" (?_set_new_handler_@@YAPEAU__cdecl_int_ulong64@func@@H@Z)` |
| 21 | `?_updatetlocinfoEx_nolock@@YAPEAUdata@locale@crt@@PEAPEA02@Z` | `"struct crt::locale::data * __cdecl _updatetlocinfoEx_nolock(locale * *,...)" (?_updatetlocinfoEx_nolock@@YAPEAUdata@locale@crt@@PEAPEA02@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140002F60.obj — recode_masm_CCCC12FD70067FBA` |
| 22 | `?Asset@Asset@engine@@YAPEAUAsset_@2@PEA0I@Z` | `"struct engine::Asset_ * __cdecl engine::Asset::Asset( ?? :: ?? ::Z::I *, ?? )" (?Asset@Asset@engine@@YAPEAUAsset_@2@PEA0I@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140001F30.obj — "?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@0II@Z" (?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@0II@Z)` |
| 23 | `?check_icall_fo_default@guard@@3IA` | `"unsigned int guard::check_icall_fo_default" (?check_icall_fo_default@guard@@3IA)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002B38.obj — "void __cdecl abort(void)" (?abort@@YAXXZ)` |
| 24 | `?Entity@Entity@engine@@YAPEAUEntity_@2@PEA0HPEAC@Z` | `"struct engine::Entity_ * __cdecl engine::Entity::Entity( ?? :: ?? ::Z::HPEAC *, ?? )" (?Entity@Entity@engine@@YAPEAUEntity_@2@PEA0HPEAC@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140001ED0.obj — "?Ped@Ped@engine@@YAPEAUPed_@2@0HPEACH@Z" (?Ped@Ped@engine@@YAPEAUPed_@2@0HPEACH@Z)` |
| 25 | `?exception_@exception@bad@std_@@YAPEAU0bad@3@PEA0@Z` | `"struct std_::bad::exception_ * " (?exception_@exception@bad@std_@@YAPEAU0bad@3@PEA0@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400076EC.obj — "void " (?FindHandler___FrameHandler3@@YAXPEAUEHExceptionRecord_@@PEA_KPEAU_CONTEXT_@@PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@EHPEA2@Z)` |
| 26 | `?get_raw_ptd@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ` | `"struct acrt::ptd * __cdecl crt::cached_ptd_host::get_raw_ptd(void)" (?get_raw_ptd@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ)` | LNK2019 × 1; LNK2001 × 3 | `FUN_140002828.obj — "void __cdecl _invalid_parameter(unsigned short *,unsigned short *,unsigned short *,unsigned int,unsigned __int64)" (?_invalid_parameter@@YAXPEAG00I_K@Z)` |
| 27 | `?get_raw_ptd_noexit@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ` | `"struct acrt::ptd * __cdecl crt::cached_ptd_host::get_raw_ptd_noexit(void)" (?get_raw_ptd_noexit@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400028C4.obj — "void __cdecl _invalid_parameter_internal(unsigned short *,unsigned short *,unsigned short *,unsigned int,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_invalid_parameter_internal@@YAXPEAG00I_KPEAUcached_ptd_host_@crt@@@Z)` |
| 28 | `?get_sigabrt_handler_@acrt@@YAP6AXH@ZXZ` | `"void (__cdecl*__cdecl acrt::get_sigabrt_handler_(void))(int)" (?get_sigabrt_handler_@acrt@@YAP6AXH@ZXZ)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002B38.obj — "void __cdecl abort(void)" (?abort@@YAXXZ)` |
| 29 | `?GetEstablisherFrame@FrameHandler3_ns@@YAPEA_KPEA0PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@2@Z` | `"?GetEstablisherFrame@FrameHandler3_ns@@YAPEA_KPEA0PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@2@Z" (?GetEstablisherFrame@FrameHandler3_ns@@YAPEA_KPEA0PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@2@Z)` | LNK2019 × 1; LNK2001 × 5 | `FUN_1400076EC.obj — "void " (?FindHandler___FrameHandler3@@YAXPEAUEHExceptionRecord_@@PEA_KPEAU_CONTEXT_@@PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@EHPEA2@Z)` |
| 30 | `?GetRangeOfTrysToCheck@FrameHandler3_ns@@YAUpair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator@std_@@PEAUTryBlockMap_@__FrameHandler3@@HPEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@H@Z` | `"struct std_::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator __cdecl FrameHandler3_ns::GetRangeOfTrysToCheck(struct __FrameHandler3::TryBlockMap_ *,int,struct _xDISPATCHER_CONTEXT *,struct _s_FuncInfo *,int)" (?GetRangeOfTrysToCheck@FrameHandler3_ns@@YAUpair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator@std_@@PEAUTryBlockMap_@__FrameHandler3@@HPEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@H@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_1400076EC.obj — "void " (?FindHandler___FrameHandler3@@YAXPEAUEHExceptionRecord_@@PEA_KPEAU_CONTEXT_@@PEAU_xDISPATCHER_CONTEXT@@PEAU_s_FuncInfo@@EHPEA2@Z)` |
| 31 | `?internal_pst@@3U_Mbstatet@@A` | `"struct _Mbstatet internal_pst" (?internal_pst@@3U_Mbstatet@@A)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140009320.obj — "unsigned __int64 __cdecl crt::mbstring::__mbrtoc32_utf8(unsigned int *,signed char *,unsigned int *,struct _Mbstatet *,struct crt::cached_ptd_host_ *)" (?__mbrtoc32_utf8@mbstring@crt@@YA_KPEAIPEAC0PEAU_Mbstatet@@PEAUcached_ptd_host_@2@@Z)` |
| 32 | `?internal_state@@3U_Mbstatet@@A` | `"struct _Mbstatet internal_state" (?internal_state@@3U_Mbstatet@@A)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140009170.obj — "int __cdecl _mbtowc_internal(unsigned short *,signed char *,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_mbtowc_internal@@YAHPEAGPEAC_KPEAUcached_ptd_host_@crt@@@Z)` |
| 33 | `?operator_@_lambda_f03950bc5685219e0bcd2087efbe011e@@YAHXZ` | `"int __cdecl _lambda_f03950bc5685219e0bcd2087efbe011e::operator_(void)" (?operator_@_lambda_f03950bc5685219e0bcd2087efbe011e@@YAHXZ)` | LNK2019 × 1; LNK2001 × 0 | `FUN_140005088.obj — recode_masm_77EA1E968FC101BF` |
| 34 | `?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXXZ` | `"void __cdecl _lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(void)" (?operator__@_lambda_6e4b09c48022b2350581041d5f6b0c4c@@YAXXZ)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000300C.obj — recode_masm_B20BBE4CA36065AF` |
| 35 | `?Ped@Ped@engine@@YAPEAUPed_@2@PEA0HPEACH@Z` | `"struct engine::Ped_ * __cdecl engine::Ped::Ped( ?? :: ?? ::Z::HPEACH *, ?? )" (?Ped@Ped@engine@@YAPEAUPed_@2@PEA0HPEACH@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140001C30.obj — "void __cdecl fixture_entry(void)" (?fixture_entry@@YAXXZ)` |
| 36 | `?Player@Player@engine@@YAPEAUPlayer_@2@PEA0HPEACHI@Z` | `"struct engine::Player_ * __cdecl engine::Player::Player( ?? :: ?? ::Z::HPEACHI *, ?? )" (?Player@Player@engine@@YAPEAUPlayer_@2@PEA0HPEACHI@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400018B0.obj — "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)` |
| 37 | `?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@PEA0II@Z` | `"struct engine::ScriptAsset_ * __cdecl engine::ScriptAsset::ScriptAsset( ?? :: ?? ::Z::II *, ?? )" (?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@PEA0II@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400018B0.obj — "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)` |
| 38 | `?switchdataD_14001b064@n_140005ed4@switchD@@3KA` | `"unsigned long switchD::n_140005ed4::switchdataD_14001b064" (?switchdataD_14001b064@n_140005ed4@switchD@@3KA)` | LNK2019 × 0; LNK2001 × 1 | `FUN_140005C80.obj` |
| 39 | `?switchdataD_14001b0b0@n_140006a9b@switchD@@3KA` | `"unsigned long switchD::n_140006a9b::switchdataD_14001b0b0" (?switchdataD_14001b0b0@n_140006a9b@switchD@@3KA)` | LNK2019 × 0; LNK2001 × 1 | `FUN_140006A70.obj` |
| 40 | `?switchdataD_14001b114@n_140006e12@switchD@@3KA` | `"unsigned long switchD::n_140006e12::switchdataD_14001b114" (?switchdataD_14001b114@n_140006e12@switchD@@3KA)` | LNK2019 × 0; LNK2001 × 1 | `FUN_140006A70.obj` |
| 41 | `?TextureAsset@TextureAsset@engine@@YAPEAUTextureAsset_@2@PEA0III@Z` | `"struct engine::TextureAsset_ * __cdecl engine::TextureAsset::TextureAsset( ?? :: ?? ::Z::III *, ?? )" (?TextureAsset@TextureAsset@engine@@YAPEAUTextureAsset_@2@PEA0III@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400018B0.obj — "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)` |
| 42 | `?update_locale_slow@cached_ptd_host@crt@@YAXXZ` | `"void __cdecl crt::cached_ptd_host::update_locale_slow(void)" (?update_locale_slow@cached_ptd_host@crt@@YAXXZ)` | LNK2019 × 1; LNK2001 × 2 | `FUN_140009170.obj — "int __cdecl _mbtowc_internal(unsigned short *,signed char *,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_mbtowc_internal@@YAHPEAGPEAC_KPEAUcached_ptd_host_@crt@@@Z)` |
| 43 | `?update_thread_multibyte_data_internal_@@YAPEAUmultibyte_data@crt@@PEAUptd@acrt@@PEAPEA0@Z` | `"struct crt::multibyte_data * " (?update_thread_multibyte_data_internal_@@YAPEAUmultibyte_data@crt@@PEAUptd@acrt@@PEAPEA0@Z)` | LNK2019 × 1; LNK2001 × 1 | `FUN_140004384.obj — "int __cdecl setmbcp_internal_(int,bool,struct acrt::ptd *,struct crt::multibyte_data * *)" (?setmbcp_internal_@@YAHH_NPEAUptd@acrt@@PEAPEAUmultibyte_data@crt@@@Z)` |
| 44 | `?Vehicle@Vehicle@engine@@YAPEAUVehicle_@2@PEA0HPEACH@Z` | `"struct engine::Vehicle_ * __cdecl engine::Vehicle::Vehicle( ?? :: ?? ::Z::HPEACH *, ?? )" (?Vehicle@Vehicle@engine@@YAPEAUVehicle_@2@PEA0HPEACH@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400018B0.obj — "unsigned int __cdecl engine_tick(int,signed char *)" (?engine_tick@@YAIHPEAC@Z)` |
| 45 | `?write_double_translated_ansi_nolock@@YAUwrite_result@n_17268360@anon@@HPEACIPEAUcached_ptd_host_@crt@@@Z` | `"struct anon::n_17268360::write_result __cdecl write_double_translated_ansi_nolock(int,signed char *,unsigned int,struct crt::cached_ptd_host_ *)" (?write_double_translated_ansi_nolock@@YAUwrite_result@n_17268360@anon@@HPEACIPEAUcached_ptd_host_@crt@@@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000AB08.obj — "int __cdecl _write_nolock(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_nolock@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)` |
| 46 | `?write_text_ansi_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z` | `"struct anon::n_17268360::write_result __cdecl write_text_ansi_nolock(int,signed char *,unsigned int)" (?write_text_ansi_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000AB08.obj — "int __cdecl _write_nolock(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_nolock@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)` |
| 47 | `?write_text_utf16le_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z` | `"struct anon::n_17268360::write_result __cdecl write_text_utf16le_nolock(int,signed char *,unsigned int)" (?write_text_utf16le_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000AB08.obj — "int __cdecl _write_nolock(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_nolock@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)` |
| 48 | `?write_text_utf8_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z` | `"struct anon::n_17268360::write_result __cdecl write_text_utf8_nolock(int,signed char *,unsigned int)" (?write_text_utf8_nolock@@YAUwrite_result@n_17268360@anon@@HPEACI@Z)` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000AB08.obj — "int __cdecl _write_nolock(int,void *,unsigned int,struct crt::cached_ptd_host_ *)" (?_write_nolock@@YAHHPEAXIPEAUcached_ptd_host_@crt@@@Z)` |
| 49 | `recode_masm_11C416248DC97495` | `recode_masm_11C416248DC97495` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400032D0.obj — "void __cdecl __recode_local_function_ram_1400032d0(void)" (?__recode_local_function_ram_1400032d0@@YAXXZ)` |
| 50 | `recode_masm_222FE49A7FF23C89` | `recode_masm_222FE49A7FF23C89` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000B02C.obj — "int __cdecl _close_internal_(int,struct crt::cached_ptd_host_ *)" (?_close_internal_@@YAHHPEAUcached_ptd_host_@crt@@@Z)` |
| 51 | `recode_masm_303E9E02C6AF875D` | `recode_masm_303E9E02C6AF875D` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002C18.obj — "void __cdecl construct_ptd_array(struct acrt::ptd *)" (?construct_ptd_array@@YAXPEAUptd@acrt@@@Z)` |
| 52 | `recode_masm_351227DE94A0364A` | `recode_masm_351227DE94A0364A` | LNK2019 × 1; LNK2001 × 0 | `FUN_140009AEC.obj — "int __cdecl common::flush_all_(bool)" (?flush_all_@common@@YAH_N@Z)` |
| 53 | `recode_masm_4A443E93B55E2427` | `recode_masm_4A443E93B55E2427` | LNK2019 × 1; LNK2001 × 0 | `FUN_140009A08.obj — recode_masm_CA6D42BB91474EA9` |
| 54 | `recode_masm_4BEC4E32A2D763DE` | `recode_masm_4BEC4E32A2D763DE` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400028C4.obj — "void __cdecl _invalid_parameter_internal(unsigned short *,unsigned short *,unsigned short *,unsigned int,unsigned __int64,struct crt::cached_ptd_host_ *)" (?_invalid_parameter_internal@@YAXPEAG00I_KPEAUcached_ptd_host_@crt@@@Z)` |
| 55 | `recode_masm_78D11C2D8E352DF8` | `recode_masm_78D11C2D8E352DF8` | LNK2019 × 1; LNK2001 × 0 | `FUN_14000A128.obj — "int __cdecl _commit_(int)" (?_commit_@@YAHH@Z)` |
| 56 | `recode_masm_95F6D7D018E464F1` | `recode_masm_95F6D7D018E464F1` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002C18.obj — "void __cdecl construct_ptd_array(struct acrt::ptd *)" (?construct_ptd_array@@YAXPEAUptd@acrt@@@Z)` |
| 57 | `recode_masm_A49DEA35CD6536E7` | `recode_masm_A49DEA35CD6536E7` | LNK2019 × 1; LNK2001 × 0 | `FUN_1400051DC.obj — "int __cdecl _execute_onexit_table_(struct _onexit_table_t *)" (?_execute_onexit_table_@@YAHPEAU_onexit_table_t@@@Z)` |
| 58 | `recode_masm_D16B8A7A8D5D2CDD` | `recode_masm_D16B8A7A8D5D2CDD` | LNK2019 × 1; LNK2001 × 0 | `FUN_140002FDC.obj — "void __cdecl acrt::uninitialize_locale_(void)" (?uninitialize_locale_@acrt@@YAXXZ)` |
| 59 | `recode_masm_DE865CD012F6B38A` | `recode_masm_DE865CD012F6B38A` | LNK2019 × 1; LNK2001 × 0 | `FUN_140003104.obj — "void __cdecl common::exit_(int,enum crt::exit_cleanup_mode,enum crt::exit_return_mode)" (?exit_@common@@YAXHW4exit_cleanup_mode@crt@@W4exit_return_mode@crt@@@Z)` |

## Name-Mismatch Evidence

Several unresolved names have a likely name mismatch with a corresponding generated MASM definition. This is supported by comparing the unresolved decorated name from the link log with `PUBLIC` names in the refreshed sidecars; these comparisons establish a mismatch symptom, not the complete cause of every linker failure.

| Unresolved identity requested by a reference | Definition identity found in a function sidecar |
|---|---|
| `?Asset@Asset@engine@@YAPEAUAsset_@2@PEA0I@Z` | `?Asset@Asset@engine@@YAPEAUAsset_@2@0I@Z` |
| `?Entity@Entity@engine@@YAPEAUEntity_@2@PEA0HPEAC@Z` | `?Entity@Entity@engine@@YAPEAUEntity_@2@0HPEAC@Z` |
| `?Ped@Ped@engine@@YAPEAUPed_@2@PEA0HPEACH@Z` | `?Ped@Ped@engine@@YAPEAUPed_@2@0HPEACH@Z` |
| `?Player@Player@engine@@YAPEAUPlayer_@2@PEA0HPEACHI@Z` | `?Player@Player@engine@@YAPEAUPlayer_@2@0HPEACHI@Z` |
| `?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@PEA0II@Z` | `?ScriptAsset@ScriptAsset@engine@@YAPEAUScriptAsset_@2@0II@Z` |
| `?TextureAsset@TextureAsset@engine@@YAPEAUTextureAsset_@2@PEA0III@Z` | `?TextureAsset@TextureAsset@engine@@YAPEAUTextureAsset_@2@0III@Z` |
| `?Vehicle@Vehicle@engine@@YAPEAUVehicle_@2@PEA0HPEACH@Z` | `?Vehicle@Vehicle@engine@@YAPEAUVehicle_@2@0HPEACH@Z` |
| `?get_raw_ptd@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ` | `?get_raw_ptd@cached_ptd_host@crt@@YAPEAUptd@acrt@@PEAUcached_ptd_host_@2@@Z` |
| `?get_raw_ptd_noexit@cached_ptd_host@crt@@YAPEAUptd@acrt@@XZ` | `?get_raw_ptd_noexit@cached_ptd_host@crt@@YAPEAUptd@acrt@@PEAUcached_ptd_host_@2@@Z` |

The (pseudo)-signature spellings in some demangled diagnostics contain `??` fragments. MSVC still provides the exact decorated symbol, which is the reliable key for matching definitions and references.

## Interpretation and Limits

1. **Decorated names are not guaranteed to match just because both spellings are valid MSVC names.** The constructor and `get_raw_ptd*` rows above demonstrate concrete requested-versus-defined identity differences.
2. **Hashed `recode_masm_*` names are linker-facing short identifiers.** The records show that the specific referenced short names had no definition available under that identity in this link. The table preserves all 11 such names.
3. **Data and section-like names** include `_data`, `_bss`, `_RDATA`, switch-table data, CRT globals, guard data, and RTTI/vftable-like entries. The link log alone does not determine whether each is missing from the selected source set, has a different decorated spelling, or should be provided by a runtime library.
4. **Runtime and recovered helper functions** include CRT locale/thread-state routines, exception-handler helpers, memory allocation/new-handler routines, text-writing routines, and lambda-like functions. The exact unresolved spellings and available requester context are listed above.
5. These errors do not indicate a MASM syntax failure: the generated MASM units proceeded through compilation to link. They also do not establish runtime equivalence; this build was a compile/link experiment.

## Sources and Reproduction

- Linker log: `%TEMP%\masm-materialized-build-no-alternatename.log`.
- Final generated project: `recode/build/.cmake-readonly-sources/ReCodeMaterializedSources.vcxproj`.
- Selected source manifest: `recode/build/materialized_sources.json`.
- MASM renderer implementation: [`masm_materialization.cppm`](../services/source_materialization/src/masm/masm_materialization.cppm).
- Runtime MASM capture and reference resolution: [`backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm).

## Execution Timeline

- 2026-11-23 16:42 UTC — Created this execution report and located the final log `%TEMP%\masm-materialized-build-no-alternatename.log`.
- 2026-11-23 16:44 UTC — Parsed the linker output; confirmed 113 LNK2019/LNK2001 records collapse to 59 unique unresolved symbol identities.
- 2026-11-23 16:46 UTC — Inspected the final generated project manifest and confirmed the selected project has 959 C++ compile items and 360 MASM items; checked 356 refreshed function sidecars.
- 2026-11-23 16:48 UTC — Compared unresolved constructor/runtime identities with `PUBLIC` names in generated sidecars to document concrete decorated-name mismatches while marking other roots as unconfirmed.
- 2026-11-23 16:51 UTC — Wrote the requested English report with all 59 symbols, record counts, object consumers, requester contexts, and diagnostic interpretation.

## Implementation Details

This task produced the standalone inventory in this file. It contains 59 numbered rows. Each row includes the exact unresolved linker symbol, the linker's external-symbol text, LNK2019/LNK2001 occurrence counts, object files, and any `referenced in function` context.

The report records the final migration configuration (`mode: all`, headers enabled, `functions/*.cpp` excluded, `functions/*.asm` included), the 959 C++ / 360 MASM project item counts, and the 356 refreshed function sidecars. It distinguishes direct evidence of name mismatches from likely categories that cannot be proven from a linker log alone. No implementation source was changed for this documentation task.

## Problems and Resolutions

- The linker emitted 113 records, not 59 lines. Grouping by exact decorated identity and retaining both LNK2019 and LNK2001 occurrence counts resolved the difference: there are 59 unique unresolved symbols.
- Some demangled function descriptions contain nested parentheses or are replaced by the decorated name. The report preserves the original external text from link.exe and uses the decorated symbol as the grouping key to avoid incorrectly splitting one identity.
- The log alone cannot prove the cause of every unresolved symbol. The report marks family labels as inferred and limits confirmed mismatch claims to cases where an emitted `PUBLIC` sidecar name was directly compared with the requested name.

## Validation

- The final log contained 54 `LNK2019` and 59 `LNK2001` unresolved-symbol records, grouped to exactly 59 unique names.
- The final link summary was `LNK1120: 59 unresolved externals`.
- The refreshed function sidecar count was 356.
- No linker alias directive was present in the final function sidecars.
- The report contains exactly 59 numbered inventory rows.
- `git diff --check` — passed.

## Performance and Process Reflection

The report took about 9 minutes wall-clock time from start through validation. Investigation and parsing took roughly 5 minutes; report drafting and checking took roughly 4 minutes. The linker build itself was not repeated, avoiding another multi-minute run because the final authoritative log was available. No tests were applicable, no retries or parallel agents were used, and no generated binaries or temporary artifacts were created.

## Final Outcome

Completed the requested detailed English Markdown inventory of all 59 unresolved symbols and the 113 linker records that produced them. The final build outcome remains a link failure with 59 unresolved externals; this report documents the evidence and does not attempt to resolve the symbols.

