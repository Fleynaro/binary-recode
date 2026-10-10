# Ghidra Analyzer Integration Snapshot

> Generated for backend differential analysis. The initial sample is limited by entry address; `--max-functions 0` exports all local functions.

## Run and input

- **Generated at (UTC):** `2026-10-10T01:27:55+00:00`
- **Input executable:** `services/analyzers/tests/data/test_analyzers_integration.exe`
- **File size:** `96768` bytes
- **SHA-256:** `0eb606fc5b1ffbeb8aae32a240ce764c8cf731deefb6a31afc3c7f23db9e5532`
- **Executable format:** `Portable Executable (PE)`
- **Ghidra version:** `12.1.3`
- **Ghidra release:** `PUBLIC`
- **Ghidra build date:** `2026-Aug-17 1710 UTC`
- **Ghidra revision:** `8b4c91d4d5bd1549622bfbade0df199585b98365`
- **Elapsed import, analysis, and export time:** `19.98` seconds

## Architecture

- **Processor:** `x86`
- **Language ID:** `x86:LE:64:default`
- **Compiler specification:** `windows`
- **Pointer size:** `8` bytes
- **Byte order:** `little-endian`
- **Image base:** `0x140000000`

## Function counts

- **Local functions before analysis:** `254`
- **Local functions after analysis:** `356`
- **Functions exported in this run:** `356`
- **Functions omitted by sample limit:** `0`

## Exported functions

