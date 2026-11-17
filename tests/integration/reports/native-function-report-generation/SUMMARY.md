# Native function report generation

## Input and analysis

- Executable: `services/analyzers/tests/data/test_analyzers_integration.exe`
- Architecture: `x86-64`
- Image base: `0x140000000`
- Image end: `0x14001D7FF`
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
| 44 | `acrt::thread_parameter` | [`thread_parameter.md`](types/thread_parameter.md) |
| 45 | `std::ranges::_Adjacent_find_fn` | [`_adjacent_find_fn.md`](types/_adjacent_find_fn.md) |
| 46 | `_TypeDescriptor` | [`_typedescriptor.md`](types/_typedescriptor.md) |
| 47 | `PdbNestedType_7025` | [`pdbnestedtype_7025.md`](types/pdbnestedtype_7025.md) |
| 48 | `tag::CAUL` | [`caul.md`](types/caul.md) |
| 49 | `scrt::no_environment_policy` | [`no_environment_policy.md`](types/no_environment_policy.md) |
| 50 | `crt::signal_action_t` | [`signal_action_t.md`](types/signal_action_t.md) |
| 51 | `crt::stdio_output::length_modifier` | [`length_modifier.md`](types/length_modifier.md) |
| 52 | `std::ranges::_Not_quite_object` | [`_not_quite_object.md`](types/_not_quite_object.md) |
| 53 | `StringLiteral` | [`stringliteral.md`](types/stringliteral.md) |
| 54 | `IMAGE::SECTION_HEADER` | [`section_header.md`](types/section_header.md) |
| 55 | `PS::CREATE_STATE` | [`create_state.md`](types/create_state.md) |
| 56 | `FH4::SepIPtoStateMapEntry4` | [`sepiptostatemapentry4.md`](types/sepiptostatemapentry4.md) |
| 57 | `std::ranges::_Prev_fn` | [`_prev_fn.md`](types/_prev_fn.md) |
| 58 | `_SCOPE_TABLE_AMD64` | [`_scope_table_amd64.md`](types/_scope_table_amd64.md) |
| 59 | `tag::BLOB` | [`blob.md`](types/blob.md) |
| 60 | `tag::ShutdownType` | [`shutdowntype.md`](types/shutdowntype.md) |
| 61 | `_PMD` | [`_pmd.md`](types/_pmd.md) |
| 62 | `_EXCEPTION_DISPOSITION` | [`_exception_disposition.md`](types/_exception_disposition.md) |
| 63 | `ReplacesCorHdrNumericDefines` | [`replacescorhdrnumericdefines.md`](types/replacescorhdrnumericdefines.md) |
| 64 | `crt::cached_ptd_host::locale_status` | [`locale_status.md`](types/locale_status.md) |
| 65 | `_SYSTEM_PROCESS_CLASSIFICATION` | [`_system_process_classification.md`](types/_system_process_classification.md) |
| 66 | `FH4::FuncInfoHeader` | [`funcinfoheader.md`](types/funcinfoheader.md) |
| 67 | `IMAGE::DATA_DIRECTORY` | [`data_directory.md`](types/data_directory.md) |
| 68 | `std::bad::optional_access` | [`optional_access.md`](types/optional_access.md) |
| 69 | `tag::CAPROPVARIANT` | [`capropvariant.md`](types/capropvariant.md) |
| 70 | `crt::fast_encoded_nullptr_t` | [`fast_encoded_nullptr_t.md`](types/fast_encoded_nullptr_t.md) |
| 71 | `_TP_CALLBACK_ENVIRON_V3` | [`_tp_callback_environ_v3.md`](types/_tp_callback_environ_v3.md) |
| 72 | `std::_Itraits_pointer_strategy` | [`_itraits_pointer_strategy.md`](types/_itraits_pointer_strategy.md) |
| 73 | `std::_Iterator_base12` | [`_iterator_base12.md`](types/_iterator_base12.md) |
| 74 | `tag::CAH` | [`cah.md`](types/cah.md) |
| 75 | `std::ranges::_Mismatch_fn` | [`_mismatch_fn.md`](types/_mismatch_fn.md) |
| 76 | `PdbNestedType_4607` | [`pdbnestedtype_4607.md`](types/pdbnestedtype_4607.md) |
| 77 | `FH4::UWMap4` | [`uwmap4.md`](types/uwmap4.md) |
| 78 | `PS::PROTECTED_TYPE` | [`protected_type.md`](types/protected_type.md) |
| 79 | `UT64_` | [`ut64.md`](types/ut64.md) |
| 80 | `tag::BINDSTRING` | [`bindstring.md`](types/bindstring.md) |
| 81 | `_UNICODE_STRING` | [`_unicode_string.md`](types/_unicode_string.md) |
| 82 | `PS::PROTECTED_SIGNER` | [`protected_signer.md`](types/protected_signer.md) |
| 83 | `tag::CAUH` | [`cauh.md`](types/cauh.md) |
| 84 | `WinRTExceptionInfo` | [`winrtexceptioninfo.md`](types/winrtexceptioninfo.md) |
| 85 | `acrt::ptd` | [`ptd.md`](types/ptd.md) |
| 86 | `IDispatch` | [`idispatch.md`](types/idispatch.md) |
| 87 | `tag::FUNCDESC` | [`funcdesc.md`](types/funcdesc.md) |
| 88 | `_Mbstatet` | [`_mbstatet.md`](types/_mbstatet.md) |
| 89 | `crt::scoped_get_last_error_reset` | [`scoped_get_last_error_reset.md`](types/scoped_get_last_error_reset.md) |
| 90 | `tag::CACLIPDATA` | [`caclipdata.md`](types/caclipdata.md) |
| 91 | `std::partial_ordering` | [`partial_ordering.md`](types/partial_ordering.md) |
| 92 | `PS::STD_HANDLE_STATE` | [`std_handle_state.md`](types/std_handle_state.md) |
| 93 | `std::_Invoker_strategy` | [`_invoker_strategy.md`](types/_invoker_strategy.md) |
| 94 | `_I64` | [`_i64.md`](types/_i64.md) |
| 95 | `std::ranges::_Copy_fn` | [`_copy_fn.md`](types/_copy_fn.md) |
| 96 | `_MEMORY_PHYSICAL_CONTIGUITY_UNIT_STATE` | [`_memory_physical_contiguity_unit_state.md`](types/_memory_physical_contiguity_unit_state.md) |
| 97 | `EHExceptionRecord::EHParameters` | [`ehparameters.md`](types/ehparameters.md) |
| 98 | `IMAGE::DOS_HEADER` | [`dos_header.md`](types/dos_header.md) |
| 99 | `_JOBOBJECT_PAGE_PRIORITY_LIMIT_FLAGS` | [`_jobobject_page_priority_limit_flags.md`](types/_jobobject_page_priority_limit_flags.md) |
| 100 | `engine::TextureAsset_` | [`textureasset.md`](types/textureasset.md) |
| 101 | `tag::TLIBATTR` | [`tlibattr.md`](types/tlibattr.md) |
| 102 | `PrefixKind` | [`prefixkind.md`](types/prefixkind.md) |
| 103 | `Replicator` | [`replicator.md`](types/replicator.md) |
| 104 | `pDNameNode` | [`pdnamenode.md`](types/pdnamenode.md) |
| 105 | `std::_Comparison_category` | [`_comparison_category.md`](types/_comparison_category.md) |
| 106 | `windowing_model_policy` | [`windowing_model_policy.md`](types/windowing_model_policy.md) |
| 107 | `_U32ARRAY` | [`_u32array.md`](types/_u32array.md) |
| 108 | `process_end_policy` | [`process_end_policy.md`](types/process_end_policy.md) |
| 109 | `tag::BINDSTATUS` | [`bindstatus.md`](types/bindstatus.md) |
| 110 | `_BCD80` | [`_bcd80.md`](types/_bcd80.md) |
| 111 | `crt::state_management::scoped_global_state_reset` | [`scoped_global_state_reset.md`](types/scoped_global_state_reset.md) |
| 112 | `std::_Compare_eq` | [`_compare_eq.md`](types/_compare_eq.md) |
| 113 | `DISPLAYCONFIG_SCANLINE_ORDERING` | [`displayconfig_scanline_ordering.md`](types/displayconfig_scanline_ordering.md) |
| 114 | `CsFrameEncoded` | [`csframeencoded.md`](types/csframeencoded.md) |
| 115 | `JOB_OBJECT_IO_RATE_CONTROL_FLAGS` | [`job_object_io_rate_control_flags.md`](types/job_object_io_rate_control_flags.md) |
| 116 | `ITypeLib` | [`itypelib.md`](types/itypelib.md) |
| 117 | `SnapshotFileTime` | [`snapshotfiletime.md`](types/snapshotfiletime.md) |
| 118 | `tag::INVOKEKIND` | [`invokekind.md`](types/invokekind.md) |
| 119 | `scrt::narrow_argv_policy` | [`narrow_argv_policy.md`](types/narrow_argv_policy.md) |
| 120 | `_lldiv_t` | [`_lldiv_t.md`](types/_lldiv_t.md) |
| 121 | `std::_Default_allocate_traits` | [`_default_allocate_traits.md`](types/_default_allocate_traits.md) |
| 122 | `IUnknown` | [`iunknown.md`](types/iunknown.md) |
| 123 | `__MIDL_IUri_0002` | [`__midl_iuri_0002.md`](types/__midl_iuri_0002.md) |
| 124 | `std::_Fake_allocator` | [`_fake_allocator.md`](types/_fake_allocator.md) |
| 125 | `std::memory_order` | [`memory_order.md`](types/memory_order.md) |
| 126 | `crt::stdio_output::state` | [`state.md`](types/state.md) |
| 127 | `lconv` | [`lconv.md`](types/lconv.md) |
| 128 | `RO_INIT_TYPE` | [`ro_init_type.md`](types/ro_init_type.md) |
| 129 | `std::float_denorm_style` | [`float_denorm_style.md`](types/float_denorm_style.md) |
| 130 | `_FPIEEE_ROUNDING_MODE` | [`_fpieee_rounding_mode.md`](types/_fpieee_rounding_mode.md) |
| 131 | `tag::DEC` | [`dec.md`](types/dec.md) |
| 132 | `RTL::DRIVE_LETTER_CURDIR` | [`drive_letter_curdir.md`](types/drive_letter_curdir.md) |
| 133 | `_LIST_ENTRY` | [`_list_entry.md`](types/_list_entry.md) |
| 134 | `std::_Lockit` | [`_lockit.md`](types/_lockit.md) |
| 135 | `EHExceptionRecord_` | [`ehexceptionrecord.md`](types/ehexceptionrecord.md) |
| 136 | `TrustLevel` | [`trustlevel.md`](types/trustlevel.md) |
| 137 | `tag::FUNCKIND` | [`funckind.md`](types/funckind.md) |
| 138 | `FH4::HandlerTypeHeader_` | [`handlertypeheader.md`](types/handlertypeheader.md) |
| 139 | `engine::Player_` | [`player.md`](types/player.md) |
| 140 | `tag::TYPEATTR` | [`typeattr.md`](types/typeattr.md) |
| 141 | `PMD` | [`pmd.md`](types/pmd.md) |
| 142 | `std::bad::typeid_` | [`typeid.md`](types/typeid.md) |
| 143 | `PIDMSI_STATUS_VALUE` | [`pidmsi_status_value.md`](types/pidmsi_status_value.md) |
| 144 | `IptoStateMapEntry` | [`iptostatemapentry.md`](types/iptostatemapentry.md) |
| 145 | `crt::multibyte_data` | [`multibyte_data.md`](types/multibyte_data.md) |
| 146 | `_FPIEEE_FORMAT` | [`_fpieee_format.md`](types/_fpieee_format.md) |
| 147 | `_s_FuncInfo` | [`_s_funcinfo.md`](types/_s_funcinfo.md) |
| 148 | `_UNWIND_HISTORY_TABLE` | [`_unwind_history_table.md`](types/_unwind_history_table.md) |
| 149 | `HINSTANCE__` | [`hinstance.md`](types/hinstance.md) |
| 150 | `_EVENT_DATA_DESCRIPTOR` | [`_event_data_descriptor.md`](types/_event_data_descriptor.md) |
| 151 | `SnapshotLinkNode` | [`snapshotlinknode.md`](types/snapshotlinknode.md) |
| 152 | `crt::stdio_output::character_type` | [`character_type.md`](types/character_type.md) |
| 153 | `AppPolicyShowDeveloperDiagnostic` | [`apppolicyshowdeveloperdiagnostic.md`](types/apppolicyshowdeveloperdiagnostic.md) |
| 154 | `_HeapManager_` | [`_heapmanager.md`](types/_heapmanager.md) |
| 155 | `_ldiv_t` | [`_ldiv_t.md`](types/_ldiv_t.md) |
| 156 | `_FP_OPERATION_CODE` | [`_fp_operation_code.md`](types/_fp_operation_code.md) |
| 157 | `tag::EXCEPINFO` | [`excepinfo.md`](types/excepinfo.md) |
| 158 | `crt::stdio_stream` | [`stdio_stream.md`](types/stdio_stream.md) |
| 159 | `std::_Nontrivial_dummy_type` | [`_nontrivial_dummy_type.md`](types/_nontrivial_dummy_type.md) |
| 160 | `tag::GLOBALOPT_EH_VALUES` | [`globalopt_eh_values.md`](types/globalopt_eh_values.md) |
| 161 | `_xDISPATCHER_CONTEXT` | [`_xdispatcher_context.md`](types/_xdispatcher_context.md) |
| 162 | `scrt::wide_argv_policy` | [`wide_argv_policy.md`](types/wide_argv_policy.md) |
| 163 | `std::exception_ptr` | [`exception_ptr.md`](types/exception_ptr.md) |
| 164 | `_CONSOLE_READCONSOLE_CONTROL` | [`_console_readconsole_control.md`](types/_console_readconsole_control.md) |
| 165 | `PdbNestedType_4565` | [`pdbnestedtype_4565.md`](types/pdbnestedtype_4565.md) |
| 166 | `_SLIST_HEADER` | [`_slist_header.md`](types/_slist_header.md) |
| 167 | `UnDecorator::getDecoratedName::__l2::TrackRecursion` | [`trackrecursion.md`](types/trackrecursion.md) |
| 168 | `_XSAVE_FORMAT` | [`_xsave_format.md`](types/_xsave_format.md) |
| 169 | `engine::ScriptAsset_` | [`scriptasset.md`](types/scriptasset.md) |
| 170 | `tag::BSTRBLOB` | [`bstrblob.md`](types/bstrblob.md) |
| 171 | `std::ranges::_Find_if_not_fn` | [`_find_if_not_fn.md`](types/_find_if_not_fn.md) |
| 172 | `tag::CAC` | [`cac.md`](types/cac.md) |
| 173 | `_s_ESTypeList` | [`_s_estypelist.md`](types/_s_estypelist.md) |
| 174 | `_nlsversioninfo` | [`_nlsversioninfo.md`](types/_nlsversioninfo.md) |
| 175 | `IMAGE::OPTIONAL_HEADER64` | [`optional_header64.md`](types/optional_header64.md) |
| 176 | `_SYSTEM_INFORMATION_CLASS` | [`_system_information_class.md`](types/_system_information_class.md) |
| 177 | `_LARGE_INTEGER` | [`_large_integer.md`](types/_large_integer.md) |
| 178 | `_WIN32_FIND_DATAW` | [`_win32_find_dataw.md`](types/_win32_find_dataw.md) |
| 179 | `engine::Entity_` | [`entity.md`](types/entity.md) |
| 180 | `_EXCEPTION_POINTERS` | [`_exception_pointers.md`](types/_exception_pointers.md) |
| 181 | `IStorage` | [`istorage.md`](types/istorage.md) |
| 182 | `AppPolicyThreadInitializationType` | [`apppolicythreadinitializationtype.md`](types/apppolicythreadinitializationtype.md) |
| 183 | `RTL::BITMAP` | [`bitmap.md`](types/bitmap.md) |
| 184 | `_TP_CALLBACK_PRIORITY` | [`_tp_callback_priority.md`](types/_tp_callback_priority.md) |
| 185 | `__FrameHandler3_` | [`__framehandler3.md`](types/__framehandler3.md) |
| 186 | `_JOBOBJECT_IO_PRIORITY_LIMIT_FLAGS` | [`_jobobject_io_priority_limit_flags.md`](types/_jobobject_io_priority_limit_flags.md) |
| 187 | `_EXCEPTION_REGISTRATION_RECORD` | [`_exception_registration_record.md`](types/_exception_registration_record.md) |
| 188 | `crt::locale::strings` | [`strings.md`](types/strings.md) |
| 189 | `engine::Vehicle_` | [`vehicle.md`](types/vehicle.md) |
| 190 | `crt::stdio_output::state_transition_pair` | [`state_transition_pair.md`](types/state_transition_pair.md) |
| 191 | `_GROUP_AFFINITY` | [`_group_affinity.md`](types/_group_affinity.md) |
| 192 | `ITypeComp` | [`itypecomp.md`](types/itypecomp.md) |
| 193 | `RTL::SCP_CFG_PAGE_TYPE` | [`scp_cfg_page_type.md`](types/scp_cfg_page_type.md) |
| 194 | `tm` | [`tm.md`](types/tm.md) |
| 195 | `tag::ApplicationType` | [`applicationtype.md`](types/applicationtype.md) |
| 196 | `IStream` | [`istream.md`](types/istream.md) |
| 197 | `LSA_FOREST_TRUST_RECORD_TYPE` | [`lsa_forest_trust_record_type.md`](types/lsa_forest_trust_record_type.md) |
| 198 | `_VRF_TRIAGE_CONTEXT` | [`_vrf_triage_context.md`](types/_vrf_triage_context.md) |
| 199 | `_FPIEEE_VALUE` | [`_fpieee_value.md`](types/_fpieee_value.md) |
| 200 | `SLD_STATUS` | [`sld_status.md`](types/sld_status.md) |
| 201 | `_LocaleUpdate_` | [`_localeupdate.md`](types/_localeupdate.md) |
| 202 | `acrt::get_begin_thread_init_policy::__l2::begin_thread_init_policy_properties` | [`begin_thread_init_policy_properties.md`](types/begin_thread_init_policy_properties.md) |
| 203 | `tag::CHANGEKIND` | [`changekind.md`](types/changekind.md) |
| 204 | `tag::CABOOL` | [`cabool.md`](types/cabool.md) |
| 205 | `tag::STATSTG` | [`statstg.md`](types/statstg.md) |
| 206 | `tag::TYPEDESC` | [`typedesc.md`](types/typedesc.md) |
| 207 | `std::bad::exception_` | [`exception.md`](types/exception.md) |
| 208 | `_s_ThrowInfo` | [`_s_throwinfo.md`](types/_s_throwinfo.md) |
| 209 | `std::_Leave_proxy_unbound` | [`_leave_proxy_unbound.md`](types/_leave_proxy_unbound.md) |
| 210 | `IMAGE::LOAD_CONFIG_CODE_INTEGRITY` | [`load_config_code_integrity.md`](types/load_config_code_integrity.md) |
| 211 | `crt::locale::data` | [`data.md`](types/data.md) |
| 212 | `_iobuf` | [`_iobuf.md`](types/_iobuf.md) |
| 213 | `tag::CAUB` | [`caub.md`](types/caub.md) |
| 214 | `SnapshotHeapNode` | [`snapshotheapnode.md`](types/snapshotheapnode.md) |
| 215 | `crt::locale::string::table` | [`table.md`](types/table.md) |
| 216 | `acrt::get_process_end_policy::__l2::process_end_policy_properties` | [`process_end_policy_properties.md`](types/process_end_policy_properties.md) |
| 217 | `tag::BINDPTR` | [`bindptr.md`](types/bindptr.md) |
| 218 | `std::ranges::_Search_fn` | [`_search_fn.md`](types/_search_fn.md) |
| 219 | `_SYSTEM_FEATURE_CONFIGURATION_SECTION_TYPE` | [`_system_feature_configuration_section_type.md`](types/_system_feature_configuration_section_type.md) |
| 220 | `_URLZONEREG` | [`_urlzonereg.md`](types/_urlzonereg.md) |
| 221 | `std::_Num_int_base` | [`_num_int_base.md`](types/_num_int_base.md) |
| 222 | `_s_UnwindMapEntry` | [`_s_unwindmapentry.md`](types/_s_unwindmapentry.md) |
| 223 | `std::_Iterator_base0` | [`_iterator_base0.md`](types/_iterator_base0.md) |
| 224 | `RTL::SYSTEM_OVERRIDE_ENUM` | [`system_override_enum.md`](types/system_override_enum.md) |
| 225 | `_REFS_STREAM_SNAPSHOT_OPERATION` | [`_refs_stream_snapshot_operation.md`](types/_refs_stream_snapshot_operation.md) |
| 226 | `tag::CACY` | [`cacy.md`](types/cacy.md) |
| 227 | `FH4::TryBlockMapEntry4` | [`tryblockmapentry4.md`](types/tryblockmapentry4.md) |
| 228 | `pcharNode` | [`pcharnode.md`](types/pcharnode.md) |
| 229 | `_EVENT_DESCRIPTOR` | [`_event_descriptor.md`](types/_event_descriptor.md) |
| 230 | `tag::ARRAYDESC` | [`arraydesc.md`](types/arraydesc.md) |
| 231 | `tag::CADATE` | [`cadate.md`](types/cadate.md) |
| 232 | `_s__RTTIClassHierarchyDescriptor` | [`_s__rtticlasshierarchydescriptor.md`](types/_s__rtticlasshierarchydescriptor.md) |
| 233 | `engine::Ped_` | [`ped.md`](types/ped.md) |
| 234 | `acrt::stdio::temporary_buffering_guard` | [`temporary_buffering_guard.md`](types/temporary_buffering_guard.md) |
| 235 | `tag::USEROBJECTFLAGS` | [`userobjectflags.md`](types/userobjectflags.md) |
| 236 | `code_page_info` | [`code_page_info.md`](types/code_page_info.md) |
| 237 | `tag::CAI` | [`cai.md`](types/cai.md) |
| 238 | `begin_thread_init_policy` | [`begin_thread_init_policy.md`](types/begin_thread_init_policy.md) |
| 239 | `_TEB` | [`_teb.md`](types/_teb.md) |
| 240 | `_WIN32_FIND_DATAA` | [`_win32_find_dataa.md`](types/_win32_find_dataa.md) |
| 241 | `std::_Container_base12` | [`_container_base12.md`](types/_container_base12.md) |
| 242 | `_exception` | [`_exception.md`](types/_exception.md) |
| 243 | `_dbl` | [`_dbl.md`](types/_dbl.md) |
| 244 | `_UNWIND_INFO` | [`_unwind_info.md`](types/_unwind_info.md) |
| 245 | `_GDI_TEB_BATCH` | [`_gdi_teb_batch.md`](types/_gdi_teb_batch.md) |
| 246 | `tag::CAL` | [`cal.md`](types/cal.md) |
| 247 | `_PEB` | [`_peb.md`](types/_peb.md) |
| 248 | `tag::SYSKIND` | [`syskind.md`](types/syskind.md) |
| 249 | `PS::ATTRIBUTE_NUM` | [`attribute_num.md`](types/attribute_num.md) |
| 250 | `crt::lowio_handle_data` | [`lowio_handle_data.md`](types/lowio_handle_data.md) |
| 251 | `UnDecorator_` | [`undecorator.md`](types/undecorator.md) |
| 252 | `SE_WS_APPX_SIGNATURE_ORIGIN` | [`se_ws_appx_signature_origin.md`](types/se_ws_appx_signature_origin.md) |
| 253 | `tag::CY` | [`cy.md`](types/cy.md) |
| 254 | `ITypeInfo` | [`itypeinfo.md`](types/itypeinfo.md) |
| 255 | `_HeapManager::Block` | [`block.md`](types/block.md) |
| 256 | `tag::URLZONE` | [`urlzone.md`](types/urlzone.md) |
| 257 | `tag::VARDESC` | [`vardesc.md`](types/vardesc.md) |
| 258 | `std::ranges::_Fill_n_fn` | [`_fill_n_fn.md`](types/_fill_n_fn.md) |
| 259 | `_OVERLAPPED` | [`_overlapped.md`](types/_overlapped.md) |
| 260 | `type::info_` | [`info.md`](types/info.md) |
| 261 | `fenv_t` | [`fenv_t.md`](types/fenv_t.md) |
| 262 | `tag::CAFILETIME` | [`cafiletime.md`](types/cafiletime.md) |
| 263 | `FH4::UnwindMapEntry4::Type` | [`type.md`](types/type.md) |
| 264 | `RTL::FEATURE_CONFIGURATION_PRIORITY` | [`feature_configuration_priority.md`](types/feature_configuration_priority.md) |
| 265 | `tag::PARAMDESCEX` | [`paramdescex.md`](types/paramdescex.md) |
| 266 | `_USER_ACTIVITY_PRESENCE` | [`_user_activity_presence.md`](types/_user_activity_presence.md) |
| 267 | `tag::PSUACTION` | [`psuaction.md`](types/psuaction.md) |
| 268 | `__MIDL_IGetBindHandle_0001` | [`__midl_igetbindhandle_0001.md`](types/__midl_igetbindhandle_0001.md) |
| 269 | `StringLife` | [`stringlife.md`](types/stringlife.md) |
| 270 | `crt::cached_ptd_host_` | [`cached_ptd_host.md`](types/cached_ptd_host.md) |
| 271 | `std::ranges::_Find_fn` | [`_find_fn.md`](types/_find_fn.md) |
| 272 | `crt::locale::pointers` | [`pointers.md`](types/pointers.md) |
| 273 | `tag::PARAMDESC` | [`paramdesc.md`](types/paramdesc.md) |
| 274 | `tag::CALLCONV` | [`callconv.md`](types/callconv.md) |
| 275 | `crt::lc_time_data` | [`lc_time_data.md`](types/lc_time_data.md) |
| 276 | `DNameStatus` | [`dnamestatus.md`](types/dnamestatus.md) |
| 277 | `_CLIENT_ID` | [`_client_id.md`](types/_client_id.md) |
| 278 | `_GUID` | [`_guid.md`](types/_guid.md) |
| 279 | `_FP80` | [`_fp80.md`](types/_fp80.md) |
| 280 | `ISequentialStream` | [`isequentialstream.md`](types/isequentialstream.md) |
| 281 | `tag::PARSEACTION` | [`parseaction.md`](types/parseaction.md) |
| 282 | `std::strong_ordering` | [`strong_ordering.md`](types/strong_ordering.md) |
| 283 | `Tokens` | [`tokens.md`](types/tokens.md) |
| 284 | `CsFrame` | [`csframe.md`](types/csframe.md) |
| 285 | `_PROCESSOR_NUMBER` | [`_processor_number.md`](types/_processor_number.md) |
| 286 | `_s__RTTIBaseClassDescriptor` | [`_s__rttibaseclassdescriptor.md`](types/_s__rttibaseclassdescriptor.md) |
| 287 | `_KNONVOLATILE_CONTEXT_POINTERS` | [`_knonvolatile_context_pointers.md`](types/_knonvolatile_context_pointers.md) |
| 288 | `_s__RTTICompleteObjectLocator2` | [`_s__rtticompleteobjectlocator2.md`](types/_s__rtticompleteobjectlocator2.md) |
| 289 | `std::ranges::_Distance_fn` | [`_distance_fn.md`](types/_distance_fn.md) |
| 290 | `vcrt::lock_id` | [`lock_id.md`](types/lock_id.md) |
| 291 | `tag::DISPPARAMS` | [`dispparams.md`](types/dispparams.md) |
| 292 | `tag::DOMNodeType` | [`domnodetype.md`](types/domnodetype.md) |
| 293 | `_ACTIVATION_CONTEXT_STACK` | [`_activation_context_stack.md`](types/_activation_context_stack.md) |
| 294 | `std::ranges::subrange_kind` | [`subrange_kind.md`](types/subrange_kind.md) |
| 295 | `crt::locale::data_public` | [`data_public.md`](types/data_public.md) |
| 296 | `crt::qualified_locale_data_downlevel` | [`qualified_locale_data_downlevel.md`](types/qualified_locale_data_downlevel.md) |
| 297 | `std::float_round_style` | [`float_round_style.md`](types/float_round_style.md) |
| 298 | `_s__RTTIBaseClassArray` | [`_s__rttibaseclassarray.md`](types/_s__rttibaseclassarray.md) |
| 299 | `GS::HANDLER_DATA` | [`handler_data.md`](types/handler_data.md) |
| 300 | `crt::strtox::big_integer` | [`big_integer.md`](types/big_integer.md) |
| 301 | `std::_Container_base0` | [`_container_base0.md`](types/_container_base0.md) |
| 302 | `pairNode` | [`pairnode.md`](types/pairnode.md) |
| 303 | `_CUSTOM_SYSTEM_EVENT_TRIGGER_CONFIG` | [`_custom_system_event_trigger_config.md`](types/_custom_system_event_trigger_config.md) |
| 304 | `crt::stdio_output::FLAG` | [`flag.md`](types/flag.md) |
| 305 | `IMAGE::FILE_HEADER` | [`file_header.md`](types/file_header.md) |
| 306 | `scrt::narrow_environment_policy` | [`narrow_environment_policy.md`](types/narrow_environment_policy.md) |
| 307 | `CastGuardVftables` | [`castguardvftables.md`](types/castguardvftables.md) |
| 308 | `VARENUM` | [`varenum.md`](types/varenum.md) |
| 309 | `FH4::SepIPtoStateMap4` | [`sepiptostatemap4.md`](types/sepiptostatemap4.md) |
| 310 | `crt::qualified_locale_data` | [`qualified_locale_data.md`](types/qualified_locale_data.md) |
| 311 | `std::bad::alloc` | [`alloc.md`](types/alloc.md) |
| 312 | `_s_TryBlockMapEntry` | [`_s_tryblockmapentry.md`](types/_s_tryblockmapentry.md) |
| 313 | `std::weak_ordering` | [`weak_ordering.md`](types/weak_ordering.md) |
| 314 | `tag::CLIPDATA` | [`clipdata.md`](types/clipdata.md) |
| 315 | `DNameStatusNode` | [`dnamestatusnode.md`](types/dnamestatusnode.md) |
| 316 | `IMAGE::NT_HEADERS64` | [`nt_headers64.md`](types/nt_headers64.md) |
| 317 | `IRecordInfo` | [`irecordinfo.md`](types/irecordinfo.md) |
| 318 | `_CRT_DOUBLE` | [`_crt_double.md`](types/_crt_double.md) |
| 319 | `tag::VARKIND` | [`varkind.md`](types/varkind.md) |
| 320 | `acrt::fp_class` | [`fp_class.md`](types/fp_class.md) |
| 321 | `TPI_t` | [`tpi_t.md`](types/tpi_t.md) |
| 322 | `tag::CABSTR` | [`cabstr.md`](types/cabstr.md) |
| 323 | `std::bad::variant_access` | [`variant_access.md`](types/variant_access.md) |
| 324 | `FH4::IPtoStateMap4` | [`iptostatemap4.md`](types/iptostatemap4.md) |
| 325 | `tag::VersionedStream` | [`versionedstream.md`](types/versionedstream.md) |
| 326 | `crt::ctype_compatibility_data` | [`ctype_compatibility_data.md`](types/ctype_compatibility_data.md) |
| 327 | `IEnumSTATSTG` | [`ienumstatstg.md`](types/ienumstatstg.md) |
| 328 | `acrt::get_developer_information_policy::__l2::developer_information_policy_properties` | [`developer_information_policy_properties.md`](types/developer_information_policy_properties.md) |
| 329 | `__MIDL_ICodeInstall_0001` | [`__midl_icodeinstall_0001.md`](types/__midl_icodeinstall_0001.md) |
| 330 | `__FrameHandler4` | [`__framehandler4.md`](types/__framehandler4.md) |
| 331 | `tag::IDLDESC` | [`idldesc.md`](types/idldesc.md) |
| 332 | `tag::PROPVARIANT` | [`propvariant.md`](types/propvariant.md) |
| 333 | `__std_type_info_data` | [`__std_type_info_data.md`](types/__std_type_info_data.md) |
| 334 | `tag::CLSCTX` | [`clsctx.md`](types/clsctx.md) |
| 335 | `tag::CALPWSTR` | [`calpwstr.md`](types/calpwstr.md) |
| 336 | `AppPolicyWindowingModel` | [`apppolicywindowingmodel.md`](types/apppolicywindowingmodel.md) |
| 337 | `acrt::rounding_mode` | [`rounding_mode.md`](types/rounding_mode.md) |
| 338 | `_TEB_ACTIVE_FRAME` | [`_teb_active_frame.md`](types/_teb_active_frame.md) |
| 339 | `tag::CALPSTR` | [`calpstr.md`](types/calpstr.md) |
| 340 | `acrt::fenv_abstract_control` | [`fenv_abstract_control.md`](types/fenv_abstract_control.md) |
| 341 | `_DISPATCHER_CONTEXT` | [`_dispatcher_context.md`](types/_dispatcher_context.md) |
| 342 | `_FP128` | [`_fp128.md`](types/_fp128.md) |
| 343 | `acrt::fenv_machine_sse_control` | [`fenv_machine_sse_control.md`](types/fenv_machine_sse_control.md) |
| 344 | `std::_Basic_container_proxy_ptr12` | [`_basic_container_proxy_ptr12.md`](types/_basic_container_proxy_ptr12.md) |
| 345 | `_FPQ64` | [`_fpq64.md`](types/_fpq64.md) |
| 346 | `HWND__` | [`hwnd.md`](types/hwnd.md) |
| 347 | `ISA_AVAILABILITY` | [`isa_availability.md`](types/isa_availability.md) |
| 348 | `__MIDL_IUri_0001` | [`__midl_iuri_0001.md`](types/__midl_iuri_0001.md) |
| 349 | `_s_CatchableType` | [`_s_catchabletype.md`](types/_s_catchabletype.md) |
| 350 | `crt::lowio_text_mode` | [`lowio_text_mode.md`](types/lowio_text_mode.md) |
| 351 | `tag::VARIANT` | [`variant.md`](types/variant.md) |
| 352 | `FH4::HandlerMap4` | [`handlermap4.md`](types/handlermap4.md) |
| 353 | `_M128A` | [`_m128a.md`](types/_m128a.md) |
| 354 | `FH4::HandlerType4` | [`handlertype4.md`](types/handlertype4.md) |
| 355 | `PdbNestedType_7004` | [`pdbnestedtype_7004.md`](types/pdbnestedtype_7004.md) |
| 356 | `crt::exit_cleanup_mode` | [`exit_cleanup_mode.md`](types/exit_cleanup_mode.md) |
| 357 | `engine::Asset_` | [`asset.md`](types/asset.md) |
| 358 | `_NT_TIB` | [`_nt_tib.md`](types/_nt_tib.md) |
| 359 | `std::_Num_float_base` | [`_num_float_base.md`](types/_num_float_base.md) |
| 360 | `FH4::Compress::RVAoffsets` | [`rvaoffsets.md`](types/rvaoffsets.md) |
| 361 | `std::nullopt_t` | [`nullopt_t.md`](types/nullopt_t.md) |
| 362 | `tag::QUERYOPTION` | [`queryoption.md`](types/queryoption.md) |
| 363 | `std::bad::array_new_length` | [`array_new_length.md`](types/array_new_length.md) |
| 364 | `FH4::IPtoStateMapEntry4` | [`iptostatemapentry4.md`](types/iptostatemapentry4.md) |
| 365 | `IMAGE::RUNTIME_FUNCTION_ENTRY` | [`runtime_function_entry.md`](types/runtime_function_entry.md) |
| 366 | `_JOBOBJECTINFOCLASS` | [`_jobobjectinfoclass.md`](types/_jobobjectinfoclass.md) |
| 367 | `_s_CatchableTypeArray` | [`_s_catchabletypearray.md`](types/_s_catchabletypearray.md) |
| 368 | `crt::internal_free_policy` | [`internal_free_policy.md`](types/internal_free_policy.md) |
| 369 | `acrt::fenv_abstract_status` | [`fenv_abstract_status.md`](types/fenv_abstract_status.md) |
| 370 | `crt::state_management::global_state_index` | [`global_state_index.md`](types/global_state_index.md) |
| 371 | `RTL::CRITICAL_SECTION` | [`critical_section.md`](types/critical_section.md) |
| 372 | `crt::hmodule_traits` | [`hmodule_traits.md`](types/hmodule_traits.md) |
| 373 | `developer_information_policy` | [`developer_information_policy.md`](types/developer_information_policy.md) |
| 374 | `_U64` | [`_u64.md`](types/_u64.md) |
| 375 | `_expandlocale_locale_name_cache` | [`_expandlocale_locale_name_cache.md`](types/_expandlocale_locale_name_cache.md) |
| 376 | `FH4::UnwindMapEntry4_` | [`unwindmapentry4.md`](types/unwindmapentry4.md) |
| 377 | `tag::DESCKIND` | [`desckind.md`](types/desckind.md) |
| 378 | `PS::WAKE_REASON` | [`wake_reason.md`](types/wake_reason.md) |
| 379 | `std::ranges::dangling` | [`dangling.md`](types/dangling.md) |
| 380 | `tag::SAFEARRAYBOUND` | [`safearraybound.md`](types/safearraybound.md) |
| 381 | `_PEB_LDR_DATA` | [`_peb_ldr_data.md`](types/_peb_ldr_data.md) |
| 382 | `__std_exception_data` | [`__std_exception_data.md`](types/__std_exception_data.md) |
| 383 | `IndirectionKind` | [`indirectionkind.md`](types/indirectionkind.md) |
| 384 | `_JUMP_BUFFER` | [`_jump_buffer.md`](types/_jump_buffer.md) |
| 385 | `_MEM_DEDICATED_ATTRIBUTE_TYPE` | [`_mem_dedicated_attribute_type.md`](types/_mem_dedicated_attribute_type.md) |
| 386 | `demangle_fixture::Calculator_` | [`calculator.md`](types/calculator.md) |
| 387 | `_s__CatchableTypeArray` | [`_s__catchabletypearray.md`](types/_s__catchabletypearray.md) |
| 388 | `_bcp47_section` | [`_bcp47_section.md`](types/_bcp47_section.md) |
| 389 | `std::ranges::_Advance_fn` | [`_advance_fn.md`](types/_advance_fn.md) |
| 390 | `acrt::fenv_machine_sse_status` | [`fenv_machine_sse_status.md`](types/fenv_machine_sse_status.md) |
| 391 | `tag::CACLSID` | [`caclsid.md`](types/caclsid.md) |
| 392 | `std::_Unused_parameter` | [`_unused_parameter.md`](types/_unused_parameter.md) |
| 393 | `FH4::TryBlockMap4` | [`tryblockmap4.md`](types/tryblockmap4.md) |
| 394 | `tag::AR_STATE` | [`ar_state.md`](types/ar_state.md) |
| 395 | `_SYSTEMTIME` | [`_systemtime.md`](types/_systemtime.md) |
| 396 | `_FILETIME` | [`_filetime.md`](types/_filetime.md) |
| 397 | `tag::CADBL` | [`cadbl.md`](types/cadbl.md) |
| 398 | `FT` | [`ft.md`](types/ft.md) |
| 399 | `std::endian` | [`endian.md`](types/endian.md) |
| 400 | `_onexit_table_t` | [`_onexit_table_t.md`](types/_onexit_table_t.md) |
| 401 | `std::in_place_t` | [`in_place_t.md`](types/in_place_t.md) |
| 402 | `__m128i` | [`__m128i.md`](types/__m128i.md) |
| 403 | `EngineConfig_` | [`engineconfig.md`](types/engineconfig.md) |
| 404 | `RTL::USER_PROCESS_PARAMETERS` | [`user_process_parameters.md`](types/user_process_parameters.md) |
| 405 | `_bcp47_section_delimiter` | [`_bcp47_section_delimiter.md`](types/_bcp47_section_delimiter.md) |
| 406 | `_MACHINE_ATTRIBUTES` | [`_machine_attributes.md`](types/_machine_attributes.md) |
| 407 | `PdbNestedType_10143` | [`pdbnestedtype_10143.md`](types/pdbnestedtype_10143.md) |
| 408 | `std::ranges::_Next_fn` | [`_next_fn.md`](types/_next_fn.md) |
| 409 | `PacketControlFlags_` | [`packetcontrolflags.md`](types/packetcontrolflags.md) |
| 410 | `_SYSTEM_POOL_LIMIT_MEM_TYPE` | [`_system_pool_limit_mem_type.md`](types/_system_pool_limit_mem_type.md) |
| 411 | `type::info_node` | [`info_node.md`](types/info_node.md) |
| 412 | `tag::COINITBASE` | [`coinitbase.md`](types/coinitbase.md) |
| 413 | `std::_Distance_unknown` | [`_distance_unknown.md`](types/_distance_unknown.md) |
| 414 | `std::bad::cast` | [`cast.md`](types/cast.md) |
| 415 | `std::nested_exception` | [`nested_exception.md`](types/nested_exception.md) |
| 416 | `_FPIEEE_EXCEPTION_FLAGS` | [`_fpieee_exception_flags.md`](types/_fpieee_exception_flags.md) |
| 417 | `FH4::FuncInfo4` | [`funcinfo4.md`](types/funcinfo4.md) |
| 418 | `scrt::wide_environment_policy` | [`wide_environment_policy.md`](types/wide_environment_policy.md) |
| 419 | `acrt::has_trailing_digits` | [`has_trailing_digits.md`](types/has_trailing_digits.md) |
| 420 | `tag::CAUI` | [`caui.md`](types/caui.md) |
| 421 | `tag::CABSTRBLOB` | [`cabstrblob.md`](types/cabstrblob.md) |
| 422 | `_EXCEPTION_RECORD` | [`_exception_record.md`](types/_exception_record.md) |
| 423 | `tag::TYSPEC` | [`tyspec.md`](types/tyspec.md) |
| 424 | `acrt::precision_style` | [`precision_style.md`](types/precision_style.md) |
| 425 | `_STARTUPINFOW` | [`_startupinfow.md`](types/_startupinfow.md) |
| 426 | `_CONTEXT` | [`_context.md`](types/_context.md) |
| 427 | `tag::CASCODE` | [`cascode.md`](types/cascode.md) |
| 428 | `_UNWIND_CODE` | [`_unwind_code.md`](types/_unwind_code.md) |
| 429 | `_STARTUPINFOA` | [`_startupinfoa.md`](types/_startupinfoa.md) |
| 430 | `scrt::no_argv_policy` | [`no_argv_policy.md`](types/no_argv_policy.md) |
| 431 | `_ULARGE_INTEGER` | [`_ularge_integer.md`](types/_ularge_integer.md) |
| 432 | `std::_Container_proxy` | [`_container_proxy.md`](types/_container_proxy.md) |
| 433 | `_SLIST_ENTRY` | [`_slist_entry.md`](types/_slist_entry.md) |
| 434 | `_STRING` | [`_string.md`](types/_string.md) |
| 435 | `RTL::ACTIVATION_CONTEXT_STACK_FRAME` | [`activation_context_stack_frame.md`](types/activation_context_stack_frame.md) |
| 436 | `HWINSTA__` | [`hwinsta.md`](types/hwinsta.md) |
| 437 | `_FPIEEE_RECORD` | [`_fpieee_record.md`](types/_fpieee_record.md) |
| 438 | `_SECURITY_ATTRIBUTES` | [`_security_attributes.md`](types/_security_attributes.md) |
| 439 | `__m256i` | [`__m256i.md`](types/__m256i.md) |
| 440 | `_SETJMP_FLOAT128` | [`_setjmp_float128.md`](types/_setjmp_float128.md) |
| 441 | `_POWER_LIMIT_TYPES` | [`_power_limit_types.md`](types/_power_limit_types.md) |
| 442 | `_s__ThrowInfo` | [`_s__throwinfo.md`](types/_s__throwinfo.md) |
| 443 | `tag::ELEMDESC` | [`elemdesc.md`](types/elemdesc.md) |
| 444 | `_s__CatchableType` | [`_s__catchabletype.md`](types/_s__catchabletype.md) |
| 445 | `std::_Compare_ncmp` | [`_compare_ncmp.md`](types/_compare_ncmp.md) |
| 446 | `crt::public_free_policy` | [`public_free_policy.md`](types/public_free_policy.md) |
| 447 | `crt::exit_return_mode` | [`exit_return_mode.md`](types/exit_return_mode.md) |
| 448 | `acrt::get_windowing_model_policy::__l2::windowing_model_policy_properties` | [`windowing_model_policy_properties.md`](types/windowing_model_policy_properties.md) |
| 449 | `_s_HandlerType` | [`_s_handlertype.md`](types/_s_handlertype.md) |
| 450 | `RTL::CRITICAL_SECTION_DEBUG` | [`critical_section_debug.md`](types/critical_section_debug.md) |
| 451 | `tag::CAFLT` | [`caflt.md`](types/caflt.md) |
| 452 | `crt::stdio_output::formatting_buffer` | [`formatting_buffer.md`](types/formatting_buffer.md) |
| 453 | `_RS5_IMAGE_LOAD_CONFIG_DIRECTORY64` | [`_rs5_image_load_config_directory64.md`](types/_rs5_image_load_config_directory64.md) |
| 454 | `FH4::HandlerTypeHeader::contType` | [`conttype.md`](types/conttype.md) |
| 455 | `std::__non_rtti_object` | [`__non_rtti_object.md`](types/__non_rtti_object.md) |
| 456 | `_TEB_ACTIVE_FRAME_CONTEXT` | [`_teb_active_frame_context.md`](types/_teb_active_frame_context.md) |
| 457 | `crt::strtox::multiply_by_power_of_ten::__l2::unpack_index` | [`unpack_index.md`](types/unpack_index.md) |
| 458 | `vcrt::ptd` | [`ptd.md`](types/ptd.md) |
| 459 | `FrameInfo` | [`frameinfo.md`](types/frameinfo.md) |
| 460 | `crt::locale::refcount` | [`refcount.md`](types/refcount.md) |
| 461 | `std::_Compare_ord` | [`_compare_ord.md`](types/_compare_ord.md) |
| 462 | `tag::TYPEKIND` | [`typekind.md`](types/typekind.md) |
| 463 | `PdbFunctionType_12777` | [`pdbfunctiontype_12777.md`](types/pdbfunctiontype_12777.md) |
| 464 | `PdbFunctionType_4153` | [`pdbfunctiontype_4153.md`](types/pdbfunctiontype_4153.md) |
| 465 | `PdbFunctionType_4196` | [`pdbfunctiontype_4196.md`](types/pdbfunctiontype_4196.md) |
| 466 | `PdbFunctionType_4219` | [`pdbfunctiontype_4219.md`](types/pdbfunctiontype_4219.md) |
| 467 | `PdbFunctionType_4257` | [`pdbfunctiontype_4257.md`](types/pdbfunctiontype_4257.md) |
| 468 | `PdbFunctionType_4414` | [`pdbfunctiontype_4414.md`](types/pdbfunctiontype_4414.md) |
| 469 | `PdbFunctionType_4459` | [`pdbfunctiontype_4459.md`](types/pdbfunctiontype_4459.md) |
| 470 | `PdbFunctionType_4718` | [`pdbfunctiontype_4718.md`](types/pdbfunctiontype_4718.md) |
| 471 | `PdbFunctionType_4722` | [`pdbfunctiontype_4722.md`](types/pdbfunctiontype_4722.md) |
| 472 | `PdbFunctionType_4729` | [`pdbfunctiontype_4729.md`](types/pdbfunctiontype_4729.md) |
| 473 | `PdbFunctionType_5473` | [`pdbfunctiontype_5473.md`](types/pdbfunctiontype_5473.md) |
| 474 | `PdbFunctionType_5508` | [`pdbfunctiontype_5508.md`](types/pdbfunctiontype_5508.md) |
| 475 | `PdbFunctionType_5863` | [`pdbfunctiontype_5863.md`](types/pdbfunctiontype_5863.md) |
| 476 | `PdbFunctionType_7582` | [`pdbfunctiontype_7582.md`](types/pdbfunctiontype_7582.md) |
| 477 | `PdbFunctionType_7588` | [`pdbfunctiontype_7588.md`](types/pdbfunctiontype_7588.md) |
| 478 | `PdbFunctionType_8198` | [`pdbfunctiontype_8198.md`](types/pdbfunctiontype_8198.md) |
| 479 | `PdbFunctionType_9444` | [`pdbfunctiontype_9444.md`](types/pdbfunctiontype_9444.md) |
| 480 | `wchar_t` | [`wchar_t.md`](types/wchar_t.md) |
| 481 | `Player` | [`player.md`](types/player.md) |
| 482 | `PlayerCallback` | [`playercallback.md`](types/playercallback.md) |
| 483 | `PlayerId` | [`playerid.md`](types/playerid.md) |
| 484 | `PlayerKind` | [`playerkind.md`](types/playerkind.md) |
| 485 | `uint1` | [`uint1.md`](types/uint1.md) |
| 486 | `uint2` | [`uint2.md`](types/uint2.md) |
| 487 | `uint32_t` | [`uint32_t.md`](types/uint32_t.md) |
| 488 | `uint4` | [`uint4.md`](types/uint4.md) |
| 489 | `uint64_t` | [`uint64_t.md`](types/uint64_t.md) |
| 490 | `uint8` | [`uint8.md`](types/uint8.md) |
| 491 | `undefined` | [`undefined.md`](types/undefined.md) |
| 492 | `undefined1` | [`undefined1.md`](types/undefined1.md) |
| 493 | `undefined2` | [`undefined2.md`](types/undefined2.md) |
| 494 | `undefined4` | [`undefined4.md`](types/undefined4.md) |
| 495 | `undefined8` | [`undefined8.md`](types/undefined8.md) |
| 496 | `void_t` | [`void_t.md`](types/void_t.md) |

