# Native function report generation

## Input and analysis

- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`
- Architecture: `x86-64`
- Image base: `0x140001000`
- Image end: `0x140017AC0`
- Backend version: `recode-cpp23/1.0`
- Analysis status: `completed`
- Local functions in project: `340`
- Reports generated: `340`
- Function order: entry address ascending
- Explicit per-analyzer settings: none; analyzer catalog defaults apply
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
| 5 | `add` | `0x140001070` | 4 | 10 | [`FUN_140001070.md`](FUN_140001070.md) |
| 6 | `scale` | `0x140001090` | 4 | 10 | [`FUN_140001090.md`](FUN_140001090.md) |
| 7 | `combine` | `0x1400010B0` | 3 | 16 | [`FUN_1400010B0.md`](FUN_1400010B0.md) |
| 8 | `combine` | `0x1400010C0` | 4 | 6 | [`FUN_1400010C0.md`](FUN_1400010C0.md) |
| 9 | `callback_add` | `0x1400010E0` | 2 | 6 | [`FUN_1400010E0.md`](FUN_1400010E0.md) |
| 10 | `callback_rotate` | `0x1400010F0` | 3 | 29 | [`FUN_1400010F0.md`](FUN_1400010F0.md) |
| 11 | `callback_mask` | `0x140001100` | 4 | 25 | [`FUN_140001100.md`](FUN_140001100.md) |
| 12 | `overloaded_sum` | `0x140001120` | 3 | 16 | [`FUN_140001120.md`](FUN_140001120.md) |
| 13 | `overloaded_sum_float` | `0x140001130` | 4 | 6 | [`FUN_140001130.md`](FUN_140001130.md) |
| 14 | `FUN_140001150` | `0x140001150` | 15 | 83 | [`FUN_140001150.md`](FUN_140001150.md) |
| 15 | `FUN_140001180` | `0x140001180` | 11 | 68 | [`FUN_140001180.md`](FUN_140001180.md) |
| 16 | `FUN_1400011B0` | `0x1400011B0` | 11 | 69 | [`FUN_1400011B0.md`](FUN_1400011B0.md) |
| 17 | `switch_mode` | `0x1400011E0` | 9 | 35 | [`FUN_1400011E0.md`](FUN_1400011E0.md) |
| 18 | `sparse_mode` | `0x140001260` | 13 | 60 | [`FUN_140001260.md`](FUN_140001260.md) |
| 19 | `invoke_callback` | `0x140001290` | 6 | 20 | [`FUN_140001290.md`](FUN_140001290.md) |
| 20 | `FUN_1400012B0` | `0x1400012B0` | 19 | 71 | [`FUN_1400012B0.md`](FUN_1400012B0.md) |
| 21 | `update_entity_pointer` | `0x140001300` | 6 | 27 | [`FUN_140001300.md`](FUN_140001300.md) |
| 22 | `snapshot_damage` | `0x140001320` | 8 | 35 | [`FUN_140001320.md`](FUN_140001320.md) |
| 23 | `FUN_140001340` | `0x140001340` | 5 | 14 | [`FUN_140001340.md`](FUN_140001340.md) |
| 24 | `FUN_140001360` | `0x140001360` | 10 | 49 | [`FUN_140001360.md`](FUN_140001360.md) |
| 25 | `FUN_140001390` | `0x140001390` | 10 | 50 | [`FUN_140001390.md`](FUN_140001390.md) |
| 26 | `FUN_1400013C0` | `0x1400013C0` | 10 | 50 | [`FUN_1400013C0.md`](FUN_1400013C0.md) |
| 27 | `FUN_1400013F0` | `0x1400013F0` | 27 | 104 | [`FUN_1400013F0.md`](FUN_1400013F0.md) |
| 28 | `FUN_140001470` | `0x140001470` | 10 | 43 | [`FUN_140001470.md`](FUN_140001470.md) |
| 29 | `FUN_1400014B0` | `0x1400014B0` | 9 | 54 | [`FUN_1400014B0.md`](FUN_1400014B0.md) |
| 30 | `FUN_1400014D0` | `0x1400014D0` | 15 | 85 | [`FUN_1400014D0.md`](FUN_1400014D0.md) |
| 31 | `FUN_140001500` | `0x140001500` | 16 | 74 | [`FUN_140001500.md`](FUN_140001500.md) |
| 32 | `FUN_140001550` | `0x140001550` | 27 | 116 | [`FUN_140001550.md`](FUN_140001550.md) |
| 33 | `snapshot_kernel_api_tail` | `0x1400015C0` | 1 | 1 | [`FUN_1400015C0.md`](FUN_1400015C0.md) |
| 34 | `snapshot_global_write_helper` | `0x1400015D0` | 6 | 35 | [`FUN_1400015D0.md`](FUN_1400015D0.md) |
| 35 | `FUN_1400015F0` | `0x1400015F0` | 5 | 34 | [`FUN_1400015F0.md`](FUN_1400015F0.md) |
| 36 | `snapshot_compare_ints` | `0x140001610` | 9 | 47 | [`FUN_140001610.md`](FUN_140001610.md) |
| 37 | `FUN_140001630` | `0x140001630` | 49 | 227 | [`FUN_140001630.md`](FUN_140001630.md) |
| 38 | `snapshot_nested_leaf` | `0x1400016D0` | 27 | 157 | [`FUN_1400016D0.md`](FUN_1400016D0.md) |
| 39 | `FUN_140001720` | `0x140001720` | 91 | 448 | [`FUN_140001720.md`](FUN_140001720.md) |
| 40 | `snapshot_pointer_retarget` | `0x140001840` | 17 | 77 | [`FUN_140001840.md`](FUN_140001840.md) |
| 41 | `FUN_140001890` | `0x140001890` | 3 | 15 | [`FUN_140001890.md`](FUN_140001890.md) |
| 42 | `FUN_1400018B0` | `0x1400018B0` | 148 | 528 | [`FUN_1400018B0.md`](FUN_1400018B0.md) |
| 43 | `update_packet_control_flags` | `0x140001B40` | 49 | 502 | [`FUN_140001B40.md`](FUN_140001B40.md) |
| 44 | `snapshot_eight_argument_callee` | `0x140001BD0` | 8 | 83 | [`FUN_140001BD0.md`](FUN_140001BD0.md) |
| 45 | `FUN_140001BF0` | `0x140001BF0` | 13 | 61 | [`FUN_140001BF0.md`](FUN_140001BF0.md) |
| 46 | `FUN_140001C30` | `0x140001C30` | 120 | 413 | [`FUN_140001C30.md`](FUN_140001C30.md) |
| 47 | `FUN_140001E90` | `0x140001E90` | 5 | 10 | [`FUN_140001E90.md`](FUN_140001E90.md) |
| 48 | `FUN_140001EB0` | `0x140001EB0` | 6 | 13 | [`FUN_140001EB0.md`](FUN_140001EB0.md) |
| 49 | `FUN_140001ED0` | `0x140001ED0` | 14 | 47 | [`FUN_140001ED0.md`](FUN_140001ED0.md) |
| 50 | `FUN_140001F00` | `0x140001F00` | 12 | 43 | [`FUN_140001F00.md`](FUN_140001F00.md) |
| 51 | `FUN_140001F30` | `0x140001F30` | 14 | 47 | [`FUN_140001F30.md`](FUN_140001F30.md) |
| 52 | `FUN_140001F60` | `0x140001F60` | 18 | 58 | [`FUN_140001F60.md`](FUN_140001F60.md) |
| 53 | `FUN_140001FA0` | `0x140001FA0` | 14 | 47 | [`FUN_140001FA0.md`](FUN_140001FA0.md) |
| 54 | `FUN_140001FD0` | `0x140001FD0` | 3 | 6 | [`FUN_140001FD0.md`](FUN_140001FD0.md) |
| 55 | `FUN_140001FE0` | `0x140001FE0` | 3 | 6 | [`FUN_140001FE0.md`](FUN_140001FE0.md) |
| 56 | `FUN_140001FF0` | `0x140001FF0` | 4 | 7 | [`FUN_140001FF0.md`](FUN_140001FF0.md) |
| 57 | `FUN_140002010` | `0x140002010` | 4 | 7 | [`FUN_140002010.md`](FUN_140002010.md) |
| 58 | `FUN_140002030` | `0x140002030` | 1 | 1 | [`FUN_140002030.md`](FUN_140002030.md) |
| 59 | `FUN_140002040` | `0x140002040` | 1 | 1 | [`FUN_140002040.md`](FUN_140002040.md) |
| 60 | `FUN_140002050` | `0x140002050` | 4 | 7 | [`FUN_140002050.md`](FUN_140002050.md) |
| 61 | `FUN_140002070` | `0x140002070` | 4 | 36 | [`FUN_140002070.md`](FUN_140002070.md) |
| 62 | `FUN_140002080` | `0x140002080` | 2 | 20 | [`FUN_140002080.md`](FUN_140002080.md) |
| 63 | `FUN_1400020D0` | `0x1400020D0` | 2 | 20 | [`FUN_1400020D0.md`](FUN_1400020D0.md) |
| 64 | `FUN_1400020E0` | `0x1400020E0` | 2 | 6 | [`FUN_1400020E0.md`](FUN_1400020E0.md) |
| 65 | `FUN_1400020F0` | `0x1400020F0` | 2 | 7 | [`FUN_1400020F0.md`](FUN_1400020F0.md) |
| 66 | `FUN_140002100` | `0x140002100` | 8 | 46 | [`FUN_140002100.md`](FUN_140002100.md) |
| 67 | `FUN_140002120` | `0x140002120` | 10 | 51 | [`FUN_140002120.md`](FUN_140002120.md) |
| 68 | `FUN_140002140` | `0x140002140` | 7 | 44 | [`FUN_140002140.md`](FUN_140002140.md) |
| 69 | `FUN_140002160` | `0x140002160` | 12 | 87 | [`FUN_140002160.md`](FUN_140002160.md) |
| 70 | `FUN_140002190` | `0x140002190` | 14 | 71 | [`FUN_140002190.md`](FUN_140002190.md) |
| 71 | `FUN_1400021C0` | `0x1400021C0` | 14 | 92 | [`FUN_1400021C0.md`](FUN_1400021C0.md) |
| 72 | `FUN_140002200` | `0x140002200` | 37 | 143 | [`FUN_140002200.md`](FUN_140002200.md) |
| 73 | `FUN_140002292` | `0x140002292` | 217 | 923 | [`FUN_140002292.md`](FUN_140002292.md) |
| 74 | `FUN_140002578` | `0x140002578` | 9 | 43 | [`FUN_140002578.md`](FUN_140002578.md) |
| 75 | `FUN_140002598` | `0x140002598` | 29 | 132 | [`FUN_140002598.md`](FUN_140002598.md) |
| 76 | `FUN_140002600` | `0x140002600` | 30 | 113 | [`FUN_140002600.md`](FUN_140002600.md) |
| 77 | `FUN_14000266C` | `0x14000266C` | 22 | 89 | [`FUN_14000266C.md`](FUN_14000266C.md) |
| 78 | `FUN_1400026B8` | `0x1400026B8` | 86 | 366 | [`FUN_1400026B8.md`](FUN_1400026B8.md) |
| 79 | `FUN_140002828` | `0x140002828` | 39 | 181 | [`FUN_140002828.md`](FUN_140002828.md) |
| 80 | `FUN_1400028C4` | `0x1400028C4` | 50 | 177 | [`FUN_1400028C4.md`](FUN_1400028C4.md) |
| 81 | `FUN_14000297C` | `0x14000297C` | 9 | 79 | [`FUN_14000297C.md`](FUN_14000297C.md) |
| 82 | `FUN_14000299C` | `0x14000299C` | 16 | 51 | [`FUN_14000299C.md`](FUN_14000299C.md) |
| 83 | `FUN_1400029E4` | `0x1400029E4` | 60 | 243 | [`FUN_1400029E4.md`](FUN_1400029E4.md) |
| 84 | `FUN_140002AB4` | `0x140002AB4` | 11 | 44 | [`FUN_140002AB4.md`](FUN_140002AB4.md) |
| 85 | `FUN_140002AD8` | `0x140002AD8` | 9 | 48 | [`FUN_140002AD8.md`](FUN_140002AD8.md) |
| 86 | `FUN_140002AFC` | `0x140002AFC` | 9 | 48 | [`FUN_140002AFC.md`](FUN_140002AFC.md) |
| 87 | `FUN_140002B20` | `0x140002B20` | 6 | 26 | [`FUN_140002B20.md`](FUN_140002B20.md) |
| 88 | `FUN_140002B38` | `0x140002B38` | 2 | 12 | [`FUN_140002B38.md`](FUN_140002B38.md) |
| 89 | `FUN_140002B90` | `0x140002B90` | 15 | 55 | [`FUN_140002B90.md`](FUN_140002B90.md) |
| 90 | `FUN_140002BD0` | `0x140002BD0` | 18 | 46 | [`FUN_140002BD0.md`](FUN_140002BD0.md) |
| 91 | `FUN_140002C18` | `0x140002C18` | 40 | 116 | [`FUN_140002C18.md`](FUN_140002C18.md) |
| 92 | `FUN_140002CE8` | `0x140002CE8` | 43 | 181 | [`FUN_140002CE8.md`](FUN_140002CE8.md) |
| 93 | `?replace_current_thread_locale_nolock@@YAXQEAU__acrt_ptd@@QEAU__crt_locale_data@@@Z` | `0x140002DA0` | 27 | 112 | [`FUN_140002DA0.md`](FUN_140002DA0.md) |
| 94 | `FUN_140002E08` | `0x140002E08` | 7 | 37 | [`FUN_140002E08.md`](FUN_140002E08.md) |
| 95 | `FUN_140002E24` | `0x140002E24` | 19 | 90 | [`FUN_140002E24.md`](FUN_140002E24.md) |
| 96 | `FUN_140002E68` | `0x140002E68` | 43 | 163 | [`FUN_140002E68.md`](FUN_140002E68.md) |
| 97 | `FUN_140002EF8` | `0x140002EF8` | 27 | 122 | [`FUN_140002EF8.md`](FUN_140002EF8.md) |
| 98 | `FUN_140002F60` | `0x140002F60` | 25 | 80 | [`FUN_140002F60.md`](FUN_140002F60.md) |
| 99 | `FUN_140002FD0` | `0x140002FD0` | 3 | 9 | [`FUN_140002FD0.md`](FUN_140002FD0.md) |
| 100 | `FUN_140002FDC` | `0x140002FDC` | 10 | 28 | [`FUN_140002FDC.md`](FUN_140002FDC.md) |
| 101 | `FUN_14000300C` | `0x14000300C` | 14 | 36 | [`FUN_14000300C.md`](FUN_14000300C.md) |
| 102 | `FUN_140003044` | `0x140003044` | 47 | 218 | [`FUN_140003044.md`](FUN_140003044.md) |
| 103 | `FUN_140003104` | `0x140003104` | 45 | 184 | [`FUN_140003104.md`](FUN_140003104.md) |
| 104 | `FUN_1400031E8` | `0x1400031E8` | 13 | 46 | [`FUN_1400031E8.md`](FUN_1400031E8.md) |
| 105 | `FUN_140003218` | `0x140003218` | 26 | 115 | [`FUN_140003218.md`](FUN_140003218.md) |
| 106 | `FUN_14000327C` | `0x14000327C` | 3 | 14 | [`FUN_14000327C.md`](FUN_14000327C.md) |
| 107 | `FUN_140003288` | `0x140003288` | 16 | 77 | [`FUN_140003288.md`](FUN_140003288.md) |
| 108 | `FUN_1400032D0` | `0x1400032D0` | 10 | 28 | [`FUN_1400032D0.md`](FUN_1400032D0.md) |
| 109 | `FUN_140003300` | `0x140003300` | 175 | 889 | [`FUN_140003300.md`](FUN_140003300.md) |
| 110 | `FUN_140003560` | `0x140003560` | 34 | 145 | [`FUN_140003560.md`](FUN_140003560.md) |
| 111 | `FUN_1400035E0` | `0x1400035E0` | 19 | 81 | [`FUN_1400035E0.md`](FUN_1400035E0.md) |
| 112 | `__acrt_add_locale_ref` | `0x140003638` | 37 | 244 | [`FUN_140003638.md`](FUN_140003638.md) |
| 113 | `FUN_1400036C4` | `0x1400036C4` | 72 | 326 | [`FUN_1400036C4.md`](FUN_1400036C4.md) |
| 114 | `FUN_14000383C` | `0x14000383C` | 11 | 58 | [`FUN_14000383C.md`](FUN_14000383C.md) |
| 115 | `__acrt_locale_free_lc_time_if_unreferenced` | `0x140003864` | 18 | 73 | [`FUN_140003864.md`](FUN_140003864.md) |
| 116 | `FUN_14000389C` | `0x14000389C` | 11 | 67 | [`FUN_14000389C.md`](FUN_14000389C.md) |
| 117 | `__acrt_release_locale_ref` | `0x1400038C4` | 43 | 301 | [`FUN_1400038C4.md`](FUN_1400038C4.md) |
| 118 | `FUN_14000396C` | `0x14000396C` | 26 | 83 | [`FUN_14000396C.md`](FUN_14000396C.md) |
| 119 | `FUN_1400039DC` | `0x1400039DC` | 32 | 131 | [`FUN_1400039DC.md`](FUN_1400039DC.md) |
| 120 | `FUN_140003A44` | `0x140003A44` | 5 | 9 | [`FUN_140003A44.md`](FUN_140003A44.md) |
| 121 | `FUN_140003A60` | `0x140003A60` | 5 | 9 | [`FUN_140003A60.md`](FUN_140003A60.md) |
| 122 | `FUN_140003A7C` | `0x140003A7C` | 102 | 405 | [`FUN_140003A7C.md`](FUN_140003A7C.md) |
| 123 | `FUN_140003C30` | `0x140003C30` | 22 | 78 | [`FUN_140003C30.md`](FUN_140003C30.md) |
| 124 | `FUN_140003C94` | `0x140003C94` | 2 | 2 | [`FUN_140003C94.md`](FUN_140003C94.md) |
| 125 | `FUN_140003CB0` | `0x140003CB0` | 54 | 164 | [`FUN_140003CB0.md`](FUN_140003CB0.md) |
| 126 | `FUN_140003DA4` | `0x140003DA4` | 25 | 80 | [`FUN_140003DA4.md`](FUN_140003DA4.md) |
| 127 | `FUN_140003E08` | `0x140003E08` | 118 | 499 | [`FUN_140003E08.md`](FUN_140003E08.md) |
| 128 | `??0_LocaleUpdate@@QEAA@QEAU__crt_locale_pointers@@@Z` | `0x140003FD8` | 41 | 145 | [`FUN_140003FD8.md`](FUN_140003FD8.md) |
| 129 | `?getSystemCP@@YAHH@Z` | `0x140004074` | 31 | 145 | [`FUN_140004074.md`](FUN_140004074.md) |
| 130 | `FUN_1400040F4` | `0x1400040F4` | 38 | 178 | [`FUN_1400040F4.md`](FUN_1400040F4.md) |
| 131 | `FUN_14000418C` | `0x14000418C` | 132 | 635 | [`FUN_14000418C.md`](FUN_14000418C.md) |
| 132 | `FUN_140004384` | `0x140004384` | 147 | 604 | [`FUN_140004384.md`](FUN_140004384.md) |
| 133 | `?update_thread_multibyte_data_internal@@YAPEAU__crt_multibyte_data@@QEAU__acrt_ptd@@QEAPEAU1@@Z` | `0x1400045F4` | 47 | 208 | [`FUN_1400045F4.md`](FUN_1400045F4.md) |
| 134 | `__acrt_initialize_multibyte` | `0x1400046AC` | 19 | 51 | [`FUN_1400046AC.md`](FUN_1400046AC.md) |
| 135 | `FUN_14000470C` | `0x14000470C` | 6 | 24 | [`FUN_14000470C.md`](FUN_14000470C.md) |
| 136 | `FUN_140004728` | `0x140004728` | 197 | 918 | [`FUN_140004728.md`](FUN_140004728.md) |
| 137 | `__acrt_locale_free_monetary` | `0x1400049F0` | 60 | 260 | [`FUN_1400049F0.md`](FUN_1400049F0.md) |
| 138 | `FUN_140004AFC` | `0x140004AFC` | 28 | 123 | [`FUN_140004AFC.md`](FUN_140004AFC.md) |
| 139 | `FUN_140004B68` | `0x140004B68` | 13 | 54 | [`FUN_140004B68.md`](FUN_140004B68.md) |
| 140 | `FUN_140004B9C` | `0x140004B9C` | 11 | 38 | [`FUN_140004B9C.md`](FUN_140004B9C.md) |
| 141 | `FUN_140004CB0` | `0x140004CB0` | 27 | 116 | [`FUN_140004CB0.md`](FUN_140004CB0.md) |
| 142 | `wcsncmp` | `0x140004D10` | 20 | 108 | [`FUN_140004D10.md`](FUN_140004D10.md) |
| 143 | `FUN_140004D44` | `0x140004D44` | 114 | 526 | [`FUN_140004D44.md`](FUN_140004D44.md) |
| 144 | `FUN_140004ED4` | `0x140004ED4` | 51 | 258 | [`FUN_140004ED4.md`](FUN_140004ED4.md) |
| 145 | `FUN_140004F64` | `0x140004F64` | 14 | 62 | [`FUN_140004F64.md`](FUN_140004F64.md) |
| 146 | `FUN_140004F98` | `0x140004F98` | 15 | 66 | [`FUN_140004F98.md`](FUN_140004F98.md) |
| 147 | `FUN_140004FD0` | `0x140004FD0` | 14 | 62 | [`FUN_140004FD0.md`](FUN_140004FD0.md) |
| 148 | `FUN_140005004` | `0x140005004` | 15 | 66 | [`FUN_140005004.md`](FUN_140005004.md) |
| 149 | `FUN_140005050` | `0x140005050` | 18 | 83 | [`FUN_140005050.md`](FUN_140005050.md) |
| 150 | `FUN_140005088` | `0x140005088` | 14 | 38 | [`FUN_140005088.md`](FUN_140005088.md) |
| 151 | `FUN_1400050C4` | `0x1400050C4` | 83 | 428 | [`FUN_1400050C4.md`](FUN_1400050C4.md) |
| 152 | `FUN_1400051DC` | `0x1400051DC` | 14 | 39 | [`FUN_1400051DC.md`](FUN_1400051DC.md) |
| 153 | `FUN_140005220` | `0x140005220` | 8 | 32 | [`FUN_140005220.md`](FUN_140005220.md) |
| 154 | `FUN_140005240` | `0x140005240` | 6 | 64 | [`FUN_140005240.md`](FUN_140005240.md) |
| 155 | `FUN_14000525C` | `0x14000525C` | 6 | 58 | [`FUN_14000525C.md`](FUN_14000525C.md) |
| 156 | `FUN_140005274` | `0x140005274` | 15 | 76 | [`FUN_140005274.md`](FUN_140005274.md) |
| 157 | `FUN_1400052B0` | `0x1400052B0` | 5 | 19 | [`FUN_1400052B0.md`](FUN_1400052B0.md) |
| 158 | `FUN_140005300` | `0x140005300` | 13 | 84 | [`FUN_140005300.md`](FUN_140005300.md) |
| 159 | `FUN_140005340` | `0x140005340` | 21 | 134 | [`FUN_140005340.md`](FUN_140005340.md) |
| 160 | `FUN_1400053B0` | `0x1400053B0` | 3 | 5 | [`FUN_1400053B0.md`](FUN_1400053B0.md) |
| 161 | `FUN_1400053C0` | `0x1400053C0` | 12 | 59 | [`FUN_1400053C0.md`](FUN_1400053C0.md) |
| 162 | `FUN_140005400` | `0x140005400` | 7 | 37 | [`FUN_140005400.md`](FUN_140005400.md) |
| 163 | `FUN_140005458` | `0x140005458` | 50 | 227 | [`FUN_140005458.md`](FUN_140005458.md) |
| 164 | `FUN_140005500` | `0x140005500` | 227 | 965 | [`FUN_140005500.md`](FUN_140005500.md) |
| 165 | `__acrt_LCMapStringA` | `0x140005834` | 35 | 118 | [`FUN_140005834.md`](FUN_140005834.md) |
| 166 | `FUN_1400058CC` | `0x1400058CC` | 6 | 36 | [`FUN_1400058CC.md`](FUN_1400058CC.md) |
| 167 | `FUN_1400058E0` | `0x1400058E0` | 30 | 105 | [`FUN_1400058E0.md`](FUN_1400058E0.md) |
| 168 | `FUN_140005960` | `0x140005960` | 31 | 136 | [`FUN_140005960.md`](FUN_140005960.md) |
| 169 | `FUN_1400059D0` | `0x1400059D0` | 46 | 196 | [`FUN_1400059D0.md`](FUN_1400059D0.md) |
| 170 | `FUN_140005A80` | `0x140005A80` | 9 | 59 | [`FUN_140005A80.md`](FUN_140005A80.md) |
| 171 | `FUN_140005A98` | `0x140005A98` | 73 | 324 | [`FUN_140005A98.md`](FUN_140005A98.md) |
| 172 | `FUN_140005B80` | `0x140005B80` | 14 | 71 | [`FUN_140005B80.md`](FUN_140005B80.md) |
| 173 | `FUN_140005BD0` | `0x140005BD0` | 35 | 138 | [`FUN_140005BD0.md`](FUN_140005BD0.md) |
| 174 | `FUN_140005C60` | `0x140005C60` | 8 | 26 | [`FUN_140005C60.md`](FUN_140005C60.md) |
| 175 | `FUN_140005C80` | `0x140005C80` | 110 | 658 | [`FUN_140005C80.md`](FUN_140005C80.md) |
| 176 | `__DestructExceptionObject` | `0x140006008` | 33 | 169 | [`FUN_140006008.md`](FUN_140006008.md) |
| 177 | `FUN_140006078` | `0x140006078` | 1 | 1 | [`FUN_140006078.md`](FUN_140006078.md) |
| 178 | `FUN_14000607C` | `0x14000607C` | 4 | 16 | [`FUN_14000607C.md`](FUN_14000607C.md) |
| 179 | `__AdjustPointer` | `0x1400060AC` | 11 | 60 | [`FUN_1400060AC.md`](FUN_1400060AC.md) |
| 180 | `FUN_1400060D0` | `0x1400060D0` | 19 | 90 | [`FUN_1400060D0.md`](FUN_1400060D0.md) |
| 181 | `FUN_140006138` | `0x140006138` | 2 | 12 | [`FUN_140006138.md`](FUN_140006138.md) |
| 182 | `FUN_140006144` | `0x140006144` | 144 | 670 | [`FUN_140006144.md`](FUN_140006144.md) |
| 183 | `FUN_14000633C` | `0x14000633C` | 12 | 50 | [`FUN_14000633C.md`](FUN_14000633C.md) |
| 184 | `FUN_140006390` | `0x140006390` | 20 | 81 | [`FUN_140006390.md`](FUN_140006390.md) |
| 185 | `FUN_1400063F4` | `0x1400063F4` | 14 | 51 | [`FUN_1400063F4.md`](FUN_1400063F4.md) |
| 186 | `FUN_140006420` | `0x140006420` | 24 | 69 | [`FUN_140006420.md`](FUN_140006420.md) |
| 187 | `FUN_140006484` | `0x140006484` | 66 | 288 | [`FUN_140006484.md`](FUN_140006484.md) |
| 188 | `FUN_140006550` | `0x140006550` | 96 | 420 | [`FUN_140006550.md`](FUN_140006550.md) |
| 189 | `FUN_140006690` | `0x140006690` | 59 | 232 | [`FUN_140006690.md`](FUN_140006690.md) |
| 190 | `FUN_140006794` | `0x140006794` | 5 | 18 | [`FUN_140006794.md`](FUN_140006794.md) |
| 191 | `FUN_1400067D0` | `0x1400067D0` | 5 | 19 | [`FUN_1400067D0.md`](FUN_1400067D0.md) |
| 192 | `FUN_140006824` | `0x140006824` | 2 | 12 | [`FUN_140006824.md`](FUN_140006824.md) |
| 193 | `FUN_140006838` | `0x140006838` | 2 | 12 | [`FUN_140006838.md`](FUN_140006838.md) |
| 194 | `FUN_14000684C` | `0x14000684C` | 4 | 16 | [`FUN_14000684C.md`](FUN_14000684C.md) |
| 195 | `FUN_140006864` | `0x140006864` | 4 | 16 | [`FUN_140006864.md`](FUN_140006864.md) |
| 196 | `FUN_14000687C` | `0x14000687C` | 12 | 34 | [`FUN_14000687C.md`](FUN_14000687C.md) |
| 197 | `FUN_140006920` | `0x140006920` | 68 | 565 | [`FUN_140006920.md`](FUN_140006920.md) |
| 198 | `FUN_1400069E8` | `0x1400069E8` | 17 | 79 | [`FUN_1400069E8.md`](FUN_1400069E8.md) |
| 199 | `FUN_140006A50` | `0x140006A50` | 9 | 37 | [`FUN_140006A50.md`](FUN_140006A50.md) |
| 200 | `FUN_140006A70` | `0x140006A70` | 204 | 1156 | [`FUN_140006A70.md`](FUN_140006A70.md) |
| 201 | `FUN_1400070E8` | `0x1400070E8` | 7 | 37 | [`FUN_1400070E8.md`](FUN_1400070E8.md) |
| 202 | `FUN_140007104` | `0x140007104` | 53 | 198 | [`FUN_140007104.md`](FUN_140007104.md) |
| 203 | `FUN_1400071E0` | `0x1400071E0` | 5 | 11 | [`FUN_1400071E0.md`](FUN_1400071E0.md) |
| 204 | `FUN_140007200` | `0x140007200` | 1 | 3 | [`FUN_140007200.md`](FUN_140007200.md) |
| 205 | `FUN_140007210` | `0x140007210` | 1 | 3 | [`FUN_140007210.md`](FUN_140007210.md) |
| 206 | `FUN_140007214` | `0x140007214` | 13 | 52 | [`FUN_140007214.md`](FUN_140007214.md) |
| 207 | `FUN_14000724C` | `0x14000724C` | 12 | 50 | [`FUN_14000724C.md`](FUN_14000724C.md) |
| 208 | `FUN_140007274` | `0x140007274` | 12 | 48 | [`FUN_140007274.md`](FUN_140007274.md) |
| 209 | `FUN_1400072A0` | `0x1400072A0` | 4 | 12 | [`FUN_1400072A0.md`](FUN_1400072A0.md) |
| 210 | `FUN_1400072AC` | `0x1400072AC` | 17 | 72 | [`FUN_1400072AC.md`](FUN_1400072AC.md) |
| 211 | `FUN_1400072E8` | `0x1400072E8` | 2 | 3 | [`FUN_1400072E8.md`](FUN_1400072E8.md) |
| 212 | `FUN_1400072F0` | `0x1400072F0` | 33 | 165 | [`FUN_1400072F0.md`](FUN_1400072F0.md) |
| 213 | `FUN_140007358` | `0x140007358` | 133 | 573 | [`FUN_140007358.md`](FUN_140007358.md) |
| 214 | `FUN_140007558` | `0x140007558` | 50 | 178 | [`FUN_140007558.md`](FUN_140007558.md) |
| 215 | `FUN_140007618` | `0x140007618` | 33 | 87 | [`FUN_140007618.md`](FUN_140007618.md) |
| 216 | `FUN_1400076EC` | `0x1400076EC` | 178 | 881 | [`FUN_1400076EC.md`](FUN_1400076EC.md) |
| 217 | `FUN_140007BC4` | `0x140007BC4` | 29 | 103 | [`FUN_140007BC4.md`](FUN_140007BC4.md) |
| 218 | `FUN_140007DE0` | `0x140007DE0` | 23 | 86 | [`FUN_140007DE0.md`](FUN_140007DE0.md) |
| 219 | `FUN_140007F20` | `0x140007F20` | 14 | 36 | [`FUN_140007F20.md`](FUN_140007F20.md) |
| 220 | `FUN_140008158` | `0x140008158` | 1 | 1 | [`FUN_140008158.md`](FUN_140008158.md) |
| 221 | `FUN_140008160` | `0x140008160` | 17 | 50 | [`FUN_140008160.md`](FUN_140008160.md) |
| 222 | `FUN_14000819C` | `0x14000819C` | 7 | 26 | [`FUN_14000819C.md`](FUN_14000819C.md) |
| 223 | `FUN_1400081BC` | `0x1400081BC` | 15 | 47 | [`FUN_1400081BC.md`](FUN_1400081BC.md) |
| 224 | `FUN_140008204` | `0x140008204` | 19 | 68 | [`FUN_140008204.md`](FUN_140008204.md) |
| 225 | `FUN_140008248` | `0x140008248` | 19 | 68 | [`FUN_140008248.md`](FUN_140008248.md) |
| 226 | `FUN_14000828C` | `0x14000828C` | 15 | 92 | [`FUN_14000828C.md`](FUN_14000828C.md) |
| 227 | `FUN_140008478` | `0x140008478` | 38 | 214 | [`FUN_140008478.md`](FUN_140008478.md) |
| 228 | `FUN_140008500` | `0x140008500` | 16 | 47 | [`FUN_140008500.md`](FUN_140008500.md) |
| 229 | `?GetHandlerSearchState@__FrameHandler3@@SAHPEA_KPEAU_xDISPATCHER_CONTEXT@@PEBU_s_FuncInfo@@@Z` | `0x14000868C` | 44 | 109 | [`FUN_14000868C.md`](FUN_14000868C.md) |
| 230 | `FUN_140008724` | `0x140008724` | 30 | 126 | [`FUN_140008724.md`](FUN_140008724.md) |
| 231 | `FUN_140008814` | `0x140008814` | 18 | 93 | [`FUN_140008814.md`](FUN_140008814.md) |
| 232 | `FUN_14000889C` | `0x14000889C` | 3 | 3 | [`FUN_14000889C.md`](FUN_14000889C.md) |
| 233 | `FUN_1400088A8` | `0x1400088A8` | 5 | 6 | [`FUN_1400088A8.md`](FUN_1400088A8.md) |
| 234 | `FUN_1400088CC` | `0x1400088CC` | 88 | 369 | [`FUN_1400088CC.md`](FUN_1400088CC.md) |
| 235 | `FUN_140008A1C` | `0x140008A1C` | 17 | 61 | [`FUN_140008A1C.md`](FUN_140008A1C.md) |
| 236 | `FUN_140008A64` | `0x140008A64` | 21 | 66 | [`FUN_140008A64.md`](FUN_140008A64.md) |
| 237 | `_CallSettingFrame` | `0x140008AD0` | 16 | 53 | [`FUN_140008AD0.md`](FUN_140008AD0.md) |
| 238 | `FUN_140008B20` | `0x140008B20` | 11 | 43 | [`FUN_140008B20.md`](FUN_140008B20.md) |
| 239 | `FUN_140008B50` | `0x140008B50` | 9 | 36 | [`FUN_140008B50.md`](FUN_140008B50.md) |
| 240 | `FUN_140008B80` | `0x140008B80` | 17 | 57 | [`FUN_140008B80.md`](FUN_140008B80.md) |
| 241 | `FUN_140008BC8` | `0x140008BC8` | 40 | 156 | [`FUN_140008BC8.md`](FUN_140008BC8.md) |
| 242 | `__std_exception_destroy` | `0x140008C58` | 12 | 64 | [`FUN_140008C58.md`](FUN_140008C58.md) |
| 243 | `__std_type_info_compare` | `0x140008C80` | 16 | 109 | [`FUN_140008C80.md`](FUN_140008C80.md) |
| 244 | `FUN_140008CA8` | `0x140008CA8` | 42 | 154 | [`FUN_140008CA8.md`](FUN_140008CA8.md) |
| 245 | `FUN_140008D50` | `0x140008D50` | 61 | 200 | [`FUN_140008D50.md`](FUN_140008D50.md) |
| 246 | `FUN_140008EC4` | `0x140008EC4` | 8 | 30 | [`FUN_140008EC4.md`](FUN_140008EC4.md) |
| 247 | `__GSHandlerCheckCommon` | `0x140008EE4` | 28 | 135 | [`FUN_140008EE4.md`](FUN_140008EE4.md) |
| 248 | `FUN_140008F40` | `0x140008F40` | 2 | 12 | [`FUN_140008F40.md`](FUN_140008F40.md) |
| 249 | `__chkstk` | `0x140008F60` | 19 | 95 | [`FUN_140008F60.md`](FUN_140008F60.md) |
| 250 | `FUN_140008FB0` | `0x140008FB0` | 13 | 47 | [`FUN_140008FB0.md`](FUN_140008FB0.md) |
| 251 | `_FindPESection` | `0x140008FE0` | 23 | 141 | [`FUN_140008FE0.md`](FUN_140008FE0.md) |
| 252 | `_IsNonwritableInCurrentImage` | `0x140009030` | 24 | 133 | [`FUN_140009030.md`](FUN_140009030.md) |
| 253 | `FUN_140009080` | `0x140009080` | 14 | 79 | [`FUN_140009080.md`](FUN_140009080.md) |
| 254 | `FUN_1400090AC` | `0x1400090AC` | 1 | 1 | [`FUN_1400090AC.md`](FUN_1400090AC.md) |
| 255 | `FUN_1400090B4` | `0x1400090B4` | 1 | 1 | [`FUN_1400090B4.md`](FUN_1400090B4.md) |
| 256 | `FUN_1400090C0` | `0x1400090C0` | 1 | 1 | [`FUN_1400090C0.md`](FUN_1400090C0.md) |
| 257 | `FUN_1400090D0` | `0x1400090D0` | 1 | 1 | [`FUN_1400090D0.md`](FUN_1400090D0.md) |
| 258 | `FUN_1400090E0` | `0x1400090E0` | 1 | 1 | [`FUN_1400090E0.md`](FUN_1400090E0.md) |
| 259 | `FUN_1400090F0` | `0x1400090F0` | 36 | 161 | [`FUN_1400090F0.md`](FUN_1400090F0.md) |
| 260 | `FUN_140009170` | `0x140009170` | 103 | 408 | [`FUN_140009170.md`](FUN_140009170.md) |
| 261 | `FUN_1400092E8` | `0x1400092E8` | 24 | 117 | [`FUN_1400092E8.md`](FUN_1400092E8.md) |
| 262 | `FUN_140009320` | `0x140009320` | 130 | 674 | [`FUN_140009320.md`](FUN_140009320.md) |
| 263 | `FUN_1400094E0` | `0x1400094E0` | 20 | 97 | [`FUN_1400094E0.md`](FUN_1400094E0.md) |
| 264 | `FUN_140009528` | `0x140009528` | 123 | 589 | [`FUN_140009528.md`](FUN_140009528.md) |
| 265 | `FUN_1400096E0` | `0x1400096E0` | 12 | 55 | [`FUN_1400096E0.md`](FUN_1400096E0.md) |
| 266 | `FUN_140009708` | `0x140009708` | 24 | 85 | [`FUN_140009708.md`](FUN_140009708.md) |
| 267 | `FUN_140009828` | `0x140009828` | 3 | 15 | [`FUN_140009828.md`](FUN_140009828.md) |
| 268 | `FUN_140009884` | `0x140009884` | 2 | 10 | [`FUN_140009884.md`](FUN_140009884.md) |
| 269 | `FUN_140009890` | `0x140009890` | 2 | 10 | [`FUN_140009890.md`](FUN_140009890.md) |
| 270 | `FUN_14000989C` | `0x14000989C` | 3 | 18 | [`FUN_14000989C.md`](FUN_14000989C.md) |
| 271 | `FUN_1400098A4` | `0x1400098A4` | 5 | 32 | [`FUN_1400098A4.md`](FUN_1400098A4.md) |
| 272 | `FUN_1400098B8` | `0x1400098B8` | 39 | 197 | [`FUN_1400098B8.md`](FUN_1400098B8.md) |
| 273 | `FUN_14000996C` | `0x14000996C` | 56 | 275 | [`FUN_14000996C.md`](FUN_14000996C.md) |
| 274 | `FUN_140009A08` | `0x140009A08` | 58 | 237 | [`FUN_140009A08.md`](FUN_140009A08.md) |
| 275 | `FUN_140009AEC` | `0x140009AEC` | 20 | 79 | [`FUN_140009AEC.md`](FUN_140009AEC.md) |
| 276 | `FUN_140009B4C` | `0x140009B4C` | 47 | 268 | [`FUN_140009B4C.md`](FUN_140009B4C.md) |
| 277 | `FUN_140009BD8` | `0x140009BD8` | 60 | 312 | [`FUN_140009BD8.md`](FUN_140009BD8.md) |
| 278 | `FUN_140009CAC` | `0x140009CAC` | 2 | 2 | [`FUN_140009CAC.md`](FUN_140009CAC.md) |
| 279 | `FUN_140009CB4` | `0x140009CB4` | 18 | 147 | [`FUN_140009CB4.md`](FUN_140009CB4.md) |
| 280 | `FUN_140009CF8` | `0x140009CF8` | 26 | 157 | [`FUN_140009CF8.md`](FUN_140009CF8.md) |
| 281 | `FUN_140009D58` | `0x140009D58` | 9 | 64 | [`FUN_140009D58.md`](FUN_140009D58.md) |
| 282 | `FUN_140009D80` | `0x140009D80` | 9 | 64 | [`FUN_140009D80.md`](FUN_140009D80.md) |
| 283 | `FUN_140009DA8` | `0x140009DA8` | 52 | 290 | [`FUN_140009DA8.md`](FUN_140009DA8.md) |
| 284 | `FUN_140009E64` | `0x140009E64` | 31 | 193 | [`FUN_140009E64.md`](FUN_140009E64.md) |
| 285 | `FUN_140009EE0` | `0x140009EE0` | 39 | 195 | [`FUN_140009EE0.md`](FUN_140009EE0.md) |
| 286 | `FUN_140009F5C` | `0x140009F5C` | 50 | 251 | [`FUN_140009F5C.md`](FUN_140009F5C.md) |
| 287 | `FUN_14000A004` | `0x14000A004` | 40 | 182 | [`FUN_14000A004.md`](FUN_14000A004.md) |
| 288 | `FUN_14000A09C` | `0x14000A09C` | 35 | 165 | [`FUN_14000A09C.md`](FUN_14000A09C.md) |
| 289 | `FUN_14000A128` | `0x14000A128` | 36 | 179 | [`FUN_14000A128.md`](FUN_14000A128.md) |
| 290 | `FUN_14000A1BC` | `0x14000A1BC` | 304 | 1400 | [`FUN_14000A1BC.md`](FUN_14000A1BC.md) |
| 291 | `FUN_14000A650` | `0x14000A650` | 75 | 382 | [`FUN_14000A650.md`](FUN_14000A650.md) |
| 292 | `FUN_14000A758` | `0x14000A758` | 77 | 408 | [`FUN_14000A758.md`](FUN_14000A758.md) |
| 293 | `FUN_14000A874` | `0x14000A874` | 100 | 511 | [`FUN_14000A874.md`](FUN_14000A874.md) |
| 294 | `FUN_14000A9E8` | `0x14000A9E8` | 77 | 401 | [`FUN_14000A9E8.md`](FUN_14000A9E8.md) |
| 295 | `FUN_14000AB08` | `0x14000AB08` | 229 | 1121 | [`FUN_14000AB08.md`](FUN_14000AB08.md) |
| 296 | `FUN_14000AE38` | `0x14000AE38` | 47 | 222 | [`FUN_14000AE38.md`](FUN_14000AE38.md) |
| 297 | `FUN_14000AEE8` | `0x14000AEE8` | 1 | 1 | [`FUN_14000AEE8.md`](FUN_14000AEE8.md) |
| 298 | `FUN_14000AEF0` | `0x14000AEF0` | 2 | 5 | [`FUN_14000AEF0.md`](FUN_14000AEF0.md) |
| 299 | `FUN_14000AF00` | `0x14000AF00` | 50 | 522 | [`FUN_14000AF00.md`](FUN_14000AF00.md) |
| 300 | `FUN_14000AFB4` | `0x14000AFB4` | 29 | 135 | [`FUN_14000AFB4.md`](FUN_14000AFB4.md) |
| 301 | `FUN_14000B02C` | `0x14000B02C` | 47 | 242 | [`FUN_14000B02C.md`](FUN_14000B02C.md) |
| 302 | `FUN_14000B0F0` | `0x14000B0F0` | 59 | 274 | [`FUN_14000B0F0.md`](FUN_14000B0F0.md) |
| 303 | `FUN_14000B1C0` | `0x14000B1C0` | 9 | 50 | [`FUN_14000B1C0.md`](FUN_14000B1C0.md) |
| 304 | `FUN_14000B1DC` | `0x14000B1DC` | 17 | 76 | [`FUN_14000B1DC.md`](FUN_14000B1DC.md) |
| 305 | `__dcrt_lowio_ensure_console_output_initialized` | `0x14000B21C` | 21 | 94 | [`FUN_14000B21C.md`](FUN_14000B21C.md) |
| 306 | `FUN_14000B270` | `0x14000B270` | 7 | 39 | [`FUN_14000B270.md`](FUN_14000B270.md) |
| 307 | `__dcrt_write_console` | `0x14000B28C` | 48 | 201 | [`FUN_14000B28C.md`](FUN_14000B28C.md) |
| 308 | `FUN_14000B34C` | `0x14000B34C` | 37 | 145 | [`FUN_14000B34C.md`](FUN_14000B34C.md) |
| 309 | `FUN_14000B3E0` | `0x14000B3E0` | 1 | 1 | [`FUN_14000B3E0.md`](FUN_14000B3E0.md) |
| 310 | `FUN_14000B400` | `0x14000B400` | 1 | 1 | [`FUN_14000B400.md`](FUN_14000B400.md) |
| 311 | `FUN_14000B420` | `0x14000B420` | 1 | 1 | [`FUN_14000B420.md`](FUN_14000B420.md) |
| 312 | `FUN_14000B440` | `0x14000B440` | 8 | 73 | [`FUN_14000B440.md`](FUN_14000B440.md) |
| 313 | `FUN_14000B470` | `0x14000B470` | 37 | 213 | [`FUN_14000B470.md`](FUN_14000B470.md) |
| 314 | `FUN_14000B4F0` | `0x14000B4F0` | 8 | 33 | [`FUN_14000B4F0.md`](FUN_14000B4F0.md) |
| 315 | `FUN_14000B50A` | `0x14000B50A` | 8 | 33 | [`FUN_14000B50A.md`](FUN_14000B50A.md) |
| 316 | `FUN_14000B524` | `0x14000B524` | 8 | 33 | [`FUN_14000B524.md`](FUN_14000B524.md) |
| 317 | `FUN_14000B53E` | `0x14000B53E` | 8 | 33 | [`FUN_14000B53E.md`](FUN_14000B53E.md) |
| 318 | `FUN_14000B558` | `0x14000B558` | 15 | 68 | [`FUN_14000B558.md`](FUN_14000B558.md) |
| 319 | `FUN_14000B585` | `0x14000B585` | 8 | 33 | [`FUN_14000B585.md`](FUN_14000B585.md) |
| 320 | `FUN_14000B59F` | `0x14000B59F` | 10 | 46 | [`FUN_14000B59F.md`](FUN_14000B59F.md) |
| 321 | `FUN_14000B5C0` | `0x14000B5C0` | 7 | 28 | [`FUN_14000B5C0.md`](FUN_14000B5C0.md) |
| 322 | `FUN_14000B5D9` | `0x14000B5D9` | 8 | 33 | [`FUN_14000B5D9.md`](FUN_14000B5D9.md) |
| 323 | `FUN_14000B5F3` | `0x14000B5F3` | 7 | 28 | [`FUN_14000B5F3.md`](FUN_14000B5F3.md) |
| 324 | `FUN_14000B60C` | `0x14000B60C` | 8 | 33 | [`FUN_14000B60C.md`](FUN_14000B60C.md) |
| 325 | `FUN_14000B630` | `0x14000B630` | 7 | 37 | [`FUN_14000B630.md`](FUN_14000B630.md) |
| 326 | `FUN_14000B646` | `0x14000B646` | 7 | 37 | [`FUN_14000B646.md`](FUN_14000B646.md) |
| 327 | `FUN_14000B65C` | `0x14000B65C` | 33 | 155 | [`FUN_14000B65C.md`](FUN_14000B65C.md) |
| 328 | `FUN_14000B6F2` | `0x14000B6F2` | 8 | 28 | [`FUN_14000B6F2.md`](FUN_14000B6F2.md) |
| 329 | `FUN_14000B795` | `0x14000B795` | 11 | 40 | [`FUN_14000B795.md`](FUN_14000B795.md) |
| 330 | `FUN_14000B7BA` | `0x14000B7BA` | 6 | 22 | [`FUN_14000B7BA.md`](FUN_14000B7BA.md) |
| 331 | `FUN_14000B840` | `0x14000B840` | 8 | 32 | [`FUN_14000B840.md`](FUN_14000B840.md) |
| 332 | `FUN_14000B856` | `0x14000B856` | 4 | 16 | [`FUN_14000B856.md`](FUN_14000B856.md) |
| 333 | `FUN_14000B880` | `0x14000B880` | 11 | 55 | [`FUN_14000B880.md`](FUN_14000B880.md) |
| 334 | `FUN_14000B8A0` | `0x14000B8A0` | 7 | 28 | [`FUN_14000B8A0.md`](FUN_14000B8A0.md) |
| 335 | `FUN_14000B8B9` | `0x14000B8B9` | 8 | 32 | [`FUN_14000B8B9.md`](FUN_14000B8B9.md) |
| 336 | `FUN_14000B8D4` | `0x14000B8D4` | 8 | 33 | [`FUN_14000B8D4.md`](FUN_14000B8D4.md) |
| 337 | `FUN_14000B8F1` | `0x14000B8F1` | 7 | 30 | [`FUN_14000B8F1.md`](FUN_14000B8F1.md) |
| 338 | `FUN_14000B909` | `0x14000B909` | 8 | 33 | [`FUN_14000B909.md`](FUN_14000B909.md) |
| 339 | `FUN_14000B923` | `0x14000B923` | 7 | 31 | [`FUN_14000B923.md`](FUN_14000B923.md) |
| 340 | `FUN_14000B93A` | `0x14000B93A` | 8 | 33 | [`FUN_14000B93A.md`](FUN_14000B93A.md) |

- Original instructions across these reports: `9683`
- P-code operations across these reports: `44539`
- Call-relationship links to functions outside this generated report set are marked as not included.
- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.
- The function Markdown is generated by the native backend and is intended for direct comparison with the corresponding PyGhidra oracle files.