| Entry address | Name | Report |
| --- | --- | --- |
| `0x140001000` | `filler_engine_a` | [FUN_140001000.md](FUN_140001000.md) |
| `0x140001020` | `filler_engine_b` | [FUN_140001020.md](FUN_140001020.md) |
| `0x140001040` | `filler_engine_c` | [FUN_140001040.md](FUN_140001040.md) |
| `0x140001060` | `filler_engine_d` | [FUN_140001060.md](FUN_140001060.md) |
| `0x140001070` | `add` | [FUN_140001070.md](FUN_140001070.md) |
| `0x140001090` | `scale` | [FUN_140001090.md](FUN_140001090.md) |
| `0x1400010B0` | `combine` | [FUN_1400010B0.md](FUN_1400010B0.md) |
| `0x1400010C0` | `combine` | [FUN_1400010C0.md](FUN_1400010C0.md) |
| `0x1400010E0` | `callback_add` | [FUN_1400010E0.md](FUN_1400010E0.md) |
| `0x1400010F0` | `callback_rotate` | [FUN_1400010F0.md](FUN_1400010F0.md) |
| `0x140001100` | `callback_mask` | [FUN_140001100.md](FUN_140001100.md) |
| `0x140001120` | `overloaded_sum` | [FUN_140001120.md](FUN_140001120.md) |
| `0x140001130` | `overloaded_sum_float` | [FUN_140001130.md](FUN_140001130.md) |
| `0x140001150` | `recursive_score` | [FUN_140001150.md](FUN_140001150.md) |
| `0x140001180` | `mutual_alpha` | [FUN_140001180.md](FUN_140001180.md) |
| `0x1400011B0` | `mutual_beta` | [FUN_1400011B0.md](FUN_1400011B0.md) |
| `0x1400011E0` | `switch_mode` | [FUN_1400011E0.md](FUN_1400011E0.md) |
| `0x140001260` | `sparse_mode` | [FUN_140001260.md](FUN_140001260.md) |
| `0x140001290` | `invoke_callback` | [FUN_140001290.md](FUN_140001290.md) |
| `0x1400012B0` | `update_entity` | [FUN_1400012B0.md](FUN_1400012B0.md) |
| `0x140001300` | `update_entity_pointer` | [FUN_140001300.md](FUN_140001300.md) |
| `0x140001320` | `snapshot_damage` | [FUN_140001320.md](FUN_140001320.md) |
| `0x140001340` | `engine_abort` | [FUN_140001340.md](FUN_140001340.md) |
| `0x140001360` | `abort_path_one` | [FUN_140001360.md](FUN_140001360.md) |
| `0x140001390` | `abort_path_two` | [FUN_140001390.md](FUN_140001390.md) |
| `0x1400013C0` | `abort_path_three` | [FUN_1400013C0.md](FUN_1400013C0.md) |
| `0x1400013F0` | `resource_lookup` | [FUN_1400013F0.md](FUN_1400013F0.md) |
| `0x140001470` | `system_calls` | [FUN_140001470.md](FUN_140001470.md) |
| `0x1400014B0` | `snapshot_kernel_api` | [FUN_1400014B0.md](FUN_1400014B0.md) |
| `0x1400014D0` | `snapshot_kernel_filetime` | [FUN_1400014D0.md](FUN_1400014D0.md) |
| `0x140001500` | `snapshot_kernel_heap_publish` | [FUN_140001500.md](FUN_140001500.md) |
| `0x140001550` | `snapshot_kernel_heap_graph_publish` | [FUN_140001550.md](FUN_140001550.md) |
| `0x1400015C0` | `snapshot_kernel_api_tail` | [FUN_1400015C0.md](FUN_1400015C0.md) |
| `0x1400015D0` | `snapshot_global_write_helper` | [FUN_1400015D0.md](FUN_1400015D0.md) |
| `0x1400015F0` | `snapshot_global_write_caller` | [FUN_1400015F0.md](FUN_1400015F0.md) |
| `0x140001610` | `snapshot_compare_ints` | [FUN_140001610.md](FUN_140001610.md) |
| `0x140001630` | `snapshot_static_qsort` | [FUN_140001630.md](FUN_140001630.md) |
| `0x1400016D0` | `snapshot_nested_leaf` | [FUN_1400016D0.md](FUN_1400016D0.md) |
| `0x140001720` | `snapshot_nested_control_flow` | [FUN_140001720.md](FUN_140001720.md) |
| `0x140001840` | `snapshot_pointer_retarget` | [FUN_140001840.md](FUN_140001840.md) |
| `0x140001890` | `shutdown_engine` | [FUN_140001890.md](FUN_140001890.md) |
| `0x1400018B0` | `engine_tick` | [FUN_1400018B0.md](FUN_1400018B0.md) |
| `0x140001B40` | `update_packet_control_flags` | [FUN_140001B40.md](FUN_140001B40.md) |
| `0x140001BD0` | `snapshot_eight_argument_callee` | [FUN_140001BD0.md](FUN_140001BD0.md) |
| `0x140001BF0` | `snapshot_eight_argument_caller` | [FUN_140001BF0.md](FUN_140001BF0.md) |
| `0x140001C30` | `fixture_entry` | [FUN_140001C30.md](FUN_140001C30.md) |
| `0x140001E90` | `Asset` | [FUN_140001E90.md](FUN_140001E90.md) |
| `0x140001EB0` | `Entity` | [FUN_140001EB0.md](FUN_140001EB0.md) |
| `0x140001ED0` | `Ped` | [FUN_140001ED0.md](FUN_140001ED0.md) |
| `0x140001F00` | `Player` | [FUN_140001F00.md](FUN_140001F00.md) |
| `0x140001F30` | `ScriptAsset` | [FUN_140001F30.md](FUN_140001F30.md) |
| `0x140001F60` | `TextureAsset` | [FUN_140001F60.md](FUN_140001F60.md) |
| `0x140001FA0` | `Vehicle` | [FUN_140001FA0.md](FUN_140001FA0.md) |
| `0x140001FD0` | `~Asset` | [FUN_140001FD0.md](FUN_140001FD0.md) |
| `0x140001FE0` | `~Entity` | [FUN_140001FE0.md](FUN_140001FE0.md) |
| `0x140001FF0` | `~Ped` | [FUN_140001FF0.md](FUN_140001FF0.md) |
| `0x140002010` | `~Player` | [FUN_140002010.md](FUN_140002010.md) |
| `0x140002030` | `~ScriptAsset` | [FUN_140002030.md](FUN_140002030.md) |
| `0x140002040` | `~TextureAsset` | [FUN_140002040.md](FUN_140002040.md) |
| `0x140002050` | `~Vehicle` | [FUN_140002050.md](FUN_140002050.md) |
| `0x140002070` | `checksum` | [FUN_140002070.md](FUN_140002070.md) |
| `0x140002080` | `damage` | [FUN_140002080.md](FUN_140002080.md) |
| `0x140002090` | `kind` | [FUN_140002090.md](FUN_140002090.md) |
| `0x1400020A0` | `kind` | [FUN_1400020A0.md](FUN_1400020A0.md) |
| `0x1400020B0` | `kind` | [FUN_1400020B0.md](FUN_1400020B0.md) |
| `0x1400020C0` | `kind` | [FUN_1400020C0.md](FUN_1400020C0.md) |
| `0x1400020D0` | `refuel` | [FUN_1400020D0.md](FUN_1400020D0.md) |
| `0x1400020E0` | `select_weapon` | [FUN_1400020E0.md](FUN_1400020E0.md) |
| `0x1400020F0` | `size` | [FUN_1400020F0.md](FUN_1400020F0.md) |
| `0x140002100` | `size` | [FUN_140002100.md](FUN_140002100.md) |
| `0x140002120` | `size` | [FUN_140002120.md](FUN_140002120.md) |
| `0x140002140` | `update` | [FUN_140002140.md](FUN_140002140.md) |
| `0x140002160` | `update` | [FUN_140002160.md](FUN_140002160.md) |
| `0x140002190` | `update` | [FUN_140002190.md](FUN_140002190.md) |
| `0x1400021C0` | `update` | [FUN_1400021C0.md](FUN_1400021C0.md) |
| `0x140002200` | `qsort` | [FUN_140002200.md](FUN_140002200.md) |
| `0x140002598` | `get_raw_ptd` | [FUN_140002598.md](FUN_140002598.md) |
| `0x140002600` | `get_raw_ptd_noexit` | [FUN_140002600.md](FUN_140002600.md) |
| `0x14000266C` | `value` | [FUN_14000266C.md](FUN_14000266C.md) |
| `0x1400026B8` | `__acrt_call_reportfault` | [FUN_1400026B8.md](FUN_1400026B8.md) |
| `0x140002828` | `_invalid_parameter` | [FUN_140002828.md](FUN_140002828.md) |
| `0x1400028C4` | `_invalid_parameter_internal` | [FUN_1400028C4.md](FUN_1400028C4.md) |
| `0x14000297C` | `_invalid_parameter_noinfo` | [FUN_14000297C.md](FUN_14000297C.md) |
| `0x14000299C` | `_invoke_watson` | [FUN_14000299C.md](FUN_14000299C.md) |
| `0x1400029E4` | `__acrt_errno_from_os_error` | [FUN_1400029E4.md](FUN_1400029E4.md) |
| `0x140002AB4` | `__acrt_errno_map_os_error_ptd` | [FUN_140002AB4.md](FUN_140002AB4.md) |
| `0x140002AD8` | `__doserrno` | [FUN_140002AD8.md](FUN_140002AD8.md) |
| `0x140002AFC` | `_errno` | [FUN_140002AFC.md](FUN_140002AFC.md) |
| `0x140002B20` | `_guard_check_icall` | [FUN_140002B20.md](FUN_140002B20.md) |
| `0x140002B38` | `abort` | [FUN_140002B38.md](FUN_140002B38.md) |
| `0x140002B90` | `operator()<<lambda_0ae27a3a962d80f24befdcbee591983d>,<lambda_8d0ee55de4b1038c4002e0adecdf1839>_&,<lambda_dc504788e8f1664fe9b84e20bfb512f2>_>` | [FUN_140002B90.md](FUN_140002B90.md) |
| `0x140002BD0` | `operator()<<lambda_aa87e3671a710a21b5dc78c0bdf72e11>,<lambda_92619d2358a28f41a33ba319515a20b9>_&,<lambda_6992ecaafeb10aed2b74cb1fae11a551>_>` | [FUN_140002BD0.md](FUN_140002BD0.md) |
| `0x140002C18` | `construct_ptd_array` | [FUN_140002C18.md](FUN_140002C18.md) |
| `0x140002CE8` | `internal_get_ptd_head_slow` | [FUN_140002CE8.md](FUN_140002CE8.md) |
| `0x140002DA0` | `replace_current_thread_locale_nolock` | [FUN_140002DA0.md](FUN_140002DA0.md) |
| `0x140002E08` | `__acrt_getptd` | [FUN_140002E08.md](FUN_140002E08.md) |
| `0x140002E24` | `__acrt_getptd_head` | [FUN_140002E24.md](FUN_140002E24.md) |
| `0x140002E68` | `__acrt_getptd_noexit` | [FUN_140002E68.md](FUN_140002E68.md) |
| `0x140002EF8` | `__acrt_getptd_noexit_explicit` | [FUN_140002EF8.md](FUN_140002EF8.md) |
| `0x140002F60` | `operator()<<lambda_410d79af7f07d98d83a3f525b3859a53>,<lambda_3e16ef9562a7dcce91392c22ab16ea36>_&,<lambda_38119f0e861e05405d8a144b9b982f0a>_>` | [FUN_140002F60.md](FUN_140002F60.md) |
| `0x140002FD0` | `__acrt_set_locale_changed` | [FUN_140002FD0.md](FUN_140002FD0.md) |
| `0x140002FDC` | `__acrt_uninitialize_locale` | [FUN_140002FDC.md](FUN_140002FDC.md) |
| `0x14000300C` | `operator()<<lambda_d80eeec6fff315bfe5c115232f3240e3>,<lambda_6e4b09c48022b2350581041d5f6b0c4c>_&,<lambda_2358e3775559c9db80273638284d5e45>_>` | [FUN_14000300C.md](FUN_14000300C.md) |
| `0x140003044` | `operator()` | [FUN_140003044.md](FUN_140003044.md) |
| `0x140003104` | `common_exit` | [FUN_140003104.md](FUN_140003104.md) |
| `0x1400031E8` | `exit_or_terminate_process` | [FUN_1400031E8.md](FUN_1400031E8.md) |
| `0x140003218` | `try_cor_exit_process` | [FUN_140003218.md](FUN_140003218.md) |
| `0x14000327C` | `_exit` | [FUN_14000327C.md](FUN_14000327C.md) |
| `0x140003288` | `operator()<<lambda_450d765d439847d4c735a33c368b5fc0>,<lambda_44731a7d0e6d81c3e6aa82d741081786>_&,<lambda_601a2a7da3b7a96e9554ac7215c4b07c>_>` | [FUN_140003288.md](FUN_140003288.md) |
| `0x1400032D0` | `__acrt_get_sigabrt_handler` | [FUN_1400032D0.md](FUN_1400032D0.md) |
| `0x140003300` | `raise` | [FUN_140003300.md](FUN_140003300.md) |
| `0x140003560` | `_calloc_base` | [FUN_140003560.md](FUN_140003560.md) |
| `0x1400035E0` | `_free_base` | [FUN_1400035E0.md](FUN_1400035E0.md) |
| `0x140003630` | `select_heap` | [FUN_140003630.md](FUN_140003630.md) |
| `0x140003638` | `__acrt_add_locale_ref` | [FUN_140003638.md](FUN_140003638.md) |
| `0x1400036C4` | `__acrt_free_locale` | [FUN_1400036C4.md](FUN_1400036C4.md) |
| `0x14000383C` | `__acrt_locale_add_lc_time_reference` | [FUN_14000383C.md](FUN_14000383C.md) |
| `0x140003864` | `__acrt_locale_free_lc_time_if_unreferenced` | [FUN_140003864.md](FUN_140003864.md) |
| `0x14000389C` | `__acrt_locale_release_lc_time_reference` | [FUN_14000389C.md](FUN_14000389C.md) |
| `0x1400038C4` | `__acrt_release_locale_ref` | [FUN_1400038C4.md](FUN_1400038C4.md) |
| `0x14000396C` | `__acrt_update_thread_locale_data` | [FUN_14000396C.md](FUN_14000396C.md) |
| `0x1400039DC` | `_updatetlocinfoEx_nolock` | [FUN_1400039DC.md](FUN_1400039DC.md) |
| `0x140003A44` | `__acrt_lock` | [FUN_140003A44.md](FUN_140003A44.md) |
| `0x140003A60` | `__acrt_unlock` | [FUN_140003A60.md](FUN_140003A60.md) |
| `0x140003A7C` | `try_get_function_slow` | [FUN_140003A7C.md](FUN_140003A7C.md) |
| `0x140003C30` | `__acrt_AppPolicyGetProcessTerminationMethodInternal` | [FUN_140003C30.md](FUN_140003C30.md) |
| `0x140003C8C` | `__acrt_FlsGetValue` | [FUN_140003C8C.md](FUN_140003C8C.md) |
| `0x140003C94` | `__acrt_FlsGetValue2` | [FUN_140003C94.md](FUN_140003C94.md) |
| `0x140003CA0` | `__acrt_FlsSetValue` | [FUN_140003CA0.md](FUN_140003CA0.md) |
| `0x140003CA8` | `__acrt_InitializeCriticalSectionEx` | [FUN_140003CA8.md](FUN_140003CA8.md) |
| `0x140003CB0` | `__acrt_LCMapStringEx` | [FUN_140003CB0.md](FUN_140003CB0.md) |
| `0x140003DA4` | `__acrt_LocaleNameToLCID` | [FUN_140003DA4.md](FUN_140003DA4.md) |
| `0x140003E08` | `operator()<<lambda_efdfa57d1f175319df784efa44bb7b81>,<lambda_5f0a4c1567f8adc6734073e5d1e1b35c>_&,<lambda_2e8a7d3640ea6ccb4c2413664c2db6fd>_>` | [FUN_140003E08.md](FUN_140003E08.md) |
| `0x140003FD8` | `_LocaleUpdate` | [FUN_140003FD8.md](FUN_140003FD8.md) |
| `0x140004074` | `getSystemCP` | [FUN_140004074.md](FUN_140004074.md) |
| `0x1400040F4` | `setSBCS` | [FUN_1400040F4.md](FUN_1400040F4.md) |
| `0x14000418C` | `setSBUpLow` | [FUN_14000418C.md](FUN_14000418C.md) |
| `0x140004384` | `setmbcp_internal` | [FUN_140004384.md](FUN_140004384.md) |
| `0x1400045F4` | `update_thread_multibyte_data_internal` | [FUN_1400045F4.md](FUN_1400045F4.md) |
| `0x1400046AC` | `__acrt_initialize_multibyte` | [FUN_1400046AC.md](FUN_1400046AC.md) |
| `0x14000470C` | `__acrt_update_thread_multibyte_data` | [FUN_14000470C.md](FUN_14000470C.md) |
| `0x140004728` | `_setmbcp_nolock` | [FUN_140004728.md](FUN_140004728.md) |
| `0x1400049F0` | `__acrt_locale_free_monetary` | [FUN_1400049F0.md](FUN_1400049F0.md) |
| `0x140004AFC` | `__acrt_locale_free_numeric` | [FUN_140004AFC.md](FUN_140004AFC.md) |
| `0x140004B68` | `free_crt_array_internal` | [FUN_140004B68.md](FUN_140004B68.md) |
| `0x140004B9C` | `__acrt_locale_free_time` | [FUN_140004B9C.md](FUN_140004B9C.md) |
| `0x140004CB0` | `_malloc_base` | [FUN_140004CB0.md](FUN_140004CB0.md) |
| `0x140004D10` | `wcsncmp` | [FUN_140004D10.md](FUN_140004D10.md) |
| `0x140004D44` | `__acrt_GetStringTypeA` | [FUN_140004D44.md](FUN_140004D44.md) |
| `0x140004ED4` | `__acrt_MultiByteToWideChar` | [FUN_140004ED4.md](FUN_140004ED4.md) |
| `0x140004F64` | `__acrt_update_locale_info` | [FUN_140004F64.md](FUN_140004F64.md) |
| `0x140004F98` | `__acrt_update_locale_info_explicit` | [FUN_140004F98.md](FUN_140004F98.md) |
| `0x140004FD0` | `__acrt_update_multibyte_info` | [FUN_140004FD0.md](FUN_140004FD0.md) |
| `0x140005004` | `__acrt_update_multibyte_info_explicit` | [FUN_140005004.md](FUN_140005004.md) |
| `0x140005040` | `_guard_check_icall_nop` | [FUN_140005040.md](FUN_140005040.md) |
| `0x140005050` | `_initterm` | [FUN_140005050.md](FUN_140005050.md) |
| `0x140005088` | `operator()<<lambda_7777bce6b2f8c936911f934f8298dc43>,<lambda_f03950bc5685219e0bcd2087efbe011e>_&,<lambda_3883c3dff614d5e0c5f61bb1ac94921c>_>` | [FUN_140005088.md](FUN_140005088.md) |
| `0x1400050C4` | `operator()` | [FUN_1400050C4.md](FUN_1400050C4.md) |
| `0x1400051DC` | `_execute_onexit_table` | [FUN_1400051DC.md](FUN_1400051DC.md) |
| `0x140005220` | `terminate` | [FUN_140005220.md](FUN_140005220.md) |
| `0x140005240` | `__acrt_app_verifier_enabled` | [FUN_140005240.md](FUN_140005240.md) |
| `0x14000525C` | `__acrt_is_secure_process` | [FUN_14000525C.md](FUN_14000525C.md) |
| `0x140005274` | `__acrt_get_process_end_policy` | [FUN_140005274.md](FUN_140005274.md) |
| `0x1400052B0` | `_callnewh` | [FUN_1400052B0.md](FUN_1400052B0.md) |
| `0x1400052F0` | `__acrt_initialize_new_handler` | [FUN_1400052F0.md](FUN_1400052F0.md) |
| `0x140005300` | `_query_new_handler` | [FUN_140005300.md](FUN_140005300.md) |
| `0x140005340` | `_set_new_handler` | [FUN_140005340.md](FUN_140005340.md) |
| `0x1400053A0` | `_set_new_handler` | [FUN_1400053A0.md](FUN_1400053A0.md) |
| `0x1400053B0` | `_query_new_mode` | [FUN_1400053B0.md](FUN_1400053B0.md) |
| `0x1400053C0` | `_set_new_mode` | [FUN_1400053C0.md](FUN_1400053C0.md) |
| `0x1400053F0` | `_get_heap_handle` | [FUN_1400053F0.md](FUN_1400053F0.md) |
| `0x140005400` | `__acrt_initialize_heap` | [FUN_140005400.md](FUN_140005400.md) |
| `0x140005430` | `__acrt_uninitialize_heap` | [FUN_140005430.md](FUN_140005430.md) |
| `0x140005450` | `__acrt_getheap` | [FUN_140005450.md](FUN_140005450.md) |
| `0x140005458` | `__acrt_DownlevelLocaleNameToLCID` | [FUN_140005458.md](FUN_140005458.md) |
| `0x140005500` | `__acrt_LCMapStringA_stat` | [FUN_140005500.md](FUN_140005500.md) |
| `0x140005834` | `__acrt_LCMapStringA` | [FUN_140005834.md](FUN_140005834.md) |
| `0x1400058CC` | `initialize_multibyte` | [FUN_1400058CC.md](FUN_1400058CC.md) |
| `0x1400058E0` | `update_locale_slow` | [FUN_1400058E0.md](FUN_1400058E0.md) |
| `0x140005960` | `__ascii_wcsnicmp` | [FUN_140005960.md](FUN_140005960.md) |
| `0x1400059D0` | `_recalloc_base` | [FUN_1400059D0.md](FUN_1400059D0.md) |
| `0x140005A70` | `_recalloc` | [FUN_140005A70.md](FUN_140005A70.md) |
| `0x140005A80` | `__strncnt` | [FUN_140005A80.md](FUN_140005A80.md) |
| `0x140005A98` | `__acrt_WideCharToMultiByte` | [FUN_140005A98.md](FUN_140005A98.md) |
| `0x140005B80` | `_msize_base` | [FUN_140005B80.md](FUN_140005B80.md) |
| `0x140005BC0` | `_msize` | [FUN_140005BC0.md](FUN_140005BC0.md) |
| `0x140005BD0` | `_realloc_base` | [FUN_140005BD0.md](FUN_140005BD0.md) |
| `0x140005C60` | `memset_repstos` | [FUN_140005C60.md](FUN_140005C60.md) |
| `0x140005C80` | `memset` | [FUN_140005C80.md](FUN_140005C80.md) |
| `0x140006008` | `__DestructExceptionObject` | [FUN_140006008.md](FUN_140006008.md) |
| `0x140006078` | `_CallMemberFunction0` | [FUN_140006078.md](FUN_140006078.md) |
| `0x14000607C` | `_IsExceptionObjectToBeDestroyed` | [FUN_14000607C.md](FUN_14000607C.md) |
| `0x1400060AC` | `__AdjustPointer` | [FUN_1400060AC.md](FUN_1400060AC.md) |
| `0x1400060D0` | `__FrameUnwindFilter` | [FUN_1400060D0.md](FUN_1400060D0.md) |
| `0x140006138` | `__std_terminate` | [FUN_140006138.md](FUN_140006138.md) |
| `0x140006144` | `__C_specific_handler` | [FUN_140006144.md](FUN_140006144.md) |
| `0x14000633C` | `_CallSETranslator<__FrameHandler3>` | [FUN_14000633C.md](FUN_14000633C.md) |
| `0x140006390` | `CatchTryBlock` | [FUN_140006390.md](FUN_140006390.md) |
| `0x1400063F4` | `ExecutionInCatch` | [FUN_1400063F4.md](FUN_1400063F4.md) |
| `0x140006420` | `FrameUnwindToEmptyState` | [FUN_140006420.md](FUN_140006420.md) |
| `0x140006484` | `GetEstablisherFrame` | [FUN_140006484.md](FUN_140006484.md) |
| `0x140006550` | `GetRangeOfTrysToCheck` | [FUN_140006550.md](FUN_140006550.md) |
| `0x140006690` | `UnwindNestedFrames` | [FUN_140006690.md](FUN_140006690.md) |
| `0x140006794` | `_CreateFrameInfo` | [FUN_140006794.md](FUN_140006794.md) |
| `0x1400067D0` | `_FindAndUnlinkFrame` | [FUN_1400067D0.md](FUN_1400067D0.md) |
| `0x140006824` | `_GetImageBase` | [FUN_140006824.md](FUN_140006824.md) |
| `0x140006838` | `_GetThrowImageBase` | [FUN_140006838.md](FUN_140006838.md) |
| `0x14000684C` | `_SetImageBase` | [FUN_14000684C.md](FUN_14000684C.md) |
| `0x140006864` | `_SetThrowImageBase` | [FUN_140006864.md](FUN_140006864.md) |
| `0x14000687C` | `__CxxFrameHandler3` | [FUN_14000687C.md](FUN_14000687C.md) |
| `0x140006920` | `memcmp` | [FUN_140006920.md](FUN_140006920.md) |
| `0x1400069E8` | `__C_specific_handler_noexcept` | [FUN_1400069E8.md](FUN_1400069E8.md) |
| `0x140006A50` | `memcpy_repmovs` | [FUN_140006A50.md](FUN_140006A50.md) |
| `0x140006A70` | `memcpy` | [FUN_140006A70.md](FUN_140006A70.md) |
| `0x1400070E8` | `__vcrt_getptd` | [FUN_1400070E8.md](FUN_1400070E8.md) |
| `0x140007104` | `__vcrt_getptd_noexit` | [FUN_140007104.md](FUN_140007104.md) |
| `0x1400071E0` | `_NLG_Notify` | [FUN_1400071E0.md](FUN_1400071E0.md) |
| `0x140007200` | `__NLG_Dispatch2` | [FUN_140007200.md](FUN_140007200.md) |
| `0x140007210` | `__NLG_Return2` | [FUN_140007210.md](FUN_140007210.md) |
| `0x140007214` | `__except_validate_context_record` | [FUN_140007214.md](FUN_140007214.md) |
| `0x14000724C` | `GetCurrentState` | [FUN_14000724C.md](FUN_14000724C.md) |
| `0x140007274` | `GetUnwindTryBlock` | [FUN_140007274.md](FUN_140007274.md) |
| `0x1400072A0` | `SetState` | [FUN_1400072A0.md](FUN_1400072A0.md) |
| `0x1400072AC` | `SetUnwindTryBlock` | [FUN_1400072AC.md](FUN_1400072AC.md) |
| `0x1400072E8` | `StateFromControlPc` | [FUN_1400072E8.md](FUN_1400072E8.md) |
| `0x1400072F0` | `StateFromIp` | [FUN_1400072F0.md](FUN_1400072F0.md) |
| `0x140007358` | `BuildCatchObjectHelperInternal<__FrameHandler3>` | [FUN_140007358.md](FUN_140007358.md) |
| `0x140007558` | `BuildCatchObjectInternal<__FrameHandler3>` | [FUN_140007558.md](FUN_140007558.md) |
| `0x140007618` | `CatchIt<__FrameHandler3>` | [FUN_140007618.md](FUN_140007618.md) |
| `0x1400076EC` | `FindHandler<__FrameHandler3>` | [FUN_1400076EC.md](FUN_1400076EC.md) |
| `0x140007BC4` | `FindHandlerForForeignException<__FrameHandler3>` | [FUN_140007BC4.md](FUN_140007BC4.md) |
| `0x140007DE0` | `TypeMatchHelper<__FrameHandler3>` | [FUN_140007DE0.md](FUN_140007DE0.md) |
| `0x140007F20` | `__InternalCxxFrameHandler<__FrameHandler3>` | [FUN_140007F20.md](FUN_140007F20.md) |
| `0x140008158` | `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` | [FUN_140008158.md](FUN_140008158.md) |
| `0x140008160` | `bad_exception` | [FUN_140008160.md](FUN_140008160.md) |
| `0x14000819C` | `bad_exception` | [FUN_14000819C.md](FUN_14000819C.md) |
| `0x1400081BC` | `exception` | [FUN_1400081BC.md](FUN_1400081BC.md) |
| `0x1400081F0` | `~bad_exception` | [FUN_1400081F0.md](FUN_1400081F0.md) |
| `0x140008204` | ``scalar_deleting_destructor'` | [FUN_140008204.md](FUN_140008204.md) |
| `0x140008248` | ``scalar_deleting_destructor'` | [FUN_140008248.md](FUN_140008248.md) |
| `0x14000828C` | `CxxCallCatchBlock` | [FUN_14000828C.md](FUN_14000828C.md) |
| `0x140008478` | `ExFilterRethrow` | [FUN_140008478.md](FUN_140008478.md) |
| `0x140008500` | `FrameUnwindToState` | [FUN_140008500.md](FUN_140008500.md) |
| `0x14000868C` | `GetHandlerSearchState` | [FUN_14000868C.md](FUN_14000868C.md) |
| `0x140008724` | `IsInExceptionSpec` | [FUN_140008724.md](FUN_140008724.md) |
| `0x140008814` | `Is_bad_exception_allowed` | [FUN_140008814.md](FUN_140008814.md) |
| `0x14000889C` | `_CallMemberFunction1` | [FUN_14000889C.md](FUN_14000889C.md) |
| `0x1400088A8` | `_CallMemberFunction2` | [FUN_1400088A8.md](FUN_1400088A8.md) |
| `0x1400088B8` | `what` | [FUN_1400088B8.md](FUN_1400088B8.md) |
| `0x1400088CC` | `try_get_function` | [FUN_1400088CC.md](FUN_1400088CC.md) |
| `0x140008A1C` | `__vcrt_FlsGetValue` | [FUN_140008A1C.md](FUN_140008A1C.md) |
| `0x140008A64` | `__vcrt_FlsSetValue` | [FUN_140008A64.md](FUN_140008A64.md) |
| `0x140008AD0` | `_CallSettingFrame` | [FUN_140008AD0.md](FUN_140008AD0.md) |
| `0x140008B20` | `_CallSettingFrame_LookupContinuationIndex` | [FUN_140008B20.md](FUN_140008B20.md) |
| `0x140008B50` | `_CallSettingFrame_NotifyContinuationAddr` | [FUN_140008B50.md](FUN_140008B50.md) |
| `0x140008B80` | `_CallSettingFrameEncoded` | [FUN_140008B80.md](FUN_140008B80.md) |
| `0x140008BC8` | `__std_exception_copy` | [FUN_140008BC8.md](FUN_140008BC8.md) |
| `0x140008C58` | `__std_exception_destroy` | [FUN_140008C58.md](FUN_140008C58.md) |
| `0x140008C80` | `__std_type_info_compare` | [FUN_140008C80.md](FUN_140008C80.md) |
| `0x140008CA8` | `_CxxThrowException` | [FUN_140008CA8.md](FUN_140008CA8.md) |
| `0x140008D50` | `__report_gsfailure` | [FUN_140008D50.md](FUN_140008D50.md) |
| `0x140008EC4` | `__GSHandlerCheck` | [FUN_140008EC4.md](FUN_140008EC4.md) |
| `0x140008EE4` | `__GSHandlerCheckCommon` | [FUN_140008EE4.md](FUN_140008EE4.md) |
| `0x140008F40` | `__crt_debugger_hook` | [FUN_140008F40.md](FUN_140008F40.md) |
| `0x140008F60` | `__chkstk` | [FUN_140008F60.md](FUN_140008F60.md) |
| `0x140008FB0` | ``scalar_deleting_destructor'` | [FUN_140008FB0.md](FUN_140008FB0.md) |
| `0x140008FE0` | `_FindPESection` | [FUN_140008FE0.md](FUN_140008FE0.md) |
| `0x140009030` | `_IsNonwritableInCurrentImage` | [FUN_140009030.md](FUN_140009030.md) |
| `0x140009080` | `_ValidateImageBase` | [FUN_140009080.md](FUN_140009080.md) |
| `0x1400090AC` | `operator_delete` | [FUN_1400090AC.md](FUN_1400090AC.md) |
| `0x1400090B4` | `operator_delete` | [FUN_1400090B4.md](FUN_1400090B4.md) |
| `0x1400090C0` | `calloc` | [FUN_1400090C0.md](FUN_1400090C0.md) |
| `0x1400090D0` | `free` | [FUN_1400090D0.md](FUN_1400090D0.md) |
| `0x1400090E0` | `malloc` | [FUN_1400090E0.md](FUN_1400090E0.md) |
| `0x1400090F0` | `strcpy_s` | [FUN_1400090F0.md](FUN_1400090F0.md) |
| `0x140009170` | `_mbtowc_internal` | [FUN_140009170.md](FUN_140009170.md) |
| `0x1400092E8` | `__mblen_utf8` | [FUN_1400092E8.md](FUN_1400092E8.md) |
| `0x140009320` | `__mbrtoc32_utf8` | [FUN_140009320.md](FUN_140009320.md) |
| `0x1400094E0` | `__mbrtowc_utf8` | [FUN_1400094E0.md](FUN_1400094E0.md) |
| `0x140009528` | `__mbsrtowcs_utf8` | [FUN_140009528.md](FUN_140009528.md) |
| `0x1400096E0` | `_fileno` | [FUN_1400096E0.md](FUN_1400096E0.md) |
| `0x140009708` | `__acrt_initialize_stdio` | [FUN_140009708.md](FUN_140009708.md) |
| `0x140009828` | `__acrt_uninitialize_stdio` | [FUN_140009828.md](FUN_140009828.md) |
| `0x140009884` | `_lock_file` | [FUN_140009884.md](FUN_140009884.md) |
| `0x140009890` | `_unlock_file` | [FUN_140009890.md](FUN_140009890.md) |
| `0x14000989C` | `reset_and_return` | [FUN_14000989C.md](FUN_14000989C.md) |
| `0x1400098A4` | `return_illegal_sequence` | [FUN_1400098A4.md](FUN_1400098A4.md) |
| `0x1400098B8` | `_fcloseall` | [FUN_1400098B8.md](FUN_1400098B8.md) |
| `0x14000996C` | `operator()<<lambda_842d9ff0dc9ef11c61343bbaebe7f885>,<lambda_c5860995281e5c4ce005b3de8f5874ee>_&,<lambda_d90129c13df834fdcbf8d2b88dafcf2d>_>` | [FUN_14000996C.md](FUN_14000996C.md) |
| `0x140009A08` | `operator()<<lambda_886d6c58226a84441f68b9f2b8217b83>,<lambda_ab61a845afdef5b7c387490eaf3616ee>_&,<lambda_f7f22ab5edc0698d5f6905b0d3f44752>_>` | [FUN_140009A08.md](FUN_140009A08.md) |
| `0x140009AEC` | `common_flush_all` | [FUN_140009AEC.md](FUN_140009AEC.md) |
| `0x140009B4C` | `__acrt_stdio_flush_nolock` | [FUN_140009B4C.md](FUN_140009B4C.md) |
| `0x140009BD8` | `_fflush_nolock` | [FUN_140009BD8.md](FUN_140009BD8.md) |
| `0x140009CAC` | `_flushall` | [FUN_140009CAC.md](FUN_140009CAC.md) |
| `0x140009CB4` | `__acrt_stdio_free_buffer_nolock` | [FUN_140009CB4.md](FUN_140009CB4.md) |
| `0x140009CF8` | `_isatty` | [FUN_140009CF8.md](FUN_140009CF8.md) |
| `0x140009D58` | `__acrt_lowio_lock_fh` | [FUN_140009D58.md](FUN_140009D58.md) |
| `0x140009D80` | `__acrt_lowio_unlock_fh` | [FUN_140009D80.md](FUN_140009D80.md) |
| `0x140009DA8` | `_free_osfhnd` | [FUN_140009DA8.md](FUN_140009DA8.md) |
| `0x140009E64` | `_get_osfhandle` | [FUN_140009E64.md](FUN_140009E64.md) |
| `0x140009EE0` | `_fclose_internal` | [FUN_140009EE0.md](FUN_140009EE0.md) |
| `0x140009F5C` | `_fclose_nolock_internal` | [FUN_140009F5C.md](FUN_140009F5C.md) |
| `0x14000A004` | `fclose` | [FUN_14000A004.md](FUN_14000A004.md) |
| `0x14000A09C` | `operator()<<lambda_a37b2b86f63e897a80ea819b0eb08c01>,<lambda_38ce7e780aa69e748d6df282ebc68efe>_&,<lambda_99fb1378e971ab6e7edea83e3a7a83a2>_>` | [FUN_14000A09C.md](FUN_14000A09C.md) |
| `0x14000A128` | `_commit` | [FUN_14000A128.md](FUN_14000A128.md) |
| `0x14000A1BC` | `write_double_translated_ansi_nolock` | [FUN_14000A1BC.md](FUN_14000A1BC.md) |
| `0x14000A650` | `write_text_ansi_nolock` | [FUN_14000A650.md](FUN_14000A650.md) |
| `0x14000A758` | `write_text_utf16le_nolock` | [FUN_14000A758.md](FUN_14000A758.md) |
| `0x14000A874` | `write_text_utf8_nolock` | [FUN_14000A874.md](FUN_14000A874.md) |
| `0x14000A9E8` | `_write_internal` | [FUN_14000A9E8.md](FUN_14000A9E8.md) |
| `0x14000AB08` | `_write_nolock` | [FUN_14000AB08.md](FUN_14000AB08.md) |
| `0x14000AE38` | `common_lseek_nolock<__int64>` | [FUN_14000AE38.md](FUN_14000AE38.md) |
| `0x14000AEE8` | `_lseeki64_nolock_internal` | [FUN_14000AEE8.md](FUN_14000AEE8.md) |
| `0x14000AEF0` | `_query_app_type` | [FUN_14000AEF0.md](FUN_14000AEF0.md) |
| `0x14000AF00` | `__acrt_initialize_fma3` | [FUN_14000AF00.md](FUN_14000AF00.md) |
| `0x14000AFB4` | `operator()<<lambda_ad8af0d99a0adf03d037d7dffe354bb5>,<lambda_c9ba49e555ba839a7b07aa3fbecb7617>_&,<lambda_2f1ebd5d68526518146ae959c9e734c8>_>` | [FUN_14000AFB4.md](FUN_14000AFB4.md) |
| `0x14000B02C` | `_close_internal` | [FUN_14000B02C.md](FUN_14000B02C.md) |
| `0x14000B0F0` | `_close_nolock_internal` | [FUN_14000B0F0.md](FUN_14000B0F0.md) |
| `0x14000B1C0` | `__acrt_stdio_free_stream` | [FUN_14000B1C0.md](FUN_14000B1C0.md) |
| `0x14000B1DC` | `_putwch_nolock` | [FUN_14000B1DC.md](FUN_14000B1DC.md) |
| `0x14000B21C` | `__dcrt_lowio_ensure_console_output_initialized` | [FUN_14000B21C.md](FUN_14000B21C.md) |
| `0x14000B270` | `__dcrt_terminate_console_output` | [FUN_14000B270.md](FUN_14000B270.md) |
| `0x14000B28C` | `__dcrt_write_console` | [FUN_14000B28C.md](FUN_14000B28C.md) |
| `0x14000B34C` | `__GSHandlerCheck_EH` | [FUN_14000B34C.md](FUN_14000B34C.md) |
| `0x14000B3E0` | `_guard_dispatch_icall` | [FUN_14000B3E0.md](FUN_14000B3E0.md) |
| `0x14000B400` | `_guard_dispatch_icall_nop` | [FUN_14000B400.md](FUN_14000B400.md) |
| `0x14000B420` | `_guard_xfg_dispatch_icall_nop` | [FUN_14000B420.md](FUN_14000B420.md) |
| `0x14000B440` | `__security_check_cookie` | [FUN_14000B440.md](FUN_14000B440.md) |
| `0x14000B470` | `strncmp` | [FUN_14000B470.md](FUN_14000B470.md) |
| `0x14000B4F0` | `fin$0` | [FUN_14000B4F0.md](FUN_14000B4F0.md) |
| `0x14000B50A` | `fin$0` | [FUN_14000B50A.md](FUN_14000B50A.md) |
| `0x14000B524` | `fin$0` | [FUN_14000B524.md](FUN_14000B524.md) |
| `0x14000B53E` | `fin$0` | [FUN_14000B53E.md](FUN_14000B53E.md) |
| `0x14000B558` | `filt$0` | [FUN_14000B558.md](FUN_14000B558.md) |
| `0x14000B585` | `fin$0` | [FUN_14000B585.md](FUN_14000B585.md) |
| `0x14000B59F` | `raise$fin$0` | [FUN_14000B59F.md](FUN_14000B59F.md) |
| `0x14000B5C0` | `__acrt_update_thread_locale_data$fin$0` | [FUN_14000B5C0.md](FUN_14000B5C0.md) |
| `0x14000B5D9` | `fin$0` | [FUN_14000B5D9.md](FUN_14000B5D9.md) |
| `0x14000B5F3` | `fin$0` | [FUN_14000B5F3.md](FUN_14000B5F3.md) |
| `0x14000B60C` | `fin$0` | [FUN_14000B60C.md](FUN_14000B60C.md) |
| `0x14000B630` | `_query_new_handler$fin$0` | [FUN_14000B630.md](FUN_14000B630.md) |
| `0x14000B646` | `_set_new_handler$fin$0` | [FUN_14000B646.md](FUN_14000B646.md) |
| `0x14000B65C` | `__DestructExceptionObject$filt$0` | [FUN_14000B65C.md](FUN_14000B65C.md) |
| `0x14000B6F2` | `filt$0` | [FUN_14000B6F2.md](FUN_14000B6F2.md) |
| `0x14000B795` | `filt$0` | [FUN_14000B795.md](FUN_14000B795.md) |
| `0x14000B7BA` | `fin$1` | [FUN_14000B7BA.md](FUN_14000B7BA.md) |
| `0x14000B840` | `filt$0` | [FUN_14000B840.md](FUN_14000B840.md) |
| `0x14000B856` | `fin$1` | [FUN_14000B856.md](FUN_14000B856.md) |
| `0x14000B880` | `_IsNonwritableInCurrentImage$filt$0` | [FUN_14000B880.md](FUN_14000B880.md) |
| `0x14000B8A0` | `_fcloseall$fin$0` | [FUN_14000B8A0.md](FUN_14000B8A0.md) |
| `0x14000B8B9` | `fin$0` | [FUN_14000B8B9.md](FUN_14000B8B9.md) |
| `0x14000B8D4` | `fin$0` | [FUN_14000B8D4.md](FUN_14000B8D4.md) |
| `0x14000B8F1` | `fin$0` | [FUN_14000B8F1.md](FUN_14000B8F1.md) |
| `0x14000B909` | `fin$0` | [FUN_14000B909.md](FUN_14000B909.md) |
| `0x14000B923` | `_write_internal$fin$0` | [FUN_14000B923.md](FUN_14000B923.md) |
| `0x14000B93A` | `fin$0` | [FUN_14000B93A.md](FUN_14000B93A.md) |