- Current types reported: `496`
- Type report files: `483`
- Pointer and array wrapper types are omitted.
- Type order: stable type ID ascending; same-name types share one report file.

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
| 8 | `overload_fixture::combine_` | `0x1400010C0` | 4 | 6 | [`FUN_1400010C0.md`](FUN_1400010C0.md) |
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
| 22 | `snapshot::damage` | `0x140001320` | 8 | 35 | [`FUN_140001320.md`](FUN_140001320.md) |
| 23 | `engine::abort` | `0x140001340` | 5 | 14 | [`FUN_140001340.md`](FUN_140001340.md) |
| 24 | `abort_path_one` | `0x140001360` | 10 | 49 | [`FUN_140001360.md`](FUN_140001360.md) |
| 25 | `abort_path_two` | `0x140001390` | 10 | 50 | [`FUN_140001390.md`](FUN_140001390.md) |
| 26 | `abort_path_three` | `0x1400013C0` | 10 | 50 | [`FUN_1400013C0.md`](FUN_1400013C0.md) |
| 27 | `resource_lookup` | `0x1400013F0` | 27 | 104 | [`FUN_1400013F0.md`](FUN_1400013F0.md) |
| 28 | `system_calls` | `0x140001470` | 10 | 43 | [`FUN_140001470.md`](FUN_140001470.md) |
| 29 | `snapshot::kernel_api` | `0x1400014B0` | 9 | 54 | [`FUN_1400014B0.md`](FUN_1400014B0.md) |
| 30 | `snapshot::kernel_filetime` | `0x1400014D0` | 15 | 85 | [`FUN_1400014D0.md`](FUN_1400014D0.md) |
| 31 | `snapshot::kernel_heap_publish` | `0x140001500` | 16 | 74 | [`FUN_140001500.md`](FUN_140001500.md) |
| 32 | `snapshot::kernel_heap_graph_publish` | `0x140001550` | 27 | 116 | [`FUN_140001550.md`](FUN_140001550.md) |
| 33 | `snapshot::kernel_api_tail` | `0x1400015C0` | 1 | 1 | [`FUN_1400015C0.md`](FUN_1400015C0.md) |
| 34 | `snapshot::global_write_helper` | `0x1400015D0` | 6 | 35 | [`FUN_1400015D0.md`](FUN_1400015D0.md) |
| 35 | `snapshot::global_write_caller` | `0x1400015F0` | 5 | 34 | [`FUN_1400015F0.md`](FUN_1400015F0.md) |
| 36 | `snapshot::compare_ints` | `0x140001610` | 9 | 47 | [`FUN_140001610.md`](FUN_140001610.md) |
| 37 | `snapshot::static_qsort` | `0x140001630` | 49 | 227 | [`FUN_140001630.md`](FUN_140001630.md) |
| 38 | `snapshot::nested_leaf` | `0x1400016D0` | 27 | 157 | [`FUN_1400016D0.md`](FUN_1400016D0.md) |
| 39 | `snapshot::nested_control_flow` | `0x140001720` | 91 | 448 | [`FUN_140001720.md`](FUN_140001720.md) |
| 40 | `snapshot::pointer_retarget` | `0x140001840` | 17 | 77 | [`FUN_140001840.md`](FUN_140001840.md) |
| 41 | `shutdown_engine` | `0x140001890` | 3 | 15 | [`FUN_140001890.md`](FUN_140001890.md) |
| 42 | `engine::tick` | `0x1400018B0` | 148 | 528 | [`FUN_1400018B0.md`](FUN_1400018B0.md) |
| 43 | `update_packet_control_flags` | `0x140001B40` | 49 | 502 | [`FUN_140001B40.md`](FUN_140001B40.md) |
| 44 | `snapshot::eight_argument_callee` | `0x140001BD0` | 8 | 83 | [`FUN_140001BD0.md`](FUN_140001BD0.md) |
| 45 | `snapshot::eight_argument_caller` | `0x140001BF0` | 13 | 61 | [`FUN_140001BF0.md`](FUN_140001BF0.md) |
| 46 | `fixture_entry` | `0x140001C30` | 120 | 413 | [`FUN_140001C30.md`](FUN_140001C30.md) |
| 47 | `engine::Asset::Asset` | `0x140001E90` | 5 | 10 | [`FUN_140001E90.md`](FUN_140001E90.md) |
| 48 | `engine::Entity::Entity` | `0x140001EB0` | 6 | 13 | [`FUN_140001EB0.md`](FUN_140001EB0.md) |
| 49 | `engine::Ped::Ped` | `0x140001ED0` | 14 | 47 | [`FUN_140001ED0.md`](FUN_140001ED0.md) |
| 50 | `engine::Player::Player` | `0x140001F00` | 12 | 43 | [`FUN_140001F00.md`](FUN_140001F00.md) |
| 51 | `engine::ScriptAsset::ScriptAsset` | `0x140001F30` | 14 | 47 | [`FUN_140001F30.md`](FUN_140001F30.md) |
| 52 | `engine::TextureAsset::TextureAsset` | `0x140001F60` | 18 | 58 | [`FUN_140001F60.md`](FUN_140001F60.md) |
| 53 | `engine::Vehicle::Vehicle` | `0x140001FA0` | 14 | 47 | [`FUN_140001FA0.md`](FUN_140001FA0.md) |
| 54 | `engine::Asset::_Asset` | `0x140001FD0` | 3 | 6 | [`FUN_140001FD0.md`](FUN_140001FD0.md) |
| 55 | `engine::Entity::_Entity` | `0x140001FE0` | 3 | 6 | [`FUN_140001FE0.md`](FUN_140001FE0.md) |
| 56 | `engine::Ped::_Ped` | `0x140001FF0` | 4 | 7 | [`FUN_140001FF0.md`](FUN_140001FF0.md) |
| 57 | `engine::Player::_Player` | `0x140002010` | 4 | 7 | [`FUN_140002010.md`](FUN_140002010.md) |
| 58 | `engine::ScriptAsset::_ScriptAsset` | `0x140002030` | 1 | 1 | [`FUN_140002030.md`](FUN_140002030.md) |
| 59 | `engine::TextureAsset::_TextureAsset` | `0x140002040` | 1 | 1 | [`FUN_140002040.md`](FUN_140002040.md) |
| 60 | `engine::Vehicle::_Vehicle` | `0x140002050` | 4 | 7 | [`FUN_140002050.md`](FUN_140002050.md) |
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
| 77 | `crt::cached_ptd_host::get_raw_ptd` | `0x140002598` | 29 | 132 | [`FUN_140002598.md`](FUN_140002598.md) |
| 78 | `crt::cached_ptd_host::get_raw_ptd_noexit` | `0x140002600` | 30 | 113 | [`FUN_140002600.md`](FUN_140002600.md) |
| 79 | `crt::state_management::dual::state::global_void____cdecl_wchar_t_const__wchar_t_const__wchar_t_const__unsigned_int_unsigned___int64::value` | `0x14000266C` | 22 | 89 | [`FUN_14000266C.md`](FUN_14000266C.md) |
| 80 | `acrt::call_reportfault` | `0x1400026B8` | 86 | 366 | [`FUN_1400026B8.md`](FUN_1400026B8.md) |
| 81 | `_invalid_parameter` | `0x140002828` | 39 | 181 | [`FUN_140002828.md`](FUN_140002828.md) |
| 82 | `_invalid_parameter_internal` | `0x1400028C4` | 49 | 174 | [`FUN_1400028C4.md`](FUN_1400028C4.md) |
| 83 | `_invalid_parameter_noinfo` | `0x14000297C` | 9 | 79 | [`FUN_14000297C.md`](FUN_14000297C.md) |
| 84 | `_invoke_watson` | `0x14000299C` | 16 | 51 | [`FUN_14000299C.md`](FUN_14000299C.md) |
| 85 | `acrt::errno_from_os_error` | `0x1400029E4` | 60 | 243 | [`FUN_1400029E4.md`](FUN_1400029E4.md) |
| 86 | `acrt::errno_map_os_error_ptd` | `0x140002AB4` | 11 | 44 | [`FUN_140002AB4.md`](FUN_140002AB4.md) |
| 87 | `__doserrno` | `0x140002AD8` | 9 | 48 | [`FUN_140002AD8.md`](FUN_140002AD8.md) |
| 88 | `_errno` | `0x140002AFC` | 9 | 48 | [`FUN_140002AFC.md`](FUN_140002AFC.md) |
| 89 | `guard::check_icall` | `0x140002B20` | 6 | 26 | [`FUN_140002B20.md`](FUN_140002B20.md) |
| 90 | `abort` | `0x140002B38` | 20 | 66 | [`FUN_140002B38.md`](FUN_140002B38.md) |
| 91 | `crt::seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__` | `0x140002B90` | 19 | 74 | [`FUN_140002B90.md`](FUN_140002B90.md) |
| 92 | `crt::seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__` | `0x140002BD0` | 22 | 65 | [`FUN_140002BD0.md`](FUN_140002BD0.md) |
| 93 | `construct_ptd_array` | `0x140002C18` | 48 | 143 | [`FUN_140002C18.md`](FUN_140002C18.md) |
| 94 | `internal_get_ptd_head_slow` | `0x140002CE8` | 51 | 204 | [`FUN_140002CE8.md`](FUN_140002CE8.md) |
| 95 | `replace_current_thread_locale_nolock` | `0x140002DA0` | 27 | 112 | [`FUN_140002DA0.md`](FUN_140002DA0.md) |
| 96 | `acrt::getptd` | `0x140002E08` | 7 | 37 | [`FUN_140002E08.md`](FUN_140002E08.md) |
| 97 | `acrt::getptd_head` | `0x140002E24` | 19 | 90 | [`FUN_140002E24.md`](FUN_140002E24.md) |
| 98 | `acrt::getptd_noexit` | `0x140002E68` | 43 | 163 | [`FUN_140002E68.md`](FUN_140002E68.md) |
| 99 | `acrt::getptd_noexit_explicit` | `0x140002EF8` | 27 | 122 | [`FUN_140002EF8.md`](FUN_140002EF8.md) |
| 100 | `crt::seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__` | `0x140002F60` | 30 | 102 | [`FUN_140002F60.md`](FUN_140002F60.md) |
| 101 | `acrt::set_locale_changed` | `0x140002FD0` | 3 | 9 | [`FUN_140002FD0.md`](FUN_140002FD0.md) |
| 102 | `acrt::uninitialize_locale` | `0x140002FDC` | 12 | 40 | [`FUN_140002FDC.md`](FUN_140002FDC.md) |
| 103 | `crt::seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__` | `0x14000300C` | 18 | 55 | [`FUN_14000300C.md`](FUN_14000300C.md) |
| 104 | `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__` | `0x140003044` | 48 | 218 | [`FUN_140003044.md`](FUN_140003044.md) |
| 105 | `common::exit` | `0x140003104` | 64 | 273 | [`FUN_140003104.md`](FUN_140003104.md) |
| 106 | `exit_or_terminate_process` | `0x1400031E8` | 13 | 46 | [`FUN_1400031E8.md`](FUN_1400031E8.md) |
| 107 | `try_cor_exit_process` | `0x140003218` | 26 | 115 | [`FUN_140003218.md`](FUN_140003218.md) |
| 108 | `_exit` | `0x14000327C` | 3 | 14 | [`FUN_14000327C.md`](FUN_14000327C.md) |
| 109 | `crt::seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__` | `0x140003288` | 21 | 97 | [`FUN_140003288.md`](FUN_140003288.md) |
| 110 | `acrt::get_sigabrt_handler` | `0x1400032D0` | 12 | 40 | [`FUN_1400032D0.md`](FUN_1400032D0.md) |
| 111 | `raise` | `0x140003300` | 173 | 886 | [`FUN_140003300.md`](FUN_140003300.md) |
| 112 | `_calloc_base` | `0x140003560` | 36 | 155 | [`FUN_140003560.md`](FUN_140003560.md) |
| 113 | `_free_base` | `0x1400035E0` | 19 | 81 | [`FUN_1400035E0.md`](FUN_1400035E0.md) |
| 114 | `select_heap` | `0x140003630` | 2 | 4 | [`FUN_140003630.md`](FUN_140003630.md) |
| 115 | `acrt::add_locale_ref` | `0x140003638` | 37 | 244 | [`FUN_140003638.md`](FUN_140003638.md) |
| 116 | `acrt::free_locale` | `0x1400036C4` | 89 | 386 | [`FUN_1400036C4.md`](FUN_1400036C4.md) |
| 117 | `acrt::locale::add_lc_time_reference` | `0x14000383C` | 11 | 58 | [`FUN_14000383C.md`](FUN_14000383C.md) |
| 118 | `acrt::locale::free_lc_time_if_unreferenced` | `0x140003864` | 18 | 73 | [`FUN_140003864.md`](FUN_140003864.md) |
| 119 | `acrt::locale::release_lc_time_reference` | `0x14000389C` | 11 | 67 | [`FUN_14000389C.md`](FUN_14000389C.md) |
| 120 | `acrt::release_locale_ref` | `0x1400038C4` | 43 | 301 | [`FUN_1400038C4.md`](FUN_1400038C4.md) |
| 121 | `acrt::update_thread_locale_data` | `0x14000396C` | 29 | 96 | [`FUN_14000396C.md`](FUN_14000396C.md) |
| 122 | `_updatetlocinfoEx_nolock` | `0x1400039DC` | 33 | 132 | [`FUN_1400039DC.md`](FUN_1400039DC.md) |
| 123 | `acrt::lock` | `0x140003A44` | 5 | 9 | [`FUN_140003A44.md`](FUN_140003A44.md) |
| 124 | `acrt::unlock` | `0x140003A60` | 5 | 9 | [`FUN_140003A60.md`](FUN_140003A60.md) |
| 125 | `try_get_function_slow` | `0x140003A7C` | 113 | 447 | [`FUN_140003A7C.md`](FUN_140003A7C.md) |
| 126 | `acrt::AppPolicyGetProcessTerminationMethodInternal` | `0x140003C30` | 24 | 88 | [`FUN_140003C30.md`](FUN_140003C30.md) |
| 127 | `acrt::FlsGetValue` | `0x140003C8C` | 1 | 1 | [`FUN_140003C8C.md`](FUN_140003C8C.md) |
| 128 | `acrt::FlsGetValue2` | `0x140003C94` | 2 | 2 | [`FUN_140003C94.md`](FUN_140003C94.md) |
| 129 | `acrt::FlsSetValue` | `0x140003CA0` | 1 | 1 | [`FUN_140003CA0.md`](FUN_140003CA0.md) |
| 130 | `acrt::InitializeCriticalSectionEx` | `0x140003CA8` | 1 | 1 | [`FUN_140003CA8.md`](FUN_140003CA8.md) |
| 131 | `acrt::LCMapStringEx` | `0x140003CB0` | 57 | 175 | [`FUN_140003CB0.md`](FUN_140003CB0.md) |
| 132 | `acrt::LocaleNameToLCID` | `0x140003DA4` | 27 | 90 | [`FUN_140003DA4.md`](FUN_140003DA4.md) |
| 133 | `crt::seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__` | `0x140003E08` | 122 | 518 | [`FUN_140003E08.md`](FUN_140003E08.md) |
| 134 | `_LocaleUpdate::_LocaleUpdate` | `0x140003FD8` | 41 | 145 | [`FUN_140003FD8.md`](FUN_140003FD8.md) |
| 135 | `getSystemCP` | `0x140004074` | 31 | 145 | [`FUN_140004074.md`](FUN_140004074.md) |
| 136 | `setSBCS` | `0x1400040F4` | 38 | 178 | [`FUN_1400040F4.md`](FUN_1400040F4.md) |
| 137 | `setSBUpLow` | `0x14000418C` | 132 | 635 | [`FUN_14000418C.md`](FUN_14000418C.md) |
| 138 | `setmbcp_internal` | `0x140004384` | 157 | 636 | [`FUN_140004384.md`](FUN_140004384.md) |
| 139 | `update_thread_multibyte_data_internal_` | `0x1400045F4` | 47 | 208 | [`FUN_1400045F4.md`](FUN_1400045F4.md) |
| 140 | `acrt::initialize_multibyte` | `0x1400046AC` | 19 | 51 | [`FUN_1400046AC.md`](FUN_1400046AC.md) |
| 141 | `acrt::update_thread_multibyte_data` | `0x14000470C` | 6 | 24 | [`FUN_14000470C.md`](FUN_14000470C.md) |
| 142 | `_setmbcp_nolock` | `0x140004728` | 197 | 918 | [`FUN_140004728.md`](FUN_140004728.md) |
| 143 | `acrt::locale::free_monetary` | `0x1400049F0` | 60 | 260 | [`FUN_1400049F0.md`](FUN_1400049F0.md) |
| 144 | `acrt::locale::free_numeric` | `0x140004AFC` | 28 | 123 | [`FUN_140004AFC.md`](FUN_140004AFC.md) |
| 145 | `free_crt_array_internal` | `0x140004B68` | 16 | 75 | [`FUN_140004B68.md`](FUN_140004B68.md) |
| 146 | `acrt::locale::free_time` | `0x140004B9C` | 57 | 167 | [`FUN_140004B9C.md`](FUN_140004B9C.md) |
| 147 | `_malloc_base` | `0x140004CB0` | 29 | 126 | [`FUN_140004CB0.md`](FUN_140004CB0.md) |
| 148 | `wcsncmp` | `0x140004D10` | 20 | 108 | [`FUN_140004D10.md`](FUN_140004D10.md) |
| 149 | `acrt::GetStringTypeA` | `0x140004D44` | 114 | 526 | [`FUN_140004D44.md`](FUN_140004D44.md) |
| 150 | `acrt::MultiByteToWideChar` | `0x140004ED4` | 51 | 258 | [`FUN_140004ED4.md`](FUN_140004ED4.md) |
| 151 | `acrt::update_locale_info` | `0x140004F64` | 14 | 62 | [`FUN_140004F64.md`](FUN_140004F64.md) |
| 152 | `acrt::update_locale_info_explicit` | `0x140004F98` | 15 | 66 | [`FUN_140004F98.md`](FUN_140004F98.md) |
| 153 | `acrt::update_multibyte_info` | `0x140004FD0` | 14 | 62 | [`FUN_140004FD0.md`](FUN_140004FD0.md) |
| 154 | `acrt::update_multibyte_info_explicit` | `0x140005004` | 15 | 66 | [`FUN_140005004.md`](FUN_140005004.md) |
| 155 | `guard::check_icall_nop` | `0x140005040` | 1 | 4 | [`FUN_140005040.md`](FUN_140005040.md) |
| 156 | `_initterm` | `0x140005050` | 18 | 83 | [`FUN_140005050.md`](FUN_140005050.md) |
| 157 | `crt::seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__` | `0x140005088` | 19 | 59 | [`FUN_140005088.md`](FUN_140005088.md) |
| 158 | `_lambda_f03950bc5685219e0bcd2087efbe011e::operator_` | `0x1400050C4` | 84 | 429 | [`FUN_1400050C4.md`](FUN_1400050C4.md) |
| 159 | `_execute_onexit_table` | `0x1400051DC` | 17 | 51 | [`FUN_1400051DC.md`](FUN_1400051DC.md) |
| 160 | `terminate` | `0x140005220` | 8 | 32 | [`FUN_140005220.md`](FUN_140005220.md) |
| 161 | `acrt::app_verifier_enabled` | `0x140005240` | 6 | 64 | [`FUN_140005240.md`](FUN_140005240.md) |
| 162 | `acrt::is_secure_process` | `0x14000525C` | 6 | 58 | [`FUN_14000525C.md`](FUN_14000525C.md) |
| 163 | `acrt::get_process_end_policy_` | `0x140005274` | 15 | 76 | [`FUN_140005274.md`](FUN_140005274.md) |
| 164 | `_callnewh` | `0x1400052B0` | 17 | 75 | [`FUN_1400052B0.md`](FUN_1400052B0.md) |
| 165 | `acrt::initialize_new_handler` | `0x1400052F0` | 2 | 4 | [`FUN_1400052F0.md`](FUN_1400052F0.md) |
| 166 | `_query_new_handler` | `0x140005300` | 17 | 101 | [`FUN_140005300.md`](FUN_140005300.md) |
| 167 | `_set_new_handler` | `0x140005340` | 26 | 154 | [`FUN_140005340.md`](FUN_140005340.md) |
| 168 | `_set_new_handler_` | `0x1400053A0` | 2 | 2 | [`FUN_1400053A0.md`](FUN_1400053A0.md) |
| 169 | `_query_new_mode` | `0x1400053B0` | 3 | 5 | [`FUN_1400053B0.md`](FUN_1400053B0.md) |
| 170 | `_set_new_mode` | `0x1400053C0` | 12 | 59 | [`FUN_1400053C0.md`](FUN_1400053C0.md) |
| 171 | `_get_heap_handle` | `0x1400053F0` | 2 | 4 | [`FUN_1400053F0.md`](FUN_1400053F0.md) |
| 172 | `acrt::initialize_heap` | `0x140005400` | 7 | 37 | [`FUN_140005400.md`](FUN_140005400.md) |
| 173 | `acrt::uninitialize_heap` | `0x140005430` | 3 | 13 | [`FUN_140005430.md`](FUN_140005430.md) |
| 174 | `acrt::getheap` | `0x140005450` | 2 | 4 | [`FUN_140005450.md`](FUN_140005450.md) |
| 175 | `acrt::DownlevelLocaleNameToLCID` | `0x140005458` | 50 | 227 | [`FUN_140005458.md`](FUN_140005458.md) |
| 176 | `acrt::LCMapStringA_stat` | `0x140005500` | 228 | 966 | [`FUN_140005500.md`](FUN_140005500.md) |
| 177 | `acrt::LCMapStringA` | `0x140005834` | 35 | 118 | [`FUN_140005834.md`](FUN_140005834.md) |
| 178 | `initialize_multibyte` | `0x1400058CC` | 6 | 36 | [`FUN_1400058CC.md`](FUN_1400058CC.md) |
| 179 | `crt::cached_ptd_host::update_locale_slow` | `0x1400058E0` | 30 | 105 | [`FUN_1400058E0.md`](FUN_1400058E0.md) |
| 180 | `__ascii_wcsnicmp` | `0x140005960` | 31 | 136 | [`FUN_140005960.md`](FUN_140005960.md) |
| 181 | `_recalloc_base` | `0x1400059D0` | 46 | 196 | [`FUN_1400059D0.md`](FUN_1400059D0.md) |
| 182 | `_recalloc` | `0x140005A70` | 1 | 1 | [`FUN_140005A70.md`](FUN_140005A70.md) |
| 183 | `__strncnt` | `0x140005A80` | 9 | 59 | [`FUN_140005A80.md`](FUN_140005A80.md) |
| 184 | `acrt::WideCharToMultiByte` | `0x140005A98` | 73 | 324 | [`FUN_140005A98.md`](FUN_140005A98.md) |
| 185 | `_msize_base` | `0x140005B80` | 14 | 71 | [`FUN_140005B80.md`](FUN_140005B80.md) |
| 186 | `_msize` | `0x140005BC0` | 1 | 1 | [`FUN_140005BC0.md`](FUN_140005BC0.md) |
| 187 | `_realloc_base` | `0x140005BD0` | 38 | 149 | [`FUN_140005BD0.md`](FUN_140005BD0.md) |
| 188 | `memset_repstos` | `0x140005C60` | 8 | 26 | [`FUN_140005C60.md`](FUN_140005C60.md) |
| 189 | `memset` | `0x140005C80` | 156 | 901 | [`FUN_140005C80.md`](FUN_140005C80.md) |
| 190 | `__DestructExceptionObject` | `0x140006008` | 33 | 169 | [`FUN_140006008.md`](FUN_140006008.md) |
| 191 | `_CallMemberFunction0` | `0x140006078` | 1 | 1 | [`FUN_140006078.md`](FUN_140006078.md) |
| 192 | `_IsExceptionObjectToBeDestroyed` | `0x14000607C` | 17 | 76 | [`FUN_14000607C.md`](FUN_14000607C.md) |
| 193 | `__AdjustPointer` | `0x1400060AC` | 11 | 60 | [`FUN_1400060AC.md`](FUN_1400060AC.md) |
| 194 | `__FrameUnwindFilter` | `0x1400060D0` | 28 | 138 | [`FUN_1400060D0.md`](FUN_1400060D0.md) |
| 195 | `__std_terminate` | `0x140006138` | 2 | 12 | [`FUN_140006138.md`](FUN_140006138.md) |
| 196 | `__C_specific_handler` | `0x140006144` | 144 | 670 | [`FUN_140006144.md`](FUN_140006144.md) |
| 197 | `_CallSETranslator___FrameHandler3_` | `0x14000633C` | 22 | 86 | [`FUN_14000633C.md`](FUN_14000633C.md) |
| 198 | `__FrameHandler3::CatchTryBlock` | `0x140006390` | 31 | 142 | [`FUN_140006390.md`](FUN_140006390.md) |
| 199 | `__FrameHandler3::ExecutionInCatch` | `0x1400063F4` | 14 | 51 | [`FUN_1400063F4.md`](FUN_1400063F4.md) |
| 200 | `__FrameHandler3::FrameUnwindToEmptyState` | `0x140006420` | 29 | 91 | [`FUN_140006420.md`](FUN_140006420.md) |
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
| 214 | `memcpy` | `0x140006A70` | 304 | 1569 | [`FUN_140006A70.md`](FUN_140006A70.md) |
| 215 | `vcrt::getptd` | `0x1400070E8` | 7 | 37 | [`FUN_1400070E8.md`](FUN_1400070E8.md) |
| 216 | `vcrt::getptd_noexit` | `0x140007104` | 53 | 198 | [`FUN_140007104.md`](FUN_140007104.md) |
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
| 227 | `BuildCatchObjectHelperInternal___FrameHandler3` | `0x140007358` | 145 | 609 | [`FUN_140007358.md`](FUN_140007358.md) |
| 228 | `BuildCatchObjectInternal___FrameHandler3` | `0x140007558` | 54 | 202 | [`FUN_140007558.md`](FUN_140007558.md) |
| 229 | `CatchIt___FrameHandler3` | `0x140007618` | 58 | 175 | [`FUN_140007618.md`](FUN_140007618.md) |
| 230 | `FindHandler___FrameHandler3` | `0x1400076EC` | 310 | 1423 | [`FUN_1400076EC.md`](FUN_1400076EC.md) |
| 231 | `FindHandlerForForeignException___FrameHandler3` | `0x140007BC4` | 143 | 660 | [`FUN_140007BC4.md`](FUN_140007BC4.md) |
| 232 | `TypeMatchHelper___FrameHandler3` | `0x140007DE0` | 99 | 430 | [`FUN_140007DE0.md`](FUN_140007DE0.md) |
| 233 | `__InternalCxxFrameHandler___FrameHandler3` | `0x140007F20` | 143 | 632 | [`FUN_140007F20.md`](FUN_140007F20.md) |
| 234 | `__InternalCxxFrameHandlerWrapper___FrameHandler3` | `0x140008158` | 1 | 1 | [`FUN_140008158.md`](FUN_140008158.md) |
| 235 | `std::bad::exception::exception` | `0x140008160` | 17 | 50 | [`FUN_140008160.md`](FUN_140008160.md) |
| 236 | `std::bad::exception::exception_` | `0x14000819C` | 7 | 26 | [`FUN_14000819C.md`](FUN_14000819C.md) |
| 237 | `std::exception::exception` | `0x1400081BC` | 15 | 47 | [`FUN_1400081BC.md`](FUN_1400081BC.md) |
| 238 | `std::bad::exception::_bad_exception` | `0x1400081F0` | 4 | 13 | [`FUN_1400081F0.md`](FUN_1400081F0.md) |
| 239 | `std::bad::exception::scalar_deleting_destructor` | `0x140008204` | 19 | 68 | [`FUN_140008204.md`](FUN_140008204.md) |
| 240 | `std::exception::scalar_deleting_destructor` | `0x140008248` | 19 | 68 | [`FUN_140008248.md`](FUN_140008248.md) |
| 241 | `__FrameHandler3::CxxCallCatchBlock_` | `0x14000828C` | 93 | 364 | [`FUN_14000828C.md`](FUN_14000828C.md) |
| 242 | `ExFilterRethrow` | `0x140008478` | 42 | 222 | [`FUN_140008478.md`](FUN_140008478.md) |
| 243 | `__FrameHandler3::FrameUnwindToState_` | `0x140008500` | 104 | 414 | [`FUN_140008500.md`](FUN_140008500.md) |
| 244 | `__FrameHandler3::GetHandlerSearchState` | `0x14000868C` | 44 | 109 | [`FUN_14000868C.md`](FUN_14000868C.md) |
| 245 | `IsInExceptionSpec` | `0x140008724` | 69 | 295 | [`FUN_140008724.md`](FUN_140008724.md) |
| 246 | `Is_bad_exception_allowed` | `0x140008814` | 41 | 212 | [`FUN_140008814.md`](FUN_140008814.md) |
| 247 | `_CallMemberFunction1` | `0x14000889C` | 3 | 3 | [`FUN_14000889C.md`](FUN_14000889C.md) |
| 248 | `_CallMemberFunction2` | `0x1400088A8` | 5 | 6 | [`FUN_1400088A8.md`](FUN_1400088A8.md) |
| 249 | `std::exception::what` | `0x1400088B8` | 4 | 23 | [`FUN_1400088B8.md`](FUN_1400088B8.md) |
| 250 | `try_get_function` | `0x1400088CC` | 88 | 369 | [`FUN_1400088CC.md`](FUN_1400088CC.md) |
| 251 | `vcrt::FlsGetValue` | `0x140008A1C` | 17 | 61 | [`FUN_140008A1C.md`](FUN_140008A1C.md) |
| 252 | `vcrt::FlsSetValue` | `0x140008A64` | 21 | 66 | [`FUN_140008A64.md`](FUN_140008A64.md) |
| 253 | `_CallSettingFrame` | `0x140008AD0` | 16 | 53 | [`FUN_140008AD0.md`](FUN_140008AD0.md) |
| 254 | `_CallSettingFrame_LookupContinuationIndex` | `0x140008B20` | 11 | 43 | [`FUN_140008B20.md`](FUN_140008B20.md) |
| 255 | `_CallSettingFrame_NotifyContinuationAddr` | `0x140008B50` | 9 | 36 | [`FUN_140008B50.md`](FUN_140008B50.md) |
| 256 | `_CallSettingFrameEncoded` | `0x140008B80` | 17 | 57 | [`FUN_140008B80.md`](FUN_140008B80.md) |
| 257 | `__std_exception_copy` | `0x140008BC8` | 41 | 157 | [`FUN_140008BC8.md`](FUN_140008BC8.md) |
| 258 | `__std_exception_destroy` | `0x140008C58` | 12 | 64 | [`FUN_140008C58.md`](FUN_140008C58.md) |
| 259 | `__std_type_info_compare` | `0x140008C80` | 16 | 109 | [`FUN_140008C80.md`](FUN_140008C80.md) |
| 260 | `_CxxThrowException` | `0x140008CA8` | 42 | 154 | [`FUN_140008CA8.md`](FUN_140008CA8.md) |
| 261 | `__report_gsfailure` | `0x140008D50` | 61 | 200 | [`FUN_140008D50.md`](FUN_140008D50.md) |
| 262 | `GS::HandlerCheck` | `0x140008EC4` | 8 | 30 | [`FUN_140008EC4.md`](FUN_140008EC4.md) |
| 263 | `GS::HandlerCheckCommon` | `0x140008EE4` | 28 | 135 | [`FUN_140008EE4.md`](FUN_140008EE4.md) |
| 264 | `crt::debugger_hook` | `0x140008F40` | 2 | 12 | [`FUN_140008F40.md`](FUN_140008F40.md) |
| 265 | `__chkstk` | `0x140008F60` | 19 | 95 | [`FUN_140008F60.md`](FUN_140008F60.md) |
| 266 | `type::info::scalar_deleting_destructor` | `0x140008FB0` | 13 | 47 | [`FUN_140008FB0.md`](FUN_140008FB0.md) |
| 267 | `_FindPESection` | `0x140008FE0` | 23 | 141 | [`FUN_140008FE0.md`](FUN_140008FE0.md) |
| 268 | `_IsNonwritableInCurrentImage` | `0x140009030` | 24 | 133 | [`FUN_140009030.md`](FUN_140009030.md) |
| 269 | `_ValidateImageBase` | `0x140009080` | 14 | 79 | [`FUN_140009080.md`](FUN_140009080.md) |
| 270 | `operator_delete` | `0x1400090AC` | 1 | 1 | [`FUN_1400090AC.md`](FUN_1400090AC.md) |
| 271 | `operator_delete_` | `0x1400090B4` | 1 | 1 | [`FUN_1400090B4.md`](FUN_1400090B4.md) |
| 272 | `calloc` | `0x1400090C0` | 1 | 1 | [`FUN_1400090C0.md`](FUN_1400090C0.md) |
| 273 | `free` | `0x1400090D0` | 1 | 1 | [`FUN_1400090D0.md`](FUN_1400090D0.md) |
| 274 | `malloc` | `0x1400090E0` | 1 | 1 | [`FUN_1400090E0.md`](FUN_1400090E0.md) |
| 275 | `strcpy_s` | `0x1400090F0` | 36 | 161 | [`FUN_1400090F0.md`](FUN_1400090F0.md) |
| 276 | `_mbtowc_internal` | `0x140009170` | 103 | 408 | [`FUN_140009170.md`](FUN_140009170.md) |
| 277 | `crt::mbstring::__mblen_utf8` | `0x1400092E8` | 24 | 117 | [`FUN_1400092E8.md`](FUN_1400092E8.md) |
| 278 | `crt::mbstring::__mbrtoc32_utf8` | `0x140009320` | 130 | 674 | [`FUN_140009320.md`](FUN_140009320.md) |
| 279 | `crt::mbstring::__mbrtowc_utf8` | `0x1400094E0` | 20 | 97 | [`FUN_1400094E0.md`](FUN_1400094E0.md) |
| 280 | `crt::mbstring::__mbsrtowcs_utf8` | `0x140009528` | 123 | 589 | [`FUN_140009528.md`](FUN_140009528.md) |
| 281 | `_fileno` | `0x1400096E0` | 12 | 55 | [`FUN_1400096E0.md`](FUN_1400096E0.md) |
| 282 | `acrt::initialize_stdio` | `0x140009708` | 72 | 337 | [`FUN_140009708.md`](FUN_140009708.md) |
| 283 | `acrt::uninitialize_stdio` | `0x140009828` | 21 | 104 | [`FUN_140009828.md`](FUN_140009828.md) |
| 284 | `_lock_file` | `0x140009884` | 2 | 10 | [`FUN_140009884.md`](FUN_140009884.md) |
| 285 | `_unlock_file` | `0x140009890` | 2 | 10 | [`FUN_140009890.md`](FUN_140009890.md) |
| 286 | `crt::mbstring::reset_and_return` | `0x14000989C` | 3 | 18 | [`FUN_14000989C.md`](FUN_14000989C.md) |
| 287 | `crt::mbstring::return_illegal_sequence` | `0x1400098A4` | 5 | 32 | [`FUN_1400098A4.md`](FUN_1400098A4.md) |
| 288 | `_fcloseall` | `0x1400098B8` | 46 | 237 | [`FUN_1400098B8.md`](FUN_1400098B8.md) |
| 289 | `crt::seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__` | `0x14000996C` | 56 | 275 | [`FUN_14000996C.md`](FUN_14000996C.md) |
| 290 | `crt::seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__` | `0x140009A08` | 64 | 264 | [`FUN_140009A08.md`](FUN_140009A08.md) |
| 291 | `common::flush_all` | `0x140009AEC` | 26 | 119 | [`FUN_140009AEC.md`](FUN_140009AEC.md) |
| 292 | `acrt::stdio::flush_nolock` | `0x140009B4C` | 47 | 268 | [`FUN_140009B4C.md`](FUN_140009B4C.md) |
| 293 | `_fflush_nolock` | `0x140009BD8` | 62 | 315 | [`FUN_140009BD8.md`](FUN_140009BD8.md) |
| 294 | `_flushall` | `0x140009CAC` | 2 | 2 | [`FUN_140009CAC.md`](FUN_140009CAC.md) |
| 295 | `acrt::stdio::free_buffer_nolock` | `0x140009CB4` | 23 | 182 | [`FUN_140009CB4.md`](FUN_140009CB4.md) |
| 296 | `_isatty` | `0x140009CF8` | 26 | 157 | [`FUN_140009CF8.md`](FUN_140009CF8.md) |
| 297 | `acrt::lowio_lock_fh` | `0x140009D58` | 9 | 64 | [`FUN_140009D58.md`](FUN_140009D58.md) |
| 298 | `acrt::lowio_unlock_fh` | `0x140009D80` | 9 | 64 | [`FUN_140009D80.md`](FUN_140009D80.md) |
| 299 | `_free_osfhnd` | `0x140009DA8` | 52 | 290 | [`FUN_140009DA8.md`](FUN_140009DA8.md) |
| 300 | `_get_osfhandle` | `0x140009E64` | 31 | 193 | [`FUN_140009E64.md`](FUN_140009E64.md) |
| 301 | `_fclose_internal_` | `0x140009EE0` | 39 | 195 | [`FUN_140009EE0.md`](FUN_140009EE0.md) |
| 302 | `_fclose_nolock_internal` | `0x140009F5C` | 51 | 266 | [`FUN_140009F5C.md`](FUN_140009F5C.md) |
| 303 | `fclose` | `0x14000A004` | 40 | 182 | [`FUN_14000A004.md`](FUN_14000A004.md) |
| 304 | `crt::seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__` | `0x14000A09C` | 40 | 186 | [`FUN_14000A09C.md`](FUN_14000A09C.md) |
| 305 | `_commit` | `0x14000A128` | 37 | 180 | [`FUN_14000A128.md`](FUN_14000A128.md) |
| 306 | `write_double_translated_ansi_nolock` | `0x14000A1BC` | 304 | 1400 | [`FUN_14000A1BC.md`](FUN_14000A1BC.md) |
| 307 | `write_text_ansi_nolock` | `0x14000A650` | 75 | 382 | [`FUN_14000A650.md`](FUN_14000A650.md) |
| 308 | `write_text_utf16le_nolock` | `0x14000A758` | 77 | 408 | [`FUN_14000A758.md`](FUN_14000A758.md) |
| 309 | `write_text_utf8_nolock` | `0x14000A874` | 100 | 511 | [`FUN_14000A874.md`](FUN_14000A874.md) |
| 310 | `_write_internal` | `0x14000A9E8` | 79 | 404 | [`FUN_14000A9E8.md`](FUN_14000A9E8.md) |
| 311 | `_write_nolock` | `0x14000AB08` | 229 | 1121 | [`FUN_14000AB08.md`](FUN_14000AB08.md) |
| 312 | `common::lseek_nolock___int64` | `0x14000AE38` | 47 | 222 | [`FUN_14000AE38.md`](FUN_14000AE38.md) |
| 313 | `_lseeki64_nolock_internal` | `0x14000AEE8` | 1 | 1 | [`FUN_14000AEE8.md`](FUN_14000AEE8.md) |
| 314 | `_query_app_type` | `0x14000AEF0` | 2 | 5 | [`FUN_14000AEF0.md`](FUN_14000AEF0.md) |
| 315 | `acrt::initialize_fma3` | `0x14000AF00` | 50 | 522 | [`FUN_14000AF00.md`](FUN_14000AF00.md) |
| 316 | `crt::seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__` | `0x14000AFB4` | 34 | 156 | [`FUN_14000AFB4.md`](FUN_14000AFB4.md) |
| 317 | `_close_internal` | `0x14000B02C` | 48 | 243 | [`FUN_14000B02C.md`](FUN_14000B02C.md) |
| 318 | `_close_nolock_internal` | `0x14000B0F0` | 59 | 274 | [`FUN_14000B0F0.md`](FUN_14000B0F0.md) |
| 319 | `acrt::stdio::free_stream` | `0x14000B1C0` | 9 | 50 | [`FUN_14000B1C0.md`](FUN_14000B1C0.md) |
| 320 | `_putwch_nolock` | `0x14000B1DC` | 17 | 76 | [`FUN_14000B1DC.md`](FUN_14000B1DC.md) |
| 321 | `dcrt::lowio_ensure_console_output_initialized` | `0x14000B21C` | 21 | 94 | [`FUN_14000B21C.md`](FUN_14000B21C.md) |
| 322 | `dcrt::terminate_console_output` | `0x14000B270` | 7 | 39 | [`FUN_14000B270.md`](FUN_14000B270.md) |
| 323 | `dcrt::write_console` | `0x14000B28C` | 48 | 201 | [`FUN_14000B28C.md`](FUN_14000B28C.md) |
| 324 | `GS::HandlerCheck_EH` | `0x14000B34C` | 37 | 145 | [`FUN_14000B34C.md`](FUN_14000B34C.md) |
| 325 | `guard::dispatch_icall` | `0x14000B3E0` | 1 | 1 | [`FUN_14000B3E0.md`](FUN_14000B3E0.md) |
| 326 | `guard::dispatch_icall_nop` | `0x14000B400` | 1 | 1 | [`FUN_14000B400.md`](FUN_14000B400.md) |
| 327 | `guard::xfg_dispatch_icall_nop` | `0x14000B420` | 1 | 1 | [`FUN_14000B420.md`](FUN_14000B420.md) |
| 328 | `__security_check_cookie` | `0x14000B440` | 8 | 73 | [`FUN_14000B440.md`](FUN_14000B440.md) |
| 329 | `strncmp` | `0x14000B470` | 37 | 213 | [`FUN_14000B470.md`](FUN_14000B470.md) |
| 330 | `__crt_seh_guarded_call_void::operator_lambda_0ae27a3a962d80f24befdcbee591983d_lambda_8d0ee55de4b1038c4002e0adecdf1839___lambda_dc504788e8f1664fe9b84e20bfb512f2__::__l1::fin0` | `0x14000B4F0` | 8 | 33 | [`FUN_14000B4F0.md`](FUN_14000B4F0.md) |
| 331 | `__crt_seh_guarded_call_void::operator_lambda_aa87e3671a710a21b5dc78c0bdf72e11_lambda_92619d2358a28f41a33ba319515a20b9___lambda_6992ecaafeb10aed2b74cb1fae11a551__::__l1::fin0` | `0x14000B50A` | 8 | 33 | [`FUN_14000B50A.md`](FUN_14000B50A.md) |
| 332 | `__crt_seh_guarded_call_void::operator_lambda_410d79af7f07d98d83a3f525b3859a53_lambda_3e16ef9562a7dcce91392c22ab16ea36___lambda_38119f0e861e05405d8a144b9b982f0a__::__l1::fin0` | `0x14000B524` | 8 | 33 | [`FUN_14000B524.md`](FUN_14000B524.md) |
| 333 | `__crt_seh_guarded_call_void::operator_lambda_d80eeec6fff315bfe5c115232f3240e3_lambda_6e4b09c48022b2350581041d5f6b0c4c___lambda_2358e3775559c9db80273638284d5e45__::__l1::fin0` | `0x14000B53E` | 8 | 33 | [`FUN_14000B53E.md`](FUN_14000B53E.md) |
| 334 | `_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator_::__l1::filt0` | `0x14000B558` | 15 | 68 | [`FUN_14000B558.md`](FUN_14000B558.md) |
| 335 | `__crt_seh_guarded_call_void____cdecl_int::operator_lambda_450d765d439847d4c735a33c368b5fc0_lambda_44731a7d0e6d81c3e6aa82d741081786___lambda_601a2a7da3b7a96e9554ac7215c4b07c__::__l1::fin0` | `0x14000B585` | 8 | 33 | [`FUN_14000B585.md`](FUN_14000B585.md) |
| 336 | `raisefin0` | `0x14000B59F` | 11 | 46 | [`FUN_14000B59F.md`](FUN_14000B59F.md) |
| 337 | `acrt::update_thread_locale_datafin0` | `0x14000B5C0` | 7 | 28 | [`FUN_14000B5C0.md`](FUN_14000B5C0.md) |
| 338 | `__crt_seh_guarded_call_void::operator_lambda_efdfa57d1f175319df784efa44bb7b81_lambda_5f0a4c1567f8adc6734073e5d1e1b35c___lambda_2e8a7d3640ea6ccb4c2413664c2db6fd__::__l1::fin0` | `0x14000B5D9` | 8 | 33 | [`FUN_14000B5D9.md`](FUN_14000B5D9.md) |
| 339 | `update_thread_multibyte_data_internal::__l1::fin0` | `0x14000B5F3` | 7 | 28 | [`FUN_14000B5F3.md`](FUN_14000B5F3.md) |
| 340 | `__crt_seh_guarded_call_int::operator_lambda_7777bce6b2f8c936911f934f8298dc43_lambda_f03950bc5685219e0bcd2087efbe011e___lambda_3883c3dff614d5e0c5f61bb1ac94921c__::__l1::fin0` | `0x14000B60C` | 8 | 33 | [`FUN_14000B60C.md`](FUN_14000B60C.md) |
| 341 | `_query_new_handlerfin0` | `0x14000B630` | 7 | 37 | [`FUN_14000B630.md`](FUN_14000B630.md) |
| 342 | `_set_new_handlerfin0` | `0x14000B646` | 7 | 37 | [`FUN_14000B646.md`](FUN_14000B646.md) |
| 343 | `__DestructExceptionObjectfilt0` | `0x14000B65C` | 40 | 176 | [`FUN_14000B65C.md`](FUN_14000B65C.md) |
| 344 | `_CallSETranslator___FrameHandler3::__l1::filt0` | `0x14000B6F2` | 39 | 160 | [`FUN_14000B6F2.md`](FUN_14000B6F2.md) |
| 345 | `__FrameHandler3::CxxCallCatchBlock::__l1::filt0` | `0x14000B795` | 11 | 40 | [`FUN_14000B795.md`](FUN_14000B795.md) |
| 346 | `__FrameHandler3::CxxCallCatchBlock::__l1::fin1` | `0x14000B7BA` | 37 | 165 | [`FUN_14000B7BA.md`](FUN_14000B7BA.md) |
| 347 | `__FrameHandler3::FrameUnwindToState::__l1::filt0` | `0x14000B840` | 8 | 32 | [`FUN_14000B840.md`](FUN_14000B840.md) |
| 348 | `__FrameHandler3::FrameUnwindToState::__l1::fin1` | `0x14000B856` | 11 | 65 | [`FUN_14000B856.md`](FUN_14000B856.md) |
| 349 | `_IsNonwritableInCurrentImagefilt0` | `0x14000B880` | 11 | 55 | [`FUN_14000B880.md`](FUN_14000B880.md) |
| 350 | `_fcloseallfin0` | `0x14000B8A0` | 7 | 28 | [`FUN_14000B8A0.md`](FUN_14000B8A0.md) |
| 351 | `__crt_seh_guarded_call_void::operator_lambda_842d9ff0dc9ef11c61343bbaebe7f885_lambda_c5860995281e5c4ce005b3de8f5874ee___lambda_d90129c13df834fdcbf8d2b88dafcf2d__::__l1::fin0` | `0x14000B8B9` | 8 | 32 | [`FUN_14000B8B9.md`](FUN_14000B8B9.md) |
| 352 | `__crt_seh_guarded_call_void::operator_lambda_886d6c58226a84441f68b9f2b8217b83_lambda_ab61a845afdef5b7c387490eaf3616ee___lambda_f7f22ab5edc0698d5f6905b0d3f44752__::__l1::fin0` | `0x14000B8D4` | 8 | 33 | [`FUN_14000B8D4.md`](FUN_14000B8D4.md) |
| 353 | `_fclose_internal::__l1::fin0` | `0x14000B8F1` | 7 | 30 | [`FUN_14000B8F1.md`](FUN_14000B8F1.md) |
| 354 | `__crt_seh_guarded_call_int::operator_lambda_a37b2b86f63e897a80ea819b0eb08c01_lambda_38ce7e780aa69e748d6df282ebc68efe___lambda_99fb1378e971ab6e7edea83e3a7a83a2__::__l1::fin0` | `0x14000B909` | 8 | 33 | [`FUN_14000B909.md`](FUN_14000B909.md) |
| 355 | `_write_internalfin0` | `0x14000B923` | 7 | 31 | [`FUN_14000B923.md`](FUN_14000B923.md) |
| 356 | `__crt_seh_guarded_call_int::operator_lambda_ad8af0d99a0adf03d037d7dffe354bb5_lambda_c9ba49e555ba839a7b07aa3fbecb7617___lambda_2f1ebd5d68526518146ae959c9e734c8__::__l1::fin0` | `0x14000B93A` | 8 | 33 | [`FUN_14000B93A.md`](FUN_14000B93A.md) |

- Original instructions across these reports: `11129`
- P-code operations across these reports: `50689`
- Call-relationship links to functions outside this generated report set are marked as not included.
- Native call rows include resolved local direct calls; unresolved indirect calls are omitted.
- The function Markdown is generated by the native backend and is intended for direct comparison with the corresponding PyGhidra oracle files.
