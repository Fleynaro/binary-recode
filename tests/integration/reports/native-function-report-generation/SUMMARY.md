# Native function report generation

## Input and analysis

- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`
- Architecture: `x86-64`
- Image base: `0x140000000`
- Image end: `0x14001F7FF`
- Backend version: `recode-cpp23/1.0`
- Analysis status: `completed`
- Local functions in project: `396`
- Reports generated: `396`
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
- `data-referenced-function-discovery` - Data Referenced Function Discovery
- `undefined-function-coverage` - Undefined Function Coverage
  - `requireEntryReference` default: `true`
- `variadic-function-signature-override` - Variadic Function Signature Override
- `windows-pe-x86-propagate-external-parameters` - Windows PE x86 External Parameters
- `windows-resource-reference` - Windows Resource Reference
- `x86-constant-reference` - x86 Constant Reference

## Generated types

| # | Name | Report |
| ---: | --- | --- |
| 1 | `float4` | [`float4.md`](types/float4.md) |
| 2 | `float8` | [`float8.md`](types/float8.md) |
| 3 | `int1` | [`int1.md`](types/int1.md) |
| 4 | `int2` | [`int2.md`](types/int2.md) |
| 5 | `int4` | [`int4.md`](types/int4.md) |
| 6 | `int8` | [`int8.md`](types/int8.md) |
| 7 | `Asset` | [`asset.md`](types/asset.md) |
| 8 | `Calculator` | [`calculator.md`](types/calculator.md) |
| 9 | `EngineConfig` | [`engineconfig.md`](types/engineconfig.md) |
| 10 | `Entity` | [`entity.md`](types/entity.md) |
| 11 | `Ped` | [`ped.md`](types/ped.md) |
| 12 | `EnginePlayer` | [`engineplayer.md`](types/engineplayer.md) |
| 13 | `ScriptAsset` | [`scriptasset.md`](types/scriptasset.md) |
| 14 | `TextureAsset` | [`textureasset.md`](types/textureasset.md) |
| 15 | `Vehicle` | [`vehicle.md`](types/vehicle.md) |
| 16 | `PacketControlFlags` | [`packetcontrolflags.md`](types/packetcontrolflags.md) |
| 17 | `bool` | [`bool.md`](types/bool.md) |
| 18 | `char32_t` | [`char32_t.md`](types/char32_t.md) |
| 19 | `float` | [`float.md`](types/float.md) |
| 20 | `double` | [`double.md`](types/double.md) |
| 21 | `std::exception_` | [`exception.md`](types/exception.md) |
| 22 | `crt::app_type` | [`app_type.md`](types/app_type.md) |
| 23 | `_cpinfo` | [`_cpinfo.md`](types/_cpinfo.md) |
| 24 | `crt::stdio_stream_data` | [`stdio_stream_data.md`](types/stdio_stream_data.md) |
| 25 | `_KCONTINUE_TYPE` | [`_kcontinue_type.md`](types/_kcontinue_type.md) |
| 26 | `DName` | [`dname.md`](types/dname.md) |
| 27 | `_CURDIR` | [`_curdir.md`](types/_curdir.md) |
| 28 | `tag::SAFEARRAY` | [`safearray.md`](types/safearray.md) |
| 29 | `std::ranges::_Find_if_fn` | [`_find_if_fn.md`](types/_find_if_fn.md) |
| 30 | `PdbNestedType_7673` | [`pdbnestedtype_7673.md`](types/pdbnestedtype_7673.md) |
| 31 | `tag::XMLEMEM_TYPE` | [`xmlemem_type.md`](types/xmlemem_type.md) |
| 32 | `std::_Fake_proxy_ptr_impl` | [`_fake_proxy_ptr_impl.md`](types/_fake_proxy_ptr_impl.md) |
| 33 | `PdbNestedType_7034` | [`pdbnestedtype_7034.md`](types/pdbnestedtype_7034.md) |
| 34 | `acrt::lock_id` | [`lock_id.md`](types/lock_id.md) |
| 35 | `AppPolicyProcessTerminationMethod` | [`apppolicyprocessterminationmethod.md`](types/apppolicyprocessterminationmethod.md) |
| 36 | `TypeDescriptor` | [`typedescriptor.md`](types/typedescriptor.md) |
| 37 | `tag::INTERNETFEATURELIST` | [`internetfeaturelist.md`](types/internetfeaturelist.md) |
| 38 | `_strflt` | [`_strflt.md`](types/_strflt.md) |
| 39 | `std::_Num_base` | [`_num_base.md`](types/_num_base.md) |
| 40 | `DNameNode` | [`dnamenode.md`](types/dnamenode.md) |
| 41 | `_UNWIND_HISTORY_TABLE_ENTRY` | [`_unwind_history_table_entry.md`](types/_unwind_history_table_entry.md) |
| 42 | `JOB_OBJECT_NET_RATE_CONTROL_FLAGS` | [`job_object_net_rate_control_flags.md`](types/job_object_net_rate_control_flags.md) |
| 43 | `charNode` | [`charnode.md`](types/charnode.md) |
| 44 | `common::flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee` | [`_lambda_ab61a845afdef5b7c387490eaf3616ee.md`](types/_lambda_ab61a845afdef5b7c387490eaf3616ee.md) |
| 45 | `acrt::thread_parameter` | [`thread_parameter.md`](types/thread_parameter.md) |
| 46 | `std::ranges::_Adjacent_find_fn` | [`_adjacent_find_fn.md`](types/_adjacent_find_fn.md) |
| 47 | `_TypeDescriptor` | [`_typedescriptor.md`](types/_typedescriptor.md) |
| 48 | `PdbNestedType_7025` | [`pdbnestedtype_7025.md`](types/pdbnestedtype_7025.md) |
| 49 | `tag::CAUL` | [`caul.md`](types/caul.md) |
| 50 | `scrt::no_environment_policy` | [`no_environment_policy.md`](types/no_environment_policy.md) |
| 51 | `acrt::lowio_lock_fh_and_call::__l2::_lambda_99fb1378e971ab6e7edea83e3a7a83a2` | [`_lambda_99fb1378e971ab6e7edea83e3a7a83a2.md`](types/_lambda_99fb1378e971ab6e7edea83e3a7a83a2.md) |
| 52 | `crt::signal_action_t` | [`signal_action_t.md`](types/signal_action_t.md) |
| 53 | `crt::stdio_output::length_modifier` | [`length_modifier.md`](types/length_modifier.md) |
| 54 | `std::ranges::_Not_quite_object` | [`_not_quite_object.md`](types/_not_quite_object.md) |
| 55 | `StringLiteral` | [`stringliteral.md`](types/stringliteral.md) |
| 56 | `IMAGE::SECTION_HEADER` | [`section_header.md`](types/section_header.md) |
| 57 | `acrt::lock_and_call::__l2::_lambda_886d6c58226a84441f68b9f2b8217b83` | [`_lambda_886d6c58226a84441f68b9f2b8217b83.md`](types/_lambda_886d6c58226a84441f68b9f2b8217b83.md) |
| 58 | `PS::CREATE_STATE` | [`create_state.md`](types/create_state.md) |
| 59 | `FH4::SepIPtoStateMapEntry4` | [`sepiptostatemapentry4.md`](types/sepiptostatemapentry4.md) |
| 60 | `std::ranges::_Prev_fn` | [`_prev_fn.md`](types/_prev_fn.md) |
| 61 | `_SCOPE_TABLE_AMD64` | [`_scope_table_amd64.md`](types/_scope_table_amd64.md) |
| 62 | `tag::BLOB` | [`blob.md`](types/blob.md) |
| 63 | `tag::ShutdownType` | [`shutdowntype.md`](types/shutdowntype.md) |
| 64 | `_PMD` | [`_pmd.md`](types/_pmd.md) |
| 65 | `_EXCEPTION_DISPOSITION` | [`_exception_disposition.md`](types/_exception_disposition.md) |
| 66 | `ReplacesCorHdrNumericDefines` | [`replacescorhdrnumericdefines.md`](types/replacescorhdrnumericdefines.md) |
| 67 | `crt::cached_ptd_host::locale_status` | [`locale_status.md`](types/locale_status.md) |
| 68 | `_SYSTEM_PROCESS_CLASSIFICATION` | [`_system_process_classification.md`](types/_system_process_classification.md) |
| 69 | `FH4::FuncInfoHeader` | [`funcinfoheader.md`](types/funcinfoheader.md) |
| 70 | `IMAGE::DATA_DIRECTORY` | [`data_directory.md`](types/data_directory.md) |
| 71 | `std::bad::optional_access` | [`optional_access.md`](types/optional_access.md) |
| 72 | `tag::CAPROPVARIANT` | [`capropvariant.md`](types/capropvariant.md) |
| 73 | `crt::fast_encoded_nullptr_t` | [`fast_encoded_nullptr_t.md`](types/fast_encoded_nullptr_t.md) |
| 74 | `_TP_CALLBACK_ENVIRON_V3` | [`_tp_callback_environ_v3.md`](types/_tp_callback_environ_v3.md) |
| 75 | `std::_Itraits_pointer_strategy` | [`_itraits_pointer_strategy.md`](types/_itraits_pointer_strategy.md) |
| 76 | `std::_Iterator_base12` | [`_iterator_base12.md`](types/_iterator_base12.md) |
| 77 | `tag::CAH` | [`cah.md`](types/cah.md) |
| 78 | `std::ranges::_Mismatch_fn` | [`_mismatch_fn.md`](types/_mismatch_fn.md) |
| 79 | `PdbNestedType_4607` | [`pdbnestedtype_4607.md`](types/pdbnestedtype_4607.md) |
| 80 | `FH4::UWMap4_` | [`uwmap4.md`](types/uwmap4.md) |
| 81 | `setmbcp_internal::__l2::_lambda_5f0a4c1567f8adc6734073e5d1e1b35c` | [`_lambda_5f0a4c1567f8adc6734073e5d1e1b35c.md`](types/_lambda_5f0a4c1567f8adc6734073e5d1e1b35c.md) |
| 82 | `PS::PROTECTED_TYPE` | [`protected_type.md`](types/protected_type.md) |
| 83 | `UT64_` | [`ut64.md`](types/ut64.md) |
| 84 | `tag::BINDSTRING` | [`bindstring.md`](types/bindstring.md) |
| 85 | `FH4::TryBlockMap4::iterator` | [`iterator.md`](types/iterator.md) |
| 86 | `_UNICODE_STRING` | [`_unicode_string.md`](types/_unicode_string.md) |
| 87 | `PS::PROTECTED_SIGNER` | [`protected_signer.md`](types/protected_signer.md) |
| 88 | `tag::CAUH` | [`cauh.md`](types/cauh.md) |
| 89 | `WinRTExceptionInfo` | [`winrtexceptioninfo.md`](types/winrtexceptioninfo.md) |
| 90 | `acrt::ptd` | [`ptd.md`](types/ptd.md) |
| 91 | `IDispatch` | [`idispatch.md`](types/idispatch.md) |
| 92 | `tag::FUNCDESC` | [`funcdesc.md`](types/funcdesc.md) |
| 93 | `_Mbstatet` | [`_mbstatet.md`](types/_mbstatet.md) |
| 94 | `__FrameHandler3::TryBlockMap::iterator` | [`iterator.md`](types/iterator.md) |
| 95 | `crt::scoped_get_last_error_reset` | [`scoped_get_last_error_reset.md`](types/scoped_get_last_error_reset.md) |
| 96 | `tag::CACLIPDATA` | [`caclipdata.md`](types/caclipdata.md) |
| 97 | `std::partial_ordering` | [`partial_ordering.md`](types/partial_ordering.md) |
| 98 | `PS::STD_HANDLE_STATE` | [`std_handle_state.md`](types/std_handle_state.md) |
| 99 | `std::_Invoker_strategy` | [`_invoker_strategy.md`](types/_invoker_strategy.md) |
| 100 | `_I64` | [`_i64.md`](types/_i64.md) |
| 101 | `std::ranges::_Copy_fn` | [`_copy_fn.md`](types/_copy_fn.md) |
| 102 | `_MEMORY_PHYSICAL_CONTIGUITY_UNIT_STATE` | [`_memory_physical_contiguity_unit_state.md`](types/_memory_physical_contiguity_unit_state.md) |
| 103 | `EHExceptionRecord::EHParameters` | [`ehparameters.md`](types/ehparameters.md) |
| 104 | `acrt::lock_and_call::__l2::_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd` | [`_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd.md`](types/_lambda_2e8a7d3640ea6ccb4c2413664c2db6fd.md) |
| 105 | `IMAGE::DOS_HEADER` | [`dos_header.md`](types/dos_header.md) |
| 106 | `_JOBOBJECT_PAGE_PRIORITY_LIMIT_FLAGS` | [`_jobobject_page_priority_limit_flags.md`](types/_jobobject_page_priority_limit_flags.md) |
| 107 | `engine::TextureAsset_` | [`textureasset.md`](types/textureasset.md) |
| 108 | `tag::TLIBATTR` | [`tlibattr.md`](types/tlibattr.md) |
| 109 | `PrefixKind` | [`prefixkind.md`](types/prefixkind.md) |
| 110 | `Replicator` | [`replicator.md`](types/replicator.md) |
| 111 | `pDNameNode` | [`pdnamenode.md`](types/pdnamenode.md) |
| 112 | `std::_Comparison_category` | [`_comparison_category.md`](types/_comparison_category.md) |
| 113 | `windowing_model_policy` | [`windowing_model_policy.md`](types/windowing_model_policy.md) |
| 114 | `_U32ARRAY` | [`_u32array.md`](types/_u32array.md) |
| 115 | `crt::seh_guarded_call_void___cdecl_int` | [`seh_guarded_call_void___cdecl_int.md`](types/seh_guarded_call_void___cdecl_int.md) |
| 116 | `process_end_policy` | [`process_end_policy.md`](types/process_end_policy.md) |
| 117 | `tag::BINDSTATUS` | [`bindstatus.md`](types/bindstatus.md) |
| 118 | `_BCD80` | [`_bcd80.md`](types/_bcd80.md) |
| 119 | `crt::state_management::scoped_global_state_reset` | [`scoped_global_state_reset.md`](types/scoped_global_state_reset.md) |
| 120 | `std::_Compare_eq` | [`_compare_eq.md`](types/_compare_eq.md) |
| 121 | `DISPLAYCONFIG_SCANLINE_ORDERING` | [`displayconfig_scanline_ordering.md`](types/displayconfig_scanline_ordering.md) |
| 122 | `CsFrameEncoded` | [`csframeencoded.md`](types/csframeencoded.md) |
| 123 | `acrt::lock_stream_and_call::__l2::_lambda_842d9ff0dc9ef11c61343bbaebe7f885` | [`_lambda_842d9ff0dc9ef11c61343bbaebe7f885.md`](types/_lambda_842d9ff0dc9ef11c61343bbaebe7f885.md) |
| 124 | `JOB_OBJECT_IO_RATE_CONTROL_FLAGS` | [`job_object_io_rate_control_flags.md`](types/job_object_io_rate_control_flags.md) |
| 125 | `ITypeLib` | [`itypelib.md`](types/itypelib.md) |
| 126 | `SnapshotFileTime` | [`snapshotfiletime.md`](types/snapshotfiletime.md) |
| 127 | `tag::INVOKEKIND` | [`invokekind.md`](types/invokekind.md) |
| 128 | `acrt::lock_and_call::__l2::_lambda_3883c3dff614d5e0c5f61bb1ac94921c` | [`_lambda_3883c3dff614d5e0c5f61bb1ac94921c.md`](types/_lambda_3883c3dff614d5e0c5f61bb1ac94921c.md) |
| 129 | `scrt::narrow_argv_policy` | [`narrow_argv_policy.md`](types/narrow_argv_policy.md) |
| 130 | `_lldiv_t` | [`_lldiv_t.md`](types/_lldiv_t.md) |
| 131 | `std::_Default_allocate_traits` | [`_default_allocate_traits.md`](types/_default_allocate_traits.md) |
| 132 | `IUnknown` | [`iunknown.md`](types/iunknown.md) |
| 133 | `__MIDL_IUri_0002` | [`__midl_iuri_0002.md`](types/__midl_iuri_0002.md) |
| 134 | `std::_Fake_allocator` | [`_fake_allocator.md`](types/_fake_allocator.md) |
| 135 | `std::memory_order` | [`memory_order.md`](types/memory_order.md) |
| 136 | `crt::stdio_output::state` | [`state.md`](types/state.md) |
| 137 | `crt::seh_guarded_call_void_` | [`seh_guarded_call_void.md`](types/seh_guarded_call_void.md) |
| 138 | `lconv` | [`lconv.md`](types/lconv.md) |
| 139 | `RO_INIT_TYPE` | [`ro_init_type.md`](types/ro_init_type.md) |
| 140 | `std::float_denorm_style` | [`float_denorm_style.md`](types/float_denorm_style.md) |
| 141 | `_FPIEEE_ROUNDING_MODE` | [`_fpieee_rounding_mode.md`](types/_fpieee_rounding_mode.md) |
| 142 | `tag::DEC` | [`dec.md`](types/dec.md) |
| 143 | `RTL::DRIVE_LETTER_CURDIR` | [`drive_letter_curdir.md`](types/drive_letter_curdir.md) |
| 144 | `_LIST_ENTRY` | [`_list_entry.md`](types/_list_entry.md) |
| 145 | `std::_Lockit` | [`_lockit.md`](types/_lockit.md) |
| 146 | `EHExceptionRecord_` | [`ehexceptionrecord.md`](types/ehexceptionrecord.md) |
| 147 | `TrustLevel` | [`trustlevel.md`](types/trustlevel.md) |
| 148 | `tag::FUNCKIND` | [`funckind.md`](types/funckind.md) |
| 149 | `FH4::HandlerTypeHeader_` | [`handlertypeheader.md`](types/handlertypeheader.md) |
| 150 | `engine::Player_` | [`player.md`](types/player.md) |
| 151 | `tag::TYPEATTR` | [`typeattr.md`](types/typeattr.md) |
| 152 | `PMD` | [`pmd.md`](types/pmd.md) |
| 153 | `std::bad::typeid_` | [`typeid.md`](types/typeid.md) |
| 154 | `PIDMSI_STATUS_VALUE` | [`pidmsi_status_value.md`](types/pidmsi_status_value.md) |
| 155 | `acrt::lock_and_call::__l2::_lambda_efdfa57d1f175319df784efa44bb7b81` | [`_lambda_efdfa57d1f175319df784efa44bb7b81.md`](types/_lambda_efdfa57d1f175319df784efa44bb7b81.md) |
| 156 | `IptoStateMapEntry` | [`iptostatemapentry.md`](types/iptostatemapentry.md) |
| 157 | `crt::multibyte_data` | [`multibyte_data.md`](types/multibyte_data.md) |
| 158 | `_FPIEEE_FORMAT` | [`_fpieee_format.md`](types/_fpieee_format.md) |
| 159 | `acrt::lock_and_call::__l2::_lambda_6992ecaafeb10aed2b74cb1fae11a551` | [`_lambda_6992ecaafeb10aed2b74cb1fae11a551.md`](types/_lambda_6992ecaafeb10aed2b74cb1fae11a551.md) |
| 160 | `_s_FuncInfo` | [`_s_funcinfo.md`](types/_s_funcinfo.md) |
| 161 | `FH4::UWMap4::iterator` | [`iterator.md`](types/iterator.md) |
| 162 | `_UNWIND_HISTORY_TABLE` | [`_unwind_history_table.md`](types/_unwind_history_table.md) |
| 163 | `acrt::lock_and_call::__l2::_lambda_0ae27a3a962d80f24befdcbee591983d` | [`_lambda_0ae27a3a962d80f24befdcbee591983d.md`](types/_lambda_0ae27a3a962d80f24befdcbee591983d.md) |
| 164 | `HINSTANCE__` | [`hinstance.md`](types/hinstance.md) |
| 165 | `_EVENT_DATA_DESCRIPTOR` | [`_event_data_descriptor.md`](types/_event_data_descriptor.md) |
| 166 | `SnapshotLinkNode` | [`snapshotlinknode.md`](types/snapshotlinknode.md) |
| 167 | `crt::stdio_output::character_type` | [`character_type.md`](types/character_type.md) |
| 168 | `common::exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c` | [`_lambda_6e4b09c48022b2350581041d5f6b0c4c.md`](types/_lambda_6e4b09c48022b2350581041d5f6b0c4c.md) |
| 169 | `crt::state_management::dual::state::global_void___cdecl_wchar_t_const_wchar_t_const_wchar_t_const_unsigned_int_unsigned___int64` | [`global_void___cdecl_wchar_t_const_wchar_t_const_wchar_t_const_unsigned_int_unsig.md`](types/global_void___cdecl_wchar_t_const_wchar_t_const_wchar_t_const_unsigned_int_unsig.md) |
| 170 | `AppPolicyShowDeveloperDiagnostic` | [`apppolicyshowdeveloperdiagnostic.md`](types/apppolicyshowdeveloperdiagnostic.md) |
| 171 | `_HeapManager_` | [`_heapmanager.md`](types/_heapmanager.md) |
| 172 | `_ldiv_t` | [`_ldiv_t.md`](types/_ldiv_t.md) |
| 173 | `_FP_OPERATION_CODE` | [`_fp_operation_code.md`](types/_fp_operation_code.md) |
| 174 | `tag::EXCEPINFO` | [`excepinfo.md`](types/excepinfo.md) |
| 175 | `crt::stdio_stream` | [`stdio_stream.md`](types/stdio_stream.md) |
| 176 | `std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator` | [`pair___framehandler3_tryblockmap_iterator___framehandler3_tryblockmap_iterator.md`](types/pair___framehandler3_tryblockmap_iterator___framehandler3_tryblockmap_iterator.md) |
| 177 | `std::_Nontrivial_dummy_type` | [`_nontrivial_dummy_type.md`](types/_nontrivial_dummy_type.md) |
| 178 | `tag::GLOBALOPT_EH_VALUES` | [`globalopt_eh_values.md`](types/globalopt_eh_values.md) |
| 179 | `_xDISPATCHER_CONTEXT` | [`_xdispatcher_context.md`](types/_xdispatcher_context.md) |
| 180 | `scrt::wide_argv_policy` | [`wide_argv_policy.md`](types/wide_argv_policy.md) |
| 181 | `acrt::lock_and_call::__l2::_lambda_2358e3775559c9db80273638284d5e45` | [`_lambda_2358e3775559c9db80273638284d5e45.md`](types/_lambda_2358e3775559c9db80273638284d5e45.md) |
| 182 | `std::exception_ptr` | [`exception_ptr.md`](types/exception_ptr.md) |
| 183 | `construct_ptd::__l2::_lambda_8d0ee55de4b1038c4002e0adecdf1839` | [`_lambda_8d0ee55de4b1038c4002e0adecdf1839.md`](types/_lambda_8d0ee55de4b1038c4002e0adecdf1839.md) |
| 184 | `acrt::get_sigabrt_handler::__l2::_lambda_44731a7d0e6d81c3e6aa82d741081786` | [`_lambda_44731a7d0e6d81c3e6aa82d741081786.md`](types/_lambda_44731a7d0e6d81c3e6aa82d741081786.md) |
| 185 | `_CONSOLE_READCONSOLE_CONTROL` | [`_console_readconsole_control.md`](types/_console_readconsole_control.md) |
| 186 | `PdbNestedType_4565` | [`pdbnestedtype_4565.md`](types/pdbnestedtype_4565.md) |
| 187 | `_SLIST_HEADER` | [`_slist_header.md`](types/_slist_header.md) |
| 188 | `UnDecorator::getDecoratedName::__l2::TrackRecursion` | [`trackrecursion.md`](types/trackrecursion.md) |
| 189 | `_XSAVE_FORMAT` | [`_xsave_format.md`](types/_xsave_format.md) |
| 190 | `engine::ScriptAsset_` | [`scriptasset.md`](types/scriptasset.md) |
| 191 | `tag::BSTRBLOB` | [`bstrblob.md`](types/bstrblob.md) |
| 192 | `std::ranges::_Find_if_not_fn` | [`_find_if_not_fn.md`](types/_find_if_not_fn.md) |
| 193 | `tag::CAC` | [`cac.md`](types/cac.md) |
| 194 | `_s_ESTypeList` | [`_s_estypelist.md`](types/_s_estypelist.md) |
| 195 | `_nlsversioninfo` | [`_nlsversioninfo.md`](types/_nlsversioninfo.md) |
| 196 | `IMAGE::OPTIONAL_HEADER64` | [`optional_header64.md`](types/optional_header64.md) |
| 197 | `_SYSTEM_INFORMATION_CLASS` | [`_system_information_class.md`](types/_system_information_class.md) |
| 198 | `_LARGE_INTEGER` | [`_large_integer.md`](types/_large_integer.md) |
| 199 | `_WIN32_FIND_DATAW` | [`_win32_find_dataw.md`](types/_win32_find_dataw.md) |
| 200 | `engine::Entity_` | [`entity.md`](types/entity.md) |
| 201 | `_EXCEPTION_POINTERS` | [`_exception_pointers.md`](types/_exception_pointers.md) |
| 202 | `IStorage` | [`istorage.md`](types/istorage.md) |
| 203 | `AppPolicyThreadInitializationType` | [`apppolicythreadinitializationtype.md`](types/apppolicythreadinitializationtype.md) |
| 204 | `RTL::BITMAP` | [`bitmap.md`](types/bitmap.md) |
| 205 | `_TP_CALLBACK_PRIORITY` | [`_tp_callback_priority.md`](types/_tp_callback_priority.md) |
| 206 | `__FrameHandler3_` | [`__framehandler3.md`](types/__framehandler3.md) |
| 207 | `_JOBOBJECT_IO_PRIORITY_LIMIT_FLAGS` | [`_jobobject_io_priority_limit_flags.md`](types/_jobobject_io_priority_limit_flags.md) |
| 208 | `_EXCEPTION_REGISTRATION_RECORD` | [`_exception_registration_record.md`](types/_exception_registration_record.md) |
| 209 | `crt::locale::strings` | [`strings.md`](types/strings.md) |
| 210 | `engine::Vehicle_` | [`vehicle.md`](types/vehicle.md) |
| 211 | `crt::stdio_output::state_transition_pair` | [`state_transition_pair.md`](types/state_transition_pair.md) |
| 212 | `_GROUP_AFFINITY` | [`_group_affinity.md`](types/_group_affinity.md) |
| 213 | `ITypeComp` | [`itypecomp.md`](types/itypecomp.md) |
| 214 | `RTL::SCP_CFG_PAGE_TYPE` | [`scp_cfg_page_type.md`](types/scp_cfg_page_type.md) |
| 215 | `tm` | [`tm.md`](types/tm.md) |
| 216 | `tag::ApplicationType` | [`applicationtype.md`](types/applicationtype.md) |
| 217 | `IStream` | [`istream.md`](types/istream.md) |
| 218 | `LSA_FOREST_TRUST_RECORD_TYPE` | [`lsa_forest_trust_record_type.md`](types/lsa_forest_trust_record_type.md) |
| 219 | `_VRF_TRIAGE_CONTEXT` | [`_vrf_triage_context.md`](types/_vrf_triage_context.md) |
| 220 | `_FPIEEE_VALUE` | [`_fpieee_value.md`](types/_fpieee_value.md) |
| 221 | `SLD_STATUS` | [`sld_status.md`](types/sld_status.md) |
| 222 | `_LocaleUpdate_` | [`_localeupdate.md`](types/_localeupdate.md) |
| 223 | `acrt::get_begin_thread_init_policy::__l2::begin_thread_init_policy_properties` | [`begin_thread_init_policy_properties.md`](types/begin_thread_init_policy_properties.md) |
| 224 | `tag::CHANGEKIND` | [`changekind.md`](types/changekind.md) |
| 225 | `tag::CABOOL` | [`cabool.md`](types/cabool.md) |
| 226 | `tag::STATSTG` | [`statstg.md`](types/statstg.md) |
| 227 | `tag::TYPEDESC` | [`typedesc.md`](types/typedesc.md) |
| 228 | `std::bad::exception_` | [`exception.md`](types/exception.md) |
| 229 | `_s_ThrowInfo` | [`_s_throwinfo.md`](types/_s_throwinfo.md) |
| 230 | `std::_Leave_proxy_unbound` | [`_leave_proxy_unbound.md`](types/_leave_proxy_unbound.md) |
| 231 | `IMAGE::LOAD_CONFIG_CODE_INTEGRITY` | [`load_config_code_integrity.md`](types/load_config_code_integrity.md) |
| 232 | `crt::locale::data` | [`data.md`](types/data.md) |
| 233 | `_iobuf` | [`_iobuf.md`](types/_iobuf.md) |
| 234 | `tag::CAUB` | [`caub.md`](types/caub.md) |
| 235 | `SnapshotHeapNode` | [`snapshotheapnode.md`](types/snapshotheapnode.md) |
| 236 | `crt::locale::string::table` | [`table.md`](types/table.md) |
| 237 | `acrt::get_process_end_policy::__l2::process_end_policy_properties` | [`process_end_policy_properties.md`](types/process_end_policy_properties.md) |
| 238 | `tag::BINDPTR` | [`bindptr.md`](types/bindptr.md) |
| 239 | `std::ranges::_Search_fn` | [`_search_fn.md`](types/_search_fn.md) |
| 240 | `_SYSTEM_FEATURE_CONFIGURATION_SECTION_TYPE` | [`_system_feature_configuration_section_type.md`](types/_system_feature_configuration_section_type.md) |
| 241 | `_URLZONEREG` | [`_urlzonereg.md`](types/_urlzonereg.md) |
| 242 | `std::_Num_int_base` | [`_num_int_base.md`](types/_num_int_base.md) |
| 243 | `_s_UnwindMapEntry` | [`_s_unwindmapentry.md`](types/_s_unwindmapentry.md) |
| 244 | `std::_Iterator_base0` | [`_iterator_base0.md`](types/_iterator_base0.md) |
| 245 | `RTL::SYSTEM_OVERRIDE_ENUM` | [`system_override_enum.md`](types/system_override_enum.md) |
| 246 | `_REFS_STREAM_SNAPSHOT_OPERATION` | [`_refs_stream_snapshot_operation.md`](types/_refs_stream_snapshot_operation.md) |
| 247 | `tag::CACY` | [`cacy.md`](types/cacy.md) |
| 248 | `FH4::TryBlockMapEntry4` | [`tryblockmapentry4.md`](types/tryblockmapentry4.md) |
| 249 | `pcharNode` | [`pcharnode.md`](types/pcharnode.md) |
| 250 | `_EVENT_DESCRIPTOR` | [`_event_descriptor.md`](types/_event_descriptor.md) |
| 251 | `tag::ARRAYDESC` | [`arraydesc.md`](types/arraydesc.md) |
| 252 | `tag::CADATE` | [`cadate.md`](types/cadate.md) |
| 253 | `_s__RTTIClassHierarchyDescriptor` | [`_s__rtticlasshierarchydescriptor.md`](types/_s__rtticlasshierarchydescriptor.md) |
| 254 | `engine::Ped_` | [`ped.md`](types/ped.md) |
| 255 | `acrt::stdio::temporary_buffering_guard` | [`temporary_buffering_guard.md`](types/temporary_buffering_guard.md) |
| 256 | `tag::USEROBJECTFLAGS` | [`userobjectflags.md`](types/userobjectflags.md) |
| 257 | `code_page_info` | [`code_page_info.md`](types/code_page_info.md) |
| 258 | `tag::CAI` | [`cai.md`](types/cai.md) |
| 259 | `begin_thread_init_policy` | [`begin_thread_init_policy.md`](types/begin_thread_init_policy.md) |
| 260 | `_TEB` | [`_teb.md`](types/_teb.md) |
| 261 | `acrt::lowio_lock_fh_and_call::__l2::_lambda_a37b2b86f63e897a80ea819b0eb08c01` | [`_lambda_a37b2b86f63e897a80ea819b0eb08c01.md`](types/_lambda_a37b2b86f63e897a80ea819b0eb08c01.md) |
| 262 | `acrt::uninitialize_locale::__l2::_lambda_3e16ef9562a7dcce91392c22ab16ea36` | [`_lambda_3e16ef9562a7dcce91392c22ab16ea36.md`](types/_lambda_3e16ef9562a7dcce91392c22ab16ea36.md) |
| 263 | `_WIN32_FIND_DATAA` | [`_win32_find_dataa.md`](types/_win32_find_dataa.md) |
| 264 | `std::_Container_base12` | [`_container_base12.md`](types/_container_base12.md) |
| 265 | `__FrameHandler3::TryBlockMap_` | [`tryblockmap.md`](types/tryblockmap.md) |
| 266 | `_exception` | [`_exception.md`](types/_exception.md) |
| 267 | `_dbl` | [`_dbl.md`](types/_dbl.md) |
| 268 | `_UNWIND_INFO` | [`_unwind_info.md`](types/_unwind_info.md) |
| 269 | `_GDI_TEB_BATCH` | [`_gdi_teb_batch.md`](types/_gdi_teb_batch.md) |
| 270 | `tag::CAL` | [`cal.md`](types/cal.md) |
| 271 | `_PEB` | [`_peb.md`](types/_peb.md) |
| 272 | `tag::SYSKIND` | [`syskind.md`](types/syskind.md) |
| 273 | `PS::ATTRIBUTE_NUM` | [`attribute_num.md`](types/attribute_num.md) |
| 274 | `crt::lowio_handle_data` | [`lowio_handle_data.md`](types/lowio_handle_data.md) |
| 275 | `acrt::lock_stream_and_call::__l2::_lambda_d90129c13df834fdcbf8d2b88dafcf2d` | [`_lambda_d90129c13df834fdcbf8d2b88dafcf2d.md`](types/_lambda_d90129c13df834fdcbf8d2b88dafcf2d.md) |
| 276 | `UnDecorator_` | [`undecorator.md`](types/undecorator.md) |
| 277 | `acrt::lock_and_call::__l2::_lambda_dc504788e8f1664fe9b84e20bfb512f2` | [`_lambda_dc504788e8f1664fe9b84e20bfb512f2.md`](types/_lambda_dc504788e8f1664fe9b84e20bfb512f2.md) |
| 278 | `SE_WS_APPX_SIGNATURE_ORIGIN` | [`se_ws_appx_signature_origin.md`](types/se_ws_appx_signature_origin.md) |
| 279 | `tag::CY` | [`cy.md`](types/cy.md) |
| 280 | `ITypeInfo` | [`itypeinfo.md`](types/itypeinfo.md) |
| 281 | `_HeapManager::Block` | [`block.md`](types/block.md) |
| 282 | `tag::URLZONE` | [`urlzone.md`](types/urlzone.md) |
| 283 | `tag::VARDESC` | [`vardesc.md`](types/vardesc.md) |
| 284 | `std::ranges::_Fill_n_fn` | [`_fill_n_fn.md`](types/_fill_n_fn.md) |
| 285 | `_OVERLAPPED` | [`_overlapped.md`](types/_overlapped.md) |
| 286 | `type::info_` | [`info.md`](types/info.md) |
| 287 | `fenv_t` | [`fenv_t.md`](types/fenv_t.md) |
| 288 | `tag::CAFILETIME` | [`cafiletime.md`](types/cafiletime.md) |
| 289 | `FH4::UnwindMapEntry4::Type` | [`type.md`](types/type.md) |
| 290 | `RTL::FEATURE_CONFIGURATION_PRIORITY` | [`feature_configuration_priority.md`](types/feature_configuration_priority.md) |
| 291 | `tag::PARAMDESCEX` | [`paramdescex.md`](types/paramdescex.md) |
| 292 | `_close_internal::__l2::_lambda_c9ba49e555ba839a7b07aa3fbecb7617` | [`_lambda_c9ba49e555ba839a7b07aa3fbecb7617.md`](types/_lambda_c9ba49e555ba839a7b07aa3fbecb7617.md) |
| 293 | `_USER_ACTIVITY_PRESENCE` | [`_user_activity_presence.md`](types/_user_activity_presence.md) |
| 294 | `tag::PSUACTION` | [`psuaction.md`](types/psuaction.md) |
| 295 | `__MIDL_IGetBindHandle_0001` | [`__midl_igetbindhandle_0001.md`](types/__midl_igetbindhandle_0001.md) |
| 296 | `StringLife` | [`stringlife.md`](types/stringlife.md) |
| 297 | `crt::cached_ptd_host_` | [`cached_ptd_host.md`](types/cached_ptd_host.md) |
| 298 | `std::ranges::_Find_fn` | [`_find_fn.md`](types/_find_fn.md) |
| 299 | `crt::locale::pointers` | [`pointers.md`](types/pointers.md) |
| 300 | `tag::PARAMDESC` | [`paramdesc.md`](types/paramdesc.md) |
| 301 | `tag::CALLCONV` | [`callconv.md`](types/callconv.md) |
| 302 | `crt::lc_time_data` | [`lc_time_data.md`](types/lc_time_data.md) |
| 303 | `_execute_onexit_table::__l2::_lambda_f03950bc5685219e0bcd2087efbe011e` | [`_lambda_f03950bc5685219e0bcd2087efbe011e.md`](types/_lambda_f03950bc5685219e0bcd2087efbe011e.md) |
| 304 | `DNameStatus` | [`dnamestatus.md`](types/dnamestatus.md) |
| 305 | `_CLIENT_ID` | [`_client_id.md`](types/_client_id.md) |
| 306 | `_GUID` | [`_guid.md`](types/_guid.md) |
| 307 | `_FP80` | [`_fp80.md`](types/_fp80.md) |
| 308 | `ISequentialStream` | [`isequentialstream.md`](types/isequentialstream.md) |
| 309 | `tag::PARSEACTION` | [`parseaction.md`](types/parseaction.md) |
| 310 | `std::strong_ordering` | [`strong_ordering.md`](types/strong_ordering.md) |
| 311 | `Tokens` | [`tokens.md`](types/tokens.md) |
| 312 | `CsFrame` | [`csframe.md`](types/csframe.md) |
| 313 | `_PROCESSOR_NUMBER` | [`_processor_number.md`](types/_processor_number.md) |
| 314 | `_s__RTTIBaseClassDescriptor` | [`_s__rttibaseclassdescriptor.md`](types/_s__rttibaseclassdescriptor.md) |
| 315 | `_KNONVOLATILE_CONTEXT_POINTERS` | [`_knonvolatile_context_pointers.md`](types/_knonvolatile_context_pointers.md) |
| 316 | `_s__RTTICompleteObjectLocator2` | [`_s__rtticompleteobjectlocator2.md`](types/_s__rtticompleteobjectlocator2.md) |
| 317 | `std::ranges::_Distance_fn` | [`_distance_fn.md`](types/_distance_fn.md) |
| 318 | `vcrt::lock_id` | [`lock_id.md`](types/lock_id.md) |
| 319 | `tag::DISPPARAMS` | [`dispparams.md`](types/dispparams.md) |
| 320 | `tag::DOMNodeType` | [`domnodetype.md`](types/domnodetype.md) |
| 321 | `_ACTIVATION_CONTEXT_STACK` | [`_activation_context_stack.md`](types/_activation_context_stack.md) |
| 322 | `acrt::lock_and_call::__l2::_lambda_7777bce6b2f8c936911f934f8298dc43` | [`_lambda_7777bce6b2f8c936911f934f8298dc43.md`](types/_lambda_7777bce6b2f8c936911f934f8298dc43.md) |
| 323 | `std::ranges::subrange_kind` | [`subrange_kind.md`](types/subrange_kind.md) |
| 324 | `crt::locale::data_public` | [`data_public.md`](types/data_public.md) |
| 325 | `crt::qualified_locale_data_downlevel` | [`qualified_locale_data_downlevel.md`](types/qualified_locale_data_downlevel.md) |
| 326 | `std::float_round_style` | [`float_round_style.md`](types/float_round_style.md) |
| 327 | `_s__RTTIBaseClassArray` | [`_s__rttibaseclassarray.md`](types/_s__rttibaseclassarray.md) |
| 328 | `GS::HANDLER_DATA` | [`handler_data.md`](types/handler_data.md) |
| 329 | `crt::strtox::big_integer` | [`big_integer.md`](types/big_integer.md) |
| 330 | `std::_Container_base0` | [`_container_base0.md`](types/_container_base0.md) |
| 331 | `pairNode` | [`pairnode.md`](types/pairnode.md) |
| 332 | `_CUSTOM_SYSTEM_EVENT_TRIGGER_CONFIG` | [`_custom_system_event_trigger_config.md`](types/_custom_system_event_trigger_config.md) |
| 333 | `crt::stdio_output::FLAG` | [`flag.md`](types/flag.md) |
| 334 | `IMAGE::FILE_HEADER` | [`file_header.md`](types/file_header.md) |
| 335 | `scrt::narrow_environment_policy` | [`narrow_environment_policy.md`](types/narrow_environment_policy.md) |
| 336 | `CastGuardVftables` | [`castguardvftables.md`](types/castguardvftables.md) |
| 337 | `VARENUM` | [`varenum.md`](types/varenum.md) |
| 338 | `FH4::SepIPtoStateMap4` | [`sepiptostatemap4.md`](types/sepiptostatemap4.md) |
| 339 | `crt::qualified_locale_data` | [`qualified_locale_data.md`](types/qualified_locale_data.md) |
| 340 | `std::bad::alloc` | [`alloc.md`](types/alloc.md) |
| 341 | `_s_TryBlockMapEntry` | [`_s_tryblockmapentry.md`](types/_s_tryblockmapentry.md) |
| 342 | `std::weak_ordering` | [`weak_ordering.md`](types/weak_ordering.md) |
| 343 | `tag::CLIPDATA` | [`clipdata.md`](types/clipdata.md) |
| 344 | `DNameStatusNode` | [`dnamestatusnode.md`](types/dnamestatusnode.md) |
| 345 | `IMAGE::NT_HEADERS64` | [`nt_headers64.md`](types/nt_headers64.md) |
| 346 | `IRecordInfo` | [`irecordinfo.md`](types/irecordinfo.md) |
| 347 | `_CRT_DOUBLE` | [`_crt_double.md`](types/_crt_double.md) |
| 348 | `tag::VARKIND` | [`varkind.md`](types/varkind.md) |
| 349 | `acrt::fp_class` | [`fp_class.md`](types/fp_class.md) |
| 350 | `TPI_t` | [`tpi_t.md`](types/tpi_t.md) |
| 351 | `tag::CABSTR` | [`cabstr.md`](types/cabstr.md) |
| 352 | `std::bad::variant_access` | [`variant_access.md`](types/variant_access.md) |
| 353 | `FH4::IPtoStateMap4` | [`iptostatemap4.md`](types/iptostatemap4.md) |
| 354 | `tag::VersionedStream` | [`versionedstream.md`](types/versionedstream.md) |
| 355 | `crt::ctype_compatibility_data` | [`ctype_compatibility_data.md`](types/ctype_compatibility_data.md) |
| 356 | `IEnumSTATSTG` | [`ienumstatstg.md`](types/ienumstatstg.md) |
| 357 | `acrt::get_developer_information_policy::__l2::developer_information_policy_properties` | [`developer_information_policy_properties.md`](types/developer_information_policy_properties.md) |
| 358 | `__MIDL_ICodeInstall_0001` | [`__midl_icodeinstall_0001.md`](types/__midl_icodeinstall_0001.md) |
| 359 | `acrt::lowio_lock_fh_and_call::__l2::_lambda_2f1ebd5d68526518146ae959c9e734c8` | [`_lambda_2f1ebd5d68526518146ae959c9e734c8.md`](types/_lambda_2f1ebd5d68526518146ae959c9e734c8.md) |
| 360 | `acrt::lock_and_call::__l2::_lambda_aa87e3671a710a21b5dc78c0bdf72e11` | [`_lambda_aa87e3671a710a21b5dc78c0bdf72e11.md`](types/_lambda_aa87e3671a710a21b5dc78c0bdf72e11.md) |
| 361 | `acrt::lock_and_call::__l2::_lambda_410d79af7f07d98d83a3f525b3859a53` | [`_lambda_410d79af7f07d98d83a3f525b3859a53.md`](types/_lambda_410d79af7f07d98d83a3f525b3859a53.md) |
| 362 | `__FrameHandler4_` | [`__framehandler4.md`](types/__framehandler4.md) |
| 363 | `tag::IDLDESC` | [`idldesc.md`](types/idldesc.md) |
| 364 | `tag::PROPVARIANT` | [`propvariant.md`](types/propvariant.md) |
| 365 | `__std_type_info_data` | [`__std_type_info_data.md`](types/__std_type_info_data.md) |
| 366 | `tag::CLSCTX` | [`clsctx.md`](types/clsctx.md) |
| 367 | `crt::seh_guarded_call_int_` | [`seh_guarded_call_int.md`](types/seh_guarded_call_int.md) |
| 368 | `tag::CALPWSTR` | [`calpwstr.md`](types/calpwstr.md) |
| 369 | `AppPolicyWindowingModel` | [`apppolicywindowingmodel.md`](types/apppolicywindowingmodel.md) |
| 370 | `acrt::rounding_mode` | [`rounding_mode.md`](types/rounding_mode.md) |
| 371 | `_TEB_ACTIVE_FRAME` | [`_teb_active_frame.md`](types/_teb_active_frame.md) |
| 372 | `tag::CALPSTR` | [`calpstr.md`](types/calpstr.md) |
| 373 | `acrt::fenv_abstract_control` | [`fenv_abstract_control.md`](types/fenv_abstract_control.md) |
| 374 | `acrt::lock_and_call::__l2::_lambda_d80eeec6fff315bfe5c115232f3240e3` | [`_lambda_d80eeec6fff315bfe5c115232f3240e3.md`](types/_lambda_d80eeec6fff315bfe5c115232f3240e3.md) |
| 375 | `_DISPATCHER_CONTEXT` | [`_dispatcher_context.md`](types/_dispatcher_context.md) |
| 376 | `_FP128` | [`_fp128.md`](types/_fp128.md) |
| 377 | `acrt::fenv_machine_sse_control` | [`fenv_machine_sse_control.md`](types/fenv_machine_sse_control.md) |
| 378 | `std::_Basic_container_proxy_ptr12` | [`_basic_container_proxy_ptr12.md`](types/_basic_container_proxy_ptr12.md) |
| 379 | `_FPQ64` | [`_fpq64.md`](types/_fpq64.md) |
| 380 | `HWND__` | [`hwnd.md`](types/hwnd.md) |
| 381 | `ISA_AVAILABILITY` | [`isa_availability.md`](types/isa_availability.md) |
| 382 | `__MIDL_IUri_0001` | [`__midl_iuri_0001.md`](types/__midl_iuri_0001.md) |
| 383 | `_s_CatchableType` | [`_s_catchabletype.md`](types/_s_catchabletype.md) |
| 384 | `crt::lowio_text_mode` | [`lowio_text_mode.md`](types/lowio_text_mode.md) |
| 385 | `tag::VARIANT` | [`variant.md`](types/variant.md) |
| 386 | `FH4::HandlerMap4_` | [`handlermap4.md`](types/handlermap4.md) |
| 387 | `acrt::lock_and_call::__l2::_lambda_f7f22ab5edc0698d5f6905b0d3f44752` | [`_lambda_f7f22ab5edc0698d5f6905b0d3f44752.md`](types/_lambda_f7f22ab5edc0698d5f6905b0d3f44752.md) |
| 388 | `_M128A` | [`_m128a.md`](types/_m128a.md) |
| 389 | `FH4::HandlerType4` | [`handlertype4.md`](types/handlertype4.md) |
| 390 | `PdbNestedType_7004` | [`pdbnestedtype_7004.md`](types/pdbnestedtype_7004.md) |
| 391 | `crt::exit_cleanup_mode` | [`exit_cleanup_mode.md`](types/exit_cleanup_mode.md) |
| 392 | `acrt::lock_and_call::__l2::_lambda_450d765d439847d4c735a33c368b5fc0` | [`_lambda_450d765d439847d4c735a33c368b5fc0.md`](types/_lambda_450d765d439847d4c735a33c368b5fc0.md) |
| 393 | `engine::Asset_` | [`asset.md`](types/asset.md) |
| 394 | `_NT_TIB` | [`_nt_tib.md`](types/_nt_tib.md) |
| 395 | `std::_Num_float_base` | [`_num_float_base.md`](types/_num_float_base.md) |
| 396 | `FH4::Compress::RVAoffsets` | [`rvaoffsets.md`](types/rvaoffsets.md) |
| 397 | `std::nullopt_t` | [`nullopt_t.md`](types/nullopt_t.md) |
| 398 | `tag::QUERYOPTION` | [`queryoption.md`](types/queryoption.md) |
| 399 | `std::bad::array_new_length` | [`array_new_length.md`](types/array_new_length.md) |
| 400 | `FH4::IPtoStateMapEntry4` | [`iptostatemapentry4.md`](types/iptostatemapentry4.md) |
| 401 | `IMAGE::RUNTIME_FUNCTION_ENTRY` | [`runtime_function_entry.md`](types/runtime_function_entry.md) |
| 402 | `_JOBOBJECTINFOCLASS` | [`_jobobjectinfoclass.md`](types/_jobobjectinfoclass.md) |
| 403 | `_s_CatchableTypeArray` | [`_s_catchabletypearray.md`](types/_s_catchabletypearray.md) |
| 404 | `crt::internal_free_policy` | [`internal_free_policy.md`](types/internal_free_policy.md) |
| 405 | `acrt::fenv_abstract_status` | [`fenv_abstract_status.md`](types/fenv_abstract_status.md) |
| 406 | `crt::state_management::global_state_index` | [`global_state_index.md`](types/global_state_index.md) |
| 407 | `RTL::CRITICAL_SECTION` | [`critical_section.md`](types/critical_section.md) |
| 408 | `crt::hmodule_traits` | [`hmodule_traits.md`](types/hmodule_traits.md) |
| 409 | `developer_information_policy` | [`developer_information_policy.md`](types/developer_information_policy.md) |
| 410 | `_U64` | [`_u64.md`](types/_u64.md) |
| 411 | `_expandlocale_locale_name_cache` | [`_expandlocale_locale_name_cache.md`](types/_expandlocale_locale_name_cache.md) |
| 412 | `FH4::UnwindMapEntry4_` | [`unwindmapentry4.md`](types/unwindmapentry4.md) |
| 413 | `tag::DESCKIND` | [`desckind.md`](types/desckind.md) |
| 414 | `PS::WAKE_REASON` | [`wake_reason.md`](types/wake_reason.md) |
| 415 | `std::ranges::dangling` | [`dangling.md`](types/dangling.md) |
| 416 | `tag::SAFEARRAYBOUND` | [`safearraybound.md`](types/safearraybound.md) |
| 417 | `_PEB_LDR_DATA` | [`_peb_ldr_data.md`](types/_peb_ldr_data.md) |
| 418 | `__std_exception_data` | [`__std_exception_data.md`](types/__std_exception_data.md) |
| 419 | `IndirectionKind` | [`indirectionkind.md`](types/indirectionkind.md) |
| 420 | `_JUMP_BUFFER` | [`_jump_buffer.md`](types/_jump_buffer.md) |
| 421 | `_MEM_DEDICATED_ATTRIBUTE_TYPE` | [`_mem_dedicated_attribute_type.md`](types/_mem_dedicated_attribute_type.md) |
| 422 | `demangle_fixture::Calculator_` | [`calculator.md`](types/calculator.md) |
| 423 | `_s__CatchableTypeArray` | [`_s__catchabletypearray.md`](types/_s__catchabletypearray.md) |
| 424 | `_bcp47_section` | [`_bcp47_section.md`](types/_bcp47_section.md) |
| 425 | `std::ranges::_Advance_fn` | [`_advance_fn.md`](types/_advance_fn.md) |
| 426 | `acrt::fenv_machine_sse_status` | [`fenv_machine_sse_status.md`](types/fenv_machine_sse_status.md) |
| 427 | `tag::CACLSID` | [`caclsid.md`](types/caclsid.md) |
| 428 | `_commit::__l2::_lambda_38ce7e780aa69e748d6df282ebc68efe` | [`_lambda_38ce7e780aa69e748d6df282ebc68efe.md`](types/_lambda_38ce7e780aa69e748d6df282ebc68efe.md) |
| 429 | `std::_Unused_parameter` | [`_unused_parameter.md`](types/_unused_parameter.md) |
| 430 | `FH4::TryBlockMap4_` | [`tryblockmap4.md`](types/tryblockmap4.md) |
| 431 | `tag::AR_STATE` | [`ar_state.md`](types/ar_state.md) |
| 432 | `_SYSTEMTIME` | [`_systemtime.md`](types/_systemtime.md) |
| 433 | `_FILETIME` | [`_filetime.md`](types/_filetime.md) |
| 434 | `tag::CADBL` | [`cadbl.md`](types/cadbl.md) |
| 435 | `std::pair_FH4_TryBlockMap4_iterator_FH4_TryBlockMap4_iterator` | [`pair_fh4_tryblockmap4_iterator_fh4_tryblockmap4_iterator.md`](types/pair_fh4_tryblockmap4_iterator_fh4_tryblockmap4_iterator.md) |
| 436 | `FT` | [`ft.md`](types/ft.md) |
| 437 | `std::endian` | [`endian.md`](types/endian.md) |
| 438 | `_onexit_table_t` | [`_onexit_table_t.md`](types/_onexit_table_t.md) |
| 439 | `std::in_place_t` | [`in_place_t.md`](types/in_place_t.md) |
| 440 | `__m128i` | [`__m128i.md`](types/__m128i.md) |
| 441 | `EngineConfig_` | [`engineconfig.md`](types/engineconfig.md) |
| 442 | `RTL::USER_PROCESS_PARAMETERS` | [`user_process_parameters.md`](types/user_process_parameters.md) |
| 443 | `_bcp47_section_delimiter` | [`_bcp47_section_delimiter.md`](types/_bcp47_section_delimiter.md) |
| 444 | `_MACHINE_ATTRIBUTES` | [`_machine_attributes.md`](types/_machine_attributes.md) |
| 445 | `PdbNestedType_10143` | [`pdbnestedtype_10143.md`](types/pdbnestedtype_10143.md) |
| 446 | `std::ranges::_Next_fn` | [`_next_fn.md`](types/_next_fn.md) |
| 447 | `PacketControlFlags_` | [`packetcontrolflags.md`](types/packetcontrolflags.md) |
| 448 | `_SYSTEM_POOL_LIMIT_MEM_TYPE` | [`_system_pool_limit_mem_type.md`](types/_system_pool_limit_mem_type.md) |
| 449 | `type::info_node` | [`info_node.md`](types/info_node.md) |
| 450 | `tag::COINITBASE` | [`coinitbase.md`](types/coinitbase.md) |
| 451 | `std::_Distance_unknown` | [`_distance_unknown.md`](types/_distance_unknown.md) |
| 452 | `std::bad::cast` | [`cast.md`](types/cast.md) |
| 453 | `acrt::lock_and_call::__l2::_lambda_38119f0e861e05405d8a144b9b982f0a` | [`_lambda_38119f0e861e05405d8a144b9b982f0a.md`](types/_lambda_38119f0e861e05405d8a144b9b982f0a.md) |
| 454 | `std::nested_exception` | [`nested_exception.md`](types/nested_exception.md) |
| 455 | `_FPIEEE_EXCEPTION_FLAGS` | [`_fpieee_exception_flags.md`](types/_fpieee_exception_flags.md) |
| 456 | `FH4::FuncInfo4` | [`funcinfo4.md`](types/funcinfo4.md) |
| 457 | `scrt::wide_environment_policy` | [`wide_environment_policy.md`](types/wide_environment_policy.md) |
| 458 | `acrt::has_trailing_digits` | [`has_trailing_digits.md`](types/has_trailing_digits.md) |
| 459 | `tag::CAUI` | [`caui.md`](types/caui.md) |
| 460 | `tag::CABSTRBLOB` | [`cabstrblob.md`](types/cabstrblob.md) |
| 461 | `_EXCEPTION_RECORD` | [`_exception_record.md`](types/_exception_record.md) |
| 462 | `tag::TYSPEC` | [`tyspec.md`](types/tyspec.md) |
| 463 | `acrt::precision_style` | [`precision_style.md`](types/precision_style.md) |
| 464 | `_STARTUPINFOW` | [`_startupinfow.md`](types/_startupinfow.md) |
| 465 | `_CONTEXT` | [`_context.md`](types/_context.md) |
| 466 | `tag::CASCODE` | [`cascode.md`](types/cascode.md) |
| 467 | `_UNWIND_CODE` | [`_unwind_code.md`](types/_unwind_code.md) |
| 468 | `_STARTUPINFOA` | [`_startupinfoa.md`](types/_startupinfoa.md) |
| 469 | `scrt::no_argv_policy` | [`no_argv_policy.md`](types/no_argv_policy.md) |
| 470 | `_ULARGE_INTEGER` | [`_ularge_integer.md`](types/_ularge_integer.md) |
| 471 | `std::_Container_proxy` | [`_container_proxy.md`](types/_container_proxy.md) |
| 472 | `_SLIST_ENTRY` | [`_slist_entry.md`](types/_slist_entry.md) |
| 473 | `_STRING` | [`_string.md`](types/_string.md) |
| 474 | `RTL::ACTIVATION_CONTEXT_STACK_FRAME` | [`activation_context_stack_frame.md`](types/activation_context_stack_frame.md) |
| 475 | `HWINSTA__` | [`hwinsta.md`](types/hwinsta.md) |
| 476 | `_FPIEEE_RECORD` | [`_fpieee_record.md`](types/_fpieee_record.md) |
| 477 | `_SECURITY_ATTRIBUTES` | [`_security_attributes.md`](types/_security_attributes.md) |
| 478 | `__m256i` | [`__m256i.md`](types/__m256i.md) |
| 479 | `_SETJMP_FLOAT128` | [`_setjmp_float128.md`](types/_setjmp_float128.md) |
| 480 | `_POWER_LIMIT_TYPES` | [`_power_limit_types.md`](types/_power_limit_types.md) |
| 481 | `construct_ptd::__l2::_lambda_92619d2358a28f41a33ba319515a20b9` | [`_lambda_92619d2358a28f41a33ba319515a20b9.md`](types/_lambda_92619d2358a28f41a33ba319515a20b9.md) |
| 482 | `_s__ThrowInfo` | [`_s__throwinfo.md`](types/_s__throwinfo.md) |
| 483 | `tag::ELEMDESC` | [`elemdesc.md`](types/elemdesc.md) |
| 484 | `_s__CatchableType` | [`_s__catchabletype.md`](types/_s__catchabletype.md) |
| 485 | `std::_Compare_ncmp` | [`_compare_ncmp.md`](types/_compare_ncmp.md) |
| 486 | `crt::public_free_policy` | [`public_free_policy.md`](types/public_free_policy.md) |
| 487 | `crt::exit_return_mode` | [`exit_return_mode.md`](types/exit_return_mode.md) |
| 488 | `acrt::get_windowing_model_policy::__l2::windowing_model_policy_properties` | [`windowing_model_policy_properties.md`](types/windowing_model_policy_properties.md) |
| 489 | `_s_HandlerType` | [`_s_handlertype.md`](types/_s_handlertype.md) |
| 490 | `RTL::CRITICAL_SECTION_DEBUG` | [`critical_section_debug.md`](types/critical_section_debug.md) |
| 491 | `tag::CAFLT` | [`caflt.md`](types/caflt.md) |
| 492 | `crt::stdio_output::formatting_buffer` | [`formatting_buffer.md`](types/formatting_buffer.md) |
| 493 | `_RS5_IMAGE_LOAD_CONFIG_DIRECTORY64` | [`_rs5_image_load_config_directory64.md`](types/_rs5_image_load_config_directory64.md) |
| 494 | `FH4::HandlerTypeHeader::contType` | [`conttype.md`](types/conttype.md) |
| 495 | `std::__non_rtti_object` | [`__non_rtti_object.md`](types/__non_rtti_object.md) |
| 496 | `acrt::lowio_lock_fh_and_call::__l2::_lambda_ad8af0d99a0adf03d037d7dffe354bb5` | [`_lambda_ad8af0d99a0adf03d037d7dffe354bb5.md`](types/_lambda_ad8af0d99a0adf03d037d7dffe354bb5.md) |
| 497 | `_TEB_ACTIVE_FRAME_CONTEXT` | [`_teb_active_frame_context.md`](types/_teb_active_frame_context.md) |
| 498 | `crt::strtox::multiply_by_power_of_ten::__l2::unpack_index` | [`unpack_index.md`](types/unpack_index.md) |
| 499 | `vcrt::ptd` | [`ptd.md`](types/ptd.md) |
| 500 | `FrameInfo` | [`frameinfo.md`](types/frameinfo.md) |
| 501 | `crt::locale::refcount` | [`refcount.md`](types/refcount.md) |
| 502 | `std::_Compare_ord` | [`_compare_ord.md`](types/_compare_ord.md) |
| 503 | `tag::TYPEKIND` | [`typekind.md`](types/typekind.md) |
| 504 | `acrt::lock_and_call::__l2::_lambda_601a2a7da3b7a96e9554ac7215c4b07c` | [`_lambda_601a2a7da3b7a96e9554ac7215c4b07c.md`](types/_lambda_601a2a7da3b7a96e9554ac7215c4b07c.md) |
| 505 | `PdbFunctionType_12773` | [`pdbfunctiontype_12773.md`](types/pdbfunctiontype_12773.md) |
| 506 | `PdbFunctionType_12785` | [`pdbfunctiontype_12785.md`](types/pdbfunctiontype_12785.md) |
| 507 | `PdbFunctionType_4153` | [`pdbfunctiontype_4153.md`](types/pdbfunctiontype_4153.md) |
| 508 | `PdbFunctionType_4196` | [`pdbfunctiontype_4196.md`](types/pdbfunctiontype_4196.md) |
| 509 | `PdbFunctionType_4219` | [`pdbfunctiontype_4219.md`](types/pdbfunctiontype_4219.md) |
| 510 | `PdbFunctionType_4257` | [`pdbfunctiontype_4257.md`](types/pdbfunctiontype_4257.md) |
| 511 | `PdbFunctionType_4414` | [`pdbfunctiontype_4414.md`](types/pdbfunctiontype_4414.md) |
| 512 | `PdbFunctionType_4459` | [`pdbfunctiontype_4459.md`](types/pdbfunctiontype_4459.md) |
| 513 | `PdbFunctionType_4718` | [`pdbfunctiontype_4718.md`](types/pdbfunctiontype_4718.md) |
| 514 | `PdbFunctionType_4722` | [`pdbfunctiontype_4722.md`](types/pdbfunctiontype_4722.md) |
| 515 | `PdbFunctionType_4729` | [`pdbfunctiontype_4729.md`](types/pdbfunctiontype_4729.md) |
| 516 | `PdbFunctionType_5473` | [`pdbfunctiontype_5473.md`](types/pdbfunctiontype_5473.md) |
| 517 | `PdbFunctionType_5508` | [`pdbfunctiontype_5508.md`](types/pdbfunctiontype_5508.md) |
| 518 | `PdbFunctionType_5863` | [`pdbfunctiontype_5863.md`](types/pdbfunctiontype_5863.md) |
| 519 | `PdbFunctionType_7560` | [`pdbfunctiontype_7560.md`](types/pdbfunctiontype_7560.md) |
| 520 | `PdbFunctionType_7588` | [`pdbfunctiontype_7588.md`](types/pdbfunctiontype_7588.md) |
| 521 | `PdbFunctionType_8198` | [`pdbfunctiontype_8198.md`](types/pdbfunctiontype_8198.md) |
| 522 | `PdbFunctionType_9444` | [`pdbfunctiontype_9444.md`](types/pdbfunctiontype_9444.md) |
| 523 | `wchar_t` | [`wchar_t.md`](types/wchar_t.md) |
| 524 | `Player` | [`player.md`](types/player.md) |
| 525 | `PlayerCallback` | [`playercallback.md`](types/playercallback.md) |
| 526 | `PlayerId` | [`playerid.md`](types/playerid.md) |
| 527 | `PlayerKind` | [`playerkind.md`](types/playerkind.md) |
| 528 | `uint1` | [`uint1.md`](types/uint1.md) |
| 529 | `uint2` | [`uint2.md`](types/uint2.md) |
| 530 | `uint32_t` | [`uint32_t.md`](types/uint32_t.md) |
| 531 | `uint4` | [`uint4.md`](types/uint4.md) |
| 532 | `uint64_t` | [`uint64_t.md`](types/uint64_t.md) |
| 533 | `uint8` | [`uint8.md`](types/uint8.md) |
| 534 | `undefined` | [`undefined.md`](types/undefined.md) |
| 535 | `undefined1` | [`undefined1.md`](types/undefined1.md) |
| 536 | `undefined2` | [`undefined2.md`](types/undefined2.md) |
| 537 | `undefined4` | [`undefined4.md`](types/undefined4.md) |
| 538 | `undefined8` | [`undefined8.md`](types/undefined8.md) |
| 539 | `void_t` | [`void_t.md`](types/void_t.md) |

- Current types reported: `539`
- Type report files: `524`
- Pointer and array wrapper types are omitted.
- Type order: stable type ID ascending; same-name types share one report file.

## Generated functions

| # | Name | Entry address | Original instructions | P-code operations | Report |
| ---: | --- | --- | ---: | ---: | --- |
| 1 | `filler_engine_a` | `0x140001000` | 4 | 16 | [`filler_engine_a.md`](filler_engine_a.md) |
| 2 | `filler_engine_b` | `0x140001020` | 4 | 16 | [`filler_engine_b.md`](filler_engine_b.md) |
| 3 | `filler_engine_c` | `0x140001040` | 4 | 16 | [`filler_engine_c.md`](filler_engine_c.md) |
| 4 | `filler_engine_d` | `0x140001060` | 4 | 16 | [`filler_engine_d.md`](filler_engine_d.md) |
| 5 | `demangle_fixture::Calculator::add` | `0x140001070` | 4 | 10 | [`demangle_fixture__Calculator__add.md`](demangle_fixture__Calculator__add.md) |
| 6 | `demangle_fixture::Calculator::scale` | `0x140001090` | 4 | 10 | [`demangle_fixture__Calculator__scale.md`](demangle_fixture__Calculator__scale.md) |
| 7 | `overload_fixture::combine` | `0x1400010B0` | 3 | 16 | [`overload_fixture__combine__1400010B0.md`](overload_fixture__combine__1400010B0.md) |
| 8 | `overload_fixture::combine_` | `0x1400010C0` | 4 | 6 | [`overload_fixture__combine__1400010C0.md`](overload_fixture__combine__1400010C0.md) |
| 9 | `callback_add` | `0x1400010E0` | 2 | 6 | [`callback_add.md`](callback_add.md) |
| 10 | `callback_rotate` | `0x1400010F0` | 3 | 29 | [`callback_rotate.md`](callback_rotate.md) |
| 11 | `callback_mask` | `0x140001100` | 4 | 25 | [`callback_mask.md`](callback_mask.md) |
| 12 | `overloaded_sum` | `0x140001120` | 3 | 16 | [`overloaded_sum.md`](overloaded_sum.md) |
| 13 | `overloaded_sum_float` | `0x140001130` | 4 | 6 | [`overloaded_sum_float.md`](overloaded_sum_float.md) |
| 14 | `recursive_score` | `0x140001150` | 15 | 83 | [`recursive_score.md`](recursive_score.md) |
| 15 | `mutual_alpha` | `0x140001180` | 11 | 68 | [`mutual_alpha.md`](mutual_alpha.md) |
| 16 | `mutual_beta` | `0x1400011B0` | 11 | 69 | [`mutual_beta.md`](mutual_beta.md) |
| 17 | `switch_mode` | `0x1400011E0` | 25 | 67 | [`switch_mode.md`](switch_mode.md) |
| 18 | `sparse_mode` | `0x140001260` | 13 | 60 | [`sparse_mode.md`](sparse_mode.md) |
| 19 | `invoke_callback` | `0x140001290` | 6 | 20 | [`invoke_callback.md`](invoke_callback.md) |
| 20 | `update_entity` | `0x1400012B0` | 19 | 71 | [`update_entity.md`](update_entity.md) |
| 21 | `update_entity_pointer` | `0x140001300` | 6 | 27 | [`update_entity_pointer.md`](update_entity_pointer.md) |
| 22 | `snapshot::damage` | `0x140001320` | 8 | 35 | [`snapshot__damage.md`](snapshot__damage.md) |
| 23 | `engine::abort` | `0x140001340` | 5 | 14 | [`engine__abort.md`](engine__abort.md) |
| 24 | `abort_path_one` | `0x140001360` | 10 | 49 | [`abort_path_one.md`](abort_path_one.md) |
| 25 | `abort_path_two` | `0x140001390` | 10 | 50 | [`abort_path_two.md`](abort_path_two.md) |
| 26 | `abort_path_three` | `0x1400013C0` | 10 | 50 | [`abort_path_three.md`](abort_path_three.md) |
| 27 | `resource_lookup` | `0x1400013F0` | 27 | 104 | [`resource_lookup.md`](resource_lookup.md) |
| 28 | `system_calls` | `0x140001470` | 10 | 43 | [`system_calls.md`](system_calls.md) |
| 29 | `snapshot::kernel_api` | `0x1400014B0` | 9 | 54 | [`snapshot__kernel_api.md`](snapshot__kernel_api.md) |
| 30 | `snapshot::kernel_filetime` | `0x1400014D0` | 15 | 85 | [`snapshot__kernel_filetime.md`](snapshot__kernel_filetime.md) |
| 31 | `snapshot::kernel_heap_publish` | `0x140001500` | 16 | 74 | [`snapshot__kernel_heap_publish.md`](snapshot__kernel_heap_publish.md) |
| 32 | `snapshot::kernel_heap_graph_publish` | `0x140001550` | 27 | 116 | [`snapshot__kernel_heap_graph_publish.md`](snapshot__kernel_heap_graph_publish.md) |
| 33 | `snapshot::kernel_api_tail` | `0x1400015C0` | 1 | 1 | [`snapshot__kernel_api_tail.md`](snapshot__kernel_api_tail.md) |
| 34 | `snapshot::global_write_helper` | `0x1400015D0` | 6 | 35 | [`snapshot__global_write_helper.md`](snapshot__global_write_helper.md) |
| 35 | `snapshot::global_write_caller` | `0x1400015F0` | 5 | 34 | [`snapshot__global_write_caller.md`](snapshot__global_write_caller.md) |
| 36 | `snapshot::compare_ints` | `0x140001610` | 9 | 47 | [`snapshot__compare_ints.md`](snapshot__compare_ints.md) |
| 37 | `snapshot::static_qsort` | `0x140001630` | 49 | 227 | [`snapshot__static_qsort.md`](snapshot__static_qsort.md) |
| 38 | `snapshot::nested_leaf` | `0x1400016D0` | 27 | 157 | [`snapshot__nested_leaf.md`](snapshot__nested_leaf.md) |
| 39 | `snapshot::nested_control_flow` | `0x140001720` | 91 | 448 | [`snapshot__nested_control_flow.md`](snapshot__nested_control_flow.md) |
| 40 | `snapshot::pointer_retarget` | `0x140001840` | 17 | 77 | [`snapshot__pointer_retarget.md`](snapshot__pointer_retarget.md) |
| 41 | `shutdown_engine` | `0x140001890` | 4 | 18 | [`shutdown_engine.md`](shutdown_engine.md) |
| 42 | `engine::tick` | `0x1400018B0` | 148 | 528 | [`engine__tick.md`](engine__tick.md) |
| 43 | `update_packet_control_flags` | `0x140001B40` | 49 | 502 | [`update_packet_control_flags.md`](update_packet_control_flags.md) |
| 44 | `snapshot::eight_argument_callee` | `0x140001BD0` | 8 | 83 | [`snapshot__eight_argument_callee.md`](snapshot__eight_argument_callee.md) |
| 45 | `snapshot::eight_argument_caller` | `0x140001BF0` | 13 | 61 | [`snapshot__eight_argument_caller.md`](snapshot__eight_argument_caller.md) |
| 46 | `fixture_entry` | `0x140001C30` | 125 | 431 | [`fixture_entry.md`](fixture_entry.md) |
| 47 | `engine::Asset::Asset` | `0x140001EB0` | 5 | 10 | [`engine__Asset__Asset.md`](engine__Asset__Asset.md) |
| 48 | `engine::Entity::Entity` | `0x140001ED0` | 6 | 13 | [`engine__Entity__Entity.md`](engine__Entity__Entity.md) |
| 49 | `engine::Ped::Ped` | `0x140001EF0` | 14 | 47 | [`engine__Ped__Ped.md`](engine__Ped__Ped.md) |
| 50 | `engine::Player::Player` | `0x140001F20` | 12 | 43 | [`engine__Player__Player.md`](engine__Player__Player.md) |
| 51 | `engine::ScriptAsset::ScriptAsset` | `0x140001F50` | 14 | 47 | [`engine__ScriptAsset__ScriptAsset.md`](engine__ScriptAsset__ScriptAsset.md) |
| 52 | `engine::TextureAsset::TextureAsset` | `0x140001F80` | 18 | 58 | [`engine__TextureAsset__TextureAsset.md`](engine__TextureAsset__TextureAsset.md) |
| 53 | `engine::Vehicle::Vehicle` | `0x140001FC0` | 14 | 47 | [`engine__Vehicle__Vehicle.md`](engine__Vehicle__Vehicle.md) |
| 54 | `engine::Asset::_Asset` | `0x140001FF0` | 3 | 6 | [`engine__Asset___Asset.md`](engine__Asset___Asset.md) |
| 55 | `engine::Entity::_Entity` | `0x140002000` | 3 | 6 | [`engine__Entity___Entity.md`](engine__Entity___Entity.md) |
| 56 | `engine::Ped::_Ped` | `0x140002010` | 4 | 7 | [`engine__Ped___Ped.md`](engine__Ped___Ped.md) |
| 57 | `engine::Player::_Player` | `0x140002030` | 4 | 7 | [`engine__Player___Player.md`](engine__Player___Player.md) |
| 58 | `engine::ScriptAsset::_ScriptAsset` | `0x140002050` | 1 | 1 | [`engine__ScriptAsset___ScriptAsset.md`](engine__ScriptAsset___ScriptAsset.md) |
| 59 | `engine::TextureAsset::_TextureAsset` | `0x140002060` | 1 | 1 | [`engine__TextureAsset___TextureAsset.md`](engine__TextureAsset___TextureAsset.md) |
| 60 | `engine::Vehicle::_Vehicle` | `0x140002070` | 4 | 7 | [`engine__Vehicle___Vehicle.md`](engine__Vehicle___Vehicle.md) |
| 61 | `engine::ScriptAsset::checksum` | `0x140002090` | 4 | 36 | [`engine__ScriptAsset__checksum.md`](engine__ScriptAsset__checksum.md) |
| 62 | `engine::Ped::damage` | `0x1400020A0` | 2 | 20 | [`engine__Ped__damage.md`](engine__Ped__damage.md) |
| 63 | `engine::Entity::kind` | `0x1400020B0` | 2 | 4 | [`engine__Entity__kind.md`](engine__Entity__kind.md) |
| 64 | `engine::Ped::kind` | `0x1400020C0` | 2 | 4 | [`engine__Ped__kind.md`](engine__Ped__kind.md) |
| 65 | `engine::Player::kind` | `0x1400020D0` | 2 | 4 | [`engine__Player__kind.md`](engine__Player__kind.md) |
| 66 | `engine::Vehicle::kind` | `0x1400020E0` | 2 | 4 | [`engine__Vehicle__kind.md`](engine__Vehicle__kind.md) |
| 67 | `engine::Vehicle::refuel` | `0x1400020F0` | 2 | 20 | [`engine__Vehicle__refuel.md`](engine__Vehicle__refuel.md) |
| 68 | `engine::Player::select_weapon` | `0x140002100` | 2 | 6 | [`engine__Player__select_weapon.md`](engine__Player__select_weapon.md) |
| 69 | `engine::Asset::size` | `0x140002110` | 2 | 7 | [`engine__Asset__size.md`](engine__Asset__size.md) |
| 70 | `engine::ScriptAsset::size` | `0x140002120` | 8 | 46 | [`engine__ScriptAsset__size.md`](engine__ScriptAsset__size.md) |
| 71 | `engine::TextureAsset::size` | `0x140002140` | 10 | 51 | [`engine__TextureAsset__size.md`](engine__TextureAsset__size.md) |
| 72 | `engine::Entity::update` | `0x140002160` | 7 | 44 | [`engine__Entity__update.md`](engine__Entity__update.md) |
| 73 | `engine::Ped::update` | `0x140002180` | 12 | 87 | [`engine__Ped__update.md`](engine__Ped__update.md) |
| 74 | `engine::Player::update` | `0x1400021B0` | 14 | 71 | [`engine__Player__update.md`](engine__Player__update.md) |
| 75 | `engine::Vehicle::update` | `0x1400021E0` | 14 | 92 | [`engine__Vehicle__update.md`](engine__Vehicle__update.md) |
| 76 | `exception_throwing_fixture` | `0x140002220` | 10 | 42 | [`exception_throwing_fixture.md`](exception_throwing_fixture.md) |
| 77 | `exception_handling_fixture` | `0x140002250` | 5 | 25 | [`exception_handling_fixture.md`](exception_handling_fixture.md) |
| 78 | `type::info::scalar_deleting_destructor` | `0x14000226C` | 13 | 47 | [`type__info__scalar_deleting_destructor.md`](type__info__scalar_deleting_destructor.md) |
| 79 | `operator_delete` | `0x140002298` | 1 | 1 | [`operator_delete__140002298.md`](operator_delete__140002298.md) |
| 80 | `operator_delete_` | `0x1400022A0` | 1 | 1 | [`operator_delete__1400022A0.md`](operator_delete__1400022A0.md) |
| 81 | `qsort` | `0x1400022B0` | 263 | 1109 | [`qsort.md`](qsort.md) |
| 82 | `free` | `0x140002650` | 1 | 1 | [`free.md`](free.md) |
| 83 | `crt::cached_ptd_host::get_raw_ptd` | `0x140002658` | 29 | 132 | [`crt__cached_ptd_host__get_raw_ptd.md`](crt__cached_ptd_host__get_raw_ptd.md) |
| 84 | `crt::cached_ptd_host::get_raw_ptd_noexit` | `0x1400026C0` | 30 | 113 | [`crt__cached_ptd_host__get_raw_ptd_noexit.md`](crt__cached_ptd_host__get_raw_ptd_noexit.md) |
| 85 | `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value` | `0x14000272C` | 22 | 89 | [`crt__state_management__dual__state__global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsig__AF384D8FA9C97C0C.md`](crt__state_management__dual__state__global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsig__AF384D8FA9C97C0C.md) |
| 86 | `acrt::call_reportfault` | `0x140002778` | 86 | 366 | [`acrt__call_reportfault.md`](acrt__call_reportfault.md) |
| 87 | `_invalid_parameter` | `0x1400028E8` | 39 | 181 | [`_invalid_parameter.md`](_invalid_parameter.md) |
| 88 | `_invalid_parameter_internal` | `0x140002984` | 49 | 174 | [`_invalid_parameter_internal.md`](_invalid_parameter_internal.md) |
| 89 | `_invalid_parameter_noinfo` | `0x140002A3C` | 9 | 79 | [`_invalid_parameter_noinfo.md`](_invalid_parameter_noinfo.md) |
| 90 | `_invoke_watson` | `0x140002A5C` | 16 | 51 | [`_invoke_watson.md`](_invoke_watson.md) |
| 91 | `acrt::errno_from_os_error` | `0x140002AA4` | 60 | 243 | [`acrt__errno_from_os_error.md`](acrt__errno_from_os_error.md) |
| 92 | `acrt::errno_map_os_error_ptd` | `0x140002B74` | 11 | 44 | [`acrt__errno_map_os_error_ptd.md`](acrt__errno_map_os_error_ptd.md) |
| 93 | `__doserrno` | `0x140002B98` | 9 | 48 | [`__doserrno.md`](__doserrno.md) |
| 94 | `_errno` | `0x140002BBC` | 9 | 48 | [`_errno.md`](_errno.md) |
| 95 | `guard::check_icall` | `0x140002BE0` | 6 | 26 | [`guard__check_icall.md`](guard__check_icall.md) |
| 96 | `_free_base` | `0x140002C00` | 19 | 81 | [`_free_base.md`](_free_base.md) |
| 97 | `select_heap` | `0x140002C50` | 2 | 4 | [`select_heap.md`](select_heap.md) |
| 98 | `abort` | `0x140002C58` | 20 | 66 | [`abort.md`](abort.md) |
| 99 | `crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__` | `0x140002CB0` | 19 | 74 | [`crt__seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___l__87720E1BAD511F0F.md`](crt__seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___l__87720E1BAD511F0F.md) |
| 100 | `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__` | `0x140002CF0` | 22 | 65 | [`crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md`](crt__seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___l__5E4413EF41150612.md) |
| 101 | `construct_ptd_array` | `0x140002D38` | 48 | 143 | [`construct_ptd_array.md`](construct_ptd_array.md) |
| 102 | `internal_get_ptd_head_slow` | `0x140002E08` | 51 | 204 | [`internal_get_ptd_head_slow.md`](internal_get_ptd_head_slow.md) |
| 103 | `replace_current_thread_locale_nolock` | `0x140002EC0` | 27 | 112 | [`replace_current_thread_locale_nolock.md`](replace_current_thread_locale_nolock.md) |
| 104 | `acrt::getptd` | `0x140002F28` | 7 | 37 | [`acrt__getptd.md`](acrt__getptd.md) |
| 105 | `acrt::getptd_head` | `0x140002F44` | 19 | 90 | [`acrt__getptd_head.md`](acrt__getptd_head.md) |
| 106 | `acrt::getptd_noexit` | `0x140002F88` | 43 | 163 | [`acrt__getptd_noexit.md`](acrt__getptd_noexit.md) |
| 107 | `acrt::getptd_noexit_explicit` | `0x140003018` | 27 | 122 | [`acrt__getptd_noexit_explicit.md`](acrt__getptd_noexit_explicit.md) |
| 108 | `crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__` | `0x140003080` | 30 | 102 | [`crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md`](crt__seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___l__D50540C1AECF862F.md) |
| 109 | `acrt::set_locale_changed` | `0x1400030F0` | 3 | 9 | [`acrt__set_locale_changed.md`](acrt__set_locale_changed.md) |
| 110 | `acrt::uninitialize_locale_` | `0x1400030FC` | 12 | 40 | [`acrt__uninitialize_locale.md`](acrt__uninitialize_locale.md) |
| 111 | `_get_heap_handle` | `0x140003130` | 2 | 4 | [`_get_heap_handle.md`](_get_heap_handle.md) |
| 112 | `acrt::initialize_heap` | `0x140003140` | 7 | 37 | [`acrt__initialize_heap.md`](acrt__initialize_heap.md) |
| 113 | `acrt::uninitialize_heap` | `0x140003170` | 3 | 13 | [`acrt__uninitialize_heap.md`](acrt__uninitialize_heap.md) |
| 114 | `acrt::getheap` | `0x140003190` | 2 | 4 | [`acrt__getheap.md`](acrt__getheap.md) |
| 115 | `crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__` | `0x140003198` | 18 | 55 | [`crt__seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___l__674983331B1D8E86.md`](crt__seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___l__674983331B1D8E86.md) |
| 116 | `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__` | `0x1400031D0` | 48 | 218 | [`_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md`](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator.md) |
| 117 | `common::exit_` | `0x140003290` | 64 | 273 | [`common__exit.md`](common__exit.md) |
| 118 | `exit_or_terminate_process` | `0x140003374` | 14 | 49 | [`exit_or_terminate_process.md`](exit_or_terminate_process.md) |
| 119 | `try_cor_exit_process` | `0x1400033A4` | 26 | 115 | [`try_cor_exit_process.md`](try_cor_exit_process.md) |
| 120 | `_exit` | `0x140003408` | 3 | 14 | [`_exit.md`](_exit.md) |
| 121 | `crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__` | `0x140003414` | 21 | 97 | [`crt__seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d__79E6EE6E01232965.md`](crt__seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d__79E6EE6E01232965.md) |
| 122 | `acrt::get_sigabrt_handler_` | `0x14000345C` | 12 | 40 | [`acrt__get_sigabrt_handler.md`](acrt__get_sigabrt_handler.md) |
| 123 | `raise` | `0x14000348C` | 173 | 886 | [`raise.md`](raise.md) |
| 124 | `_calloc_base` | `0x1400036F0` | 36 | 155 | [`_calloc_base.md`](_calloc_base.md) |
| 125 | `acrt::add_locale_ref` | `0x140003768` | 37 | 244 | [`acrt__add_locale_ref.md`](acrt__add_locale_ref.md) |
| 126 | `acrt::free_locale` | `0x1400037F4` | 89 | 386 | [`acrt__free_locale.md`](acrt__free_locale.md) |
| 127 | `acrt::locale::add_lc_time_reference` | `0x14000396C` | 11 | 58 | [`acrt__locale__add_lc_time_reference.md`](acrt__locale__add_lc_time_reference.md) |
| 128 | `acrt::locale::free_lc_time_if_unreferenced` | `0x140003994` | 18 | 73 | [`acrt__locale__free_lc_time_if_unreferenced.md`](acrt__locale__free_lc_time_if_unreferenced.md) |
| 129 | `acrt::locale::release_lc_time_reference` | `0x1400039CC` | 11 | 67 | [`acrt__locale__release_lc_time_reference.md`](acrt__locale__release_lc_time_reference.md) |
| 130 | `acrt::release_locale_ref` | `0x1400039F4` | 43 | 301 | [`acrt__release_locale_ref.md`](acrt__release_locale_ref.md) |
| 131 | `acrt::update_thread_locale_data` | `0x140003A9C` | 29 | 96 | [`acrt__update_thread_locale_data.md`](acrt__update_thread_locale_data.md) |
| 132 | `_updatetlocinfoEx_nolock` | `0x140003B0C` | 33 | 132 | [`_updatetlocinfoEx_nolock.md`](_updatetlocinfoEx_nolock.md) |
| 133 | `acrt::lock` | `0x140003B74` | 5 | 9 | [`acrt__lock.md`](acrt__lock.md) |
| 134 | `acrt::unlock` | `0x140003B90` | 5 | 9 | [`acrt__unlock.md`](acrt__unlock.md) |
| 135 | `try_get_function_slow` | `0x140003BAC` | 113 | 447 | [`try_get_function_slow.md`](try_get_function_slow.md) |
| 136 | `acrt::AppPolicyGetProcessTerminationMethodInternal` | `0x140003D60` | 24 | 88 | [`acrt__AppPolicyGetProcessTerminationMethodInternal.md`](acrt__AppPolicyGetProcessTerminationMethodInternal.md) |
| 137 | `acrt::FlsGetValue` | `0x140003DBC` | 1 | 1 | [`acrt__FlsGetValue.md`](acrt__FlsGetValue.md) |
| 138 | `acrt::FlsGetValue2` | `0x140003DC4` | 2 | 2 | [`acrt__FlsGetValue2.md`](acrt__FlsGetValue2.md) |
| 139 | `acrt::FlsSetValue` | `0x140003DD0` | 1 | 1 | [`acrt__FlsSetValue.md`](acrt__FlsSetValue.md) |
| 140 | `acrt::InitializeCriticalSectionEx` | `0x140003DD8` | 1 | 1 | [`acrt__InitializeCriticalSectionEx.md`](acrt__InitializeCriticalSectionEx.md) |
| 141 | `acrt::LCMapStringEx` | `0x140003DE0` | 57 | 175 | [`acrt__LCMapStringEx.md`](acrt__LCMapStringEx.md) |
| 142 | `acrt::LocaleNameToLCID` | `0x140003ED4` | 27 | 90 | [`acrt__LocaleNameToLCID.md`](acrt__LocaleNameToLCID.md) |
| 143 | `crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` | `0x140003F38` | 122 | 518 | [`crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md`](crt__seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___l__8E919DACE4C44628.md) |
| 144 | `_LocaleUpdate::_LocaleUpdate` | `0x140004108` | 41 | 145 | [`_LocaleUpdate___LocaleUpdate.md`](_LocaleUpdate___LocaleUpdate.md) |
| 145 | `getSystemCP` | `0x1400041A4` | 31 | 145 | [`getSystemCP.md`](getSystemCP.md) |
| 146 | `setSBCS` | `0x140004224` | 38 | 178 | [`setSBCS.md`](setSBCS.md) |
| 147 | `setSBUpLow` | `0x1400042BC` | 132 | 635 | [`setSBUpLow.md`](setSBUpLow.md) |
| 148 | `setmbcp_internal_` | `0x1400044B4` | 157 | 636 | [`setmbcp_internal.md`](setmbcp_internal.md) |
| 149 | `update_thread_multibyte_data_internal_` | `0x140004724` | 47 | 208 | [`update_thread_multibyte_data_internal.md`](update_thread_multibyte_data_internal.md) |
| 150 | `acrt::initialize_multibyte` | `0x1400047DC` | 19 | 51 | [`acrt__initialize_multibyte.md`](acrt__initialize_multibyte.md) |
| 151 | `acrt::update_thread_multibyte_data` | `0x14000483C` | 6 | 24 | [`acrt__update_thread_multibyte_data.md`](acrt__update_thread_multibyte_data.md) |
| 152 | `_setmbcp_nolock` | `0x140004858` | 197 | 918 | [`_setmbcp_nolock.md`](_setmbcp_nolock.md) |
| 153 | `acrt::locale::free_monetary` | `0x140004B20` | 60 | 260 | [`acrt__locale__free_monetary.md`](acrt__locale__free_monetary.md) |
| 154 | `acrt::locale::free_numeric` | `0x140004C2C` | 28 | 123 | [`acrt__locale__free_numeric.md`](acrt__locale__free_numeric.md) |
| 155 | `free_crt_array_internal` | `0x140004C98` | 16 | 75 | [`free_crt_array_internal.md`](free_crt_array_internal.md) |
| 156 | `acrt::locale::free_time` | `0x140004CCC` | 57 | 167 | [`acrt__locale__free_time.md`](acrt__locale__free_time.md) |
| 157 | `_malloc_base` | `0x140004DE0` | 29 | 126 | [`_malloc_base.md`](_malloc_base.md) |
| 158 | `wcsncmp` | `0x140004E40` | 20 | 108 | [`wcsncmp.md`](wcsncmp.md) |
| 159 | `acrt::GetStringTypeA` | `0x140004E74` | 114 | 526 | [`acrt__GetStringTypeA.md`](acrt__GetStringTypeA.md) |
| 160 | `acrt::MultiByteToWideChar` | `0x140005004` | 51 | 258 | [`acrt__MultiByteToWideChar.md`](acrt__MultiByteToWideChar.md) |
| 161 | `acrt::update_locale_info` | `0x140005094` | 14 | 62 | [`acrt__update_locale_info.md`](acrt__update_locale_info.md) |
| 162 | `acrt::update_locale_info_explicit` | `0x1400050C8` | 15 | 66 | [`acrt__update_locale_info_explicit.md`](acrt__update_locale_info_explicit.md) |
| 163 | `acrt::update_multibyte_info` | `0x140005100` | 14 | 62 | [`acrt__update_multibyte_info.md`](acrt__update_multibyte_info.md) |
| 164 | `acrt::update_multibyte_info_explicit` | `0x140005134` | 15 | 66 | [`acrt__update_multibyte_info_explicit.md`](acrt__update_multibyte_info_explicit.md) |
| 165 | `guard::check_icall_nop` | `0x140005170` | 1 | 4 | [`guard__check_icall_nop.md`](guard__check_icall_nop.md) |
| 166 | `_initterm` | `0x140005180` | 18 | 83 | [`_initterm.md`](_initterm.md) |
| 167 | `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__` | `0x1400051B8` | 19 | 59 | [`crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md`](crt__seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___la__6CD87D8FFEAA8EED.md) |
| 168 | `_lambda_f03950bc5685219e0bcd2087efbe011e::operator_` | `0x1400051F4` | 84 | 429 | [`_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md`](_lambda_f03950bc5685219e0bcd2087efbe011e__operator.md) |
| 169 | `_execute_onexit_table_` | `0x14000530C` | 17 | 51 | [`_execute_onexit_table.md`](_execute_onexit_table.md) |
| 170 | `terminate` | `0x140005350` | 8 | 32 | [`terminate.md`](terminate.md) |
| 171 | `acrt::app_verifier_enabled` | `0x140005370` | 6 | 64 | [`acrt__app_verifier_enabled.md`](acrt__app_verifier_enabled.md) |
| 172 | `acrt::is_secure_process` | `0x14000538C` | 6 | 58 | [`acrt__is_secure_process.md`](acrt__is_secure_process.md) |
| 173 | `acrt::get_process_end_policy_` | `0x1400053A4` | 15 | 76 | [`acrt__get_process_end_policy.md`](acrt__get_process_end_policy.md) |
| 174 | `_callnewh` | `0x1400053E0` | 17 | 75 | [`_callnewh.md`](_callnewh.md) |
| 175 | `acrt::initialize_new_handler` | `0x140005420` | 2 | 4 | [`acrt__initialize_new_handler.md`](acrt__initialize_new_handler.md) |
| 176 | `_query_new_handler` | `0x140005430` | 17 | 101 | [`_query_new_handler.md`](_query_new_handler.md) |
| 177 | `_set_new_handler` | `0x140005470` | 26 | 154 | [`_set_new_handler__140005470.md`](_set_new_handler__140005470.md) |
| 178 | `_set_new_handler_` | `0x1400054D0` | 2 | 2 | [`_set_new_handler__1400054D0.md`](_set_new_handler__1400054D0.md) |
| 179 | `_query_new_mode` | `0x1400054E0` | 3 | 5 | [`_query_new_mode.md`](_query_new_mode.md) |
| 180 | `_set_new_mode` | `0x1400054F0` | 12 | 59 | [`_set_new_mode.md`](_set_new_mode.md) |
| 181 | `acrt::DownlevelLocaleNameToLCID` | `0x14000551C` | 50 | 227 | [`acrt__DownlevelLocaleNameToLCID.md`](acrt__DownlevelLocaleNameToLCID.md) |
| 182 | `acrt::LCMapStringA_stat` | `0x1400055C4` | 228 | 966 | [`acrt__LCMapStringA_stat.md`](acrt__LCMapStringA_stat.md) |
| 183 | `acrt::LCMapStringA` | `0x1400058F8` | 35 | 118 | [`acrt__LCMapStringA.md`](acrt__LCMapStringA.md) |
| 184 | `initialize_multibyte` | `0x140005990` | 6 | 36 | [`initialize_multibyte.md`](initialize_multibyte.md) |
| 185 | `crt::cached_ptd_host::update_locale_slow` | `0x1400059B0` | 30 | 105 | [`crt__cached_ptd_host__update_locale_slow.md`](crt__cached_ptd_host__update_locale_slow.md) |
| 186 | `__ascii_wcsnicmp` | `0x140005A30` | 31 | 136 | [`__ascii_wcsnicmp.md`](__ascii_wcsnicmp.md) |
| 187 | `_recalloc_base` | `0x140005AA0` | 46 | 196 | [`_recalloc_base.md`](_recalloc_base.md) |
| 188 | `_recalloc` | `0x140005B40` | 1 | 1 | [`_recalloc.md`](_recalloc.md) |
| 189 | `__strncnt` | `0x140005B50` | 9 | 59 | [`__strncnt.md`](__strncnt.md) |
| 190 | `acrt::WideCharToMultiByte` | `0x140005B68` | 73 | 324 | [`acrt__WideCharToMultiByte.md`](acrt__WideCharToMultiByte.md) |
| 191 | `_msize_base` | `0x140005C50` | 14 | 71 | [`_msize_base.md`](_msize_base.md) |
| 192 | `_msize` | `0x140005C90` | 1 | 1 | [`_msize.md`](_msize.md) |
| 193 | `_realloc_base` | `0x140005CA0` | 38 | 149 | [`_realloc_base.md`](_realloc_base.md) |
| 194 | `_CxxThrowException` | `0x140005D1C` | 42 | 154 | [`_CxxThrowException.md`](_CxxThrowException.md) |
| 195 | `_CallSETranslator___FrameHandler3_` | `0x140005DBC` | 22 | 86 | [`_CallSETranslator___FrameHandler3.md`](_CallSETranslator___FrameHandler3.md) |
| 196 | `_CallSETranslator___FrameHandler4_` | `0x140005E10` | 22 | 86 | [`_CallSETranslator___FrameHandler4.md`](_CallSETranslator___FrameHandler4.md) |
| 197 | `__FrameHandler3::CatchTryBlock` | `0x140005E64` | 31 | 142 | [`__FrameHandler3__CatchTryBlock.md`](__FrameHandler3__CatchTryBlock.md) |
| 198 | `FH4::DecompFuncInfo` | `0x140005EC8` | 82 | 469 | [`FH4__DecompFuncInfo.md`](FH4__DecompFuncInfo.md) |
| 199 | `__FrameHandler3::ExecutionInCatch` | `0x140005FEC` | 14 | 51 | [`__FrameHandler3__ExecutionInCatch.md`](__FrameHandler3__ExecutionInCatch.md) |
| 200 | `__FrameHandler4::ExecutionInCatch` | `0x140006018` | 3 | 14 | [`__FrameHandler4__ExecutionInCatch.md`](__FrameHandler4__ExecutionInCatch.md) |
| 201 | `__FrameHandler3::FrameUnwindToEmptyState` | `0x140006020` | 29 | 91 | [`__FrameHandler3__FrameUnwindToEmptyState.md`](__FrameHandler3__FrameUnwindToEmptyState.md) |
| 202 | `__FrameHandler4::FrameUnwindToEmptyState` | `0x140006084` | 13 | 63 | [`__FrameHandler4__FrameUnwindToEmptyState.md`](__FrameHandler4__FrameUnwindToEmptyState.md) |
| 203 | `__FrameHandler3::GetEstablisherFrame` | `0x1400060B8` | 66 | 288 | [`__FrameHandler3__GetEstablisherFrame.md`](__FrameHandler3__GetEstablisherFrame.md) |
| 204 | `__FrameHandler4::GetEstablisherFrame` | `0x140006184` | 11 | 32 | [`__FrameHandler4__GetEstablisherFrame.md`](__FrameHandler4__GetEstablisherFrame.md) |
| 205 | `__FrameHandler3::GetRangeOfTrysToCheck` | `0x1400061A8` | 96 | 420 | [`__FrameHandler3__GetRangeOfTrysToCheck.md`](__FrameHandler3__GetRangeOfTrysToCheck.md) |
| 206 | `__FrameHandler4::GetRangeOfTrysToCheck` | `0x1400062E8` | 93 | 558 | [`__FrameHandler4__GetRangeOfTrysToCheck.md`](__FrameHandler4__GetRangeOfTrysToCheck.md) |
| 207 | `__FrameHandler3::UnwindNestedFrames` | `0x140006454` | 59 | 232 | [`__FrameHandler3__UnwindNestedFrames.md`](__FrameHandler3__UnwindNestedFrames.md) |
| 208 | `__FrameHandler4::UnwindNestedFrames` | `0x140006558` | 66 | 273 | [`__FrameHandler4__UnwindNestedFrames.md`](__FrameHandler4__UnwindNestedFrames.md) |
| 209 | `FH4::TryBlockMap4::setBuffer` | `0x140006678` | 103 | 835 | [`FH4__TryBlockMap4__setBuffer.md`](FH4__TryBlockMap4__setBuffer.md) |
| 210 | `_CreateFrameInfo` | `0x14000683C` | 18 | 75 | [`_CreateFrameInfo.md`](_CreateFrameInfo.md) |
| 211 | `_FindAndUnlinkFrame` | `0x140006878` | 25 | 103 | [`_FindAndUnlinkFrame.md`](_FindAndUnlinkFrame.md) |
| 212 | `_GetImageBase` | `0x1400068CC` | 5 | 27 | [`_GetImageBase.md`](_GetImageBase.md) |
| 213 | `_GetThrowImageBase` | `0x1400068E0` | 5 | 27 | [`_GetThrowImageBase.md`](_GetThrowImageBase.md) |
| 214 | `_SetImageBase` | `0x1400068F4` | 8 | 35 | [`_SetImageBase.md`](_SetImageBase.md) |
| 215 | `_SetThrowImageBase` | `0x14000690C` | 8 | 35 | [`_SetThrowImageBase.md`](_SetThrowImageBase.md) |
| 216 | `__CxxFrameHandler3` | `0x140006924` | 36 | 123 | [`__CxxFrameHandler3.md`](__CxxFrameHandler3.md) |
| 217 | `__CxxFrameHandler4` | `0x1400069AC` | 49 | 228 | [`__CxxFrameHandler4.md`](__CxxFrameHandler4.md) |
| 218 | `memset_repstos` | `0x140006A80` | 8 | 26 | [`memset_repstos.md`](memset_repstos.md) |
| 219 | `memset` | `0x140006AA0` | 161 | 1024 | [`memset.md`](memset.md) |
| 220 | `__DestructExceptionObject` | `0x140006E28` | 33 | 169 | [`__DestructExceptionObject.md`](__DestructExceptionObject.md) |
| 221 | `_CallMemberFunction0` | `0x140006E98` | 1 | 1 | [`_CallMemberFunction0.md`](_CallMemberFunction0.md) |
| 222 | `_IsExceptionObjectToBeDestroyed` | `0x140006E9C` | 17 | 76 | [`_IsExceptionObjectToBeDestroyed.md`](_IsExceptionObjectToBeDestroyed.md) |
| 223 | `__AdjustPointer` | `0x140006ECC` | 11 | 60 | [`__AdjustPointer.md`](__AdjustPointer.md) |
| 224 | `__FrameUnwindFilter` | `0x140006EF0` | 28 | 138 | [`__FrameUnwindFilter.md`](__FrameUnwindFilter.md) |
| 225 | `__std_terminate` | `0x140006F58` | 2 | 12 | [`__std_terminate.md`](__std_terminate.md) |
| 226 | `__C_specific_handler` | `0x140006F64` | 144 | 670 | [`__C_specific_handler.md`](__C_specific_handler.md) |
| 227 | `memcmp` | `0x140007170` | 68 | 565 | [`memcmp.md`](memcmp.md) |
| 228 | `__C_specific_handler_noexcept` | `0x140007238` | 21 | 91 | [`__C_specific_handler_noexcept.md`](__C_specific_handler_noexcept.md) |
| 229 | `memcpy_repmovs` | `0x1400072A0` | 9 | 37 | [`memcpy_repmovs.md`](memcpy_repmovs.md) |
| 230 | `memcpy` | `0x1400072C0` | 338 | 1822 | [`memcpy.md`](memcpy.md) |
| 231 | `vcrt::getptd` | `0x140007938` | 7 | 37 | [`vcrt__getptd.md`](vcrt__getptd.md) |
| 232 | `vcrt::getptd_noexit` | `0x140007954` | 53 | 198 | [`vcrt__getptd_noexit.md`](vcrt__getptd_noexit.md) |
| 233 | `__FrameHandler3::GetCurrentState` | `0x140007A14` | 12 | 50 | [`__FrameHandler3__GetCurrentState.md`](__FrameHandler3__GetCurrentState.md) |
| 234 | `__FrameHandler3::GetUnwindTryBlock` | `0x140007A3C` | 12 | 48 | [`__FrameHandler3__GetUnwindTryBlock.md`](__FrameHandler3__GetUnwindTryBlock.md) |
| 235 | `__FrameHandler3::SetState` | `0x140007A68` | 4 | 12 | [`__FrameHandler3__SetState.md`](__FrameHandler3__SetState.md) |
| 236 | `__FrameHandler3::SetUnwindTryBlock` | `0x140007A74` | 17 | 72 | [`__FrameHandler3__SetUnwindTryBlock.md`](__FrameHandler3__SetUnwindTryBlock.md) |
| 237 | `__FrameHandler3::StateFromControlPc` | `0x140007AB0` | 2 | 3 | [`__FrameHandler3__StateFromControlPc.md`](__FrameHandler3__StateFromControlPc.md) |
| 238 | `__FrameHandler4::StateFromControlPc` | `0x140007AB8` | 2 | 3 | [`__FrameHandler4__StateFromControlPc.md`](__FrameHandler4__StateFromControlPc.md) |
| 239 | `__FrameHandler3::StateFromIp` | `0x140007AC0` | 33 | 165 | [`__FrameHandler3__StateFromIp.md`](__FrameHandler3__StateFromIp.md) |
| 240 | `__FrameHandler4::StateFromIp` | `0x140007B28` | 64 | 437 | [`__FrameHandler4__StateFromIp.md`](__FrameHandler4__StateFromIp.md) |
| 241 | `BuildCatchObjectHelperInternal___FrameHandler3` | `0x140007C18` | 145 | 609 | [`BuildCatchObjectHelperInternal___FrameHandler3.md`](BuildCatchObjectHelperInternal___FrameHandler3.md) |
| 242 | `BuildCatchObjectHelperInternal___FrameHandler4` | `0x140007E18` | 145 | 614 | [`BuildCatchObjectHelperInternal___FrameHandler4.md`](BuildCatchObjectHelperInternal___FrameHandler4.md) |
| 243 | `BuildCatchObjectInternal___FrameHandler3` | `0x14000801C` | 54 | 202 | [`BuildCatchObjectInternal___FrameHandler3.md`](BuildCatchObjectInternal___FrameHandler3.md) |
| 244 | `BuildCatchObjectInternal___FrameHandler4` | `0x1400080DC` | 54 | 204 | [`BuildCatchObjectInternal___FrameHandler4.md`](BuildCatchObjectInternal___FrameHandler4.md) |
| 245 | `CatchIt___FrameHandler3` | `0x1400081A0` | 58 | 175 | [`CatchIt___FrameHandler3.md`](CatchIt___FrameHandler3.md) |
| 246 | `CatchIt___FrameHandler4` | `0x140008274` | 58 | 175 | [`CatchIt___FrameHandler4.md`](CatchIt___FrameHandler4.md) |
| 247 | `FindHandler___FrameHandler3` | `0x140008348` | 310 | 1423 | [`FindHandler___FrameHandler3.md`](FindHandler___FrameHandler3.md) |
| 248 | `FindHandler___FrameHandler4` | `0x140008820` | 311 | 1536 | [`FindHandler___FrameHandler4.md`](FindHandler___FrameHandler4.md) |
| 249 | `FindHandlerForForeignException___FrameHandler3` | `0x140008D1C` | 143 | 660 | [`FindHandlerForForeignException___FrameHandler3.md`](FindHandlerForForeignException___FrameHandler3.md) |
| 250 | `FindHandlerForForeignException___FrameHandler4` | `0x140008F38` | 188 | 921 | [`FindHandlerForForeignException___FrameHandler4.md`](FindHandlerForForeignException___FrameHandler4.md) |
| 251 | `TypeMatchHelper___FrameHandler3` | `0x140009228` | 99 | 430 | [`TypeMatchHelper___FrameHandler3.md`](TypeMatchHelper___FrameHandler3.md) |
| 252 | `TypeMatchHelper___FrameHandler4` | `0x140009368` | 99 | 435 | [`TypeMatchHelper___FrameHandler4.md`](TypeMatchHelper___FrameHandler4.md) |
| 253 | `__InternalCxxFrameHandler___FrameHandler3` | `0x1400094AC` | 143 | 632 | [`__InternalCxxFrameHandler___FrameHandler3.md`](__InternalCxxFrameHandler___FrameHandler3.md) |
| 254 | `__InternalCxxFrameHandler___FrameHandler4` | `0x1400096E4` | 162 | 809 | [`__InternalCxxFrameHandler___FrameHandler4.md`](__InternalCxxFrameHandler___FrameHandler4.md) |
| 255 | `__InternalCxxFrameHandlerWrapper___FrameHandler3` | `0x140009978` | 1 | 1 | [`__InternalCxxFrameHandlerWrapper___FrameHandler3.md`](__InternalCxxFrameHandlerWrapper___FrameHandler3.md) |
| 256 | `__InternalCxxFrameHandlerWrapper___FrameHandler4_` | `0x140009980` | 19 | 64 | [`__InternalCxxFrameHandlerWrapper___FrameHandler4.md`](__InternalCxxFrameHandlerWrapper___FrameHandler4.md) |
| 257 | `FH4::HandlerMap4::HandlerMap4` | `0x1400099DC` | 35 | 184 | [`FH4__HandlerMap4__HandlerMap4.md`](FH4__HandlerMap4__HandlerMap4.md) |
| 258 | `FH4::TryBlockMap4::TryBlockMap4` | `0x140009A58` | 52 | 398 | [`FH4__TryBlockMap4__TryBlockMap4.md`](FH4__TryBlockMap4__TryBlockMap4.md) |
| 259 | `std::bad::exception::exception` | `0x140009B30` | 17 | 50 | [`std__bad__exception__exception__140009B30.md`](std__bad__exception__exception__140009B30.md) |
| 260 | `std::bad::exception::exception_` | `0x140009B6C` | 7 | 26 | [`std__bad__exception__exception__140009B6C.md`](std__bad__exception__exception__140009B6C.md) |
| 261 | `std::exception::exception` | `0x140009B8C` | 15 | 47 | [`std__exception__exception.md`](std__exception__exception.md) |
| 262 | `std::bad::exception::_bad_exception` | `0x140009BC0` | 4 | 13 | [`std__bad__exception___bad_exception.md`](std__bad__exception___bad_exception.md) |
| 263 | `std::bad::exception::scalar_deleting_destructor` | `0x140009BD4` | 19 | 68 | [`std__bad__exception__scalar_deleting_destructor.md`](std__bad__exception__scalar_deleting_destructor.md) |
| 264 | `std::exception::scalar_deleting_destructor` | `0x140009C18` | 19 | 68 | [`std__exception__scalar_deleting_destructor.md`](std__exception__scalar_deleting_destructor.md) |
| 265 | `__FrameHandler3::CxxCallCatchBlock_` | `0x140009C5C` | 93 | 364 | [`__FrameHandler3__CxxCallCatchBlock.md`](__FrameHandler3__CxxCallCatchBlock.md) |
| 266 | `__FrameHandler4::CxxCallCatchBlock_` | `0x140009E48` | 115 | 498 | [`__FrameHandler4__CxxCallCatchBlock.md`](__FrameHandler4__CxxCallCatchBlock.md) |
| 267 | `FH4::HandlerMap4::DecompHandler` | `0x14000A098` | 107 | 668 | [`FH4__HandlerMap4__DecompHandler.md`](FH4__HandlerMap4__DecompHandler.md) |
| 268 | `ExFilterRethrow` | `0x14000A22C` | 42 | 222 | [`ExFilterRethrow.md`](ExFilterRethrow.md) |
| 269 | `ExFilterRethrowFH4` | `0x14000A2B4` | 16 | 61 | [`ExFilterRethrowFH4.md`](ExFilterRethrowFH4.md) |
| 270 | `__FrameHandler3::FrameUnwindToState_` | `0x14000A2E4` | 104 | 414 | [`__FrameHandler3__FrameUnwindToState.md`](__FrameHandler3__FrameUnwindToState.md) |
| 271 | `__FrameHandler4::FrameUnwindToState_` | `0x14000A470` | 170 | 728 | [`__FrameHandler4__FrameUnwindToState.md`](__FrameHandler4__FrameUnwindToState.md) |
| 272 | `__FrameHandler3::GetHandlerSearchState` | `0x14000A76C` | 44 | 109 | [`__FrameHandler3__GetHandlerSearchState.md`](__FrameHandler3__GetHandlerSearchState.md) |
| 273 | `IsInExceptionSpec` | `0x14000A804` | 69 | 295 | [`IsInExceptionSpec.md`](IsInExceptionSpec.md) |
| 274 | `Is_bad_exception_allowed` | `0x14000A8F4` | 41 | 212 | [`Is_bad_exception_allowed.md`](Is_bad_exception_allowed.md) |
| 275 | `FH4::UWMap4::ReadEntry` | `0x14000A97C` | 44 | 301 | [`FH4__UWMap4__ReadEntry.md`](FH4__UWMap4__ReadEntry.md) |
| 276 | `_CallMemberFunction1` | `0x14000AA18` | 3 | 3 | [`_CallMemberFunction1.md`](_CallMemberFunction1.md) |
| 277 | `_CallMemberFunction2` | `0x14000AA24` | 5 | 6 | [`_CallMemberFunction2.md`](_CallMemberFunction2.md) |
| 278 | `FH4::UWMap4::getStartStop` | `0x14000AA34` | 69 | 275 | [`FH4__UWMap4__getStartStop.md`](FH4__UWMap4__getStartStop.md) |
| 279 | `FH4::UWMap4::getStateFromIterators` | `0x14000AB04` | 51 | 250 | [`FH4__UWMap4__getStateFromIterators.md`](FH4__UWMap4__getStateFromIterators.md) |
| 280 | `std::exception::what` | `0x14000ABB4` | 4 | 23 | [`std__exception__what.md`](std__exception__what.md) |
| 281 | `_NLG_Notify` | `0x14000ABE0` | 5 | 11 | [`_NLG_Notify.md`](_NLG_Notify.md) |
| 282 | `__NLG_Dispatch2` | `0x14000AC00` | 1 | 3 | [`__NLG_Dispatch2.md`](__NLG_Dispatch2.md) |
| 283 | `__NLG_Return2` | `0x14000AC10` | 1 | 3 | [`__NLG_Return2.md`](__NLG_Return2.md) |
| 284 | `__except_validate_context_record` | `0x14000AC14` | 13 | 52 | [`__except_validate_context_record.md`](__except_validate_context_record.md) |
| 285 | `try_get_function` | `0x14000AC4C` | 88 | 369 | [`try_get_function.md`](try_get_function.md) |
| 286 | `vcrt::FlsGetValue` | `0x14000AD9C` | 17 | 61 | [`vcrt__FlsGetValue.md`](vcrt__FlsGetValue.md) |
| 287 | `vcrt::FlsSetValue` | `0x14000ADE4` | 21 | 66 | [`vcrt__FlsSetValue.md`](vcrt__FlsSetValue.md) |
| 288 | `_CallSettingFrame` | `0x14000AE50` | 16 | 53 | [`_CallSettingFrame.md`](_CallSettingFrame.md) |
| 289 | `_CallSettingFrame_LookupContinuationIndex` | `0x14000AEA0` | 11 | 43 | [`_CallSettingFrame_LookupContinuationIndex.md`](_CallSettingFrame_LookupContinuationIndex.md) |
| 290 | `_CallSettingFrame_NotifyContinuationAddr` | `0x14000AED0` | 9 | 36 | [`_CallSettingFrame_NotifyContinuationAddr.md`](_CallSettingFrame_NotifyContinuationAddr.md) |
| 291 | `_CallSettingFrameEncoded` | `0x14000AF00` | 17 | 57 | [`_CallSettingFrameEncoded.md`](_CallSettingFrameEncoded.md) |
| 292 | `__std_exception_copy` | `0x14000AF48` | 41 | 157 | [`__std_exception_copy.md`](__std_exception_copy.md) |
| 293 | `__std_exception_destroy` | `0x14000AFD8` | 12 | 64 | [`__std_exception_destroy.md`](__std_exception_destroy.md) |
| 294 | `__std_type_info_compare` | `0x14000B000` | 16 | 109 | [`__std_type_info_compare.md`](__std_type_info_compare.md) |
| 295 | `_local_unwind` | `0x14000B028` | 10 | 57 | [`_local_unwind.md`](_local_unwind.md) |
| 296 | `__report_gsfailure` | `0x14000B060` | 61 | 200 | [`__report_gsfailure.md`](__report_gsfailure.md) |
| 297 | `GS::HandlerCheck` | `0x14000B1D4` | 8 | 30 | [`GS__HandlerCheck.md`](GS__HandlerCheck.md) |
| 298 | `GS::HandlerCheckCommon` | `0x14000B1F4` | 28 | 135 | [`GS__HandlerCheckCommon.md`](GS__HandlerCheckCommon.md) |
| 299 | `crt::debugger_hook` | `0x14000B250` | 2 | 12 | [`crt__debugger_hook.md`](crt__debugger_hook.md) |
| 300 | `__chkstk` | `0x14000B270` | 19 | 95 | [`__chkstk.md`](__chkstk.md) |
| 301 | `_FindPESection` | `0x14000B2C0` | 23 | 141 | [`_FindPESection.md`](_FindPESection.md) |
| 302 | `_IsNonwritableInCurrentImage` | `0x14000B310` | 24 | 133 | [`_IsNonwritableInCurrentImage.md`](_IsNonwritableInCurrentImage.md) |
| 303 | `_ValidateImageBase` | `0x14000B360` | 14 | 79 | [`_ValidateImageBase.md`](_ValidateImageBase.md) |
| 304 | `GS::HandlerCheck_SEH` | `0x14000B38C` | 40 | 198 | [`GS__HandlerCheck_SEH.md`](GS__HandlerCheck_SEH.md) |
| 305 | `calloc` | `0x14000B420` | 1 | 1 | [`calloc.md`](calloc.md) |
| 306 | `malloc` | `0x14000B430` | 1 | 1 | [`malloc.md`](malloc.md) |
| 307 | `strcpy_s` | `0x14000B440` | 36 | 161 | [`strcpy_s.md`](strcpy_s.md) |
| 308 | `_mbtowc_internal` | `0x14000B4C0` | 103 | 408 | [`_mbtowc_internal.md`](_mbtowc_internal.md) |
| 309 | `crt::mbstring::__mblen_utf8` | `0x14000B638` | 24 | 117 | [`crt__mbstring____mblen_utf8.md`](crt__mbstring____mblen_utf8.md) |
| 310 | `crt::mbstring::__mbrtoc32_utf8` | `0x14000B670` | 130 | 674 | [`crt__mbstring____mbrtoc32_utf8.md`](crt__mbstring____mbrtoc32_utf8.md) |
| 311 | `crt::mbstring::__mbrtowc_utf8` | `0x14000B830` | 20 | 97 | [`crt__mbstring____mbrtowc_utf8.md`](crt__mbstring____mbrtowc_utf8.md) |
| 312 | `crt::mbstring::__mbsrtowcs_utf8` | `0x14000B878` | 123 | 589 | [`crt__mbstring____mbsrtowcs_utf8.md`](crt__mbstring____mbsrtowcs_utf8.md) |
| 313 | `_fileno` | `0x14000BA30` | 12 | 55 | [`_fileno.md`](_fileno.md) |
| 314 | `acrt::initialize_stdio` | `0x14000BA58` | 72 | 337 | [`acrt__initialize_stdio.md`](acrt__initialize_stdio.md) |
| 315 | `acrt::uninitialize_stdio` | `0x14000BB78` | 21 | 104 | [`acrt__uninitialize_stdio.md`](acrt__uninitialize_stdio.md) |
| 316 | `_lock_file` | `0x14000BBD4` | 2 | 10 | [`_lock_file.md`](_lock_file.md) |
| 317 | `_unlock_file` | `0x14000BBE0` | 2 | 10 | [`_unlock_file.md`](_unlock_file.md) |
| 318 | `crt::mbstring::reset_and_return` | `0x14000BBEC` | 3 | 18 | [`crt__mbstring__reset_and_return.md`](crt__mbstring__reset_and_return.md) |
| 319 | `crt::mbstring::return_illegal_sequence` | `0x14000BBF4` | 5 | 32 | [`crt__mbstring__return_illegal_sequence.md`](crt__mbstring__return_illegal_sequence.md) |
| 320 | `_fcloseall` | `0x14000BC08` | 46 | 237 | [`_fcloseall.md`](_fcloseall.md) |
| 321 | `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` | `0x14000BCBC` | 56 | 275 | [`crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md`](crt__seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___l__1B162F63AC84C615.md) |
| 322 | `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__` | `0x14000BD58` | 64 | 264 | [`crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md`](crt__seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___l__502652DA6186CC96.md) |
| 323 | `common::flush_all_` | `0x14000BE3C` | 26 | 119 | [`common__flush_all.md`](common__flush_all.md) |
| 324 | `acrt::stdio::flush_nolock` | `0x14000BE9C` | 47 | 268 | [`acrt__stdio__flush_nolock.md`](acrt__stdio__flush_nolock.md) |
| 325 | `_fflush_nolock` | `0x14000BF28` | 62 | 315 | [`_fflush_nolock.md`](_fflush_nolock.md) |
| 326 | `_flushall` | `0x14000BFFC` | 2 | 2 | [`_flushall.md`](_flushall.md) |
| 327 | `acrt::stdio::free_buffer_nolock` | `0x14000C004` | 23 | 182 | [`acrt__stdio__free_buffer_nolock.md`](acrt__stdio__free_buffer_nolock.md) |
| 328 | `_isatty` | `0x14000C048` | 26 | 157 | [`_isatty.md`](_isatty.md) |
| 329 | `acrt::lowio_lock_fh` | `0x14000C0A8` | 9 | 64 | [`acrt__lowio_lock_fh.md`](acrt__lowio_lock_fh.md) |
| 330 | `acrt::lowio_unlock_fh` | `0x14000C0D0` | 9 | 64 | [`acrt__lowio_unlock_fh.md`](acrt__lowio_unlock_fh.md) |
| 331 | `_free_osfhnd` | `0x14000C0F8` | 52 | 290 | [`_free_osfhnd.md`](_free_osfhnd.md) |
| 332 | `_get_osfhandle` | `0x14000C1B4` | 31 | 193 | [`_get_osfhandle.md`](_get_osfhandle.md) |
| 333 | `_fclose_internal_` | `0x14000C230` | 39 | 195 | [`_fclose_internal.md`](_fclose_internal.md) |
| 334 | `_fclose_nolock_internal` | `0x14000C2AC` | 51 | 266 | [`_fclose_nolock_internal.md`](_fclose_nolock_internal.md) |
| 335 | `fclose` | `0x14000C354` | 40 | 182 | [`fclose.md`](fclose.md) |
| 336 | `crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` | `0x14000C3EC` | 40 | 186 | [`crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md`](crt__seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___la__97DFA68C2D0A1A84.md) |
| 337 | `_commit_` | `0x14000C478` | 37 | 180 | [`_commit.md`](_commit.md) |
| 338 | `write_double_translated_ansi_nolock` | `0x14000C50C` | 304 | 1400 | [`write_double_translated_ansi_nolock.md`](write_double_translated_ansi_nolock.md) |
| 339 | `write_text_ansi_nolock` | `0x14000C9A0` | 75 | 382 | [`write_text_ansi_nolock.md`](write_text_ansi_nolock.md) |
| 340 | `write_text_utf16le_nolock` | `0x14000CAA8` | 77 | 408 | [`write_text_utf16le_nolock.md`](write_text_utf16le_nolock.md) |
| 341 | `write_text_utf8_nolock` | `0x14000CBC4` | 100 | 511 | [`write_text_utf8_nolock.md`](write_text_utf8_nolock.md) |
| 342 | `_write_internal` | `0x14000CD38` | 79 | 404 | [`_write_internal.md`](_write_internal.md) |
| 343 | `_write_nolock` | `0x14000CE58` | 229 | 1121 | [`_write_nolock.md`](_write_nolock.md) |
| 344 | `common::lseek_nolock___int64` | `0x14000D188` | 47 | 222 | [`common__lseek_nolock___int64.md`](common__lseek_nolock___int64.md) |
| 345 | `_lseeki64_nolock_internal` | `0x14000D238` | 1 | 1 | [`_lseeki64_nolock_internal.md`](_lseeki64_nolock_internal.md) |
| 346 | `_query_app_type` | `0x14000D240` | 2 | 5 | [`_query_app_type.md`](_query_app_type.md) |
| 347 | `acrt::initialize_fma3` | `0x14000D250` | 50 | 522 | [`acrt__initialize_fma3.md`](acrt__initialize_fma3.md) |
| 348 | `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__` | `0x14000D304` | 34 | 156 | [`crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md`](crt__seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___la__A80E391984D19A9D.md) |
| 349 | `_close_internal_` | `0x14000D37C` | 48 | 243 | [`_close_internal.md`](_close_internal.md) |
| 350 | `_close_nolock_internal` | `0x14000D440` | 59 | 274 | [`_close_nolock_internal.md`](_close_nolock_internal.md) |
| 351 | `acrt::stdio::free_stream` | `0x14000D510` | 9 | 50 | [`acrt__stdio__free_stream.md`](acrt__stdio__free_stream.md) |
| 352 | `_putwch_nolock` | `0x14000D52C` | 17 | 76 | [`_putwch_nolock.md`](_putwch_nolock.md) |
| 353 | `dcrt::lowio_ensure_console_output_initialized` | `0x14000D56C` | 21 | 94 | [`dcrt__lowio_ensure_console_output_initialized.md`](dcrt__lowio_ensure_console_output_initialized.md) |
| 354 | `dcrt::terminate_console_output` | `0x14000D5C0` | 7 | 39 | [`dcrt__terminate_console_output.md`](dcrt__terminate_console_output.md) |
| 355 | `dcrt::write_console` | `0x14000D5DC` | 48 | 201 | [`dcrt__write_console.md`](dcrt__write_console.md) |
| 356 | `GS::HandlerCheck_EH` | `0x14000D69C` | 37 | 145 | [`GS__HandlerCheck_EH.md`](GS__HandlerCheck_EH.md) |
| 357 | `guard::dispatch_icall` | `0x14000D730` | 1 | 1 | [`guard__dispatch_icall.md`](guard__dispatch_icall.md) |
| 358 | `guard::dispatch_icall_nop` | `0x14000D750` | 1 | 1 | [`guard__dispatch_icall_nop.md`](guard__dispatch_icall_nop.md) |
| 359 | `guard::xfg_dispatch_icall_nop` | `0x14000D770` | 1 | 1 | [`guard__xfg_dispatch_icall_nop.md`](guard__xfg_dispatch_icall_nop.md) |
| 360 | `__security_check_cookie` | `0x14000D790` | 8 | 73 | [`__security_check_cookie.md`](__security_check_cookie.md) |
| 361 | `strncmp` | `0x14000D7C0` | 37 | 213 | [`strncmp.md`](strncmp.md) |
| 362 | `exception_handling_fixturecatch0` | `0x14000D840` | 8 | 33 | [`exception_handling_fixturecatch0.md`](exception_handling_fixturecatch0.md) |
| 363 | `exception_handling_fixturecatch1` | `0x14000D85E` | 8 | 33 | [`exception_handling_fixturecatch1.md`](exception_handling_fixturecatch1.md) |
| 364 | `__crt_seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__::__l1::fin0` | `0x14000D87C` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839_____C564103C6DDCBCE4.md`](__crt_seh_guarded_call_void__operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839_____C564103C6DDCBCE4.md) |
| 365 | `__crt_seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__::__l1::fin0` | `0x14000D896` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9_____89A30C9A71F7EC4D.md`](__crt_seh_guarded_call_void__operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9_____89A30C9A71F7EC4D.md) |
| 366 | `__crt_seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__::__l1::fin0` | `0x14000D8B0` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36_____097C83C48E479608.md`](__crt_seh_guarded_call_void__operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36_____097C83C48E479608.md) |
| 367 | `__crt_seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__::__l1::fin0` | `0x14000D8CA` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c_____AE5EC3007C3D22DD.md`](__crt_seh_guarded_call_void__operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c_____AE5EC3007C3D22DD.md) |
| 368 | `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator_::__l1::filt0` | `0x14000D8E4` | 15 | 68 | [`_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator_____l1__filt0.md`](_lambda_6e4b09c48022b2350581041d5f6b0c4c__operator_____l1__filt0.md) |
| 369 | `__crt_seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__::__l1::fin0` | `0x14000D911` | 8 | 33 | [`__crt_seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82__2DB4D77BC7C63E98.md`](__crt_seh_guarded_call_void____cdecl_int__operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82__2DB4D77BC7C63E98.md) |
| 370 | `raisefin0` | `0x14000D92B` | 11 | 46 | [`raisefin0.md`](raisefin0.md) |
| 371 | `acrt::update_thread_locale_datafin0` | `0x14000D94C` | 7 | 28 | [`acrt__update_thread_locale_datafin0.md`](acrt__update_thread_locale_datafin0.md) |
| 372 | `__crt_seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__::__l1::fin0` | `0x14000D965` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c_____B0A23CA914D1B0CB.md`](__crt_seh_guarded_call_void__operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c_____B0A23CA914D1B0CB.md) |
| 373 | `update_thread_multibyte_data_internal::__l1::fin0` | `0x14000D97F` | 7 | 28 | [`update_thread_multibyte_data_internal____l1__fin0.md`](update_thread_multibyte_data_internal____l1__fin0.md) |
| 374 | `__crt_seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__::__l1::fin0` | `0x14000D998` | 8 | 33 | [`__crt_seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___l__B553996327F84B24.md`](__crt_seh_guarded_call_int__operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___l__B553996327F84B24.md) |
| 375 | `_query_new_handlerfin0` | `0x14000D9C0` | 7 | 37 | [`_query_new_handlerfin0.md`](_query_new_handlerfin0.md) |
| 376 | `_set_new_handlerfin0` | `0x14000D9D6` | 7 | 37 | [`_set_new_handlerfin0.md`](_set_new_handlerfin0.md) |
| 377 | `_CallSETranslator___FrameHandler3::__l1::filt0` | `0x14000D9EC` | 39 | 160 | [`_CallSETranslator___FrameHandler3____l1__filt0.md`](_CallSETranslator___FrameHandler3____l1__filt0.md) |
| 378 | `_CallSETranslator___FrameHandler4::__l1::filt0` | `0x14000DA8F` | 42 | 170 | [`_CallSETranslator___FrameHandler4____l1__filt0.md`](_CallSETranslator___FrameHandler4____l1__filt0.md) |
| 379 | `__DestructExceptionObjectfilt0` | `0x14000DB40` | 40 | 176 | [`__DestructExceptionObjectfilt0.md`](__DestructExceptionObjectfilt0.md) |
| 380 | `__InternalCxxFrameHandlerWrapper___FrameHandler4::__l1::fin0` | `0x14000DBD6` | 8 | 35 | [`__InternalCxxFrameHandlerWrapper___FrameHandler4____l1__fin0.md`](__InternalCxxFrameHandlerWrapper___FrameHandler4____l1__fin0.md) |
| 381 | `__FrameHandler3::CxxCallCatchBlock::__l1::filt0` | `0x14000DBF2` | 11 | 40 | [`__FrameHandler3__CxxCallCatchBlock____l1__filt0.md`](__FrameHandler3__CxxCallCatchBlock____l1__filt0.md) |
| 382 | `__FrameHandler3::CxxCallCatchBlock::__l1::fin1` | `0x14000DC17` | 37 | 165 | [`__FrameHandler3__CxxCallCatchBlock____l1__fin1.md`](__FrameHandler3__CxxCallCatchBlock____l1__fin1.md) |
| 383 | `__FrameHandler4::CxxCallCatchBlock::__l1::filt0` | `0x14000DC9D` | 12 | 44 | [`__FrameHandler4__CxxCallCatchBlock____l1__filt0.md`](__FrameHandler4__CxxCallCatchBlock____l1__filt0.md) |
| 384 | `__FrameHandler4::CxxCallCatchBlock::__l1::fin1` | `0x14000DCCC` | 40 | 175 | [`__FrameHandler4__CxxCallCatchBlock____l1__fin1.md`](__FrameHandler4__CxxCallCatchBlock____l1__fin1.md) |
| 385 | `__FrameHandler3::FrameUnwindToState::__l1::filt0` | `0x14000DD5D` | 8 | 32 | [`__FrameHandler3__FrameUnwindToState____l1__filt0.md`](__FrameHandler3__FrameUnwindToState____l1__filt0.md) |
| 386 | `__FrameHandler3::FrameUnwindToState::__l1::fin1` | `0x14000DD73` | 11 | 65 | [`__FrameHandler3__FrameUnwindToState____l1__fin1.md`](__FrameHandler3__FrameUnwindToState____l1__fin1.md) |
| 387 | `__FrameHandler4::FrameUnwindToState::__l1::filt0` | `0x14000DD96` | 8 | 32 | [`__FrameHandler4__FrameUnwindToState____l1__filt0.md`](__FrameHandler4__FrameUnwindToState____l1__filt0.md) |
| 388 | `__FrameHandler4::FrameUnwindToState::__l1::fin1` | `0x14000DDAC` | 11 | 65 | [`__FrameHandler4__FrameUnwindToState____l1__fin1.md`](__FrameHandler4__FrameUnwindToState____l1__fin1.md) |
| 389 | `_IsNonwritableInCurrentImagefilt0` | `0x14000DDD0` | 11 | 55 | [`_IsNonwritableInCurrentImagefilt0.md`](_IsNonwritableInCurrentImagefilt0.md) |
| 390 | `_fcloseallfin0` | `0x14000DDF0` | 7 | 28 | [`_fcloseallfin0.md`](_fcloseallfin0.md) |
| 391 | `__crt_seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__::__l1::fin0` | `0x14000DE09` | 8 | 32 | [`__crt_seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee_____6086E4868789AFB6.md`](__crt_seh_guarded_call_void__operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee_____6086E4868789AFB6.md) |
| 392 | `__crt_seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__::__l1::fin0` | `0x14000DE24` | 8 | 33 | [`__crt_seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee_____F98D27AB63B6FA59.md`](__crt_seh_guarded_call_void__operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee_____F98D27AB63B6FA59.md) |
| 393 | `_fclose_internal::__l1::fin0` | `0x14000DE41` | 7 | 30 | [`_fclose_internal____l1__fin0.md`](_fclose_internal____l1__fin0.md) |
| 394 | `__crt_seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__::__l1::fin0` | `0x14000DE59` | 8 | 33 | [`__crt_seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___l__076402213235C461.md`](__crt_seh_guarded_call_int__operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___l__076402213235C461.md) |
| 395 | `_write_internalfin0` | `0x14000DE73` | 7 | 31 | [`_write_internalfin0.md`](_write_internalfin0.md) |
| 396 | `__crt_seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__::__l1::fin0` | `0x14000DE8A` | 8 | 33 | [`__crt_seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___l__0CBAF7B610C33BE4.md`](__crt_seh_guarded_call_int__operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___l__0CBAF7B610C33BE4.md) |

- Original instructions across these reports: `13580`
- P-code operations across these reports: `63117`
- Call-relationship links to functions outside this generated report set are marked as not included.
- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.
- The function Markdown is generated by the native backend and is intended for direct comparison with the corresponding PyGhidra oracle files.