## Complete local function inventory

| Entry address | Name | Body ranges | Individual report |
| --- | --- | --- | --- |
| `0x140001000` | `filler_engine_a` | `0x140001000-0x14000100F` | [FUN_140001000.md](FUN_140001000.md) |
| `0x140001020` | `filler_engine_b` | `0x140001020-0x14000102F` | [FUN_140001020.md](FUN_140001020.md) |
| `0x140001040` | `filler_engine_c` | `0x140001040-0x14000104F` | [FUN_140001040.md](FUN_140001040.md) |
| `0x140001060` | `filler_engine_d` | `0x140001060-0x14000106F` | [FUN_140001060.md](FUN_140001060.md) |
| `0x140001070` | `add` | `0x140001070-0x140001080` | [FUN_140001070.md](FUN_140001070.md) |
| `0x140001090` | `scale` | `0x140001090-0x14000109F` | [FUN_140001090.md](FUN_140001090.md) |
| `0x1400010B0` | `combine` | `0x1400010B0-0x1400010B5` | [FUN_1400010B0.md](FUN_1400010B0.md) |
| `0x1400010C0` | `combine` | `0x1400010C0-0x1400010D0` | [FUN_1400010C0.md](FUN_1400010C0.md) |
| `0x1400010E0` | `callback_add` | `0x1400010E0-0x1400010E3` | [FUN_1400010E0.md](FUN_1400010E0.md) |
| `0x1400010F0` | `callback_rotate` | `0x1400010F0-0x1400010F5` | [FUN_1400010F0.md](FUN_1400010F0.md) |
| `0x140001100` | `callback_mask` | `0x140001100-0x14000110E` | [FUN_140001100.md](FUN_140001100.md) |
| `0x140001120` | `overloaded_sum` | `0x140001120-0x140001125` | [FUN_140001120.md](FUN_140001120.md) |
| `0x140001130` | `overloaded_sum_float` | `0x140001130-0x140001144` | [FUN_140001130.md](FUN_140001130.md) |
| `0x140001150` | `recursive_score` | `0x140001150-0x140001176` | [FUN_140001150.md](FUN_140001150.md) |
| `0x140001180` | `mutual_alpha` | `0x140001180-0x14000119F` | [FUN_140001180.md](FUN_140001180.md) |
| `0x1400011B0` | `mutual_beta` | `0x1400011B0-0x1400011D0` | [FUN_1400011B0.md](FUN_1400011B0.md) |
| `0x1400011E0` | `switch_mode` | `0x1400011E0-0x140001230` | [FUN_1400011E0.md](FUN_1400011E0.md) |
| `0x140001260` | `sparse_mode` | `0x140001260-0x140001286` | [FUN_140001260.md](FUN_140001260.md) |
| `0x140001290` | `invoke_callback` | `0x140001290-0x1400012A4` | [FUN_140001290.md](FUN_140001290.md) |
| `0x1400012B0` | `update_entity` | `0x1400012B0-0x1400012EA` | [FUN_1400012B0.md](FUN_1400012B0.md) |
| `0x140001300` | `update_entity_pointer` | `0x140001300-0x14000130F` | [FUN_140001300.md](FUN_140001300.md) |
| `0x140001320` | `snapshot_damage` | `0x140001320-0x140001333` | [FUN_140001320.md](FUN_140001320.md) |
| `0x140001340` | `engine_abort` | `0x140001340-0x140001354` | [FUN_140001340.md](FUN_140001340.md) |
| `0x140001360` | `abort_path_one` | `0x140001360-0x140001386` | [FUN_140001360.md](FUN_140001360.md) |
| `0x140001390` | `abort_path_two` | `0x140001390-0x1400013B7` | [FUN_140001390.md](FUN_140001390.md) |
| `0x1400013C0` | `abort_path_three` | `0x1400013C0-0x1400013E7` | [FUN_1400013C0.md](FUN_1400013C0.md) |
| `0x1400013F0` | `resource_lookup` | `0x1400013F0-0x140001467` | [FUN_1400013F0.md](FUN_1400013F0.md) |
| `0x140001470` | `system_calls` | `0x140001470-0x14000149E` | [FUN_140001470.md](FUN_140001470.md) |
| `0x1400014B0` | `snapshot_kernel_api` | `0x1400014B0-0x1400014C8` | [FUN_1400014B0.md](FUN_1400014B0.md) |
| `0x1400014D0` | `snapshot_kernel_filetime` | `0x1400014D0-0x1400014F6` | [FUN_1400014D0.md](FUN_1400014D0.md) |
| `0x140001500` | `snapshot_kernel_heap_publish` | `0x140001500-0x14000153C` | [FUN_140001500.md](FUN_140001500.md) |
| `0x140001550` | `snapshot_kernel_heap_graph_publish` | `0x140001550-0x1400015AB` | [FUN_140001550.md](FUN_140001550.md) |
| `0x1400015C0` | `snapshot_kernel_api_tail` | `0x1400015C0-0x1400015C6` | [FUN_1400015C0.md](FUN_1400015C0.md) |
| `0x1400015D0` | `snapshot_global_write_helper` | `0x1400015D0-0x1400015E6` | [FUN_1400015D0.md](FUN_1400015D0.md) |
| `0x1400015F0` | `snapshot_global_write_caller` | `0x1400015F0-0x140001600` | [FUN_1400015F0.md](FUN_1400015F0.md) |
| `0x140001610` | `snapshot_compare_ints` | `0x140001610-0x140001624` | [FUN_140001610.md](FUN_140001610.md) |
| `0x140001630` | `snapshot_static_qsort` | `0x140001630-0x1400016C5` | [FUN_140001630.md](FUN_140001630.md) |
| `0x1400016D0` | `snapshot_nested_leaf` | `0x1400016D0-0x140001717` | [FUN_1400016D0.md](FUN_1400016D0.md) |
| `0x140001720` | `snapshot_nested_control_flow` | `0x140001720-0x14000182B` | [FUN_140001720.md](FUN_140001720.md) |
| `0x140001840` | `snapshot_pointer_retarget` | `0x140001840-0x14000187A` | [FUN_140001840.md](FUN_140001840.md) |
| `0x140001890` | `shutdown_engine` | `0x140001890-0x14000189F` | [FUN_140001890.md](FUN_140001890.md) |
| `0x1400018B0` | `engine_tick` | `0x1400018B0-0x140001B2D` | [FUN_1400018B0.md](FUN_1400018B0.md) |
| `0x140001B40` | `update_packet_control_flags` | `0x140001B40-0x140001BC6` | [FUN_140001B40.md](FUN_140001B40.md) |
| `0x140001BD0` | `snapshot_eight_argument_callee` | `0x140001BD0-0x140001BE9` | [FUN_140001BD0.md](FUN_140001BD0.md) |
| `0x140001BF0` | `snapshot_eight_argument_caller` | `0x140001BF0-0x140001C25` | [FUN_140001BF0.md](FUN_140001BF0.md) |
| `0x140001C30` | `fixture_entry` | `0x140001C30-0x140001E8C` | [FUN_140001C30.md](FUN_140001C30.md) |
| `0x140001E90` | `Asset` | `0x140001E90-0x140001EA0` | [FUN_140001E90.md](FUN_140001E90.md) |
| `0x140001EB0` | `Entity` | `0x140001EB0-0x140001EC4` | [FUN_140001EB0.md](FUN_140001EB0.md) |
| `0x140001ED0` | `Ped` | `0x140001ED0-0x140001EFF` | [FUN_140001ED0.md](FUN_140001ED0.md) |
| `0x140001F00` | `Player` | `0x140001F00-0x140001F27` | [FUN_140001F00.md](FUN_140001F00.md) |
| `0x140001F30` | `ScriptAsset` | `0x140001F30-0x140001F5F` | [FUN_140001F30.md](FUN_140001F30.md) |
| `0x140001F60` | `TextureAsset` | `0x140001F60-0x140001F9F` | [FUN_140001F60.md](FUN_140001F60.md) |
| `0x140001FA0` | `Vehicle` | `0x140001FA0-0x140001FCF` | [FUN_140001FA0.md](FUN_140001FA0.md) |
| `0x140001FD0` | `~Asset` | `0x140001FD0-0x140001FDA` | [FUN_140001FD0.md](FUN_140001FD0.md) |
| `0x140001FE0` | `~Entity` | `0x140001FE0-0x140001FEA` | [FUN_140001FE0.md](FUN_140001FE0.md) |
| `0x140001FF0` | `~Ped` | `0x140001FF0-0x140002005` | [FUN_140001FF0.md](FUN_140001FF0.md) |
| `0x140002010` | `~Player` | `0x140002010-0x140002025` | [FUN_140002010.md](FUN_140002010.md) |
| `0x140002030` | `~ScriptAsset` | `0x140002030-0x140002034` | [FUN_140002030.md](FUN_140002030.md) |
| `0x140002040` | `~TextureAsset` | `0x140002040-0x140002044` | [FUN_140002040.md](FUN_140002040.md) |
| `0x140002050` | `~Vehicle` | `0x140002050-0x140002065` | [FUN_140002050.md](FUN_140002050.md) |
| `0x140002070` | `checksum` | `0x140002070-0x140002079` | [FUN_140002070.md](FUN_140002070.md) |
| `0x140002080` | `damage` | `0x140002080-0x140002083` | [FUN_140002080.md](FUN_140002080.md) |
| `0x140002090` | `kind` | `0x140002090-0x140002097` | [FUN_140002090.md](FUN_140002090.md) |
| `0x1400020A0` | `kind` | `0x1400020A0-0x1400020A7` | [FUN_1400020A0.md](FUN_1400020A0.md) |
| `0x1400020B0` | `kind` | `0x1400020B0-0x1400020B7` | [FUN_1400020B0.md](FUN_1400020B0.md) |
| `0x1400020C0` | `kind` | `0x1400020C0-0x1400020C7` | [FUN_1400020C0.md](FUN_1400020C0.md) |
| `0x1400020D0` | `refuel` | `0x1400020D0-0x1400020D3` | [FUN_1400020D0.md](FUN_1400020D0.md) |
| `0x1400020E0` | `select_weapon` | `0x1400020E0-0x1400020E3` | [FUN_1400020E0.md](FUN_1400020E0.md) |
| `0x1400020F0` | `size` | `0x1400020F0-0x1400020F4` | [FUN_1400020F0.md](FUN_1400020F0.md) |
| `0x140002100` | `size` | `0x140002100-0x140002116` | [FUN_140002100.md](FUN_140002100.md) |
| `0x140002120` | `size` | `0x140002120-0x14000213D` | [FUN_140002120.md](FUN_140002120.md) |
| `0x140002140` | `update` | `0x140002140-0x140002156` | [FUN_140002140.md](FUN_140002140.md) |
| `0x140002160` | `update` | `0x140002160-0x140002181` | [FUN_140002160.md](FUN_140002160.md) |
| `0x140002190` | `update` | `0x140002190-0x1400021BF` | [FUN_140002190.md](FUN_140002190.md) |
| `0x1400021C0` | `update` | `0x1400021C0-0x1400021F0` | [FUN_1400021C0.md](FUN_1400021C0.md) |
| `0x140002200` | `qsort` | `0x140002200-0x14000244B, 0x140002450-0x140002597` | [FUN_140002200.md](FUN_140002200.md) |
| `0x140002598` | `get_raw_ptd` | `0x140002598-0x1400025FD` | [FUN_140002598.md](FUN_140002598.md) |
| `0x140002600` | `get_raw_ptd_noexit` | `0x140002600-0x140002669` | [FUN_140002600.md](FUN_140002600.md) |
| `0x14000266C` | `value` | `0x14000266C-0x1400026B7` | [FUN_14000266C.md](FUN_14000266C.md) |
| `0x1400026B8` | `__acrt_call_reportfault` | `0x1400026B8-0x140002824` | [FUN_1400026B8.md](FUN_1400026B8.md) |
| `0x140002828` | `_invalid_parameter` | `0x140002828-0x1400028C2` | [FUN_140002828.md](FUN_140002828.md) |
| `0x1400028C4` | `_invalid_parameter_internal` | `0x1400028C4-0x140002979` | [FUN_1400028C4.md](FUN_1400028C4.md) |
| `0x14000297C` | `_invalid_parameter_noinfo` | `0x14000297C-0x140002999` | [FUN_14000297C.md](FUN_14000297C.md) |
| `0x14000299C` | `_invoke_watson` | `0x14000299C-0x1400029E2` | [FUN_14000299C.md](FUN_14000299C.md) |
| `0x1400029E4` | `__acrt_errno_from_os_error` | `0x1400029E4-0x140002AB2` | [FUN_1400029E4.md](FUN_1400029E4.md) |
| `0x140002AB4` | `__acrt_errno_map_os_error_ptd` | `0x140002AB4-0x140002AD5` | [FUN_140002AB4.md](FUN_140002AB4.md) |
| `0x140002AD8` | `__doserrno` | `0x140002AD8-0x140002AFA` | [FUN_140002AD8.md](FUN_140002AD8.md) |
| `0x140002AFC` | `_errno` | `0x140002AFC-0x140002B1E` | [FUN_140002AFC.md](FUN_140002AFC.md) |
| `0x140002B20` | `_guard_check_icall` | `0x140002B20-0x140002B34` | [FUN_140002B20.md](FUN_140002B20.md) |
| `0x140002B38` | `abort` | `0x140002B38-0x140002B8C` | [FUN_140002B38.md](FUN_140002B38.md) |
| `0x140002B90` | `operator()<<lambda_0ae27a3a962d80f24befdcbee591983d>,<lambda_8d0ee55de4b1038c4002e0adecdf1839>_&,<lambda_dc504788e8f1664fe9b84e20bfb512f2>_>` | `0x140002B90-0x140002BCE` | [FUN_140002B90.md](FUN_140002B90.md) |
| `0x140002BD0` | `operator()<<lambda_aa87e3671a710a21b5dc78c0bdf72e11>,<lambda_92619d2358a28f41a33ba319515a20b9>_&,<lambda_6992ecaafeb10aed2b74cb1fae11a551>_>` | `0x140002BD0-0x140002C14` | [FUN_140002BD0.md](FUN_140002BD0.md) |
| `0x140002C18` | `construct_ptd_array` | `0x140002C18-0x140002CE4` | [FUN_140002C18.md](FUN_140002C18.md) |
| `0x140002CE8` | `internal_get_ptd_head_slow` | `0x140002CE8-0x140002D9C` | [FUN_140002CE8.md](FUN_140002CE8.md) |
| `0x140002DA0` | `replace_current_thread_locale_nolock` | `0x140002DA0-0x140002E06` | [FUN_140002DA0.md](FUN_140002DA0.md) |
| `0x140002E08` | `__acrt_getptd` | `0x140002E08-0x140002E1F` | [FUN_140002E08.md](FUN_140002E08.md) |
| `0x140002E24` | `__acrt_getptd_head` | `0x140002E24-0x140002E64` | [FUN_140002E24.md](FUN_140002E24.md) |
| `0x140002E68` | `__acrt_getptd_noexit` | `0x140002E68-0x140002EF7` | [FUN_140002E68.md](FUN_140002E68.md) |
| `0x140002EF8` | `__acrt_getptd_noexit_explicit` | `0x140002EF8-0x140002F52` | [FUN_140002EF8.md](FUN_140002EF8.md) |
| `0x140002F60` | `operator()<<lambda_410d79af7f07d98d83a3f525b3859a53>,<lambda_3e16ef9562a7dcce91392c22ab16ea36>_&,<lambda_38119f0e861e05405d8a144b9b982f0a>_>` | `0x140002F60-0x140002FCD` | [FUN_140002F60.md](FUN_140002F60.md) |
| `0x140002FD0` | `__acrt_set_locale_changed` | `0x140002FD0-0x140002FDB` | [FUN_140002FD0.md](FUN_140002FD0.md) |
| `0x140002FDC` | `__acrt_uninitialize_locale` | `0x140002FDC-0x140003009` | [FUN_140002FDC.md](FUN_140002FDC.md) |
| `0x14000300C` | `operator()<<lambda_d80eeec6fff315bfe5c115232f3240e3>,<lambda_6e4b09c48022b2350581041d5f6b0c4c>_&,<lambda_2358e3775559c9db80273638284d5e45>_>` | `0x14000300C-0x140003043` | [FUN_14000300C.md](FUN_14000300C.md) |
| `0x140003044` | `operator()` | `0x140003044-0x1400030FD` | [FUN_140003044.md](FUN_140003044.md) |
| `0x140003104` | `common_exit` | `0x140003104-0x1400031E5` | [FUN_140003104.md](FUN_140003104.md) |
| `0x1400031E8` | `exit_or_terminate_process` | `0x1400031E8-0x140003213` | [FUN_1400031E8.md](FUN_1400031E8.md) |
| `0x140003218` | `try_cor_exit_process` | `0x140003218-0x14000327B` | [FUN_140003218.md](FUN_140003218.md) |
| `0x14000327C` | `_exit` | `0x14000327C-0x140003287` | [FUN_14000327C.md](FUN_14000327C.md) |
| `0x140003288` | `operator()<<lambda_450d765d439847d4c735a33c368b5fc0>,<lambda_44731a7d0e6d81c3e6aa82d741081786>_&,<lambda_601a2a7da3b7a96e9554ac7215c4b07c>_>` | `0x140003288-0x1400032CF` | [FUN_140003288.md](FUN_140003288.md) |
| `0x1400032D0` | `__acrt_get_sigabrt_handler` | `0x1400032D0-0x1400032FD` | [FUN_1400032D0.md](FUN_1400032D0.md) |
| `0x140003300` | `raise` | `0x140003300-0x140003559` | [FUN_140003300.md](FUN_140003300.md) |
| `0x140003560` | `_calloc_base` | `0x140003560-0x1400035D4` | [FUN_140003560.md](FUN_140003560.md) |
| `0x1400035E0` | `_free_base` | `0x1400035E0-0x14000361B` | [FUN_1400035E0.md](FUN_1400035E0.md) |
| `0x140003630` | `select_heap` | `0x140003630-0x140003637` | [FUN_140003630.md](FUN_140003630.md) |
| `0x140003638` | `__acrt_add_locale_ref` | `0x140003638-0x1400036C2` | [FUN_140003638.md](FUN_140003638.md) |
| `0x1400036C4` | `__acrt_free_locale` | `0x1400036C4-0x140003839` | [FUN_1400036C4.md](FUN_1400036C4.md) |
| `0x14000383C` | `__acrt_locale_add_lc_time_reference` | `0x14000383C-0x140003862` | [FUN_14000383C.md](FUN_14000383C.md) |
| `0x140003864` | `__acrt_locale_free_lc_time_if_unreferenced` | `0x140003864-0x14000389A` | [FUN_140003864.md](FUN_140003864.md) |
| `0x14000389C` | `__acrt_locale_release_lc_time_reference` | `0x14000389C-0x1400038C0` | [FUN_14000389C.md](FUN_14000389C.md) |
| `0x1400038C4` | `__acrt_release_locale_ref` | `0x1400038C4-0x14000396B` | [FUN_1400038C4.md](FUN_1400038C4.md) |
| `0x14000396C` | `__acrt_update_thread_locale_data` | `0x14000396C-0x1400039D8` | [FUN_14000396C.md](FUN_14000396C.md) |
| `0x1400039DC` | `_updatetlocinfoEx_nolock` | `0x1400039DC-0x140003A40` | [FUN_1400039DC.md](FUN_1400039DC.md) |
| `0x140003A44` | `__acrt_lock` | `0x140003A44-0x140003A5C` | [FUN_140003A44.md](FUN_140003A44.md) |
| `0x140003A60` | `__acrt_unlock` | `0x140003A60-0x140003A78` | [FUN_140003A60.md](FUN_140003A60.md) |
| `0x140003A7C` | `try_get_function_slow` | `0x140003A7C-0x140003C2C` | [FUN_140003A7C.md](FUN_140003A7C.md) |
| `0x140003C30` | `__acrt_AppPolicyGetProcessTerminationMethodInternal` | `0x140003C30-0x140003C8B` | [FUN_140003C30.md](FUN_140003C30.md) |
| `0x140003C8C` | `__acrt_FlsGetValue` | `0x140003C8C-0x140003C92` | [FUN_140003C8C.md](FUN_140003C8C.md) |
| `0x140003C94` | `__acrt_FlsGetValue2` | `0x140003C94-0x140003C9D` | [FUN_140003C94.md](FUN_140003C94.md) |
| `0x140003CA0` | `__acrt_FlsSetValue` | `0x140003CA0-0x140003CA6` | [FUN_140003CA0.md](FUN_140003CA0.md) |
| `0x140003CA8` | `__acrt_InitializeCriticalSectionEx` | `0x140003CA8-0x140003CAE` | [FUN_140003CA8.md](FUN_140003CA8.md) |
| `0x140003CB0` | `__acrt_LCMapStringEx` | `0x140003CB0-0x140003DA1` | [FUN_140003CB0.md](FUN_140003CB0.md) |
| `0x140003DA4` | `__acrt_LocaleNameToLCID` | `0x140003DA4-0x140003E05` | [FUN_140003DA4.md](FUN_140003DA4.md) |
| `0x140003E08` | `operator()<<lambda_efdfa57d1f175319df784efa44bb7b81>,<lambda_5f0a4c1567f8adc6734073e5d1e1b35c>_&,<lambda_2e8a7d3640ea6ccb4c2413664c2db6fd>_>` | `0x140003E08-0x140003FD5` | [FUN_140003E08.md](FUN_140003E08.md) |
| `0x140003FD8` | `_LocaleUpdate` | `0x140003FD8-0x140004072` | [FUN_140003FD8.md](FUN_140003FD8.md) |
| `0x140004074` | `getSystemCP` | `0x140004074-0x1400040F0` | [FUN_140004074.md](FUN_140004074.md) |
| `0x1400040F4` | `setSBCS` | `0x1400040F4-0x14000418B` | [FUN_1400040F4.md](FUN_1400040F4.md) |
| `0x14000418C` | `setSBUpLow` | `0x14000418C-0x140004380` | [FUN_14000418C.md](FUN_14000418C.md) |
| `0x140004384` | `setmbcp_internal` | `0x140004384-0x1400045F2` | [FUN_140004384.md](FUN_140004384.md) |
| `0x1400045F4` | `update_thread_multibyte_data_internal` | `0x1400045F4-0x1400046AA` | [FUN_1400045F4.md](FUN_1400045F4.md) |
| `0x1400046AC` | `__acrt_initialize_multibyte` | `0x1400046AC-0x14000470B` | [FUN_1400046AC.md](FUN_1400046AC.md) |
| `0x14000470C` | `__acrt_update_thread_multibyte_data` | `0x14000470C-0x140004727` | [FUN_14000470C.md](FUN_14000470C.md) |
| `0x140004728` | `_setmbcp_nolock` | `0x140004728-0x1400049EF` | [FUN_140004728.md](FUN_140004728.md) |
| `0x1400049F0` | `__acrt_locale_free_monetary` | `0x1400049F0-0x140004AF9` | [FUN_1400049F0.md](FUN_1400049F0.md) |
| `0x140004AFC` | `__acrt_locale_free_numeric` | `0x140004AFC-0x140004B67` | [FUN_140004AFC.md](FUN_140004AFC.md) |
| `0x140004B68` | `free_crt_array_internal` | `0x140004B68-0x140004B99` | [FUN_140004B68.md](FUN_140004B68.md) |
| `0x140004B9C` | `__acrt_locale_free_time` | `0x140004B9C-0x140004CA3` | [FUN_140004B9C.md](FUN_140004B9C.md) |
| `0x140004CB0` | `_malloc_base` | `0x140004CB0-0x140004D0D` | [FUN_140004CB0.md](FUN_140004CB0.md) |
| `0x140004D10` | `wcsncmp` | `0x140004D10-0x140004D43` | [FUN_140004D10.md](FUN_140004D10.md) |
| `0x140004D44` | `__acrt_GetStringTypeA` | `0x140004D44-0x140004ED2` | [FUN_140004D44.md](FUN_140004D44.md) |
| `0x140004ED4` | `__acrt_MultiByteToWideChar` | `0x140004ED4-0x140004F63` | [FUN_140004ED4.md](FUN_140004ED4.md) |
| `0x140004F64` | `__acrt_update_locale_info` | `0x140004F64-0x140004F94` | [FUN_140004F64.md](FUN_140004F64.md) |
| `0x140004F98` | `__acrt_update_locale_info_explicit` | `0x140004F98-0x140004FCC` | [FUN_140004F98.md](FUN_140004F98.md) |
| `0x140004FD0` | `__acrt_update_multibyte_info` | `0x140004FD0-0x140005000` | [FUN_140004FD0.md](FUN_140004FD0.md) |
| `0x140005004` | `__acrt_update_multibyte_info_explicit` | `0x140005004-0x140005038` | [FUN_140005004.md](FUN_140005004.md) |
| `0x140005040` | `_guard_check_icall_nop` | `0x140005040-0x140005042` | [FUN_140005040.md](FUN_140005040.md) |
| `0x140005050` | `_initterm` | `0x140005050-0x140005085` | [FUN_140005050.md](FUN_140005050.md) |
| `0x140005088` | `operator()<<lambda_7777bce6b2f8c936911f934f8298dc43>,<lambda_f03950bc5685219e0bcd2087efbe011e>_&,<lambda_3883c3dff614d5e0c5f61bb1ac94921c>_>` | `0x140005088-0x1400050C2` | [FUN_140005088.md](FUN_140005088.md) |
| `0x1400050C4` | `operator()` | `0x1400050C4-0x1400051D8` | [FUN_1400050C4.md](FUN_1400050C4.md) |
| `0x1400051DC` | `_execute_onexit_table` | `0x1400051DC-0x14000521E` | [FUN_1400051DC.md](FUN_1400051DC.md) |
| `0x140005220` | `terminate` | `0x140005220-0x14000523D` | [FUN_140005220.md](FUN_140005220.md) |
| `0x140005240` | `__acrt_app_verifier_enabled` | `0x140005240-0x140005258` | [FUN_140005240.md](FUN_140005240.md) |
| `0x14000525C` | `__acrt_is_secure_process` | `0x14000525C-0x140005273` | [FUN_14000525C.md](FUN_14000525C.md) |
| `0x140005274` | `__acrt_get_process_end_policy` | `0x140005274-0x1400052A2` | [FUN_140005274.md](FUN_140005274.md) |
| `0x1400052B0` | `_callnewh` | `0x1400052B0-0x1400052E2` | [FUN_1400052B0.md](FUN_1400052B0.md) |
| `0x1400052F0` | `__acrt_initialize_new_handler` | `0x1400052F0-0x1400052F7` | [FUN_1400052F0.md](FUN_1400052F0.md) |
| `0x140005300` | `_query_new_handler` | `0x140005300-0x140005336` | [FUN_140005300.md](FUN_140005300.md) |
| `0x140005340` | `_set_new_handler` | `0x140005340-0x140005398` | [FUN_140005340.md](FUN_140005340.md) |
| `0x1400053A0` | `_set_new_handler` | `0x1400053A0-0x1400053AB` | [FUN_1400053A0.md](FUN_1400053A0.md) |
| `0x1400053B0` | `_query_new_mode` | `0x1400053B0-0x1400053B7` | [FUN_1400053B0.md](FUN_1400053B0.md) |
| `0x1400053C0` | `_set_new_mode` | `0x1400053C0-0x1400053EA` | [FUN_1400053C0.md](FUN_1400053C0.md) |
| `0x1400053F0` | `_get_heap_handle` | `0x1400053F0-0x1400053F7` | [FUN_1400053F0.md](FUN_1400053F0.md) |
| `0x140005400` | `__acrt_initialize_heap` | `0x140005400-0x14000541B` | [FUN_140005400.md](FUN_140005400.md) |
| `0x140005430` | `__acrt_uninitialize_heap` | `0x140005430-0x14000543A` | [FUN_140005430.md](FUN_140005430.md) |
| `0x140005450` | `__acrt_getheap` | `0x140005450-0x140005457` | [FUN_140005450.md](FUN_140005450.md) |
| `0x140005458` | `__acrt_DownlevelLocaleNameToLCID` | `0x140005458-0x1400054FE` | [FUN_140005458.md](FUN_140005458.md) |
| `0x140005500` | `__acrt_LCMapStringA_stat` | `0x140005500-0x140005830` | [FUN_140005500.md](FUN_140005500.md) |
| `0x140005834` | `__acrt_LCMapStringA` | `0x140005834-0x1400058C9` | [FUN_140005834.md](FUN_140005834.md) |
| `0x1400058CC` | `initialize_multibyte` | `0x1400058CC-0x1400058DF` | [FUN_1400058CC.md](FUN_1400058CC.md) |
| `0x1400058E0` | `update_locale_slow` | `0x1400058E0-0x140005955` | [FUN_1400058E0.md](FUN_1400058E0.md) |
| `0x140005960` | `__ascii_wcsnicmp` | `0x140005960-0x140005970, 0x140005980-0x1400059C6` | [FUN_140005960.md](FUN_140005960.md) |
| `0x1400059D0` | `_recalloc_base` | `0x1400059D0-0x140005A64` | [FUN_1400059D0.md](FUN_1400059D0.md) |
| `0x140005A70` | `_recalloc` | `0x140005A70-0x140005A74` | [FUN_140005A70.md](FUN_140005A70.md) |
| `0x140005A80` | `__strncnt` | `0x140005A80-0x140005A94` | [FUN_140005A80.md](FUN_140005A80.md) |
| `0x140005A98` | `__acrt_WideCharToMultiByte` | `0x140005A98-0x140005B75` | [FUN_140005A98.md](FUN_140005A98.md) |
| `0x140005B80` | `_msize_base` | `0x140005B80-0x140005BB8` | [FUN_140005B80.md](FUN_140005B80.md) |
| `0x140005BC0` | `_msize` | `0x140005BC0-0x140005BC4` | [FUN_140005BC0.md](FUN_140005BC0.md) |
| `0x140005BD0` | `_realloc_base` | `0x140005BD0-0x140005C49` | [FUN_140005BD0.md](FUN_140005BD0.md) |
| `0x140005C60` | `memset_repstos` | `0x140005C60-0x140005C6F` | [FUN_140005C60.md](FUN_140005C60.md) |
| `0x140005C80` | `memset` | `0x140005C80-0x140005CE0, 0x140005CF0-0x140005CFC, 0x140005D00-0x140005D2E, 0x140005D30-0x140005E16, 0x140005E70-0x140005F25, 0x140005F30-0x140005FCA` | [FUN_140005C80.md](FUN_140005C80.md) |
| `0x140006008` | `__DestructExceptionObject` | `0x140006008-0x14000604F, 0x140006052-0x140006074` | [FUN_140006008.md](FUN_140006008.md) |
| `0x140006078` | `_CallMemberFunction0` | `0x140006078-0x14000607A` | [FUN_140006078.md](FUN_140006078.md) |
| `0x14000607C` | `_IsExceptionObjectToBeDestroyed` | `0x14000607C-0x1400060AA` | [FUN_14000607C.md](FUN_14000607C.md) |
| `0x1400060AC` | `__AdjustPointer` | `0x1400060AC-0x1400060CE` | [FUN_1400060AC.md](FUN_1400060AC.md) |
| `0x1400060D0` | `__FrameUnwindFilter` | `0x1400060D0-0x140006134` | [FUN_1400060D0.md](FUN_1400060D0.md) |
| `0x140006138` | `__std_terminate` | `0x140006138-0x140006140` | [FUN_140006138.md](FUN_140006138.md) |
| `0x140006144` | `__C_specific_handler` | `0x140006144-0x14000633A` | [FUN_140006144.md](FUN_140006144.md) |
| `0x14000633C` | `_CallSETranslator<__FrameHandler3>` | `0x14000633C-0x14000638C` | [FUN_14000633C.md](FUN_14000633C.md) |
| `0x140006390` | `CatchTryBlock` | `0x140006390-0x1400063F1` | [FUN_140006390.md](FUN_140006390.md) |
| `0x1400063F4` | `ExecutionInCatch` | `0x1400063F4-0x14000641D` | [FUN_1400063F4.md](FUN_1400063F4.md) |
| `0x140006420` | `FrameUnwindToEmptyState` | `0x140006420-0x140006483` | [FUN_140006420.md](FUN_140006420.md) |
| `0x140006484` | `GetEstablisherFrame` | `0x140006484-0x14000654F` | [FUN_140006484.md](FUN_140006484.md) |
| `0x140006550` | `GetRangeOfTrysToCheck` | `0x140006550-0x14000668C` | [FUN_140006550.md](FUN_140006550.md) |
| `0x140006690` | `UnwindNestedFrames` | `0x140006690-0x140006792` | [FUN_140006690.md](FUN_140006690.md) |
| `0x140006794` | `_CreateFrameInfo` | `0x140006794-0x1400067CD` | [FUN_140006794.md](FUN_140006794.md) |
| `0x1400067D0` | `_FindAndUnlinkFrame` | `0x1400067D0-0x140006821` | [FUN_1400067D0.md](FUN_1400067D0.md) |
| `0x140006824` | `_GetImageBase` | `0x140006824-0x140006835` | [FUN_140006824.md](FUN_140006824.md) |
| `0x140006838` | `_GetThrowImageBase` | `0x140006838-0x140006849` | [FUN_140006838.md](FUN_140006838.md) |
| `0x14000684C` | `_SetImageBase` | `0x14000684C-0x140006863` | [FUN_14000684C.md](FUN_14000684C.md) |
| `0x140006864` | `_SetThrowImageBase` | `0x140006864-0x14000687B` | [FUN_140006864.md](FUN_140006864.md) |
| `0x14000687C` | `__CxxFrameHandler3` | `0x14000687C-0x140006901` | [FUN_14000687C.md](FUN_14000687C.md) |
| `0x140006920` | `memcmp` | `0x140006920-0x140006968, 0x14000696A-0x1400069E6` | [FUN_140006920.md](FUN_140006920.md) |
| `0x1400069E8` | `__C_specific_handler_noexcept` | `0x1400069E8-0x140006A31` | [FUN_1400069E8.md](FUN_1400069E8.md) |
| `0x140006A50` | `memcpy_repmovs` | `0x140006A50-0x140006A5F` | [FUN_140006A50.md](FUN_140006A50.md) |
| `0x140006A70` | `memcpy` | `0x140006A70-0x140006A9E, 0x140006AA0-0x140006ADE, 0x140006AE0-0x140006B1E, 0x140006B20-0x140006B8E, 0x140006B90-0x140006CE4, 0x140006D70-0x140006EA0, 0x140006EB0-0x140006F88, 0x140007000-0x140007042, 0x140007050-0x1400070E4` | [FUN_140006A70.md](FUN_140006A70.md) |
| `0x1400070E8` | `__vcrt_getptd` | `0x1400070E8-0x1400070FF` | [FUN_1400070E8.md](FUN_1400070E8.md) |
| `0x140007104` | `__vcrt_getptd_noexit` | `0x140007104-0x1400071C2` | [FUN_140007104.md](FUN_140007104.md) |
| `0x1400071E0` | `_NLG_Notify` | `0x1400071E0-0x1400071F7` | [FUN_1400071E0.md](FUN_1400071E0.md) |
| `0x140007200` | `__NLG_Dispatch2` | `0x140007200-0x140007200` | [FUN_140007200.md](FUN_140007200.md) |
| `0x140007210` | `__NLG_Return2` | `0x140007210-0x140007210` | [FUN_140007210.md](FUN_140007210.md) |
| `0x140007214` | `__except_validate_context_record` | `0x140007214-0x14000724A` | [FUN_140007214.md](FUN_140007214.md) |
| `0x14000724C` | `GetCurrentState` | `0x14000724C-0x140007272` | [FUN_14000724C.md](FUN_14000724C.md) |
| `0x140007274` | `GetUnwindTryBlock` | `0x140007274-0x14000729C` | [FUN_140007274.md](FUN_140007274.md) |
| `0x1400072A0` | `SetState` | `0x1400072A0-0x1400072AB` | [FUN_1400072A0.md](FUN_1400072A0.md) |
| `0x1400072AC` | `SetUnwindTryBlock` | `0x1400072AC-0x1400072E6` | [FUN_1400072AC.md](FUN_1400072AC.md) |
| `0x1400072E8` | `StateFromControlPc` | `0x1400072E8-0x1400072EF` | [FUN_1400072E8.md](FUN_1400072E8.md) |
| `0x1400072F0` | `StateFromIp` | `0x1400072F0-0x140007354` | [FUN_1400072F0.md](FUN_1400072F0.md) |
| `0x140007358` | `BuildCatchObjectHelperInternal<__FrameHandler3>` | `0x140007358-0x14000754E` | [FUN_140007358.md](FUN_140007358.md) |
| `0x140007558` | `BuildCatchObjectInternal<__FrameHandler3>` | `0x140007558-0x140007611` | [FUN_140007558.md](FUN_140007558.md) |
| `0x140007618` | `CatchIt<__FrameHandler3>` | `0x140007618-0x1400076E8` | [FUN_140007618.md](FUN_140007618.md) |
| `0x1400076EC` | `FindHandler<__FrameHandler3>` | `0x1400076EC-0x140007B96, 0x140007B98-0x140007B9C, 0x140007B9E-0x140007BB9, 0x140007BBB-0x140007BBF` | [FUN_1400076EC.md](FUN_1400076EC.md) |
| `0x140007BC4` | `FindHandlerForForeignException<__FrameHandler3>` | `0x140007BC4-0x140007DDB` | [FUN_140007BC4.md](FUN_140007BC4.md) |
| `0x140007DE0` | `TypeMatchHelper<__FrameHandler3>` | `0x140007DE0-0x140007F1C` | [FUN_140007DE0.md](FUN_140007DE0.md) |
| `0x140007F20` | `__InternalCxxFrameHandler<__FrameHandler3>` | `0x140007F20-0x140008155` | [FUN_140007F20.md](FUN_140007F20.md) |
| `0x140008158` | `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` | `0x140008158-0x14000815C` | [FUN_140008158.md](FUN_140008158.md) |
| `0x140008160` | `bad_exception` | `0x140008160-0x14000819B` | [FUN_140008160.md](FUN_140008160.md) |
| `0x14000819C` | `bad_exception` | `0x14000819C-0x1400081B9` | [FUN_14000819C.md](FUN_14000819C.md) |
| `0x1400081BC` | `exception` | `0x1400081BC-0x1400081ED` | [FUN_1400081BC.md](FUN_1400081BC.md) |
| `0x1400081F0` | `~bad_exception` | `0x1400081F0-0x140008202` | [FUN_1400081F0.md](FUN_1400081F0.md) |
| `0x140008204` | ``scalar_deleting_destructor'` | `0x140008204-0x140008245` | [FUN_140008204.md](FUN_140008204.md) |
| `0x140008248` | ``scalar_deleting_destructor'` | `0x140008248-0x140008289` | [FUN_140008248.md](FUN_140008248.md) |
| `0x14000828C` | `CxxCallCatchBlock` | `0x14000828C-0x140008385, 0x1400083FE-0x140008475` | [FUN_14000828C.md](FUN_14000828C.md) |
| `0x140008478` | `ExFilterRethrow` | `0x140008478-0x1400084FD` | [FUN_140008478.md](FUN_140008478.md) |
| `0x140008500` | `FrameUnwindToState` | `0x140008500-0x14000861B, 0x14000863A-0x140008682, 0x140008684-0x140008688` | [FUN_140008500.md](FUN_140008500.md) |
| `0x14000868C` | `GetHandlerSearchState` | `0x14000868C-0x140008721` | [FUN_14000868C.md](FUN_14000868C.md) |
| `0x140008724` | `IsInExceptionSpec` | `0x140008724-0x14000880F` | [FUN_140008724.md](FUN_140008724.md) |
| `0x140008814` | `Is_bad_exception_allowed` | `0x140008814-0x14000889B` | [FUN_140008814.md](FUN_140008814.md) |
| `0x14000889C` | `_CallMemberFunction1` | `0x14000889C-0x1400088A4` | [FUN_14000889C.md](FUN_14000889C.md) |
| `0x1400088A8` | `_CallMemberFunction2` | `0x1400088A8-0x1400088B6` | [FUN_1400088A8.md](FUN_1400088A8.md) |
| `0x1400088B8` | `what` | `0x1400088B8-0x1400088C9` | [FUN_1400088B8.md](FUN_1400088B8.md) |
| `0x1400088CC` | `try_get_function` | `0x1400088CC-0x140008A19` | [FUN_1400088CC.md](FUN_1400088CC.md) |
| `0x140008A1C` | `__vcrt_FlsGetValue` | `0x140008A1C-0x140008A61` | [FUN_140008A1C.md](FUN_140008A1C.md) |
| `0x140008A64` | `__vcrt_FlsSetValue` | `0x140008A64-0x140008AB4` | [FUN_140008A64.md](FUN_140008A64.md) |
| `0x140008AD0` | `_CallSettingFrame` | `0x140008AD0-0x140008B0F` | [FUN_140008AD0.md](FUN_140008AD0.md) |
| `0x140008B20` | `_CallSettingFrame_LookupContinuationIndex` | `0x140008B20-0x140008B49` | [FUN_140008B20.md](FUN_140008B20.md) |
| `0x140008B50` | `_CallSettingFrame_NotifyContinuationAddr` | `0x140008B50-0x140008B75` | [FUN_140008B50.md](FUN_140008B50.md) |
| `0x140008B80` | `_CallSettingFrameEncoded` | `0x140008B80-0x140008BC6` | [FUN_140008B80.md](FUN_140008B80.md) |
| `0x140008BC8` | `__std_exception_copy` | `0x140008BC8-0x140008C54` | [FUN_140008BC8.md](FUN_140008BC8.md) |
| `0x140008C58` | `__std_exception_destroy` | `0x140008C58-0x140008C7C` | [FUN_140008C58.md](FUN_140008C58.md) |
| `0x140008C80` | `__std_type_info_compare` | `0x140008C80-0x140008CA6` | [FUN_140008C80.md](FUN_140008C80.md) |
| `0x140008CA8` | `_CxxThrowException` | `0x140008CA8-0x140008D47` | [FUN_140008CA8.md](FUN_140008CA8.md) |
| `0x140008D50` | `__report_gsfailure` | `0x140008D50-0x140008EC1` | [FUN_140008D50.md](FUN_140008D50.md) |
| `0x140008EC4` | `__GSHandlerCheck` | `0x140008EC4-0x140008EE0` | [FUN_140008EC4.md](FUN_140008EC4.md) |
| `0x140008EE4` | `__GSHandlerCheckCommon` | `0x140008EE4-0x140008F3E` | [FUN_140008EE4.md](FUN_140008EE4.md) |
| `0x140008F40` | `__crt_debugger_hook` | `0x140008F40-0x140008F47` | [FUN_140008F40.md](FUN_140008F40.md) |
| `0x140008F60` | `__chkstk` | `0x140008F60-0x140008FAD` | [FUN_140008F60.md](FUN_140008F60.md) |
| `0x140008FB0` | ``scalar_deleting_destructor'` | `0x140008FB0-0x140008FDA` | [FUN_140008FB0.md](FUN_140008FB0.md) |
| `0x140008FE0` | `_FindPESection` | `0x140008FE0-0x140009023` | [FUN_140008FE0.md](FUN_140008FE0.md) |
| `0x140009030` | `_IsNonwritableInCurrentImage` | `0x140009030-0x14000906F, 0x140009072-0x14000907C` | [FUN_140009030.md](FUN_140009030.md) |
| `0x140009080` | `_ValidateImageBase` | `0x140009080-0x1400090AA` | [FUN_140009080.md](FUN_140009080.md) |
| `0x1400090AC` | `operator_delete` | `0x1400090AC-0x1400090B0` | [FUN_1400090AC.md](FUN_1400090AC.md) |
| `0x1400090B4` | `operator_delete` | `0x1400090B4-0x1400090B8` | [FUN_1400090B4.md](FUN_1400090B4.md) |
| `0x1400090C0` | `calloc` | `0x1400090C0-0x1400090C4` | [FUN_1400090C0.md](FUN_1400090C0.md) |
| `0x1400090D0` | `free` | `0x1400090D0-0x1400090D4` | [FUN_1400090D0.md](FUN_1400090D0.md) |
| `0x1400090E0` | `malloc` | `0x1400090E0-0x1400090E4` | [FUN_1400090E0.md](FUN_1400090E0.md) |
| `0x1400090F0` | `strcpy_s` | `0x1400090F0-0x14000916D` | [FUN_1400090F0.md](FUN_1400090F0.md) |
| `0x140009170` | `_mbtowc_internal` | `0x140009170-0x1400092E7` | [FUN_140009170.md](FUN_140009170.md) |
| `0x1400092E8` | `__mblen_utf8` | `0x1400092E8-0x14000931F` | [FUN_1400092E8.md](FUN_1400092E8.md) |
| `0x140009320` | `__mbrtoc32_utf8` | `0x140009320-0x1400094DC` | [FUN_140009320.md](FUN_140009320.md) |
| `0x1400094E0` | `__mbrtowc_utf8` | `0x1400094E0-0x140009526` | [FUN_1400094E0.md](FUN_1400094E0.md) |
| `0x140009528` | `__mbsrtowcs_utf8` | `0x140009528-0x1400096DC` | [FUN_140009528.md](FUN_140009528.md) |
| `0x1400096E0` | `_fileno` | `0x1400096E0-0x140009706` | [FUN_1400096E0.md](FUN_1400096E0.md) |
| `0x140009708` | `__acrt_initialize_stdio` | `0x140009708-0x140009827` | [FUN_140009708.md](FUN_140009708.md) |
| `0x140009828` | `__acrt_uninitialize_stdio` | `0x140009828-0x140009882` | [FUN_140009828.md](FUN_140009828.md) |
| `0x140009884` | `_lock_file` | `0x140009884-0x14000988E` | [FUN_140009884.md](FUN_140009884.md) |
| `0x140009890` | `_unlock_file` | `0x140009890-0x14000989A` | [FUN_140009890.md](FUN_140009890.md) |
| `0x14000989C` | `reset_and_return` | `0x14000989C-0x1400098A3` | [FUN_14000989C.md](FUN_14000989C.md) |
| `0x1400098A4` | `return_illegal_sequence` | `0x1400098A4-0x1400098B7` | [FUN_1400098A4.md](FUN_1400098A4.md) |
| `0x1400098B8` | `_fcloseall` | `0x1400098B8-0x140009969` | [FUN_1400098B8.md](FUN_1400098B8.md) |
| `0x14000996C` | `operator()<<lambda_842d9ff0dc9ef11c61343bbaebe7f885>,<lambda_c5860995281e5c4ce005b3de8f5874ee>_&,<lambda_d90129c13df834fdcbf8d2b88dafcf2d>_>` | `0x14000996C-0x140009A07` | [FUN_14000996C.md](FUN_14000996C.md) |
| `0x140009A08` | `operator()<<lambda_886d6c58226a84441f68b9f2b8217b83>,<lambda_ab61a845afdef5b7c387490eaf3616ee>_&,<lambda_f7f22ab5edc0698d5f6905b0d3f44752>_>` | `0x140009A08-0x140009AE8` | [FUN_140009A08.md](FUN_140009A08.md) |
| `0x140009AEC` | `common_flush_all` | `0x140009AEC-0x140009B48` | [FUN_140009AEC.md](FUN_140009AEC.md) |
| `0x140009B4C` | `__acrt_stdio_flush_nolock` | `0x140009B4C-0x140009BD7` | [FUN_140009B4C.md](FUN_140009B4C.md) |
| `0x140009BD8` | `_fflush_nolock` | `0x140009BD8-0x140009CA9` | [FUN_140009BD8.md](FUN_140009BD8.md) |
| `0x140009CAC` | `_flushall` | `0x140009CAC-0x140009CB2` | [FUN_140009CAC.md](FUN_140009CAC.md) |
| `0x140009CB4` | `__acrt_stdio_free_buffer_nolock` | `0x140009CB4-0x140009CF5` | [FUN_140009CB4.md](FUN_140009CB4.md) |
| `0x140009CF8` | `_isatty` | `0x140009CF8-0x140009D56` | [FUN_140009CF8.md](FUN_140009CF8.md) |
| `0x140009D58` | `__acrt_lowio_lock_fh` | `0x140009D58-0x140009D7E` | [FUN_140009D58.md](FUN_140009D58.md) |
| `0x140009D80` | `__acrt_lowio_unlock_fh` | `0x140009D80-0x140009DA6` | [FUN_140009D80.md](FUN_140009D80.md) |
| `0x140009DA8` | `_free_osfhnd` | `0x140009DA8-0x140009E61` | [FUN_140009DA8.md](FUN_140009DA8.md) |
| `0x140009E64` | `_get_osfhandle` | `0x140009E64-0x140009ED8` | [FUN_140009E64.md](FUN_140009E64.md) |
| `0x140009EE0` | `_fclose_internal` | `0x140009EE0-0x140009F59` | [FUN_140009EE0.md](FUN_140009EE0.md) |
| `0x140009F5C` | `_fclose_nolock_internal` | `0x140009F5C-0x14000A000` | [FUN_140009F5C.md](FUN_140009F5C.md) |
| `0x14000A004` | `fclose` | `0x14000A004-0x14000A09B` | [FUN_14000A004.md](FUN_14000A004.md) |
| `0x14000A09C` | `operator()<<lambda_a37b2b86f63e897a80ea819b0eb08c01>,<lambda_38ce7e780aa69e748d6df282ebc68efe>_&,<lambda_99fb1378e971ab6e7edea83e3a7a83a2>_>` | `0x14000A09C-0x14000A126` | [FUN_14000A09C.md](FUN_14000A09C.md) |
| `0x14000A128` | `_commit` | `0x14000A128-0x14000A1B8` | [FUN_14000A128.md](FUN_14000A128.md) |
| `0x14000A1BC` | `write_double_translated_ansi_nolock` | `0x14000A1BC-0x14000A64E` | [FUN_14000A1BC.md](FUN_14000A1BC.md) |
| `0x14000A650` | `write_text_ansi_nolock` | `0x14000A650-0x14000A756` | [FUN_14000A650.md](FUN_14000A650.md) |
| `0x14000A758` | `write_text_utf16le_nolock` | `0x14000A758-0x14000A872` | [FUN_14000A758.md](FUN_14000A758.md) |
| `0x14000A874` | `write_text_utf8_nolock` | `0x14000A874-0x14000A9E7` | [FUN_14000A874.md](FUN_14000A874.md) |
| `0x14000A9E8` | `_write_internal` | `0x14000A9E8-0x14000AB04` | [FUN_14000A9E8.md](FUN_14000A9E8.md) |
| `0x14000AB08` | `_write_nolock` | `0x14000AB08-0x14000AE36` | [FUN_14000AB08.md](FUN_14000AB08.md) |
| `0x14000AE38` | `common_lseek_nolock<__int64>` | `0x14000AE38-0x14000AEE6` | [FUN_14000AE38.md](FUN_14000AE38.md) |
| `0x14000AEE8` | `_lseeki64_nolock_internal` | `0x14000AEE8-0x14000AEEC` | [FUN_14000AEE8.md](FUN_14000AEE8.md) |
| `0x14000AEF0` | `_query_app_type` | `0x14000AEF0-0x14000AEF6` | [FUN_14000AEF0.md](FUN_14000AEF0.md) |
| `0x14000AF00` | `__acrt_initialize_fma3` | `0x14000AF00-0x14000AFB1` | [FUN_14000AF00.md](FUN_14000AF00.md) |
| `0x14000AFB4` | `operator()<<lambda_ad8af0d99a0adf03d037d7dffe354bb5>,<lambda_c9ba49e555ba839a7b07aa3fbecb7617>_&,<lambda_2f1ebd5d68526518146ae959c9e734c8>_>` | `0x14000AFB4-0x14000B02A` | [FUN_14000AFB4.md](FUN_14000AFB4.md) |
| `0x14000B02C` | `_close_internal` | `0x14000B02C-0x14000B0EC` | [FUN_14000B02C.md](FUN_14000B02C.md) |
| `0x14000B0F0` | `_close_nolock_internal` | `0x14000B0F0-0x14000B1BC` | [FUN_14000B0F0.md](FUN_14000B0F0.md) |
| `0x14000B1C0` | `__acrt_stdio_free_stream` | `0x14000B1C0-0x14000B1DB` | [FUN_14000B1C0.md](FUN_14000B1C0.md) |
| `0x14000B1DC` | `_putwch_nolock` | `0x14000B1DC-0x14000B21B` | [FUN_14000B1DC.md](FUN_14000B1DC.md) |
| `0x14000B21C` | `__dcrt_lowio_ensure_console_output_initialized` | `0x14000B21C-0x14000B26D` | [FUN_14000B21C.md](FUN_14000B21C.md) |
| `0x14000B270` | `__dcrt_terminate_console_output` | `0x14000B270-0x14000B28B` | [FUN_14000B270.md](FUN_14000B270.md) |
| `0x14000B28C` | `__dcrt_write_console` | `0x14000B28C-0x14000B349` | [FUN_14000B28C.md](FUN_14000B28C.md) |
| `0x14000B34C` | `__GSHandlerCheck_EH` | `0x14000B34C-0x14000B3CA` | [FUN_14000B34C.md](FUN_14000B34C.md) |
| `0x14000B3E0` | `_guard_dispatch_icall` | `0x14000B3E0-0x14000B3E5` | [FUN_14000B3E0.md](FUN_14000B3E0.md) |
| `0x14000B400` | `_guard_dispatch_icall_nop` | `0x14000B400-0x14000B400` | [FUN_14000B400.md](FUN_14000B400.md) |
| `0x14000B420` | `_guard_xfg_dispatch_icall_nop` | `0x14000B420-0x14000B420` | [FUN_14000B420.md](FUN_14000B420.md) |
| `0x14000B440` | `__security_check_cookie` | `0x14000B440-0x14000B45D` | [FUN_14000B440.md](FUN_14000B440.md) |
| `0x14000B470` | `strncmp` | `0x14000B470-0x14000B4EC` | [FUN_14000B470.md](FUN_14000B470.md) |
| `0x14000B4F0` | `fin$0` | `0x14000B4F0-0x14000B508` | [FUN_14000B4F0.md](FUN_14000B4F0.md) |
| `0x14000B50A` | `fin$0` | `0x14000B50A-0x14000B522` | [FUN_14000B50A.md](FUN_14000B50A.md) |
| `0x14000B524` | `fin$0` | `0x14000B524-0x14000B53C` | [FUN_14000B524.md](FUN_14000B524.md) |
| `0x14000B53E` | `fin$0` | `0x14000B53E-0x14000B556` | [FUN_14000B53E.md](FUN_14000B53E.md) |
| `0x14000B558` | `filt$0` | `0x14000B558-0x14000B583` | [FUN_14000B558.md](FUN_14000B558.md) |
| `0x14000B585` | `fin$0` | `0x14000B585-0x14000B59D` | [FUN_14000B585.md](FUN_14000B585.md) |
| `0x14000B59F` | `raise$fin$0` | `0x14000B59F-0x14000B5BE` | [FUN_14000B59F.md](FUN_14000B59F.md) |
| `0x14000B5C0` | `__acrt_update_thread_locale_data$fin$0` | `0x14000B5C0-0x14000B5D7` | [FUN_14000B5C0.md](FUN_14000B5C0.md) |
| `0x14000B5D9` | `fin$0` | `0x14000B5D9-0x14000B5F1` | [FUN_14000B5D9.md](FUN_14000B5D9.md) |
| `0x14000B5F3` | `fin$0` | `0x14000B5F3-0x14000B60A` | [FUN_14000B5F3.md](FUN_14000B5F3.md) |
| `0x14000B60C` | `fin$0` | `0x14000B60C-0x14000B624` | [FUN_14000B60C.md](FUN_14000B60C.md) |
| `0x14000B630` | `_query_new_handler$fin$0` | `0x14000B630-0x14000B644` | [FUN_14000B630.md](FUN_14000B630.md) |
| `0x14000B646` | `_set_new_handler$fin$0` | `0x14000B646-0x14000B65A` | [FUN_14000B646.md](FUN_14000B646.md) |
| `0x14000B65C` | `__DestructExceptionObject$filt$0` | `0x14000B65C-0x14000B6DE, 0x14000B6E0-0x14000B6F0` | [FUN_14000B65C.md](FUN_14000B65C.md) |
| `0x14000B6F2` | `filt$0` | `0x14000B6F2-0x14000B793` | [FUN_14000B6F2.md](FUN_14000B6F2.md) |
| `0x14000B795` | `filt$0` | `0x14000B795-0x14000B7B8` | [FUN_14000B795.md](FUN_14000B795.md) |
| `0x14000B7BA` | `fin$1` | `0x14000B7BA-0x14000B83E` | [FUN_14000B7BA.md](FUN_14000B7BA.md) |
| `0x14000B840` | `filt$0` | `0x14000B840-0x14000B854` | [FUN_14000B840.md](FUN_14000B840.md) |
| `0x14000B856` | `fin$1` | `0x14000B856-0x14000B877` | [FUN_14000B856.md](FUN_14000B856.md) |
| `0x14000B880` | `_IsNonwritableInCurrentImage$filt$0` | `0x14000B880-0x14000B89E` | [FUN_14000B880.md](FUN_14000B880.md) |
| `0x14000B8A0` | `_fcloseall$fin$0` | `0x14000B8A0-0x14000B8B7` | [FUN_14000B8A0.md](FUN_14000B8A0.md) |
| `0x14000B8B9` | `fin$0` | `0x14000B8B9-0x14000B8D2` | [FUN_14000B8B9.md](FUN_14000B8B9.md) |
| `0x14000B8D4` | `fin$0` | `0x14000B8D4-0x14000B8EF` | [FUN_14000B8D4.md](FUN_14000B8D4.md) |
| `0x14000B8F1` | `fin$0` | `0x14000B8F1-0x14000B907` | [FUN_14000B8F1.md](FUN_14000B8F1.md) |
| `0x14000B909` | `fin$0` | `0x14000B909-0x14000B921` | [FUN_14000B909.md](FUN_14000B909.md) |
| `0x14000B923` | `_write_internal$fin$0` | `0x14000B923-0x14000B938` | [FUN_14000B923.md](FUN_14000B923.md) |
| `0x14000B93A` | `fin$0` | `0x14000B93A-0x14000B952` | [FUN_14000B93A.md](FUN_14000B93A.md) |

