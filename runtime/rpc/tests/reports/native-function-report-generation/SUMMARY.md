# Native function report generation

## Input and analysis

- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`
- Architecture: `x86-64`
- Image base: `0x140001000`
- Image end: `0x14001B138`
- Backend version: `recode-cpp23/1.0`
- Analysis status: `completed`
- Local functions in project: `356`
- Reports generated: `356`
- Function order: entry address ascending
- Explicit per-analyzer settings: `pdb-universal.pdbPath` uses the adjacent fixture PDB; other analyzer catalog defaults apply
- `pdb-msdia` was omitted because it requires machine-registered DIA COM and has dedicated tests.

## Selected analyzers

- `aggressive-instruction-finder` - Aggressive Instruction Finder
  - `minimumFunctions` default: `20`
- `apply-data-archives` - Apply Data Archives
  - `archivePaths` default: `""`
  - `applySourceLanguageArchives` default: `true`
- `ascii-strings` - ASCII Strings
  - `minimumLength` default: `5`
  - `alignment` default: `"1"`
  - `requireNullTermination` default: `true`
  - `searchAccessibleMemory` default: `true`
  - `allowMiddleReferences` default: `true`
  - `allowExistingSubstrings` default: `true`
  - `endAlignment` default: `4`
  - `forceModelReload` default: `false`
  - `modelFile` default: `"StringModel.sng"`
  - `createOneTime` default: `true`
- `call-convention-id` - Call Convention ID
  - `decompilerTimeoutMs` default: `30000`
- `call-fixup-installer` - Call-Fixup Installer
- `constant-propagation` - Constant Propagation
- `condense-filler-bytes` - Condense Filler Bytes
  - `minimumLength` default: `1`
  - `autoDetect` default: `true`
  - `fillerByte` default: `0`
- `create-address-tables` - Create Address Tables
  - `minimumEntries` default: `2`
  - `alignment` default: `4`
  - `autoLabel` default: `false`
  - `relocationGuide` default: `true`
  - `pointerAlignment` default: `1`
  - `minimumPointerAddress` default: `4132`
  - `maximumDistance` default: `16777215`
  - `allowOffcuts` default: `false`
- `data-reference` - Data Reference
- `decompiler-parameter-id` - Decompiler Parameter ID
  - `decompilerTimeoutMs` default: `30000`
- `decompiler-switch-analysis` - Decompiler Switch Analysis
  - `decompilerTimeoutMs` default: `30000`
- `demangler-microsoft` - Microsoft Demangler
  - `applyFunctionSignatures` default: `true`
  - `applyNamespaces` default: `true`
- `disassemble-entry-points` - Disassemble Entry Points
  - `respectExecuteFlag` default: `true`
  - `maximumInstructions` default: `100000`
- `embedded-media` - Embedded Media
- `external-entry-references` - External Entry References
- `function-id` - Function ID
  - `databasePaths` default: `""`
  - `minimumInstructions` default: `10`
  - `maximumMatches` default: `3`
- `function-start-search` - Function Start Search
  - `afterCode` default: `false`
  - `afterData` default: `false`
  - `patternRoot` default: `""`
- `non-returning-functions` - Non-Returning Functions
  - `knownFunctions` default: `true`
  - `discoveredFunctions` default: `true`
  - `callSiteThreshold` default: `3`
  - `noReturnNamesFile` default: `""`
- `pdb-universal` - PDB Universal
  - `pdbPath` default: `""`
  - `functionRvas` default: `""`
- `reference` - Reference
- `scalar-operand-references` - Scalar Operand References
- `shared-return-calls` - Shared Return Calls
  - `contiguousOnly` default: `true`
  - `allowConditionalJumps` default: `false`
- `stack` - Stack
  - `createParameters` default: `false`
- `subroutine-references` - Subroutine References
- `variadic-function-signature-override` - Variadic Function Signature Override
- `windows-pe-x86-propagate-external-parameters` - Windows PE x86 External Parameters
- `windows-resource-reference` - Windows Resource Reference
- `x86-constant-reference` - x86 Constant Reference

## Generated functions

| # | Name | Entry address | Original instructions | P-code operations | Report |
| ---: | --- | --- | ---: | ---: | --- |
| 1 | `filler_engine_a` | `0x140001000` | 4 | 16 | [`FUN_140001000.md`](FUN_140001000.md) |
| 2 | `filler_engine_b` | `0x140001020` | 4 | 16 | [`FUN_140001020.md`](FUN_140001020.md) |
| 3 | `filler_engine_c` | `0x140001040` | 4 | 16 | [`FUN_140001040.md`](FUN_140001040.md) |
| 4 | `filler_engine_d` | `0x140001060` | 4 | 16 | [`FUN_140001060.md`](FUN_140001060.md) |
| 5 | `demangle_fixture::Calculator::add` | `0x140001070` | 4 | 10 | [`FUN_140001070.md`](FUN_140001070.md) |
| 6 | `demangle_fixture::Calculator::scale` | `0x140001090` | 4 | 10 | [`FUN_140001090.md`](FUN_140001090.md) |
| 7 | `overload_fixture::combine` | `0x1400010B0` | 3 | 16 | [`FUN_1400010B0.md`](FUN_1400010B0.md) |
| 8 | `overload_fixture::combine` | `0x1400010C0` | 4 | 6 | [`FUN_1400010C0.md`](FUN_1400010C0.md) |
| 9 | `callback_add` | `0x1400010E0` | 2 | 6 | [`FUN_1400010E0.md`](FUN_1400010E0.md) |
| 10 | `callback_rotate` | `0x1400010F0` | 3 | 29 | [`FUN_1400010F0.md`](FUN_1400010F0.md) |
| 11 | `callback_mask` | `0x140001100` | 4 | 25 | [`FUN_140001100.md`](FUN_140001100.md) |
| 12 | `overloaded_sum` | `0x140001120` | 3 | 16 | [`FUN_140001120.md`](FUN_140001120.md) |
| 13 | `overloaded_sum_float` | `0x140001130` | 4 | 6 | [`FUN_140001130.md`](FUN_140001130.md) |
| 14 | `recursive_score` | `0x140001150` | 15 | 83 | [`FUN_140001150.md`](FUN_140001150.md) |
| 15 | `mutual_alpha` | `0x140001180` | 11 | 68 | [`FUN_140001180.md`](FUN_140001180.md) |
| 16 | `mutual_beta` | `0x1400011B0` | 11 | 69 | [`FUN_1400011B0.md`](FUN_1400011B0.md) |
| 17 | `switch_mode` | `0x1400011E0` | 25 | 67 | [`FUN_1400011E0.md`](FUN_1400011E0.md) |
| 18 | `sparse_mode` | `0x140001260` | 13 | 60 | [`FUN_140001260.md`](FUN_140001260.md) |
| 19 | `invoke_callback` | `0x140001290` | 6 | 20 | [`FUN_140001290.md`](FUN_140001290.md) |
| 20 | `update_entity` | `0x1400012B0` | 19 | 71 | [`FUN_1400012B0.md`](FUN_1400012B0.md) |
| 21 | `update_entity_pointer` | `0x140001300` | 6 | 27 | [`FUN_140001300.md`](FUN_140001300.md) |
| 22 | `snapshot_damage` | `0x140001320` | 8 | 35 | [`FUN_140001320.md`](FUN_140001320.md) |
| 23 | `engine_abort` | `0x140001340` | 5 | 14 | [`FUN_140001340.md`](FUN_140001340.md) |
| 24 | `abort_path_one` | `0x140001360` | 10 | 49 | [`FUN_140001360.md`](FUN_140001360.md) |
| 25 | `abort_path_two` | `0x140001390` | 10 | 50 | [`FUN_140001390.md`](FUN_140001390.md) |
| 26 | `abort_path_three` | `0x1400013C0` | 10 | 50 | [`FUN_1400013C0.md`](FUN_1400013C0.md) |
| 27 | `resource_lookup` | `0x1400013F0` | 27 | 104 | [`FUN_1400013F0.md`](FUN_1400013F0.md) |
| 28 | `system_calls` | `0x140001470` | 10 | 43 | [`FUN_140001470.md`](FUN_140001470.md) |
| 29 | `snapshot_kernel_api` | `0x1400014B0` | 9 | 54 | [`FUN_1400014B0.md`](FUN_1400014B0.md) |
| 30 | `snapshot_kernel_filetime` | `0x1400014D0` | 15 | 85 | [`FUN_1400014D0.md`](FUN_1400014D0.md) |
| 31 | `snapshot_kernel_heap_publish` | `0x140001500` | 16 | 74 | [`FUN_140001500.md`](FUN_140001500.md) |
| 32 | `snapshot_kernel_heap_graph_publish` | `0x140001550` | 27 | 116 | [`FUN_140001550.md`](FUN_140001550.md) |
| 33 | `snapshot_kernel_api_tail` | `0x1400015C0` | 1 | 1 | [`FUN_1400015C0.md`](FUN_1400015C0.md) |
| 34 | `snapshot_global_write_helper` | `0x1400015D0` | 6 | 35 | [`FUN_1400015D0.md`](FUN_1400015D0.md) |
| 35 | `snapshot_global_write_caller` | `0x1400015F0` | 5 | 34 | [`FUN_1400015F0.md`](FUN_1400015F0.md) |
| 36 | `snapshot_compare_ints` | `0x140001610` | 9 | 47 | [`FUN_140001610.md`](FUN_140001610.md) |
| 37 | `snapshot_static_qsort` | `0x140001630` | 49 | 227 | [`FUN_140001630.md`](FUN_140001630.md) |
| 38 | `snapshot_nested_leaf` | `0x1400016D0` | 27 | 157 | [`FUN_1400016D0.md`](FUN_1400016D0.md) |
| 39 | `snapshot_nested_control_flow` | `0x140001720` | 91 | 448 | [`FUN_140001720.md`](FUN_140001720.md) |
| 40 | `snapshot_pointer_retarget` | `0x140001840` | 17 | 77 | [`FUN_140001840.md`](FUN_140001840.md) |
| 41 | `shutdown_engine` | `0x140001890` | 3 | 15 | [`FUN_140001890.md`](FUN_140001890.md) |
| 42 | `engine_tick` | `0x1400018B0` | 148 | 528 | [`FUN_1400018B0.md`](FUN_1400018B0.md) |
| 43 | `update_packet_control_flags` | `0x140001B40` | 49 | 502 | [`FUN_140001B40.md`](FUN_140001B40.md) |
| 44 | `snapshot_eight_argument_callee` | `0x140001BD0` | 8 | 83 | [`FUN_140001BD0.md`](FUN_140001BD0.md) |
| 45 | `snapshot_eight_argument_caller` | `0x140001BF0` | 13 | 61 | [`FUN_140001BF0.md`](FUN_140001BF0.md) |
| 46 | `fixture_entry` | `0x140001C30` | 120 | 413 | [`FUN_140001C30.md`](FUN_140001C30.md) |
| 47 | `engine::Asset::Asset` | `0x140001E90` | 5 | 10 | [`FUN_140001E90.md`](FUN_140001E90.md) |
| 48 | `engine::Entity::Entity` | `0x140001EB0` | 6 | 13 | [`FUN_140001EB0.md`](FUN_140001EB0.md) |
| 49 | `engine::Ped::Ped` | `0x140001ED0` | 14 | 47 | [`FUN_140001ED0.md`](FUN_140001ED0.md) |
| 50 | `engine::Player::Player` | `0x140001F00` | 12 | 43 | [`FUN_140001F00.md`](FUN_140001F00.md) |
| 51 | `engine::ScriptAsset::ScriptAsset` | `0x140001F30` | 14 | 47 | [`FUN_140001F30.md`](FUN_140001F30.md) |
| 52 | `engine::TextureAsset::TextureAsset` | `0x140001F60` | 18 | 58 | [`FUN_140001F60.md`](FUN_140001F60.md) |
| 53 | `engine::Vehicle::Vehicle` | `0x140001FA0` | 14 | 47 | [`FUN_140001FA0.md`](FUN_140001FA0.md) |
| 54 | `engine::Asset::~Asset` | `0x140001FD0` | 3 | 6 | [`FUN_140001FD0.md`](FUN_140001FD0.md) |
| 55 | `engine::Entity::~Entity` | `0x140001FE0` | 3 | 6 | [`FUN_140001FE0.md`](FUN_140001FE0.md) |
| 56 | `engine::Ped::~Ped` | `0x140001FF0` | 4 | 7 | [`FUN_140001FF0.md`](FUN_140001FF0.md) |
| 57 | `engine::Player::~Player` | `0x140002010` | 4 | 7 | [`FUN_140002010.md`](FUN_140002010.md) |
| 58 | `engine::ScriptAsset::~ScriptAsset` | `0x140002030` | 1 | 1 | [`FUN_140002030.md`](FUN_140002030.md) |
| 59 | `engine::TextureAsset::~TextureAsset` | `0x140002040` | 1 | 1 | [`FUN_140002040.md`](FUN_140002040.md) |
| 60 | `engine::Vehicle::~Vehicle` | `0x140002050` | 4 | 7 | [`FUN_140002050.md`](FUN_140002050.md) |
| 61 | `engine::ScriptAsset::checksum` | `0x140002070` | 4 | 36 | [`FUN_140002070.md`](FUN_140002070.md) |
| 62 | `engine::Ped::damage` | `0x140002080` | 2 | 20 | [`FUN_140002080.md`](FUN_140002080.md) |
| 63 | `engine::Entity::kind` | `0x140002090` | 2 | 4 | [`FUN_140002090.md`](FUN_140002090.md) |
| 64 | `engine::Ped::kind` | `0x1400020A0` | 2 | 4 | [`FUN_1400020A0.md`](FUN_1400020A0.md) |
| 65 | `engine::Player::kind` | `0x1400020B0` | 2 | 4 | [`FUN_1400020B0.md`](FUN_1400020B0.md) |
| 66 | `engine::Vehicle::kind` | `0x1400020C0` | 2 | 4 | [`FUN_1400020C0.md`](FUN_1400020C0.md) |
| 67 | `engine::Vehicle::refuel` | `0x1400020D0` | 2 | 20 | [`FUN_1400020D0.md`](FUN_1400020D0.md) |
| 68 | `engine::Player::select_weapon` | `0x1400020E0` | 2 | 6 | [`FUN_1400020E0.md`](FUN_1400020E0.md) |
| 69 | `engine::Asset::size` | `0x1400020F0` | 2 | 7 | [`FUN_1400020F0.md`](FUN_1400020F0.md) |
| 70 | `engine::ScriptAsset::size` | `0x140002100` | 8 | 46 | [`FUN_140002100.md`](FUN_140002100.md) |
| 71 | `engine::TextureAsset::size` | `0x140002120` | 10 | 51 | [`FUN_140002120.md`](FUN_140002120.md) |
| 72 | `engine::Entity::update` | `0x140002140` | 7 | 44 | [`FUN_140002140.md`](FUN_140002140.md) |
| 73 | `engine::Ped::update` | `0x140002160` | 12 | 87 | [`FUN_140002160.md`](FUN_140002160.md) |
| 74 | `engine::Player::update` | `0x140002190` | 14 | 71 | [`FUN_140002190.md`](FUN_140002190.md) |
| 75 | `engine::Vehicle::update` | `0x1400021C0` | 14 | 92 | [`FUN_1400021C0.md`](FUN_1400021C0.md) |
| 76 | `qsort` | `0x140002200` | 263 | 1109 | [`FUN_140002200.md`](FUN_140002200.md) |
| 77 | `__crt_cached_ptd_host::get_raw_ptd` | `0x140002598` | 29 | 132 | [`FUN_140002598.md`](FUN_140002598.md) |
| 78 | `__crt_cached_ptd_host::get_raw_ptd_noexit` | `0x140002600` | 30 | 113 | [`FUN_140002600.md`](FUN_140002600.md) |
| 79 | `__crt_state_management::dual_state_global<void (__cdecl*)(wchar_t const *,wchar_t const *,wchar_t const *,unsigned int,unsigned __int64)>::value` | `0x14000266C` | 22 | 89 | [`FUN_14000266C.md`](FUN_14000266C.md) |
| 80 | `__acrt_call_reportfault` | `0x1400026B8` | 86 | 366 | [`FUN_1400026B8.md`](FUN_1400026B8.md) |
| 81 | `_invalid_parameter` | `0x140002828` | 39 | 181 | [`FUN_140002828.md`](FUN_140002828.md) |
| 82 | `_invalid_parameter_internal` | `0x1400028C4` | 49 | 174 | [`FUN_1400028C4.md`](FUN_1400028C4.md) |
| 83 | `_invalid_parameter_noinfo` | `0x14000297C` | 9 | 79 | [`FUN_14000297C.md`](FUN_14000297C.md) |
| 84 | `_invoke_watson` | `0x14000299C` | 16 | 51 | [`FUN_14000299C.md`](FUN_14000299C.md) |
| 85 | `__acrt_errno_from_os_error` | `0x1400029E4` | 60 | 243 | [`FUN_1400029E4.md`](FUN_1400029E4.md) |
| 86 | `__acrt_errno_map_os_error_ptd` | `0x140002AB4` | 11 | 44 | [`FUN_140002AB4.md`](FUN_140002AB4.md) |
| 87 | `__doserrno` | `0x140002AD8` | 9 | 48 | [`FUN_140002AD8.md`](FUN_140002AD8.md) |
| 88 | `_errno` | `0x140002AFC` | 9 | 48 | [`FUN_140002AFC.md`](FUN_140002AFC.md) |
| 89 | `_guard_check_icall` | `0x140002B20` | 6 | 26 | [`FUN_140002B20.md`](FUN_140002B20.md) |
| 90 | `abort` | `0x140002B38` | 20 | 66 | [`FUN_140002B38.md`](FUN_140002B38.md) |
| 91 | `__crt_seh_guarded_call<void>::operator()<<lambda_0ae27a3a962d80f24befdcbee591983d>,<lambda_8d0ee55de4b1038c4002e0adecdf1839> &,<lambda_dc504788e8f1664fe9b84e20bfb512f2> >` | `0x140002B90` | 19 | 74 | [`FUN_140002B90.md`](FUN_140002B90.md) |
| 92 | `__crt_seh_guarded_call<void>::operator()<<lambda_aa87e3671a710a21b5dc78c0bdf72e11>,<lambda_92619d2358a28f41a33ba319515a20b9> &,<lambda_6992ecaafeb10aed2b74cb1fae11a551> >` | `0x140002BD0` | 22 | 65 | [`FUN_140002BD0.md`](FUN_140002BD0.md) |
| 93 | `?construct_ptd_array@@YAXQEAU__acrt_ptd@@@Z` | `0x140002C18` | 48 | 143 | [`FUN_140002C18.md`](FUN_140002C18.md) |
| 94 | `internal_get_ptd_head_slow` | `0x140002CE8` | 51 | 204 | [`FUN_140002CE8.md`](FUN_140002CE8.md) |
| 95 | `?replace_current_thread_locale_nolock@@YAXQEAU__acrt_ptd@@QEAU__crt_locale_data@@@Z` | `0x140002DA0` | 27 | 112 | [`FUN_140002DA0.md`](FUN_140002DA0.md) |
| 96 | `__acrt_getptd` | `0x140002E08` | 7 | 37 | [`FUN_140002E08.md`](FUN_140002E08.md) |
| 97 | `__acrt_getptd_head` | `0x140002E24` | 19 | 90 | [`FUN_140002E24.md`](FUN_140002E24.md) |
| 98 | `__acrt_getptd_noexit` | `0x140002E68` | 43 | 163 | [`FUN_140002E68.md`](FUN_140002E68.md) |
| 99 | `__acrt_getptd_noexit_explicit` | `0x140002EF8` | 27 | 122 | [`FUN_140002EF8.md`](FUN_140002EF8.md) |
| 100 | `??$?RV<lambda_410d79af7f07d98d83a3f525b3859a53>@@AEAV<lambda_3e16ef9562a7dcce91392c22ab16ea36>@@V<lambda_38119f0e861e05405d8a144b9b982f0a>@@@?$__crt_seh_guarded_call@X@@QEAAX$$QEAV<lambda_410d79af7f07d98d83a3f525b3859a53>@@AEAV<lambda_3e16ef9562a7dcce91392c22ab16ea36>@@$$QEAV<lambda_38119f0e861e05405d8a144b9b982f0a>@@@Z` | `0x140002F60` | 30 | 102 | [`FUN_140002F60.md`](FUN_140002F60.md) |
| 101 | `__acrt_set_locale_changed` | `0x140002FD0` | 3 | 9 | [`FUN_140002FD0.md`](FUN_140002FD0.md) |
| 102 | `__acrt_uninitialize_locale` | `0x140002FDC` | 12 | 40 | [`FUN_140002FDC.md`](FUN_140002FDC.md) |
| 103 | `__crt_seh_guarded_call<void>::operator()<<lambda_d80eeec6fff315bfe5c115232f3240e3>,<lambda_6e4b09c48022b2350581041d5f6b0c4c> &,<lambda_2358e3775559c9db80273638284d5e45> >` | `0x14000300C` | 18 | 55 | [`FUN_14000300C.md`](FUN_14000300C.md) |
| 104 | `<lambda_6e4b09c48022b2350581041d5f6b0c4c>::operator()` | `0x140003044` | 48 | 218 | [`FUN_140003044.md`](FUN_140003044.md) |
| 105 | `common_exit` | `0x140003104` | 64 | 273 | [`FUN_140003104.md`](FUN_140003104.md) |
| 106 | `exit_or_terminate_process` | `0x1400031E8` | 13 | 46 | [`FUN_1400031E8.md`](FUN_1400031E8.md) |
| 107 | `try_cor_exit_process` | `0x140003218` | 26 | 115 | [`FUN_140003218.md`](FUN_140003218.md) |
| 108 | `_exit` | `0x14000327C` | 3 | 14 | [`FUN_14000327C.md`](FUN_14000327C.md) |
| 109 | `__crt_seh_guarded_call<void (__cdecl*)(int)>::operator()<<lambda_450d765d439847d4c735a33c368b5fc0>,<lambda_44731a7d0e6d81c3e6aa82d741081786> &,<lambda_601a2a7da3b7a96e9554ac7215c4b07c> >` | `0x140003288` | 21 | 97 | [`FUN_140003288.md`](FUN_140003288.md) |
| 110 | `__acrt_get_sigabrt_handler` | `0x1400032D0` | 12 | 40 | [`FUN_1400032D0.md`](FUN_1400032D0.md) |
| 111 | `raise` | `0x140003300` | 173 | 886 | [`FUN_140003300.md`](FUN_140003300.md) |
| 112 | `_calloc_base` | `0x140003560` | 36 | 155 | [`FUN_140003560.md`](FUN_140003560.md) |
| 113 | `_free_base` | `0x1400035E0` | 19 | 81 | [`FUN_1400035E0.md`](FUN_1400035E0.md) |
| 114 | `select_heap` | `0x140003630` | 2 | 4 | [`FUN_140003630.md`](FUN_140003630.md) |
| 115 | `__acrt_add_locale_ref` | `0x140003638` | 37 | 244 | [`FUN_140003638.md`](FUN_140003638.md) |
| 116 | `__acrt_free_locale` | `0x1400036C4` | 89 | 386 | [`FUN_1400036C4.md`](FUN_1400036C4.md) |
| 117 | `__acrt_locale_add_lc_time_reference` | `0x14000383C` | 11 | 58 | [`FUN_14000383C.md`](FUN_14000383C.md) |
| 118 | `__acrt_locale_free_lc_time_if_unreferenced` | `0x140003864` | 18 | 73 | [`FUN_140003864.md`](FUN_140003864.md) |
| 119 | `__acrt_locale_release_lc_time_reference` | `0x14000389C` | 11 | 67 | [`FUN_14000389C.md`](FUN_14000389C.md) |
| 120 | `__acrt_release_locale_ref` | `0x1400038C4` | 43 | 301 | [`FUN_1400038C4.md`](FUN_1400038C4.md) |
| 121 | `__acrt_update_thread_locale_data` | `0x14000396C` | 29 | 96 | [`FUN_14000396C.md`](FUN_14000396C.md) |
| 122 | `_updatetlocinfoEx_nolock` | `0x1400039DC` | 33 | 132 | [`FUN_1400039DC.md`](FUN_1400039DC.md) |
| 123 | `__acrt_lock` | `0x140003A44` | 5 | 9 | [`FUN_140003A44.md`](FUN_140003A44.md) |
| 124 | `__acrt_unlock` | `0x140003A60` | 5 | 9 | [`FUN_140003A60.md`](FUN_140003A60.md) |
| 125 | `try_get_function_slow` | `0x140003A7C` | 113 | 447 | [`FUN_140003A7C.md`](FUN_140003A7C.md) |
| 126 | `__acrt_AppPolicyGetProcessTerminationMethodInternal` | `0x140003C30` | 24 | 88 | [`FUN_140003C30.md`](FUN_140003C30.md) |
| 127 | `__acrt_FlsGetValue` | `0x140003C8C` | 1 | 1 | [`FUN_140003C8C.md`](FUN_140003C8C.md) |
| 128 | `__acrt_FlsGetValue2` | `0x140003C94` | 2 | 2 | [`FUN_140003C94.md`](FUN_140003C94.md) |
| 129 | `__acrt_FlsSetValue` | `0x140003CA0` | 1 | 1 | [`FUN_140003CA0.md`](FUN_140003CA0.md) |
| 130 | `__acrt_InitializeCriticalSectionEx` | `0x140003CA8` | 1 | 1 | [`FUN_140003CA8.md`](FUN_140003CA8.md) |
| 131 | `__acrt_LCMapStringEx` | `0x140003CB0` | 57 | 175 | [`FUN_140003CB0.md`](FUN_140003CB0.md) |
| 132 | `__acrt_LocaleNameToLCID` | `0x140003DA4` | 27 | 90 | [`FUN_140003DA4.md`](FUN_140003DA4.md) |
| 133 | `__crt_seh_guarded_call<void>::operator()<<lambda_efdfa57d1f175319df784efa44bb7b81>,<lambda_5f0a4c1567f8adc6734073e5d1e1b35c> &,<lambda_2e8a7d3640ea6ccb4c2413664c2db6fd> >` | `0x140003E08` | 122 | 518 | [`FUN_140003E08.md`](FUN_140003E08.md) |
| 134 | `??0_LocaleUpdate@@QEAA@QEAU__crt_locale_pointers@@@Z` | `0x140003FD8` | 41 | 145 | [`FUN_140003FD8.md`](FUN_140003FD8.md) |
| 135 | `?getSystemCP@@YAHH@Z` | `0x140004074` | 31 | 145 | [`FUN_140004074.md`](FUN_140004074.md) |
| 136 | `setSBCS` | `0x1400040F4` | 38 | 178 | [`FUN_1400040F4.md`](FUN_1400040F4.md) |
| 137 | `setSBUpLow` | `0x14000418C` | 132 | 635 | [`FUN_14000418C.md`](FUN_14000418C.md) |
| 138 | `setmbcp_internal` | `0x140004384` | 157 | 636 | [`FUN_140004384.md`](FUN_140004384.md) |
| 139 | `?update_thread_multibyte_data_internal@@YAPEAU__crt_multibyte_data@@QEAU__acrt_ptd@@QEAPEAU1@@Z` | `0x1400045F4` | 47 | 208 | [`FUN_1400045F4.md`](FUN_1400045F4.md) |
| 140 | `__acrt_initialize_multibyte` | `0x1400046AC` | 19 | 51 | [`FUN_1400046AC.md`](FUN_1400046AC.md) |
| 141 | `__acrt_update_thread_multibyte_data` | `0x14000470C` | 6 | 24 | [`FUN_14000470C.md`](FUN_14000470C.md) |
| 142 | `_setmbcp_nolock` | `0x140004728` | 197 | 918 | [`FUN_140004728.md`](FUN_140004728.md) |
| 143 | `__acrt_locale_free_monetary` | `0x1400049F0` | 60 | 260 | [`FUN_1400049F0.md`](FUN_1400049F0.md) |
| 144 | `__acrt_locale_free_numeric` | `0x140004AFC` | 28 | 123 | [`FUN_140004AFC.md`](FUN_140004AFC.md) |
| 145 | `free_crt_array_internal` | `0x140004B68` | 16 | 75 | [`FUN_140004B68.md`](FUN_140004B68.md) |
| 146 | `__acrt_locale_free_time` | `0x140004B9C` | 57 | 167 | [`FUN_140004B9C.md`](FUN_140004B9C.md) |
| 147 | `_malloc_base` | `0x140004CB0` | 29 | 126 | [`FUN_140004CB0.md`](FUN_140004CB0.md) |
| 148 | `wcsncmp` | `0x140004D10` | 20 | 108 | [`FUN_140004D10.md`](FUN_140004D10.md) |
| 149 | `__acrt_GetStringTypeA` | `0x140004D44` | 114 | 526 | [`FUN_140004D44.md`](FUN_140004D44.md) |
| 150 | `__acrt_MultiByteToWideChar` | `0x140004ED4` | 51 | 258 | [`FUN_140004ED4.md`](FUN_140004ED4.md) |
| 151 | `__acrt_update_locale_info` | `0x140004F64` | 14 | 62 | [`FUN_140004F64.md`](FUN_140004F64.md) |
| 152 | `__acrt_update_locale_info_explicit` | `0x140004F98` | 15 | 66 | [`FUN_140004F98.md`](FUN_140004F98.md) |
| 153 | `__acrt_update_multibyte_info` | `0x140004FD0` | 14 | 62 | [`FUN_140004FD0.md`](FUN_140004FD0.md) |
| 154 | `__acrt_update_multibyte_info_explicit` | `0x140005004` | 15 | 66 | [`FUN_140005004.md`](FUN_140005004.md) |
| 155 | `_guard_check_icall_nop` | `0x140005040` | 1 | 4 | [`FUN_140005040.md`](FUN_140005040.md) |
| 156 | `_initterm` | `0x140005050` | 18 | 83 | [`FUN_140005050.md`](FUN_140005050.md) |
| 157 | `__crt_seh_guarded_call<int>::operator()<<lambda_7777bce6b2f8c936911f934f8298dc43>,<lambda_f03950bc5685219e0bcd2087efbe011e> &,<lambda_3883c3dff614d5e0c5f61bb1ac94921c> >` | `0x140005088` | 19 | 59 | [`FUN_140005088.md`](FUN_140005088.md) |
| 158 | `<lambda_f03950bc5685219e0bcd2087efbe011e>::operator()` | `0x1400050C4` | 84 | 429 | [`FUN_1400050C4.md`](FUN_1400050C4.md) |
| 159 | `_execute_onexit_table` | `0x1400051DC` | 17 | 51 | [`FUN_1400051DC.md`](FUN_1400051DC.md) |
| 160 | `terminate` | `0x140005220` | 8 | 32 | [`FUN_140005220.md`](FUN_140005220.md) |
| 161 | `__acrt_app_verifier_enabled` | `0x140005240` | 6 | 64 | [`FUN_140005240.md`](FUN_140005240.md) |
| 162 | `__acrt_is_secure_process` | `0x14000525C` | 6 | 58 | [`FUN_14000525C.md`](FUN_14000525C.md) |
| 163 | `__acrt_get_process_end_policy` | `0x140005274` | 15 | 76 | [`FUN_140005274.md`](FUN_140005274.md) |
| 164 | `_callnewh` | `0x1400052B0` | 17 | 75 | [`FUN_1400052B0.md`](FUN_1400052B0.md) |
| 165 | `__acrt_initialize_new_handler` | `0x1400052F0` | 2 | 4 | [`FUN_1400052F0.md`](FUN_1400052F0.md) |
| 166 | `_query_new_handler` | `0x140005300` | 17 | 101 | [`FUN_140005300.md`](FUN_140005300.md) |
| 167 | `_set_new_handler` | `0x140005340` | 26 | 154 | [`FUN_140005340.md`](FUN_140005340.md) |
| 168 | `_set_new_handler` | `0x1400053A0` | 2 | 2 | [`FUN_1400053A0.md`](FUN_1400053A0.md) |
| 169 | `_query_new_mode` | `0x1400053B0` | 3 | 5 | [`FUN_1400053B0.md`](FUN_1400053B0.md) |
| 170 | `_set_new_mode` | `0x1400053C0` | 12 | 59 | [`FUN_1400053C0.md`](FUN_1400053C0.md) |
| 171 | `_get_heap_handle` | `0x1400053F0` | 2 | 4 | [`FUN_1400053F0.md`](FUN_1400053F0.md) |
| 172 | `__acrt_initialize_heap` | `0x140005400` | 7 | 37 | [`FUN_140005400.md`](FUN_140005400.md) |
| 173 | `__acrt_uninitialize_heap` | `0x140005430` | 3 | 13 | [`FUN_140005430.md`](FUN_140005430.md) |
| 174 | `__acrt_getheap` | `0x140005450` | 2 | 4 | [`FUN_140005450.md`](FUN_140005450.md) |
| 175 | `__acrt_DownlevelLocaleNameToLCID` | `0x140005458` | 50 | 227 | [`FUN_140005458.md`](FUN_140005458.md) |
| 176 | `__acrt_LCMapStringA_stat` | `0x140005500` | 228 | 966 | [`FUN_140005500.md`](FUN_140005500.md) |
| 177 | `__acrt_LCMapStringA` | `0x140005834` | 35 | 118 | [`FUN_140005834.md`](FUN_140005834.md) |
| 178 | `initialize_multibyte` | `0x1400058CC` | 6 | 36 | [`FUN_1400058CC.md`](FUN_1400058CC.md) |
| 179 | `__crt_cached_ptd_host::update_locale_slow` | `0x1400058E0` | 30 | 105 | [`FUN_1400058E0.md`](FUN_1400058E0.md) |
| 180 | `__ascii_wcsnicmp` | `0x140005960` | 31 | 136 | [`FUN_140005960.md`](FUN_140005960.md) |
| 181 | `_recalloc_base` | `0x1400059D0` | 46 | 196 | [`FUN_1400059D0.md`](FUN_1400059D0.md) |
| 182 | `_recalloc` | `0x140005A70` | 1 | 1 | [`FUN_140005A70.md`](FUN_140005A70.md) |
| 183 | `__strncnt` | `0x140005A80` | 9 | 59 | [`FUN_140005A80.md`](FUN_140005A80.md) |
| 184 | `__acrt_WideCharToMultiByte` | `0x140005A98` | 73 | 324 | [`FUN_140005A98.md`](FUN_140005A98.md) |
| 185 | `_msize_base` | `0x140005B80` | 14 | 71 | [`FUN_140005B80.md`](FUN_140005B80.md) |
| 186 | `_msize` | `0x140005BC0` | 1 | 1 | [`FUN_140005BC0.md`](FUN_140005BC0.md) |
| 187 | `_realloc_base` | `0x140005BD0` | 38 | 149 | [`FUN_140005BD0.md`](FUN_140005BD0.md) |
| 188 | `memset_repstos` | `0x140005C60` | 8 | 26 | [`FUN_140005C60.md`](FUN_140005C60.md) |
| 189 | `memset` | `0x140005C80` | 150 | 883 | [`FUN_140005C80.md`](FUN_140005C80.md) |
| 190 | `__DestructExceptionObject` | `0x140006008` | 33 | 169 | [`FUN_140006008.md`](FUN_140006008.md) |
| 191 | `_CallMemberFunction0` | `0x140006078` | 1 | 1 | [`FUN_140006078.md`](FUN_140006078.md) |
| 192 | `_IsExceptionObjectToBeDestroyed` | `0x14000607C` | 17 | 76 | [`FUN_14000607C.md`](FUN_14000607C.md) |
| 193 | `__AdjustPointer` | `0x1400060AC` | 11 | 60 | [`FUN_1400060AC.md`](FUN_1400060AC.md) |
| 194 | `__FrameUnwindFilter` | `0x1400060D0` | 28 | 138 | [`FUN_1400060D0.md`](FUN_1400060D0.md) |
| 195 | `__std_terminate` | `0x140006138` | 2 | 12 | [`FUN_140006138.md`](FUN_140006138.md) |
| 196 | `__C_specific_handler` | `0x140006144` | 144 | 670 | [`FUN_140006144.md`](FUN_140006144.md) |
| 197 | `_CallSETranslator<__FrameHandler3>` | `0x14000633C` | 22 | 86 | [`FUN_14000633C.md`](FUN_14000633C.md) |
| 198 | `__FrameHandler3::CatchTryBlock` | `0x140006390` | 31 | 142 | [`FUN_140006390.md`](FUN_140006390.md) |
| 199 | `__FrameHandler3::ExecutionInCatch` | `0x1400063F4` | 14 | 51 | [`FUN_1400063F4.md`](FUN_1400063F4.md) |
| 200 | `?FrameUnwindToEmptyState@__FrameHandler3@@SAXPEA_KPEAU_xDISPATCHER_CONTEXT@@PEBU_s_FuncInfo@@@Z` | `0x140006420` | 29 | 91 | [`FUN_140006420.md`](FUN_140006420.md) |
| 201 | `__FrameHandler3::GetEstablisherFrame` | `0x140006484` | 66 | 288 | [`FUN_140006484.md`](FUN_140006484.md) |
| 202 | `__FrameHandler3::GetRangeOfTrysToCheck` | `0x140006550` | 96 | 420 | [`FUN_140006550.md`](FUN_140006550.md) |
| 203 | `__FrameHandler3::UnwindNestedFrames` | `0x140006690` | 59 | 232 | [`FUN_140006690.md`](FUN_140006690.md) |
| 204 | `_CreateFrameInfo` | `0x140006794` | 18 | 75 | [`FUN_140006794.md`](FUN_140006794.md) |
| 205 | `_FindAndUnlinkFrame` | `0x1400067D0` | 25 | 103 | [`FUN_1400067D0.md`](FUN_1400067D0.md) |
| 206 | `_GetImageBase` | `0x140006824` | 5 | 27 | [`FUN_140006824.md`](FUN_140006824.md) |
| 207 | `_GetThrowImageBase` | `0x140006838` | 5 | 27 | [`FUN_140006838.md`](FUN_140006838.md) |
| 208 | `_SetImageBase` | `0x14000684C` | 8 | 35 | [`FUN_14000684C.md`](FUN_14000684C.md) |
| 209 | `_SetThrowImageBase` | `0x140006864` | 8 | 35 | [`FUN_140006864.md`](FUN_140006864.md) |
| 210 | `__CxxFrameHandler3` | `0x14000687C` | 36 | 123 | [`FUN_14000687C.md`](FUN_14000687C.md) |
| 211 | `memcmp` | `0x140006920` | 68 | 565 | [`FUN_140006920.md`](FUN_140006920.md) |
| 212 | `__C_specific_handler_noexcept` | `0x1400069E8` | 21 | 91 | [`FUN_1400069E8.md`](FUN_1400069E8.md) |
| 213 | `memcpy_repmovs` | `0x140006A50` | 9 | 37 | [`FUN_140006A50.md`](FUN_140006A50.md) |
| 214 | `memcpy` | `0x140006A70` | 303 | 1566 | [`FUN_140006A70.md`](FUN_140006A70.md) |
| 215 | `__vcrt_getptd` | `0x1400070E8` | 7 | 37 | [`FUN_1400070E8.md`](FUN_1400070E8.md) |
| 216 | `__vcrt_getptd_noexit` | `0x140007104` | 53 | 198 | [`FUN_140007104.md`](FUN_140007104.md) |
| 217 | `_NLG_Notify` | `0x1400071E0` | 5 | 11 | [`FUN_1400071E0.md`](FUN_1400071E0.md) |
| 218 | `__NLG_Dispatch2` | `0x140007200` | 1 | 3 | [`FUN_140007200.md`](FUN_140007200.md) |
| 219 | `__NLG_Return2` | `0x140007210` | 1 | 3 | [`FUN_140007210.md`](FUN_140007210.md) |
| 220 | `__except_validate_context_record` | `0x140007214` | 13 | 52 | [`FUN_140007214.md`](FUN_140007214.md) |
| 221 | `__FrameHandler3::GetCurrentState` | `0x14000724C` | 12 | 50 | [`FUN_14000724C.md`](FUN_14000724C.md) |
| 222 | `__FrameHandler3::GetUnwindTryBlock` | `0x140007274` | 12 | 48 | [`FUN_140007274.md`](FUN_140007274.md) |
| 223 | `__FrameHandler3::SetState` | `0x1400072A0` | 4 | 12 | [`FUN_1400072A0.md`](FUN_1400072A0.md) |
| 224 | `__FrameHandler3::SetUnwindTryBlock` | `0x1400072AC` | 17 | 72 | [`FUN_1400072AC.md`](FUN_1400072AC.md) |
| 225 | `__FrameHandler3::StateFromControlPc` | `0x1400072E8` | 2 | 3 | [`FUN_1400072E8.md`](FUN_1400072E8.md) |
| 226 | `__FrameHandler3::StateFromIp` | `0x1400072F0` | 33 | 165 | [`FUN_1400072F0.md`](FUN_1400072F0.md) |
| 227 | `BuildCatchObjectHelperInternal<__FrameHandler3>` | `0x140007358` | 145 | 609 | [`FUN_140007358.md`](FUN_140007358.md) |
| 228 | `BuildCatchObjectInternal<__FrameHandler3>` | `0x140007558` | 54 | 202 | [`FUN_140007558.md`](FUN_140007558.md) |
| 229 | `CatchIt<__FrameHandler3>` | `0x140007618` | 58 | 175 | [`FUN_140007618.md`](FUN_140007618.md) |
| 230 | `FindHandler<__FrameHandler3>` | `0x1400076EC` | 310 | 1423 | [`FUN_1400076EC.md`](FUN_1400076EC.md) |
| 231 | `FindHandlerForForeignException<__FrameHandler3>` | `0x140007BC4` | 143 | 660 | [`FUN_140007BC4.md`](FUN_140007BC4.md) |
| 232 | `TypeMatchHelper<__FrameHandler3>` | `0x140007DE0` | 99 | 430 | [`FUN_140007DE0.md`](FUN_140007DE0.md) |
| 233 | `__InternalCxxFrameHandler<__FrameHandler3>` | `0x140007F20` | 143 | 632 | [`FUN_140007F20.md`](FUN_140007F20.md) |
| 234 | `__InternalCxxFrameHandlerWrapper<__FrameHandler3>` | `0x140008158` | 1 | 1 | [`FUN_140008158.md`](FUN_140008158.md) |
| 235 | `std::bad_exception::bad_exception` | `0x140008160` | 17 | 50 | [`FUN_140008160.md`](FUN_140008160.md) |
| 236 | `std::bad_exception::bad_exception` | `0x14000819C` | 7 | 26 | [`FUN_14000819C.md`](FUN_14000819C.md) |
| 237 | `std::exception::exception` | `0x1400081BC` | 15 | 47 | [`FUN_1400081BC.md`](FUN_1400081BC.md) |
| 238 | `std::bad_exception::~bad_exception` | `0x1400081F0` | 4 | 13 | [`FUN_1400081F0.md`](FUN_1400081F0.md) |
| 239 | `std::bad_exception::`scalar deleting destructor'` | `0x140008204` | 19 | 68 | [`FUN_140008204.md`](FUN_140008204.md) |
| 240 | `std::exception::`scalar deleting destructor'` | `0x140008248` | 19 | 68 | [`FUN_140008248.md`](FUN_140008248.md) |
| 241 | `__FrameHandler3::CxxCallCatchBlock` | `0x14000828C` | 93 | 364 | [`FUN_14000828C.md`](FUN_14000828C.md) |
| 242 | `?ExFilterRethrow@@YAHPEAU_EXCEPTION_POINTERS@@PEAUEHExceptionRecord@@PEAH@Z` | `0x140008478` | 42 | 222 | [`FUN_140008478.md`](FUN_140008478.md) |
| 243 | `__FrameHandler3::FrameUnwindToState` | `0x140008500` | 104 | 414 | [`FUN_140008500.md`](FUN_140008500.md) |
| 244 | `?GetHandlerSearchState@__FrameHandler3@@SAHPEA_KPEAU_xDISPATCHER_CONTEXT@@PEBU_s_FuncInfo@@@Z` | `0x14000868C` | 44 | 109 | [`FUN_14000868C.md`](FUN_14000868C.md) |
| 245 | `IsInExceptionSpec` | `0x140008724` | 69 | 295 | [`FUN_140008724.md`](FUN_140008724.md) |
| 246 | `Is_bad_exception_allowed` | `0x140008814` | 41 | 212 | [`FUN_140008814.md`](FUN_140008814.md) |
| 247 | `_CallMemberFunction1` | `0x14000889C` | 3 | 3 | [`FUN_14000889C.md`](FUN_14000889C.md) |
| 248 | `_CallMemberFunction2` | `0x1400088A8` | 5 | 6 | [`FUN_1400088A8.md`](FUN_1400088A8.md) |
| 249 | `std::exception::what` | `0x1400088B8` | 4 | 23 | [`FUN_1400088B8.md`](FUN_1400088B8.md) |
| 250 | `try_get_function` | `0x1400088CC` | 88 | 369 | [`FUN_1400088CC.md`](FUN_1400088CC.md) |
| 251 | `__vcrt_FlsGetValue` | `0x140008A1C` | 17 | 61 | [`FUN_140008A1C.md`](FUN_140008A1C.md) |
| 252 | `__vcrt_FlsSetValue` | `0x140008A64` | 21 | 66 | [`FUN_140008A64.md`](FUN_140008A64.md) |
| 253 | `_CallSettingFrame` | `0x140008AD0` | 16 | 53 | [`FUN_140008AD0.md`](FUN_140008AD0.md) |
| 254 | `_CallSettingFrame_LookupContinuationIndex` | `0x140008B20` | 11 | 43 | [`FUN_140008B20.md`](FUN_140008B20.md) |
| 255 | `_CallSettingFrame_NotifyContinuationAddr` | `0x140008B50` | 9 | 36 | [`FUN_140008B50.md`](FUN_140008B50.md) |
| 256 | `_CallSettingFrameEncoded` | `0x140008B80` | 17 | 57 | [`FUN_140008B80.md`](FUN_140008B80.md) |
| 257 | `__std_exception_copy` | `0x140008BC8` | 41 | 157 | [`FUN_140008BC8.md`](FUN_140008BC8.md) |
| 258 | `__std_exception_destroy` | `0x140008C58` | 12 | 64 | [`FUN_140008C58.md`](FUN_140008C58.md) |
| 259 | `__std_type_info_compare` | `0x140008C80` | 16 | 109 | [`FUN_140008C80.md`](FUN_140008C80.md) |
| 260 | `_CxxThrowException` | `0x140008CA8` | 42 | 154 | [`FUN_140008CA8.md`](FUN_140008CA8.md) |
| 261 | `__report_gsfailure` | `0x140008D50` | 61 | 200 | [`FUN_140008D50.md`](FUN_140008D50.md) |
| 262 | `__GSHandlerCheck` | `0x140008EC4` | 8 | 30 | [`FUN_140008EC4.md`](FUN_140008EC4.md) |
| 263 | `__GSHandlerCheckCommon` | `0x140008EE4` | 28 | 135 | [`FUN_140008EE4.md`](FUN_140008EE4.md) |
| 264 | `__crt_debugger_hook` | `0x140008F40` | 2 | 12 | [`FUN_140008F40.md`](FUN_140008F40.md) |
| 265 | `__chkstk` | `0x140008F60` | 19 | 95 | [`FUN_140008F60.md`](FUN_140008F60.md) |
| 266 | `type_info::`scalar deleting destructor'` | `0x140008FB0` | 13 | 47 | [`FUN_140008FB0.md`](FUN_140008FB0.md) |
| 267 | `_FindPESection` | `0x140008FE0` | 23 | 141 | [`FUN_140008FE0.md`](FUN_140008FE0.md) |
| 268 | `_IsNonwritableInCurrentImage` | `0x140009030` | 24 | 133 | [`FUN_140009030.md`](FUN_140009030.md) |
| 269 | `_ValidateImageBase` | `0x140009080` | 14 | 79 | [`FUN_140009080.md`](FUN_140009080.md) |
| 270 | `operator delete` | `0x1400090AC` | 1 | 1 | [`FUN_1400090AC.md`](FUN_1400090AC.md) |
| 271 | `operator delete` | `0x1400090B4` | 1 | 1 | [`FUN_1400090B4.md`](FUN_1400090B4.md) |
| 272 | `calloc` | `0x1400090C0` | 1 | 1 | [`FUN_1400090C0.md`](FUN_1400090C0.md) |
| 273 | `free` | `0x1400090D0` | 1 | 1 | [`FUN_1400090D0.md`](FUN_1400090D0.md) |
| 274 | `malloc` | `0x1400090E0` | 1 | 1 | [`FUN_1400090E0.md`](FUN_1400090E0.md) |
| 275 | `strcpy_s` | `0x1400090F0` | 36 | 161 | [`FUN_1400090F0.md`](FUN_1400090F0.md) |
| 276 | `_mbtowc_internal` | `0x140009170` | 103 | 408 | [`FUN_140009170.md`](FUN_140009170.md) |
| 277 | `__crt_mbstring::__mblen_utf8` | `0x1400092E8` | 24 | 117 | [`FUN_1400092E8.md`](FUN_1400092E8.md) |
| 278 | `__crt_mbstring::__mbrtoc32_utf8` | `0x140009320` | 130 | 674 | [`FUN_140009320.md`](FUN_140009320.md) |
| 279 | `__crt_mbstring::__mbrtowc_utf8` | `0x1400094E0` | 20 | 97 | [`FUN_1400094E0.md`](FUN_1400094E0.md) |
| 280 | `__crt_mbstring::__mbsrtowcs_utf8` | `0x140009528` | 123 | 589 | [`FUN_140009528.md`](FUN_140009528.md) |
| 281 | `_fileno` | `0x1400096E0` | 12 | 55 | [`FUN_1400096E0.md`](FUN_1400096E0.md) |
| 282 | `__acrt_initialize_stdio` | `0x140009708` | 72 | 337 | [`FUN_140009708.md`](FUN_140009708.md) |
| 283 | `__acrt_uninitialize_stdio` | `0x140009828` | 21 | 104 | [`FUN_140009828.md`](FUN_140009828.md) |
| 284 | `_lock_file` | `0x140009884` | 2 | 10 | [`FUN_140009884.md`](FUN_140009884.md) |
| 285 | `_unlock_file` | `0x140009890` | 2 | 10 | [`FUN_140009890.md`](FUN_140009890.md) |
| 286 | `__crt_mbstring::reset_and_return` | `0x14000989C` | 3 | 18 | [`FUN_14000989C.md`](FUN_14000989C.md) |
| 287 | `__crt_mbstring::return_illegal_sequence` | `0x1400098A4` | 5 | 32 | [`FUN_1400098A4.md`](FUN_1400098A4.md) |
| 288 | `_fcloseall` | `0x1400098B8` | 46 | 237 | [`FUN_1400098B8.md`](FUN_1400098B8.md) |
| 289 | `__crt_seh_guarded_call<void>::operator()<<lambda_842d9ff0dc9ef11c61343bbaebe7f885>,<lambda_c5860995281e5c4ce005b3de8f5874ee> &,<lambda_d90129c13df834fdcbf8d2b88dafcf2d> >` | `0x14000996C` | 56 | 275 | [`FUN_14000996C.md`](FUN_14000996C.md) |
| 290 | `__crt_seh_guarded_call<void>::operator()<<lambda_886d6c58226a84441f68b9f2b8217b83>,<lambda_ab61a845afdef5b7c387490eaf3616ee> &,<lambda_f7f22ab5edc0698d5f6905b0d3f44752> >` | `0x140009A08` | 64 | 264 | [`FUN_140009A08.md`](FUN_140009A08.md) |
| 291 | `?common_flush_all@@YAH_N@Z` | `0x140009AEC` | 26 | 119 | [`FUN_140009AEC.md`](FUN_140009AEC.md) |
| 292 | `__acrt_stdio_flush_nolock` | `0x140009B4C` | 47 | 268 | [`FUN_140009B4C.md`](FUN_140009B4C.md) |
| 293 | `_fflush_nolock` | `0x140009BD8` | 62 | 315 | [`FUN_140009BD8.md`](FUN_140009BD8.md) |
| 294 | `_flushall` | `0x140009CAC` | 2 | 2 | [`FUN_140009CAC.md`](FUN_140009CAC.md) |
| 295 | `__acrt_stdio_free_buffer_nolock` | `0x140009CB4` | 23 | 182 | [`FUN_140009CB4.md`](FUN_140009CB4.md) |
| 296 | `_isatty` | `0x140009CF8` | 26 | 157 | [`FUN_140009CF8.md`](FUN_140009CF8.md) |
| 297 | `__acrt_lowio_lock_fh` | `0x140009D58` | 9 | 64 | [`FUN_140009D58.md`](FUN_140009D58.md) |
| 298 | `__acrt_lowio_unlock_fh` | `0x140009D80` | 9 | 64 | [`FUN_140009D80.md`](FUN_140009D80.md) |
| 299 | `_free_osfhnd` | `0x140009DA8` | 52 | 290 | [`FUN_140009DA8.md`](FUN_140009DA8.md) |
| 300 | `_get_osfhandle` | `0x140009E64` | 31 | 193 | [`FUN_140009E64.md`](FUN_140009E64.md) |
| 301 | `_fclose_internal` | `0x140009EE0` | 39 | 195 | [`FUN_140009EE0.md`](FUN_140009EE0.md) |
| 302 | `_fclose_nolock_internal` | `0x140009F5C` | 51 | 266 | [`FUN_140009F5C.md`](FUN_140009F5C.md) |
| 303 | `fclose` | `0x14000A004` | 40 | 182 | [`FUN_14000A004.md`](FUN_14000A004.md) |
| 304 | `__crt_seh_guarded_call<int>::operator()<<lambda_a37b2b86f63e897a80ea819b0eb08c01>,<lambda_38ce7e780aa69e748d6df282ebc68efe> &,<lambda_99fb1378e971ab6e7edea83e3a7a83a2> >` | `0x14000A09C` | 40 | 186 | [`FUN_14000A09C.md`](FUN_14000A09C.md) |
| 305 | `_commit` | `0x14000A128` | 37 | 180 | [`FUN_14000A128.md`](FUN_14000A128.md) |
| 306 | `write_double_translated_ansi_nolock` | `0x14000A1BC` | 304 | 1400 | [`FUN_14000A1BC.md`](FUN_14000A1BC.md) |
| 307 | `write_text_ansi_nolock` | `0x14000A650` | 75 | 382 | [`FUN_14000A650.md`](FUN_14000A650.md) |
| 308 | `write_text_utf16le_nolock` | `0x14000A758` | 77 | 408 | [`FUN_14000A758.md`](FUN_14000A758.md) |
| 309 | `write_text_utf8_nolock` | `0x14000A874` | 100 | 511 | [`FUN_14000A874.md`](FUN_14000A874.md) |
| 310 | `_write_internal` | `0x14000A9E8` | 79 | 404 | [`FUN_14000A9E8.md`](FUN_14000A9E8.md) |
| 311 | `_write_nolock` | `0x14000AB08` | 229 | 1121 | [`FUN_14000AB08.md`](FUN_14000AB08.md) |
| 312 | `common_lseek_nolock<__int64>` | `0x14000AE38` | 47 | 222 | [`FUN_14000AE38.md`](FUN_14000AE38.md) |
| 313 | `_lseeki64_nolock_internal` | `0x14000AEE8` | 1 | 1 | [`FUN_14000AEE8.md`](FUN_14000AEE8.md) |
| 314 | `_query_app_type` | `0x14000AEF0` | 2 | 5 | [`FUN_14000AEF0.md`](FUN_14000AEF0.md) |
| 315 | `__acrt_initialize_fma3` | `0x14000AF00` | 50 | 522 | [`FUN_14000AF00.md`](FUN_14000AF00.md) |
| 316 | `__crt_seh_guarded_call<int>::operator()<<lambda_ad8af0d99a0adf03d037d7dffe354bb5>,<lambda_c9ba49e555ba839a7b07aa3fbecb7617> &,<lambda_2f1ebd5d68526518146ae959c9e734c8> >` | `0x14000AFB4` | 34 | 156 | [`FUN_14000AFB4.md`](FUN_14000AFB4.md) |
| 317 | `_close_internal` | `0x14000B02C` | 48 | 243 | [`FUN_14000B02C.md`](FUN_14000B02C.md) |
| 318 | `_close_nolock_internal` | `0x14000B0F0` | 59 | 274 | [`FUN_14000B0F0.md`](FUN_14000B0F0.md) |
| 319 | `__acrt_stdio_free_stream` | `0x14000B1C0` | 9 | 50 | [`FUN_14000B1C0.md`](FUN_14000B1C0.md) |
| 320 | `_putwch_nolock` | `0x14000B1DC` | 17 | 76 | [`FUN_14000B1DC.md`](FUN_14000B1DC.md) |
| 321 | `__dcrt_lowio_ensure_console_output_initialized` | `0x14000B21C` | 21 | 94 | [`FUN_14000B21C.md`](FUN_14000B21C.md) |
| 322 | `__dcrt_terminate_console_output` | `0x14000B270` | 7 | 39 | [`FUN_14000B270.md`](FUN_14000B270.md) |
| 323 | `__dcrt_write_console` | `0x14000B28C` | 48 | 201 | [`FUN_14000B28C.md`](FUN_14000B28C.md) |
| 324 | `__GSHandlerCheck_EH` | `0x14000B34C` | 37 | 145 | [`FUN_14000B34C.md`](FUN_14000B34C.md) |
| 325 | `_guard_dispatch_icall` | `0x14000B3E0` | 1 | 1 | [`FUN_14000B3E0.md`](FUN_14000B3E0.md) |
| 326 | `_guard_dispatch_icall_nop` | `0x14000B400` | 1 | 1 | [`FUN_14000B400.md`](FUN_14000B400.md) |
| 327 | `_guard_xfg_dispatch_icall_nop` | `0x14000B420` | 1 | 1 | [`FUN_14000B420.md`](FUN_14000B420.md) |
| 328 | `__security_check_cookie` | `0x14000B440` | 8 | 73 | [`FUN_14000B440.md`](FUN_14000B440.md) |
| 329 | `strncmp` | `0x14000B470` | 37 | 213 | [`FUN_14000B470.md`](FUN_14000B470.md) |
| 330 | ``__crt_seh_guarded_call<void>::operator()<<lambda_0ae27a3a962d80f24befdcbee591983d>,<lambda_8d0ee55de4b1038c4002e0adecdf1839> &,<lambda_dc504788e8f1664fe9b84e20bfb512f2> >'::`1'::fin$0` | `0x14000B4F0` | 8 | 33 | [`FUN_14000B4F0.md`](FUN_14000B4F0.md) |
| 331 | ``__crt_seh_guarded_call<void>::operator()<<lambda_aa87e3671a710a21b5dc78c0bdf72e11>,<lambda_92619d2358a28f41a33ba319515a20b9> &,<lambda_6992ecaafeb10aed2b74cb1fae11a551> >'::`1'::fin$0` | `0x14000B50A` | 8 | 33 | [`FUN_14000B50A.md`](FUN_14000B50A.md) |
| 332 | ``__crt_seh_guarded_call<void>::operator()<<lambda_410d79af7f07d98d83a3f525b3859a53>,<lambda_3e16ef9562a7dcce91392c22ab16ea36> &,<lambda_38119f0e861e05405d8a144b9b982f0a> >'::`1'::fin$0` | `0x14000B524` | 8 | 33 | [`FUN_14000B524.md`](FUN_14000B524.md) |
| 333 | ``__crt_seh_guarded_call<void>::operator()<<lambda_d80eeec6fff315bfe5c115232f3240e3>,<lambda_6e4b09c48022b2350581041d5f6b0c4c> &,<lambda_2358e3775559c9db80273638284d5e45> >'::`1'::fin$0` | `0x14000B53E` | 8 | 33 | [`FUN_14000B53E.md`](FUN_14000B53E.md) |
| 334 | ``<lambda_6e4b09c48022b2350581041d5f6b0c4c>::operator()'::`1'::filt$0` | `0x14000B558` | 15 | 68 | [`FUN_14000B558.md`](FUN_14000B558.md) |
| 335 | ``__crt_seh_guarded_call<void (__cdecl*)(int)>::operator()<<lambda_450d765d439847d4c735a33c368b5fc0>,<lambda_44731a7d0e6d81c3e6aa82d741081786> &,<lambda_601a2a7da3b7a96e9554ac7215c4b07c> >'::`1'::fin$0` | `0x14000B585` | 8 | 33 | [`FUN_14000B585.md`](FUN_14000B585.md) |
| 336 | `raise$fin$0` | `0x14000B59F` | 11 | 46 | [`FUN_14000B59F.md`](FUN_14000B59F.md) |
| 337 | `__acrt_update_thread_locale_data$fin$0` | `0x14000B5C0` | 7 | 28 | [`FUN_14000B5C0.md`](FUN_14000B5C0.md) |
| 338 | ``__crt_seh_guarded_call<void>::operator()<<lambda_efdfa57d1f175319df784efa44bb7b81>,<lambda_5f0a4c1567f8adc6734073e5d1e1b35c> &,<lambda_2e8a7d3640ea6ccb4c2413664c2db6fd> >'::`1'::fin$0` | `0x14000B5D9` | 8 | 33 | [`FUN_14000B5D9.md`](FUN_14000B5D9.md) |
| 339 | ``update_thread_multibyte_data_internal'::`1'::fin$0` | `0x14000B5F3` | 7 | 28 | [`FUN_14000B5F3.md`](FUN_14000B5F3.md) |
| 340 | ``__crt_seh_guarded_call<int>::operator()<<lambda_7777bce6b2f8c936911f934f8298dc43>,<lambda_f03950bc5685219e0bcd2087efbe011e> &,<lambda_3883c3dff614d5e0c5f61bb1ac94921c> >'::`1'::fin$0` | `0x14000B60C` | 8 | 33 | [`FUN_14000B60C.md`](FUN_14000B60C.md) |
| 341 | `_query_new_handler$fin$0` | `0x14000B630` | 7 | 37 | [`FUN_14000B630.md`](FUN_14000B630.md) |
| 342 | `_set_new_handler$fin$0` | `0x14000B646` | 7 | 37 | [`FUN_14000B646.md`](FUN_14000B646.md) |
| 343 | `__DestructExceptionObject$filt$0` | `0x14000B65C` | 40 | 176 | [`FUN_14000B65C.md`](FUN_14000B65C.md) |
| 344 | ``_CallSETranslator<__FrameHandler3>'::`1'::filt$0` | `0x14000B6F2` | 39 | 160 | [`FUN_14000B6F2.md`](FUN_14000B6F2.md) |
| 345 | ``__FrameHandler3::CxxCallCatchBlock'::`1'::filt$0` | `0x14000B795` | 11 | 40 | [`FUN_14000B795.md`](FUN_14000B795.md) |
| 346 | ``__FrameHandler3::CxxCallCatchBlock'::`1'::fin$1` | `0x14000B7BA` | 37 | 165 | [`FUN_14000B7BA.md`](FUN_14000B7BA.md) |
| 347 | ``__FrameHandler3::FrameUnwindToState'::`1'::filt$0` | `0x14000B840` | 8 | 32 | [`FUN_14000B840.md`](FUN_14000B840.md) |
| 348 | ``__FrameHandler3::FrameUnwindToState'::`1'::fin$1` | `0x14000B856` | 11 | 65 | [`FUN_14000B856.md`](FUN_14000B856.md) |
| 349 | `_IsNonwritableInCurrentImage$filt$0` | `0x14000B880` | 11 | 55 | [`FUN_14000B880.md`](FUN_14000B880.md) |
| 350 | `_fcloseall$fin$0` | `0x14000B8A0` | 7 | 28 | [`FUN_14000B8A0.md`](FUN_14000B8A0.md) |
| 351 | ``__crt_seh_guarded_call<void>::operator()<<lambda_842d9ff0dc9ef11c61343bbaebe7f885>,<lambda_c5860995281e5c4ce005b3de8f5874ee> &,<lambda_d90129c13df834fdcbf8d2b88dafcf2d> >'::`1'::fin$0` | `0x14000B8B9` | 8 | 32 | [`FUN_14000B8B9.md`](FUN_14000B8B9.md) |
| 352 | ``__crt_seh_guarded_call<void>::operator()<<lambda_886d6c58226a84441f68b9f2b8217b83>,<lambda_ab61a845afdef5b7c387490eaf3616ee> &,<lambda_f7f22ab5edc0698d5f6905b0d3f44752> >'::`1'::fin$0` | `0x14000B8D4` | 8 | 33 | [`FUN_14000B8D4.md`](FUN_14000B8D4.md) |
| 353 | ``_fclose_internal'::`1'::fin$0` | `0x14000B8F1` | 7 | 30 | [`FUN_14000B8F1.md`](FUN_14000B8F1.md) |
| 354 | ``__crt_seh_guarded_call<int>::operator()<<lambda_a37b2b86f63e897a80ea819b0eb08c01>,<lambda_38ce7e780aa69e748d6df282ebc68efe> &,<lambda_99fb1378e971ab6e7edea83e3a7a83a2> >'::`1'::fin$0` | `0x14000B909` | 8 | 33 | [`FUN_14000B909.md`](FUN_14000B909.md) |
| 355 | `_write_internal$fin$0` | `0x14000B923` | 7 | 31 | [`FUN_14000B923.md`](FUN_14000B923.md) |
| 356 | ``__crt_seh_guarded_call<int>::operator()<<lambda_ad8af0d99a0adf03d037d7dffe354bb5>,<lambda_c9ba49e555ba839a7b07aa3fbecb7617> &,<lambda_2f1ebd5d68526518146ae959c9e734c8> >'::`1'::fin$0` | `0x14000B93A` | 8 | 33 | [`FUN_14000B93A.md`](FUN_14000B93A.md) |

- Original instructions across these reports: `11091`
- P-code operations across these reports: `50351`
- Call-relationship links to functions outside this generated report set are marked as not included.
- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.
- The function Markdown is generated by the native backend and is intended for direct comparison with the corresponding PyGhidra oracle files.