## Sample link coverage

Call-relationship links to local functions omitted by the sample limit keep their expected `FUN_<address>.md` target and are marked as not exported in this sample.

## Analyzer configuration

- **Enabled analyzers:** `29`
- **Requested but unavailable:** `5`

### `ASCII Strings`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Strings Containing Existing Strings` | `BOOLEAN_TYPE` | `false` |
| `Create Strings Containing References` | `BOOLEAN_TYPE` | `false` |
| `Force Model Reload` | `BOOLEAN_TYPE` | `false` |
| `Minimum String Length` | `ENUM_TYPE` | `LEN_5` |
| `Model File` | `STRING_TYPE` | `StringModel.sng` |
| `Require Null Termination for String` | `BOOLEAN_TYPE` | `false` |
| `Search Only in Accessible Memory Blocks` | `BOOLEAN_TYPE` | `false` |
| `String Start Alignment` | `ENUM_TYPE` | `ALIGN_1` |
| `String end alignment` | `INT_TYPE` | `4` |

### `Aggressive Instruction Finder`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |

### `Apply Data Archives`

| Parameter | Type | Value |
| --- | --- | --- |
| `Archive Chooser` | `STRING_TYPE` | `[Auto-Detect]` |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |
| `GDT User File Archive Path` | `FILE_TYPE` | `None` |
| `User Project Archive Path` | `STRING_TYPE` | `None` |

### `Call Convention ID`

| Parameter | Type | Value |
| --- | --- | --- |
| `Analysis Decompiler Timeout (sec)` | `INT_TYPE` | `60` |

### `Call-Fixup Installer`

No additional parameters are exposed by this analyzer in the current Ghidra build.

### `Condense Filler Bytes`

| Parameter | Type | Value |
| --- | --- | --- |
| `Filler Value` | `STRING_TYPE` | `Auto` |
| `Minimum number of sequential bytes` | `INT_TYPE` | `1` |

### `Create Address Tables`

| Parameter | Type | Value |
| --- | --- | --- |
| `Allow Offcut References` | `BOOLEAN_TYPE` | `false` |
| `Auto Label Table` | `BOOLEAN_TYPE` | `false` |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |
| `Maxmimum Pointer Distance` | `LONG_TYPE` | `16777215` |
| `Minimum Pointer Address` | `LONG_TYPE` | `4132` |
| `Minimum Table Size` | `INT_TYPE` | `2` |
| `Pointer Alignment` | `INT_TYPE` | `1` |
| `Relocation Table Guide` | `BOOLEAN_TYPE` | `false` |
| `Table Alignment` | `INT_TYPE` | `4` |

### `Data Reference`

| Parameter | Type | Value |
| --- | --- | --- |
| `Address Table Alignment` | `INT_TYPE` | `1` |
| `Address Table Minimum Size` | `INT_TYPE` | `2` |
| `Align End of Strings` | `BOOLEAN_TYPE` | `false` |
| `Ascii String References` | `BOOLEAN_TYPE` | `false` |
| `Create Address Tables` | `BOOLEAN_TYPE` | `false` |
| `Minimum String Length` | `INT_TYPE` | `5` |
| `References to Pointers` | `BOOLEAN_TYPE` | `false` |
| `Relocation Table Guide` | `BOOLEAN_TYPE` | `false` |
| `Respect Execute Flag` | `BOOLEAN_TYPE` | `false` |
| `Subroutine References` | `BOOLEAN_TYPE` | `false` |
| `Switch Table References` | `BOOLEAN_TYPE` | `false` |
| `Unicode String References` | `BOOLEAN_TYPE` | `false` |

### `Decompiler Parameter ID`

| Parameter | Type | Value |
| --- | --- | --- |
| `Analysis Clear Level` | `ENUM_TYPE` | `ANALYSIS` |
| `Analysis Decompiler Timeout (sec)` | `INT_TYPE` | `60` |
| `Commit Data Types` | `BOOLEAN_TYPE` | `false` |
| `Commit Void Return Values` | `BOOLEAN_TYPE` | `false` |
| `Prototype Evaluation` | `STRING_TYPE` | `__fastcall` |

### `Decompiler Switch Analysis`

| Parameter | Type | Value |
| --- | --- | --- |
| `Analysis Decompiler Timeout (sec)` | `INT_TYPE` | `60` |

### `Demangler Microsoft`

| Parameter | Type | Value |
| --- | --- | --- |
| `msdApplyOptions` | `CUSTOM_TYPE` | `{<br>	interpretation: FUNCTION_IF_EXISTS,<br>	applyCallingConvention: true,<br>	applySignature: true,<br>	demangleOnlyKnownPatterns: true,<br>	doDisassembly: true<br>}` |
| `msdOutputOptions` | `CUSTOM_TYPE` | `ghidra.app.util.demangler.microsoft.options.MsdOutputOption@9e5b` |

### `Disassemble Entry Points`

| Parameter | Type | Value |
| --- | --- | --- |
| `Respect Execute Flag` | `BOOLEAN_TYPE` | `false` |

### `Embedded Media`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |

### `External Entry References`

No additional parameters are exposed by this analyzer in the current Ghidra build.

### `Function ID`

| Parameter | Type | Value |
| --- | --- | --- |
| `Always Apply FID Labels` | `BOOLEAN_TYPE` | `false` |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |
| `Instruction Count Threshold` | `FLOAT_TYPE` | `14.6` |
| `Multiple Match Threshold` | `FLOAT_TYPE` | `30.0` |

### `Function Start Search`

| Parameter | Type | Value |
| --- | --- | --- |
| `Bookmark Functions` | `BOOLEAN_TYPE` | `false` |
| `Search Data Blocks` | `BOOLEAN_TYPE` | `false` |

### `Non-Returning Functions - Discovered`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |
| `Function Non-return Threshold` | `INT_TYPE` | `3` |
| `Repair Flow Damage` | `BOOLEAN_TYPE` | `false` |

### `Non-Returning Functions - Known`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |

### `PDB MSDIA`

| Parameter | Type | Value |
| --- | --- | --- |
| `Search untrusted symbol servers` | `BOOLEAN_TYPE` | `false` |

### `PDB Universal`

| Parameter | Type | Value |
| --- | --- | --- |
| `Import Source Line Info` | `BOOLEAN_TYPE` | `false` |
| `Search untrusted symbol servers` | `BOOLEAN_TYPE` | `false` |

### `Reference`

| Parameter | Type | Value |
| --- | --- | --- |
| `Address Table Alignment` | `INT_TYPE` | `1` |
| `Address Table Minimum Size` | `INT_TYPE` | `2` |
| `Align End of Strings` | `BOOLEAN_TYPE` | `false` |
| `Ascii String References` | `BOOLEAN_TYPE` | `false` |
| `Create Address Tables` | `BOOLEAN_TYPE` | `false` |
| `Minimum String Length` | `INT_TYPE` | `5` |
| `References to Pointers` | `BOOLEAN_TYPE` | `false` |
| `Relocation Table Guide` | `BOOLEAN_TYPE` | `false` |
| `Respect Execute Flag` | `BOOLEAN_TYPE` | `false` |
| `Subroutine References` | `BOOLEAN_TYPE` | `false` |
| `Switch Table References` | `BOOLEAN_TYPE` | `false` |
| `Unicode String References` | `BOOLEAN_TYPE` | `false` |

### `Scalar Operand References`

| Parameter | Type | Value |
| --- | --- | --- |
| `Relocation Table Guide` | `BOOLEAN_TYPE` | `false` |

### `Shared Return Calls`

| Parameter | Type | Value |
| --- | --- | --- |
| `Allow Conditional Jumps` | `BOOLEAN_TYPE` | `false` |
| `Assume Contiguous Functions Only` | `BOOLEAN_TYPE` | `false` |

### `Stack`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Local Variables` | `BOOLEAN_TYPE` | `false` |
| `Create Param Variables` | `BOOLEAN_TYPE` | `false` |
| `Max Threads` | `INT_TYPE` | `2` |

### `Subroutine References`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Thunks Early` | `BOOLEAN_TYPE` | `false` |

### `Variadic Function Signature Override`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |

### `WindowsPE x86 Propagate External Parameters`

No additional parameters are exposed by this analyzer in the current Ghidra build.

### `WindowsResourceReference`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Analysis Bookmarks` | `BOOLEAN_TYPE` | `false` |

### `x86 Constant Reference Analyzer`

| Parameter | Type | Value |
| --- | --- | --- |
| `Create Data from pointer` | `BOOLEAN_TYPE` | `false` |
| `Function parameter/return Pointer analysis` | `BOOLEAN_TYPE` | `false` |
| `Max Threads` | `INT_TYPE` | `2` |
| `Min absolute reference` | `LONG_TYPE` | `4` |
| `Require pointer param data type` | `BOOLEAN_TYPE` | `false` |
| `Speculative reference max` | `LONG_TYPE` | `256` |
| `Speculative reference min` | `LONG_TYPE` | `1024` |
| `Stored Value Pointer analysis` | `BOOLEAN_TYPE` | `false` |
| `Trust values read from writable memory` | `BOOLEAN_TYPE` | `false` |

### Requested but unavailable

- `Constant Propagation`
- `Function Start Pre Search`
- `Function Start Search After Code`
- `Function Start Search After Data`
- `Function Start Search In Functions`
