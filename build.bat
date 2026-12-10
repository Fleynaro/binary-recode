@echo off
rem Root entry point for ReCode's CMake/Ninja builds. It selects the requested target set,
rem initializes the MSVC/vcpkg environment, and optionally runs the matching registered tests.
setlocal

set "SCRIPT_DIR=%~dp0"
set "BUILD_ARGUMENTS=%*"
if not defined RECODE_SOURCE_ROOT set "RECODE_SOURCE_ROOT=%SCRIPT_DIR:~0,-1%"

rem MSVC has a short object-file path limit. Re-enter through a temporary
rem SUBST drive when this checkout is nested deeply enough to exceed it.
if not defined RECODE_BUILD_SHORT_PATH call :run_from_short_path
if errorlevel 1 exit /b 1
if defined RECODE_BUILD_DELEGATED exit /b %errorlevel%
if defined RECODE_BUILD_SHORT_PATH set "SCRIPT_DIR=%~dp0"

set "MODE=%~1"
if not defined MODE set "MODE=all"
set "BUILD_CONFIG=RelWithDebInfo"
set "BUILD_CONFIG_SPECIFIED="
set "BUILD_CONFIG_SKIP_NEXT="
set "BUILD_CONFIG_ERROR="
set "NORMALIZED_BUILD_CONFIG="

if /I "%MODE%"=="help" goto usage
if /I "%MODE%"=="/?" goto usage
if /I "%MODE%"=="-h" goto usage

if defined RECODE_BUILD_DIR (
    set "BUILD_DIR=%RECODE_BUILD_DIR%"
) else (
    set "BUILD_DIR=%SCRIPT_DIR%build"
)
set "BUILD_TARGET=recode_app"
set "TEST_FILTER=^recode_app_smoke$"
set "GTEST_FILTER="
set "RUN_TESTS=0"
set "INCLUDE_STRESS_TESTS=0"
set "RUN_DISABLED_GTESTS=0"
set "PRESERVE_TESTS_ENABLED=0"
set "RPC_TEST_BUILD_BACKEND_OPTION=ON"
rem CMake build parallelism uses its native default; CTest defaults to 16 slots unless overridden.
set "CMAKE_BUILD_PARALLEL_ARGUMENT=--parallel"
if defined CMAKE_BUILD_PARALLEL_LEVEL set "CMAKE_BUILD_PARALLEL_ARGUMENT=--parallel %CMAKE_BUILD_PARALLEL_LEVEL%"
set "CTEST_PARALLEL_ARGUMENT=--parallel 16"
if defined CTEST_PARALLEL_LEVEL set "CTEST_PARALLEL_ARGUMENT=--parallel %CTEST_PARALLEL_LEVEL%"
set "FULL_BUILD=0"
set "PROFILE_TESTS=0"
set "PROFILE_HAS_TESTS=1"
set "CLEAN_BUILD=0"
set "GTEST_FILTER_SUPPORTED=1"
set "GTEST_FILTER="
set "GTEST_FILTER_SPECIFIED="
set "GTEST_FILTER_PARSE_ERROR="
set "GTEST_FILTER_SKIP_NEXT="
set "SNAPSHOT_MODE=VERIFY"
set "SNAPSHOT_MODE_SPECIFIED="
set "SNAPSHOT_MODE_ERROR="
set "SNAPSHOT_MODE_SKIP_NEXT="

if /I "%MODE%"=="all" (
    set "FULL_BUILD=1"
    set "BUILD_TARGET="
    set "TEST_FILTER="
    goto mode_selected
)
if /I "%MODE%"=="app" (
    set "GTEST_FILTER_SUPPORTED=0"
    goto mode_selected
)
if /I "%MODE%"=="hello" (
    set "BUILD_TARGET=hello_service_tests"
    set "TEST_FILTER=^hello_service_tests$"
    goto mode_selected
)
if /I "%MODE%"=="core" (
    set "BUILD_TARGET=core_domain_tests"
    set "TEST_FILTER=^core_domain_tests$"
    goto mode_selected
)
if /I "%MODE%"=="runtime" (
    set "BUILD_TARGET=recode_runtime_tests"
    set "TEST_FILTER=^recode_runtime_tests$"
    goto mode_selected
)
if /I "%MODE%"=="observability" (
    set "BUILD_TARGET=recode_observability_tests recode_observability_disabled_tests"
    set "TEST_FILTER=^(recode_observability_tests|recode_observability_disabled_tests)$"
    goto mode_selected
)
if /I "%MODE%"=="patch" (
    set "BUILD_TARGET=recode_patch_sdk recode_patch_sdk_tests recode_patch_sdk_runtime_tests"
    set "TEST_FILTER=^recode_patch_sdk(_runtime)?_tests$"
    goto mode_selected
)
if /I "%MODE%"=="rpc" (
    set "BUILD_TARGET=recode-backend recode-debugger-worker recode_runtime_rpc_tests"
    set "TEST_FILTER=^(recode_runtime_rpc_tests(_shard_[1-3])?|recode_runtime_rpc_(project_migration|listing_change_type|function_layout)_test|recode_runtime_rpc_program_analysis_(dfg|value_flow|callind|psm)_test|recode_patch_sdk_tests|recode_patch_sdk_runtime_tests)$"
    goto mode_selected
)
if /I "%MODE%"=="rpc_tests" (
    set "BUILD_TARGET=recode_runtime_rpc_tests"
    set "TEST_FILTER=^(recode_runtime_rpc_tests(_shard_[1-3])?|recode_runtime_rpc_(project_migration|listing_change_type|function_layout)_test|recode_runtime_rpc_program_analysis_(dfg|value_flow|callind|psm)_test|recode_runtime_rpc_debugger_test)$"
    set "RUN_TESTS=1"
    set "RPC_TEST_BUILD_BACKEND_OPTION=OFF"
    goto mode_selected
)
if /I "%MODE%"=="rpc_compile" (
    set "BUILD_TARGET=recode_runtime_rpc"
    set "PRESERVE_TESTS_ENABLED=1"
    set "GTEST_FILTER_SUPPORTED=0"
    goto mode_selected
)
if /I "%MODE%"=="rpc_debugger" (
    set "BUILD_TARGET=recode-backend recode-debugger-worker recode_runtime_rpc_tests"
    set "GTEST_FILTER=BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints"
    set "TEST_FILTER=^recode_runtime_rpc_debugger_test$"
    goto mode_selected
)
if /I "%MODE%"=="services" (
    set "BUILD_TARGET=recode_service_tests"
    set "TEST_FILTER=^recode_service_tests$"
    goto mode_selected
)
if /I "%MODE%"=="global_dfg" (
    set "BUILD_TARGET=recode_global_dfg global_dfg_tests"
    set "TEST_FILTER=^global_dfg_tests$"
    goto mode_selected
)
if /I "%MODE%"=="class_recovery" (
    set "BUILD_TARGET=recode_class_recovery class_recovery_tests class_recovery_loader_identity_tests"
    set "TEST_FILTER=^(class_recovery_tests|class_recovery_loader_identity_tests|class_recovery_mermaid_validation)$"
    goto mode_selected
)
if /I "%MODE%"=="class_recovery_spill" (
    set "BUILD_TARGET=recode_class_recovery class_recovery_query_index_spill_tests"
    set "TEST_FILTER=^class_recovery_query_index_spill_tests$"
    goto mode_selected
)
if /I "%MODE%"=="class_recovery_source_node" (
    set "BUILD_TARGET=recode_class_recovery class_recovery_source_node_tests"
    set "TEST_FILTER=^class_recovery_source_node_tests$"
    goto mode_selected
)
if /I "%MODE%"=="class_recovery_loader_identity" (
    set "BUILD_TARGET=recode_class_recovery class_recovery_loader_identity_tests"
    set "TEST_FILTER=^class_recovery_loader_identity_tests$"
    goto mode_selected
)
if /I "%MODE%"=="migration" (
    set "BUILD_TARGET=ghidra_gzf_migrator_tests"
    set "TEST_FILTER=^ghidra_gzf_migrator_tests$"
    goto mode_selected
)
if /I "%MODE%"=="project" (
    set "BUILD_TARGET=recode_project_tests"
    set "TEST_FILTER=^recode_project_tests$"
    goto mode_selected
)
if /I "%MODE%"=="integration" (
    set "BUILD_TARGET=architecture_end_to_end_tests"
    set "TEST_FILTER=^architecture_end_to_end_tests$"
    goto mode_selected
)
if /I "%MODE%"=="replay" (
    set "BUILD_TARGET=architecture_replay_tests"
    set "TEST_FILTER=^architecture_replay_tests$"
    goto mode_selected
)
if /I "%MODE%"=="storage_scaling" (
    set "BUILD_TARGET=recode_storage_scale_fixture recode_storage_scale_benchmark recode_event_dedup_benchmark recode_projection_recovery_benchmark recode_projection_apply_benchmark recode_instruction_chunk_benchmark recode_listing_chunk_import_benchmark storage_scale_fixture_tests"
    set "TEST_FILTER=^storage_scale_fixture_tests$"
    goto mode_selected
)
if /I "%MODE%"=="bindings" (
    set "BUILD_TARGET=recode_cpp_bindings"
    set "TEST_FILTER=^$"
    set "PROFILE_HAS_TESTS=0"
    set "GTEST_FILTER_SUPPORTED=0"
    goto mode_selected
)
if /I "%MODE%"=="sleigh" (
    set "BUILD_TARGET=sleigh_runtime_tests"
    set "TEST_FILTER=^sleigh_runtime_tests$"
    goto mode_selected
)
if /I "%MODE%"=="pe" (
    set "BUILD_TARGET=pe_loader_tests pe_loader_service_tests"
    set "TEST_FILTER=^(pe_loader_tests|pe_loader_service_tests)$"
    goto mode_selected
)
if /I "%MODE%"=="function_id" (
    set "BUILD_TARGET=function_id_tests"
    set "TEST_FILTER=^function_id_tests$"
    goto mode_selected
)
if /I "%MODE%"=="source_materialization" (
    set "BUILD_TARGET=source_materialization_tests"
    set "TEST_FILTER=^source_materialization_tests$"
    goto mode_selected
)
if /I "%MODE%"=="decompiler" (
    set "BUILD_TARGET=decompiler_tests native_paramstore_tests native_circlerange_tests native_funcproto_tests decompiler_architecture_tests metadata_provider_tests decompiler_cli"
    set "TEST_FILTER=^(decompiler_tests|native_paramstore_tests|native_circlerange_tests|native_funcproto_tests|decompiler_architecture_tests|metadata_provider_tests|decompiler_cli_help)$"
    goto mode_selected
)
if /I "%MODE%"=="debugger" (
    set "BUILD_TARGET=win_dbg_eng_tests"
    set "TEST_FILTER=^win_dbg_eng_tests$"
    goto mode_selected
)
if /I "%MODE%"=="bsim" (
    set "BUILD_TARGET=bsim_tests bsim_similarity_integration_tests"
    set "TEST_FILTER=^(bsim_tests|bsim_similarity_integration_tests)$"
    goto mode_selected
)
if /I "%MODE%"=="trace_recorder" (
    set "BUILD_TARGET=ttd_recorder_tests"
    set "TEST_FILTER=^ttd_recorder_tests$"
    goto mode_selected
)
if /I "%MODE%"=="trace_analysis" (
    set "BUILD_TARGET=recode_trace_analysis trace_analysis_tests"
    set "TEST_FILTER=^trace_analysis_tests$"
    goto mode_selected
)
if /I "%MODE%"=="ttd_replay" (
    set "BUILD_TARGET=win_ttd_tests"
    set "TEST_FILTER=^win_ttd_tests$"
    goto mode_selected
)
if /I "%MODE%"=="test_snapshots" (
    set "BUILD_TARGET=recode_test_snapshots schema_snapshot_tests test_snapshot_fixture"
    set "TEST_FILTER=^(schema_snapshot_tests|test_snapshot_fixture)$"
    goto mode_selected
)
if /I "%MODE%"=="pcode_emulator" (
    set "BUILD_TARGET=recode_pcode_emulator pcode_emulator_tests"
    set "TEST_FILTER=^pcode_emulator_tests$"
    goto mode_selected
)
if /I "%MODE%"=="ttd_all" (
    set "FULL_BUILD=1"
    set "BUILD_TARGET="
    set "TEST_FILTER="
    goto mode_selected
)
if /I "%MODE%"=="ttd_setup" (
    set "BUILD_TARGET=recode_win_ttd_setup"
    set "RUN_TESTS=0"
    set "GTEST_FILTER_SUPPORTED=0"
    goto mode_selected
)
if /I "%MODE%"=="constant_propagation" (
    set "BUILD_TARGET=analyzer_constant_propagation analyzer_constant_propagation_tests"
    set "TEST_FILTER=^analyzer_constant_propagation_tests$"
    goto mode_selected
)
if /I "%MODE%"=="data_reference" (
    set "BUILD_TARGET=analyzer_data_reference analyzer_data_reference_tests"
    set "TEST_FILTER=^analyzer_data_reference_tests$"
    goto mode_selected
)
if /I "%MODE%"=="disassemble_entry_points" (
    set "BUILD_TARGET=analyzer_disassemble_entry_points analyzer_disassemble_entry_points_tests"
    set "TEST_FILTER=^analyzer_disassemble_entry_points_tests$"
    goto mode_selected
)
if /I "%MODE%"=="shared_function_body" (
    set "BUILD_TARGET=analyzer_shared_function_body_tests"
    set "TEST_FILTER=^analyzer_shared_function_body_tests$"
    goto mode_selected
)
if /I "%MODE%"=="function_start_search" (
    set "BUILD_TARGET=analyzer_function_start_search analyzer_function_start_search_tests"
    set "TEST_FILTER=^analyzer_function_start_search_tests$"
    goto mode_selected
)
if /I "%MODE%"=="non_returning_functions" (
    set "BUILD_TARGET=analyzer_non_returning_functions analyzer_non_returning_functions_tests"
    set "TEST_FILTER=^analyzer_non_returning_functions_tests$"
    goto mode_selected
)
if /I "%MODE%"=="reference" (
    set "BUILD_TARGET=analyzer_reference analyzer_reference_tests"
    set "TEST_FILTER=^analyzer_reference_tests$"
    goto mode_selected
)
if /I "%MODE%"=="scalar_operand_references" (
    set "BUILD_TARGET=analyzer_scalar_operand_references analyzer_scalar_operand_references_tests"
    set "TEST_FILTER=^analyzer_scalar_operand_references_tests$"
    goto mode_selected
)
if /I "%MODE%"=="stack" (
    set "BUILD_TARGET=analyzer_stack analyzer_stack_tests"
    set "TEST_FILTER=^analyzer_stack_tests$"
    goto mode_selected
)
if /I "%MODE%"=="subroutine_references" (
    set "BUILD_TARGET=analyzer_subroutine_references analyzer_subroutine_references_tests"
    set "TEST_FILTER=^analyzer_subroutine_references_tests$"
    goto mode_selected
)
if /I "%MODE%"=="aggressive_instruction_finder" (
    set "BUILD_TARGET=analyzer_aggressive_instruction_finder analyzer_aggressive_instruction_finder_tests"
    set "TEST_FILTER=^analyzer_aggressive_instruction_finder_tests$"
    goto mode_selected
)
if /I "%MODE%"=="apply_data_archives" (
    set "BUILD_TARGET=analyzer_apply_data_archives analyzer_apply_data_archives_tests"
    set "TEST_FILTER=^analyzer_apply_data_archives_tests$"
    goto mode_selected
)
if /I "%MODE%"=="ascii_strings" (
    set "BUILD_TARGET=analyzer_ascii_strings analyzer_ascii_strings_tests"
    set "TEST_FILTER=^analyzer_ascii_strings_tests$"
    goto mode_selected
)
if /I "%MODE%"=="call_convention_id" (
    set "BUILD_TARGET=analyzer_call_convention_id analyzer_call_convention_id_tests"
    set "TEST_FILTER=^analyzer_call_convention_id_tests$"
    goto mode_selected
)
if /I "%MODE%"=="call_fixup_installer" (
    set "BUILD_TARGET=analyzer_call_fixup_installer analyzer_call_fixup_installer_tests"
    set "TEST_FILTER=^analyzer_call_fixup_installer_tests$"
    goto mode_selected
)
if /I "%MODE%"=="condense_filler_bytes" (
    set "BUILD_TARGET=analyzer_condense_filler_bytes analyzer_condense_filler_bytes_tests"
    set "TEST_FILTER=^analyzer_condense_filler_bytes_tests$"
    goto mode_selected
)
if /I "%MODE%"=="create_address_tables" (
    set "BUILD_TARGET=analyzer_create_address_tables analyzer_create_address_tables_tests"
    set "TEST_FILTER=^analyzer_create_address_tables_tests$"
    goto mode_selected
)
if /I "%MODE%"=="decompiler_parameter_id" (
    set "BUILD_TARGET=analyzer_decompiler_parameter_id analyzer_decompiler_parameter_id_tests"
    set "TEST_FILTER=^analyzer_decompiler_parameter_id_tests$"
    goto mode_selected
)
if /I "%MODE%"=="decompiler_switch_analysis" (
    set "BUILD_TARGET=analyzer_decompiler_switch_analysis analyzer_decompiler_switch_analysis_tests"
    set "TEST_FILTER=^analyzer_decompiler_switch_analysis_tests$"
    goto mode_selected
)
if /I "%MODE%"=="demangler_microsoft" (
    set "BUILD_TARGET=analyzer_demangler_microsoft analyzer_demangler_microsoft_tests"
    set "TEST_FILTER=^analyzer_demangler_microsoft_tests$"
    goto mode_selected
)
if /I "%MODE%"=="embedded_media" (
    set "BUILD_TARGET=analyzer_embedded_media analyzer_embedded_media_tests"
    set "TEST_FILTER=^analyzer_embedded_media_tests$"
    goto mode_selected
)
if /I "%MODE%"=="external_entry_references" (
    set "BUILD_TARGET=analyzer_external_entry_references analyzer_external_entry_references_tests"
    set "TEST_FILTER=^analyzer_external_entry_references_tests$"
    goto mode_selected
)
if /I "%MODE%"=="function_id_analyzer" (
    set "BUILD_TARGET=analyzer_function_id analyzer_function_id_tests"
    set "TEST_FILTER=^analyzer_function_id_tests$"
    goto mode_selected
)
if /I "%MODE%"=="pdb_msdia" (
    set "BUILD_TARGET=analyzer_pdb_msdia analyzer_pdb_msdia_tests"
    set "TEST_FILTER=^analyzer_pdb_msdia_tests$"
    goto mode_selected
)
if /I "%MODE%"=="pdb_universal" (
    set "BUILD_TARGET=analyzer_pdb_universal analyzer_pdb_universal_tests"
    set "TEST_FILTER=^analyzer_pdb_universal_tests$"
    goto mode_selected
)
if /I "%MODE%"=="shared_return_calls" (
    set "BUILD_TARGET=analyzer_shared_return_calls analyzer_shared_return_calls_tests"
    set "TEST_FILTER=^analyzer_shared_return_calls_tests$"
    goto mode_selected
)
if /I "%MODE%"=="variadic_function_signature_override" (
    set "BUILD_TARGET=analyzer_variadic analyzer_variadic_tests"
    set "TEST_FILTER=^analyzer_variadic_function_signature_override_tests$"
    goto mode_selected
)
if /I "%MODE%"=="windows_pe_x86_propagate_external_parameters" (
    set "BUILD_TARGET=analyzer_winparams analyzer_winparams_tests"
    set "TEST_FILTER=^analyzer_windows_pe_x86_propagate_external_parameters_tests$"
    goto mode_selected
)
if /I "%MODE%"=="windows_resource_reference" (
    set "BUILD_TARGET=analyzer_windows_resource_reference analyzer_windows_resource_reference_tests"
    set "TEST_FILTER=^analyzer_windows_resource_reference_tests$"
    goto mode_selected
)
if /I "%MODE%"=="x86_constant_reference" (
    set "BUILD_TARGET=analyzer_x86_constant_reference analyzer_x86_constant_reference_tests"
    set "TEST_FILTER=^analyzer_x86_constant_reference_tests$"
    goto mode_selected
)
if /I "%MODE%"=="analyzer" (
    set "BUILD_TARGET=analyzer_aggressive_instruction_finder_tests analyzer_apply_data_archives_tests analyzer_ascii_strings_tests analyzer_call_convention_id_tests analyzer_call_fixup_installer_tests analyzer_condense_filler_bytes_tests analyzer_create_address_tables_tests analyzer_decompiler_parameter_id_tests analyzer_decompiler_switch_analysis_tests analyzer_demangler_microsoft_tests analyzer_disassemble_entry_points_tests analyzer_embedded_media_tests analyzer_external_entry_references_tests analyzer_function_id_tests analyzer_function_start_search_tests analyzer_non_returning_functions_tests analyzer_pdb_msdia_tests analyzer_pdb_universal_tests analyzer_reference_tests analyzer_scalar_operand_references_tests analyzer_shared_return_calls_tests analyzer_shared_function_body_tests analyzer_stack_tests analyzer_subroutine_references_tests analyzer_variadic_tests analyzer_winparams_tests analyzer_windows_resource_reference_tests analyzer_x86_constant_reference_tests analyzer_constant_propagation_tests analyzer_data_reference_tests analyzer_global_integration_tests"
    set "TEST_FILTER=^analyzer_(aggressive_instruction_finder|apply_data_archives|ascii_strings|call_convention_id|call_fixup_installer|condense_filler_bytes|create_address_tables|decompiler_parameter_id|decompiler_switch_analysis|demangler_microsoft|disassemble_entry_points|embedded_media|external_entry_references|function_id|function_start_search|non_returning_functions|pdb_msdia|pdb_universal|reference|scalar_operand_references|shared_return_calls|shared_function_body|stack|subroutine_references|variadic_function_signature_override|windows_pe_x86_propagate_external_parameters|windows_resource_reference|x86_constant_reference|constant_propagation|data_reference|global_integration)_tests$"
    goto mode_selected
)
if /I "%MODE%"=="analyzer_global_integration" (
    set "BUILD_TARGET=analyzer_global_integration_tests"
    set "TEST_FILTER=^analyzer_global_integration_tests$"
    goto mode_selected
)
if /I "%MODE%"=="analyzer_cli" (
    set "BUILD_TARGET=analyzer_cli"
    set "RUN_TESTS=0"
    set "GTEST_FILTER_SUPPORTED=0"
    set "ANALYZER_CLI_START=0"
    if /I "%~2"=="--start" set "ANALYZER_CLI_START=1"
    goto mode_selected
)
goto usage

:mode_selected
if /I "%MODE%"=="analyzer_cli" goto analyzer_cli_arguments_complete
if not "%~2"=="" call :parse_build_argument "%~2" "%~3"
if not "%~3"=="" call :parse_build_argument "%~3" "%~4"
if not "%~4"=="" call :parse_build_argument "%~4" "%~5"
if not "%~5"=="" call :parse_build_argument "%~5" "%~6"
if not "%~6"=="" call :parse_build_argument "%~6" "%~7"

:analyzer_cli_arguments_complete
set "BUILD_TESTING_VALUE=%RUN_TESTS%"
if "%PRESERVE_TESTS_ENABLED%"=="1" set "BUILD_TESTING_VALUE=1"
if /I "%MODE%"=="rpc_compile" if "%RUN_TESTS%"=="1" (
    echo ERROR: rpc_compile builds the production RPC library only; use rpc --test to build and run tests.
    exit /b 2
)
if defined GTEST_FILTER_PARSE_ERROR (
    echo ERROR: %GTEST_FILTER_PARSE_ERROR%
    exit /b 2
)
if defined BUILD_CONFIG_ERROR (
    echo ERROR: %BUILD_CONFIG_ERROR%
    exit /b 2
)
if defined SNAPSHOT_MODE_ERROR (
    echo ERROR: %SNAPSHOT_MODE_ERROR%
    exit /b 2
)
if defined SNAPSHOT_MODE_SPECIFIED if "%RUN_TESTS%"=="0" (
    echo ERROR: --snapshot-mode requires a test-enabled build mode and --test.
    exit /b 2
)
if "%INCLUDE_STRESS_TESTS%"=="1" if "%RUN_TESTS%"=="0" (
    echo ERROR: --include-stress-tests requires --test.
    exit /b 2
)
if /I "%BUILD_CONFIG%"=="Debug" set "NORMALIZED_BUILD_CONFIG=Debug"
if /I "%BUILD_CONFIG%"=="Release" set "NORMALIZED_BUILD_CONFIG=Release"
if /I "%BUILD_CONFIG%"=="RelWithDebInfo" set "NORMALIZED_BUILD_CONFIG=RelWithDebInfo"
if /I "%BUILD_CONFIG%"=="MinSizeRel" set "NORMALIZED_BUILD_CONFIG=MinSizeRel"
if not defined NORMALIZED_BUILD_CONFIG (
    echo ERROR: Unsupported build configuration "%BUILD_CONFIG%".
    echo Supported configurations: Debug, Release, RelWithDebInfo, MinSizeRel.
    exit /b 2
)
set "BUILD_CONFIG=%NORMALIZED_BUILD_CONFIG%"
if defined GTEST_FILTER_SPECIFIED if "%RUN_TESTS%"=="0" (
    echo ERROR: --gtest_filter requires tests to be enabled.
    exit /b 2
)
if defined GTEST_FILTER_SPECIFIED if "%GTEST_FILTER_SUPPORTED%"=="0" (
    echo ERROR: The selected mode does not run GoogleTest executables.
    exit /b 2
)
if "%RUN_DISABLED_GTESTS%"=="1" if "%RUN_TESTS%"=="0" (
    echo ERROR: --run-disabled requires --test.
    exit /b 2
)
if "%RUN_DISABLED_GTESTS%"=="1" if not defined GTEST_FILTER_SPECIFIED (
    echo ERROR: --run-disabled requires an explicit --gtest_filter to keep the opt-in test run bounded.
    exit /b 2
)
if "%RUN_DISABLED_GTESTS%"=="1" if /I not "%MODE%"=="class_recovery" (
    echo ERROR: --run-disabled is currently supported only for the class_recovery mode.
    exit /b 2
)
if "%RUN_DISABLED_GTESTS%"=="1" if "%PROFILE_TESTS%"=="1" (
    echo ERROR: --run-disabled cannot be combined with --profile.
    exit /b 2
)
if defined GTEST_FILTER_SPECIFIED (
    if "%FULL_BUILD%"=="1" set "TEST_FILTER=^.*_tests$"
    if /I "%MODE%"=="rpc" set "TEST_FILTER=^(recode_runtime_rpc_tests(_shard_[1-3])?|recode_runtime_rpc_(project_migration|listing_change_type|function_layout)_test|recode_runtime_rpc_program_analysis_(dfg|value_flow|callind|psm)_test|recode_runtime_rpc_debugger_test|recode_patch_sdk_tests|recode_patch_sdk_runtime_tests)$"
    if /I "%MODE%"=="rpc_tests" set "TEST_FILTER=^(recode_runtime_rpc_tests(_shard_[1-3])?|recode_runtime_rpc_(project_migration|listing_change_type|function_layout)_test|recode_runtime_rpc_program_analysis_(dfg|value_flow|callind|psm)_test|recode_runtime_rpc_debugger_test)$"
    if /I "%MODE%"=="decompiler" set "TEST_FILTER=^(decompiler_tests|native_paramstore_tests|native_circlerange_tests|native_funcproto_tests|decompiler_architecture_tests|metadata_provider_tests)$"
    if /I "%MODE%"=="class_recovery" set "TEST_FILTER=^(class_recovery_tests|class_recovery_loader_identity_tests)$"
    if /I "%MODE%"=="class_recovery_spill" set "TEST_FILTER=^class_recovery_query_index_spill_tests$"
    if /I "%MODE%"=="class_recovery_source_node" set "TEST_FILTER=^class_recovery_source_node_tests$"
    if /I "%MODE%"=="class_recovery_loader_identity" set "TEST_FILTER=^class_recovery_loader_identity_tests$"
)

if "%PROFILE_TESTS%"=="1" if "%RUN_TESTS%"=="0" (
    echo ERROR: --profile requires a test-enabled build mode.
    echo Add --test and choose a mode that runs tests.
    exit /b 2
)
if "%PROFILE_TESTS%"=="1" if "%PROFILE_HAS_TESTS%"=="0" (
    echo ERROR: The bindings mode has no registered CTest suite to profile.
    echo Choose a test mode such as hello, core, decompiler, or all.
    exit /b 2
)
if "%CLEAN_BUILD%"=="1" if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"

set "PROFILE_CMAKE_OPTION=OFF"
if "%PROFILE_TESTS%"=="1" set "PROFILE_CMAKE_OPTION=ON"
set "RECODE_STRESS_TESTS_OPTION=OFF"
if "%INCLUDE_STRESS_TESTS%"=="1" set "RECODE_STRESS_TESTS_OPTION=ON"
if "%INCLUDE_STRESS_TESTS%"=="1" echo Opt-in scale/stress tests: enabled
if "%INCLUDE_STRESS_TESTS%"=="0" echo Opt-in scale/stress tests: disabled by default
set "GTEST_FILTER_ENV="
if defined GTEST_FILTER (
    set "GTEST_FILTER_ENV=GTEST_FILTER=%GTEST_FILTER%"
    echo GoogleTest case filter: %GTEST_FILTER%
)

if /I "%MODE%"=="rpc" call :clear_published_backend
if /I "%MODE%"=="all" call :clear_published_backend
if errorlevel 1 exit /b 1

if "%RUN_TESTS%"=="0" (
    if /I "%MODE%"=="hello" set "BUILD_TARGET=hello_service"
    if /I "%MODE%"=="core" set "BUILD_TARGET=recode_core"
    if /I "%MODE%"=="storage_scaling" set "BUILD_TARGET=recode_storage_scale_fixture recode_storage_scale_benchmark recode_event_dedup_benchmark recode_projection_recovery_benchmark recode_projection_apply_benchmark recode_instruction_chunk_benchmark recode_listing_chunk_import_benchmark"
    if /I "%MODE%"=="runtime" set "BUILD_TARGET=recode_runtime"
    if /I "%MODE%"=="observability" set "BUILD_TARGET=recode_observability"
    if /I "%MODE%"=="patch" set "BUILD_TARGET=recode_patch_sdk"
    if /I "%MODE%"=="rpc" set "BUILD_TARGET=recode-backend"
    if /I "%MODE%"=="services" set "BUILD_TARGET=recode_services"
    if /I "%MODE%"=="services" set "BUILD_TARGET=recode_service_tests"
    if /I "%MODE%"=="migration" set "BUILD_TARGET=ghidra_gzf_migrator"
    if /I "%MODE%"=="project" set "BUILD_TARGET=recode_runtime_project"
    if /I "%MODE%"=="integration" set "BUILD_TARGET=architecture_end_to_end_tests"
    if /I "%MODE%"=="replay" set "BUILD_TARGET=architecture_replay_tests"
    if /I "%MODE%"=="bindings" set "BUILD_TARGET=recode_cpp_bindings"
    if /I "%MODE%"=="sleigh" set "BUILD_TARGET=sleigh_runtime"
    if /I "%MODE%"=="pe" set "BUILD_TARGET=pe_loader"
    if /I "%MODE%"=="function_id" set "BUILD_TARGET=function_id function_id_cli"
    if /I "%MODE%"=="source_materialization" set "BUILD_TARGET=recode_source_materialization"
    if /I "%MODE%"=="decompiler" set "BUILD_TARGET=recode_decompiler_frontend decompiler_cli"
    if /I "%MODE%"=="global_dfg" set "BUILD_TARGET=recode_global_dfg"
    if /I "%MODE%"=="class_recovery" set "BUILD_TARGET=recode_class_recovery"
    if /I "%MODE%"=="class_recovery_spill" set "BUILD_TARGET=recode_class_recovery"
    if /I "%MODE%"=="class_recovery_source_node" set "BUILD_TARGET=recode_class_recovery"
    if /I "%MODE%"=="class_recovery_loader_identity" set "BUILD_TARGET=recode_class_recovery"
    if /I "%MODE%"=="debugger" set "BUILD_TARGET=recode_win_dbg_eng"
    if /I "%MODE%"=="ttd_replay" set "BUILD_TARGET=recode_win_ttd_replay"
    if /I "%MODE%"=="test_snapshots" set "BUILD_TARGET=recode_test_snapshots"
    if /I "%MODE%"=="pcode_emulator" set "BUILD_TARGET=recode_pcode_emulator"
    if /I "%MODE%"=="trace_recorder" set "BUILD_TARGET=recode_ttd_recorder"
    if /I "%MODE%"=="trace_analysis" set "BUILD_TARGET=recode_trace_analysis"
    if /I "%MODE%"=="analyzer" set "BUILD_TARGET=analyzer"
    if /I "%MODE%"=="constant_propagation" set "BUILD_TARGET=analyzer_constant_propagation"
    if /I "%MODE%"=="data_reference" set "BUILD_TARGET=analyzer_data_reference"
    if /I "%MODE%"=="disassemble_entry_points" set "BUILD_TARGET=analyzer_disassemble_entry_points"
    if /I "%MODE%"=="shared_function_body" set "BUILD_TARGET=analyzer_shared"
    if /I "%MODE%"=="function_start_search" set "BUILD_TARGET=analyzer_function_start_search"
    if /I "%MODE%"=="non_returning_functions" set "BUILD_TARGET=analyzer_non_returning_functions"
    if /I "%MODE%"=="reference" set "BUILD_TARGET=analyzer_reference"
    if /I "%MODE%"=="scalar_operand_references" set "BUILD_TARGET=analyzer_scalar_operand_references"
    if /I "%MODE%"=="stack" set "BUILD_TARGET=analyzer_stack"
    if /I "%MODE%"=="subroutine_references" set "BUILD_TARGET=analyzer_subroutine_references"
    if /I "%MODE%"=="aggressive_instruction_finder" set "BUILD_TARGET=analyzer_aggressive_instruction_finder"
    if /I "%MODE%"=="apply_data_archives" set "BUILD_TARGET=analyzer_apply_data_archives"
    if /I "%MODE%"=="ascii_strings" set "BUILD_TARGET=analyzer_ascii_strings"
    if /I "%MODE%"=="call_convention_id" set "BUILD_TARGET=analyzer_call_convention_id"
    if /I "%MODE%"=="call_fixup_installer" set "BUILD_TARGET=analyzer_call_fixup_installer"
    if /I "%MODE%"=="condense_filler_bytes" set "BUILD_TARGET=analyzer_condense_filler_bytes"
    if /I "%MODE%"=="create_address_tables" set "BUILD_TARGET=analyzer_create_address_tables"
    if /I "%MODE%"=="decompiler_parameter_id" set "BUILD_TARGET=analyzer_decompiler_parameter_id"
    if /I "%MODE%"=="decompiler_switch_analysis" set "BUILD_TARGET=analyzer_decompiler_switch_analysis"
    if /I "%MODE%"=="demangler_microsoft" set "BUILD_TARGET=analyzer_demangler_microsoft"
    if /I "%MODE%"=="embedded_media" set "BUILD_TARGET=analyzer_embedded_media"
    if /I "%MODE%"=="external_entry_references" set "BUILD_TARGET=analyzer_external_entry_references"
    if /I "%MODE%"=="function_id_analyzer" set "BUILD_TARGET=analyzer_function_id"
    if /I "%MODE%"=="pdb_msdia" set "BUILD_TARGET=analyzer_pdb_msdia"
    if /I "%MODE%"=="pdb_universal" set "BUILD_TARGET=analyzer_pdb_universal"
    if /I "%MODE%"=="shared_return_calls" set "BUILD_TARGET=analyzer_shared_return_calls"
     if /I "%MODE%"=="variadic_function_signature_override" set "BUILD_TARGET=analyzer_variadic"
     if /I "%MODE%"=="windows_pe_x86_propagate_external_parameters" set "BUILD_TARGET=analyzer_winparams"
    if /I "%MODE%"=="windows_resource_reference" set "BUILD_TARGET=analyzer_windows_resource_reference"
    if /I "%MODE%"=="x86_constant_reference" set "BUILD_TARGET=analyzer_x86_constant_reference"
    if /I "%MODE%"=="analyzer_global_integration" set "BUILD_TARGET=analyzer_global_integration_tests"
    if /I "%MODE%"=="shared" set "BUILD_TARGET=analyzer_shared"
)

if not defined VCPKG_ROOT (
    echo ERROR: VCPKG_ROOT is not set.
    echo Set VCPKG_ROOT to the vcpkg installation directory and retry.
    exit /b 1
)

set "VSDEVCMD=%ProgramFiles%\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat"
if not exist "%VSDEVCMD%" set "VSDEVCMD=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat"
if not exist "%VSDEVCMD%" (
    echo ERROR: Visual Studio C++ tools were not found.
    exit /b 1
)
call "%VSDEVCMD%" -arch=x64
if not defined VSCMD_ARG_TGT_ARCH (
    echo ERROR: Visual Studio C++ tools were not found.
    exit /b 1
)

if not exist "%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" (
    echo ERROR: vcpkg was not found at "%VCPKG_ROOT%".
    echo Set VCPKG_ROOT to the vcpkg installation directory and retry.
    exit /b 1
)

set "CMAKE_EXE=%VCPKG_ROOT%\downloads\tools\cmake-4.4.2-windows\cmake-4.4.2-windows-x86_64\bin\cmake.exe"
if not exist "%CMAKE_EXE%" set "CMAKE_EXE=cmake"

rem Reuse a matching cache; Ninja tracks CMake inputs and will regenerate the graph when they change.
set "NEEDS_CMAKE_CONFIGURE=1"
if exist "%BUILD_DIR%\build.ninja" if exist "%BUILD_DIR%\CMakeCache.txt" (
    powershell -NoProfile -File "%SCRIPT_DIR%scripts\cmake_build_cache_matches.ps1"
    if not errorlevel 1 set "NEEDS_CMAKE_CONFIGURE=0"
)
rem The wrapper's default is VERIFY; reconfigure only when the persistent cache does not match this invocation.
set "CACHED_SNAPSHOT_MODE="
if exist "%BUILD_DIR%\CMakeCache.txt" for /f "tokens=1,* delims==" %%A in ('findstr /B /C:"RECODE_TEST_SNAPSHOT_MODE:" "%BUILD_DIR%\CMakeCache.txt"') do set "CACHED_SNAPSHOT_MODE=%%B"
if /I not "%CACHED_SNAPSHOT_MODE%"=="%SNAPSHOT_MODE%" set "NEEDS_CMAKE_CONFIGURE=1"
set "CACHED_STRESS_TESTS_OPTION="
if exist "%BUILD_DIR%\CMakeCache.txt" for /f "tokens=1,* delims==" %%A in ('findstr /B /C:"RECODE_ENABLE_STRESS_TESTS:BOOL=" "%BUILD_DIR%\CMakeCache.txt"') do set "CACHED_STRESS_TESTS_OPTION=%%B"
if /I not "%CACHED_STRESS_TESTS_OPTION%"=="%RECODE_STRESS_TESTS_OPTION%" set "NEEDS_CMAKE_CONFIGURE=1"
set "CACHED_RPC_TEST_BUILD_BACKEND_OPTION="
if exist "%BUILD_DIR%\CMakeCache.txt" for /f "tokens=1,* delims==" %%A in ('findstr /B /C:"RECODE_RPC_TEST_BUILD_BACKEND:BOOL=" "%BUILD_DIR%\CMakeCache.txt"') do set "CACHED_RPC_TEST_BUILD_BACKEND_OPTION=%%B"
if /I not "%CACHED_RPC_TEST_BUILD_BACKEND_OPTION%"=="%RPC_TEST_BUILD_BACKEND_OPTION%" set "NEEDS_CMAKE_CONFIGURE=1"

if "%NEEDS_CMAKE_CONFIGURE%"=="1" (
    echo CMake build configuration: %BUILD_CONFIG%
    "%CMAKE_EXE%" -S "%SCRIPT_DIR%." -B "%BUILD_DIR%" -G "Ninja" ^
        -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" ^
        -DVCPKG_TARGET_TRIPLET=x64-windows ^
        -DCMAKE_BUILD_TYPE=%BUILD_CONFIG% ^
        -DBUILD_TESTING=%BUILD_TESTING_VALUE% ^
        -DRECODE_ENABLE_STRESS_TESTS=%RECODE_STRESS_TESTS_OPTION% ^
        -DRECODE_RPC_TEST_BUILD_BACKEND=%RPC_TEST_BUILD_BACKEND_OPTION% ^
        -DRECODE_TEST_SNAPSHOT_MODE=%SNAPSHOT_MODE% ^
        -DRECODE_ENABLE_VTUNE_PROFILING=%PROFILE_CMAKE_OPTION% ^
        "-DRECODE_VTUNE_PROFILE_MODE=%MODE%" ^
        "-DRECODE_VTUNE_TEST_FILTER=%TEST_FILTER%" ^
        "-DRECODE_VTUNE_GTEST_FILTER=%GTEST_FILTER%"
    if errorlevel 1 exit /b 1
) else (
    echo Reusing the existing CMake configuration; Ninja will reconfigure changed project inputs.
)

if "%FULL_BUILD%"=="1" (
    "%CMAKE_EXE%" --build "%BUILD_DIR%" %CMAKE_BUILD_PARALLEL_ARGUMENT%
) else (
    "%CMAKE_EXE%" --build "%BUILD_DIR%" --target %BUILD_TARGET% %CMAKE_BUILD_PARALLEL_ARGUMENT%
)
if errorlevel 1 exit /b 1

if "%RUN_TESTS%"=="1" if "%FULL_BUILD%"=="1" (
    rem Test executables are intentionally opt-in feature targets and must be built before full CTest discovery.
    "%CMAKE_EXE%" --build "%BUILD_DIR%" --target recode_all_test_executables %CMAKE_BUILD_PARALLEL_ARGUMENT%
    if errorlevel 1 exit /b 1
)

if "%RUN_DISABLED_GTESTS%"=="1" set "DISABLED_GTEST_OUTPUT=%TEMP%\recode-disabled-gtest-%RANDOM%-%RANDOM%-%RANDOM%.log"

if "%RUN_TESTS%"=="1" (
    if "%RUN_DISABLED_GTESTS%"=="1" (
        if not exist "%BUILD_DIR%\services\class-recovery\tests\class_recovery_tests.exe" (
            echo ERROR: Class Recovery test executable not found under "%BUILD_DIR%\services\class-recovery\tests".
            exit /b 1
        )
        if exist "%DISABLED_GTEST_OUTPUT%" (
            echo ERROR: Temporary disabled-test output path already exists; refusing to overwrite it.
            exit /b 1
        )
        echo Running opt-in disabled GoogleTest filter directly: %GTEST_FILTER%
        "%BUILD_DIR%\services\class-recovery\tests\class_recovery_tests.exe" --gtest_also_run_disabled_tests --gtest_fail_if_no_test_selected "--gtest_filter=%GTEST_FILTER%" > "%DISABLED_GTEST_OUTPUT%" 2>&1
        if errorlevel 1 (
            type "%DISABLED_GTEST_OUTPUT%"
            echo ERROR: The selected disabled GoogleTest process failed or selected no test case.
            del /q "%DISABLED_GTEST_OUTPUT%"
            exit /b 1
        )
        type "%DISABLED_GTEST_OUTPUT%"
        rem Require a real run event as a second empty-selection guard if a different GoogleTest build exits zero here.
        findstr /L /C:"[ RUN " "%DISABLED_GTEST_OUTPUT%" >nul
        if errorlevel 1 (
            del /q "%DISABLED_GTEST_OUTPUT%"
            echo ERROR: GoogleTest selected no test cases for the disabled-test filter.
            exit /b 1
        )
        del /q "%DISABLED_GTEST_OUTPUT%"
        rem Disabled cases are absent from CTest's discovered list. Still validate loader identity and reports without
        rem rerunning the aggregate GoogleTest executable through CTest.
        "%CMAKE_EXE%" -E env CTEST_OUTPUT_ON_FAILURE=1 ctest --test-dir "%BUILD_DIR%" -R "^(class_recovery_loader_identity_tests|class_recovery_mermaid_validation)$"
    ) else (
        if "%PROFILE_TESTS%"=="1" (
            "%CMAKE_EXE%" --build "%BUILD_DIR%" --target recode_profile_tests
        ) else (
            if "%FULL_BUILD%"=="1" (
                "%CMAKE_EXE%" -E env CTEST_OUTPUT_ON_FAILURE=1 %GTEST_FILTER_ENV% ctest --test-dir "%BUILD_DIR%" %CTEST_PARALLEL_ARGUMENT%
            ) else (
                "%CMAKE_EXE%" -E env CTEST_OUTPUT_ON_FAILURE=1 %GTEST_FILTER_ENV% ctest --test-dir "%BUILD_DIR%" -R "%TEST_FILTER%" %CTEST_PARALLEL_ARGUMENT%
            )
        )
    )
    if errorlevel 1 exit /b 1
)

if /I "%MODE%"=="rpc" call :publish_backend
if /I "%MODE%"=="all" call :publish_backend
if errorlevel 1 exit /b 1

echo Build completed successfully.
echo Build mode: %MODE%
echo Build configuration: %BUILD_CONFIG%
echo Build directory: "%BUILD_DIR%"
if /I "%MODE%"=="analyzer_cli" if "%ANALYZER_CLI_START%"=="1" goto launch_analyzer_cli
endlocal
exit /b 0

:launch_analyzer_cli
rem Consume the mode and --start tokens, then rebuild the remaining arguments with their token boundaries intact.
shift
shift
set "ANALYZER_CLI_ARGUMENTS="
:collect_analyzer_cli_arguments
if "%~1"=="" goto invoke_analyzer_cli
set "ANALYZER_CLI_ARGUMENTS=%ANALYZER_CLI_ARGUMENTS% "%~1""
shift
goto collect_analyzer_cli_arguments

:invoke_analyzer_cli
echo Starting analyzer CLI...
"%BUILD_DIR%\analyzer_cli.exe" %ANALYZER_CLI_ARGUMENTS%
set "ANALYZER_CLI_EXIT_CODE=%errorlevel%"
endlocal & exit /b %ANALYZER_CLI_EXIT_CODE%

:clear_published_backend
rem Force post-build dependency staging to refresh configuration-specific DLLs.
if exist "%BUILD_DIR%\recode-backend.exe" del /q /f "%BUILD_DIR%\recode-backend.exe"
if exist "%BUILD_DIR%\abseil_dll.dll" (
    del /q /f "%BUILD_DIR%\abseil_dll.dll"
    if exist "%BUILD_DIR%\abseil_dll.dll" (
        echo ERROR: Could not refresh "%BUILD_DIR%\abseil_dll.dll". Close any backend process using this build and retry.
        exit /b 1
    )
)
if not defined RECODE_SOURCE_ROOT exit /b 0
for %%I in ("%BUILD_DIR%") do set "BUILD_DIR_FULL=%%~fI"
for %%I in ("%RECODE_SOURCE_ROOT%\build") do set "PUBLISH_DIR_FULL=%%~fI"
rem Custom build directories are isolated validation/build outputs and must not disturb a running published backend.
rem The short-path workflow is the exception: it builds in a temporary directory and publishes into the checkout build.
if /I not "%BUILD_DIR_FULL%"=="%PUBLISH_DIR_FULL%" if not defined RECODE_BUILD_SHORT_PATH (
    echo Isolated build directory "%BUILD_DIR_FULL%"; leaving shared backend publication untouched.
    exit /b 0
)
if exist "%RECODE_SOURCE_ROOT%\build\recode-backend.exe" del /q /f "%RECODE_SOURCE_ROOT%\build\recode-backend.exe"
for %%D in (sqlite3.dll pugixml.dll zd.dll TTDReplay.dll TTDReplayCPU.dll recode-debugger-worker.exe) do if exist "%RECODE_SOURCE_ROOT%\build\%%D" del /q /f "%RECODE_SOURCE_ROOT%\build\%%D"
if exist "%RECODE_SOURCE_ROOT%\build\abseil_dll.dll" (
    del /q /f "%RECODE_SOURCE_ROOT%\build\abseil_dll.dll"
    if exist "%RECODE_SOURCE_ROOT%\build\abseil_dll.dll" (
        echo ERROR: Could not refresh the published Abseil DLL. Close any backend process using this build and retry.
        exit /b 1
    )
)
exit /b 0

:publish_backend
if not defined RECODE_SOURCE_ROOT (
    echo ERROR: RECODE_SOURCE_ROOT is not available for backend publication.
    exit /b 1
)
if not exist "%BUILD_DIR%\recode-backend.exe" (
    echo ERROR: The RPC backend executable was not produced at "%BUILD_DIR%\recode-backend.exe".
    exit /b 1
)
if not exist "%BUILD_DIR%\recode-debugger-worker.exe" (
    echo ERROR: The isolated debugger worker executable was not produced at "%BUILD_DIR%\recode-debugger-worker.exe".
    exit /b 1
)
for %%I in ("%BUILD_DIR%") do set "BUILD_DIR_FULL=%%~fI"
for %%I in ("%RECODE_SOURCE_ROOT%\build") do set "PUBLISH_DIR_FULL=%%~fI"
if /I "%BUILD_DIR_FULL%"=="%PUBLISH_DIR_FULL%" (
    echo RPC backend is already in its publication directory: "%PUBLISH_DIR_FULL%"
    exit /b 0
)
if not defined RECODE_BUILD_SHORT_PATH (
    echo Isolated RPC build completed in "%BUILD_DIR_FULL%"; shared backend publication was left untouched.
    exit /b 0
)
if not exist "%PUBLISH_DIR_FULL%" mkdir "%PUBLISH_DIR_FULL%"
copy /y "%BUILD_DIR%\recode-backend.exe" "%PUBLISH_DIR_FULL%\recode-backend.exe" >nul
if errorlevel 1 exit /b 1
copy /y "%BUILD_DIR%\recode-debugger-worker.exe" "%PUBLISH_DIR_FULL%\recode-debugger-worker.exe" >nul
if errorlevel 1 exit /b 1
if exist "%BUILD_DIR%\.env" copy /y "%BUILD_DIR%\.env" "%PUBLISH_DIR_FULL%\.env" >nul
if errorlevel 1 exit /b 1
for %%D in (abseil_dll.dll sqlite3.dll pugixml.dll zd.dll TTDReplay.dll TTDReplayCPU.dll) do if exist "%BUILD_DIR%\%%D" copy /y "%BUILD_DIR%\%%D" "%PUBLISH_DIR_FULL%\%%D" >nul
echo Published RPC backend: "%PUBLISH_DIR_FULL%\recode-backend.exe"
exit /b 0

:run_from_short_path
rem Probe the longest known MSVC dependency-file path rather than the build
rem script itself. A checkout can have a short build.bat path while generated
rem analyzer object/dependency paths still exceed MSVC's practical limit.
set "OBJECT_PATH_PROBE=%SCRIPT_DIR%services\analyzers\aggressive_instruction_finder\CMakeFiles\analyzer_aggressive_instruction_finder_tests.dir\tests\aggressive_instruction_finder_tests.cppm.obj.ddi"
for /f %%L in ('powershell -NoProfile -Command "$p=[IO.Path]::GetFullPath($env:OBJECT_PATH_PROBE); $p.Length"') do set "OBJECT_PATH_LENGTH=%%L"
if not defined OBJECT_PATH_LENGTH exit /b 0
if %OBJECT_PATH_LENGTH% LEQ 240 exit /b 0

rem A stale SUBST mapping can point at a deleted worktree, making the root
rem inaccessible even though the drive letter is still reserved. Check the
rem SUBST table explicitly before probing the physical drive root.
for %%D in (R S T U V W X Y Z) do (
    set "SHORT_DRIVE_MAPPED="
    for /f "tokens=1 delims=:" %%M in ('subst') do if /I "%%M"=="%%D" set "SHORT_DRIVE_MAPPED=1"
    if not defined SHORT_DRIVE_MAPPED if not defined SHORT_BUILD_DRIVE if not exist "%%D:\NUL" set "SHORT_BUILD_DRIVE=%%D"
)
if not defined SHORT_BUILD_DRIVE (
    echo WARNING: No free drive letter was found for shortening the build path.
    echo          The build will continue with the original path.
    exit /b 0
)

subst %SHORT_BUILD_DRIVE%: "%SCRIPT_DIR:~0,-1%"
if errorlevel 1 (
    echo ERROR: Failed to create a temporary short build path.
    exit /b 1
)

set "RECODE_BUILD_SHORT_PATH=1"
set "RECODE_BUILD_DIR=%TEMP%\recode-build-%SHORT_BUILD_DRIVE%"
call "%SHORT_BUILD_DRIVE%:\build.bat" %BUILD_ARGUMENTS%
set "BUILD_EXIT_CODE=%errorlevel%"
subst %SHORT_BUILD_DRIVE%: /D
set "RECODE_BUILD_DELEGATED=1"
exit /b %BUILD_EXIT_CODE%

:parse_gtest_filter_option
rem Parse an inline filter token or its following value. cmd.exe can split an unquoted NAME=VALUE option at the equals sign in batch positional parameters.
if defined GTEST_FILTER_SKIP_NEXT (
    set "GTEST_FILTER_SKIP_NEXT="
    exit /b 0
)
set "GTEST_FILTER_ARGUMENT=%~1"
set "GTEST_FILTER_VALUE="
if /I "%GTEST_FILTER_ARGUMENT:~0,15%"=="--gtest_filter=" set "GTEST_FILTER_VALUE=%GTEST_FILTER_ARGUMENT:~15%"
if /I "%GTEST_FILTER_ARGUMENT%"=="--gtest_filter" (
    if /I "%~2"=="--profile" set "GTEST_FILTER_PARSE_ERROR=--gtest_filter requires a pattern before --profile."
    if /I "%~2"=="--clean" set "GTEST_FILTER_PARSE_ERROR=--gtest_filter requires a pattern before --clean."
    if /I "%~2"=="--test" set "GTEST_FILTER_PARSE_ERROR=--gtest_filter requires a pattern before --test."
    set "GTEST_FILTER_VALUE=%~2"
    set "GTEST_FILTER_SKIP_NEXT=1"
)
if not defined GTEST_FILTER_VALUE (
    if /I "%GTEST_FILTER_ARGUMENT:~0,14%"=="--gtest_filter" (
        set "GTEST_FILTER_PARSE_ERROR=--gtest_filter requires a non-empty pattern, for example --gtest_filter=Suite.Test."
    )
    exit /b 0
)
if defined GTEST_FILTER_SPECIFIED (
    set "GTEST_FILTER_PARSE_ERROR=The --gtest_filter option may only be specified once."
    exit /b 0
)
set "GTEST_FILTER=%GTEST_FILTER_VALUE%"
set "GTEST_FILTER_SPECIFIED=1"
exit /b 0

rem Apply one test/build switch and forward the adjacent token to the GoogleTest filter parser.
:parse_build_argument
if defined BUILD_CONFIG_SKIP_NEXT (
    set "BUILD_CONFIG_SKIP_NEXT="
    exit /b 0
)
if defined SNAPSHOT_MODE_SKIP_NEXT (
    set "SNAPSHOT_MODE_SKIP_NEXT="
    exit /b 0
)
set "BUILD_ARGUMENT=%~1"
if /I "%BUILD_ARGUMENT%"=="--config" (
    if defined BUILD_CONFIG_SPECIFIED (
        set "BUILD_CONFIG_ERROR=The --config option may only be specified once."
    ) else if "%~2"=="" (
        set "BUILD_CONFIG_ERROR=The --config option requires a configuration value."
    ) else (
        set "BUILD_CONFIG=%~2"
        set "BUILD_CONFIG_SPECIFIED=1"
        set "BUILD_CONFIG_SKIP_NEXT=1"
    )
    exit /b 0
)
if /I "%BUILD_ARGUMENT:~0,9%"=="--config=" (
    if defined BUILD_CONFIG_SPECIFIED (
        set "BUILD_CONFIG_ERROR=The --config option may only be specified once."
    ) else (
        set "BUILD_CONFIG=%BUILD_ARGUMENT:~9%"
        set "BUILD_CONFIG_SPECIFIED=1"
        if not defined BUILD_CONFIG set "BUILD_CONFIG_ERROR=The --config option requires a configuration value."
    )
)
if /I "%BUILD_ARGUMENT:~0,15%"=="--snapshot-mode" (
    if defined SNAPSHOT_MODE_SPECIFIED (
        set "SNAPSHOT_MODE_ERROR=The --snapshot-mode option may only be specified once."
    ) else if /I "%BUILD_ARGUMENT%"=="--snapshot-mode" (
        if "%~2"=="" (
            set "SNAPSHOT_MODE_ERROR=Use --snapshot-mode verify or --snapshot-mode rewrite."
        ) else (
            set "SNAPSHOT_MODE=%~2"
            set "SNAPSHOT_MODE_SKIP_NEXT=1"
            set "SNAPSHOT_MODE_SPECIFIED=1"
        )
    ) else (
        set "SNAPSHOT_MODE=%BUILD_ARGUMENT:~16%"
        set "SNAPSHOT_MODE_SPECIFIED=1"
    )
    if /I not "%SNAPSHOT_MODE%"=="VERIFY" if /I not "%SNAPSHOT_MODE%"=="REWRITE" set "SNAPSHOT_MODE_ERROR=--snapshot-mode must be verify or rewrite."
)
if /I "%~1"=="--test" set "RUN_TESTS=1"
if /I "%~1"=="--include-stress-tests" set "INCLUDE_STRESS_TESTS=1"
if /I "%~1"=="--run-disabled" set "RUN_DISABLED_GTESTS=1"
if /I "%~1"=="--profile" set "PROFILE_TESTS=1"
if /I "%~1"=="--clean" set "CLEAN_BUILD=1"
call :parse_gtest_filter_option "%~1" "%~2"
exit /b 0

:usage
echo Usage: build.bat [mode] [--config=Debug^|Release^|RelWithDebInfo^|MinSizeRel] [--test] [--include-stress-tests] [--run-disabled] [--snapshot-mode=verify^|rewrite] [--clean] [--profile] [--gtest_filter=PATTERN]
echo.
echo Default mode: all. The build directory is preserved for fast incremental builds.
echo Default configuration: RelWithDebInfo. It uses optimized code and keeps debug information.
echo Use --config=Release for maximum MSVC optimization, or --config=Debug for unoptimized debugging.
echo Tests are disabled by default; add --test to run the selected registered tests.
echo Markdown snapshots default to verify mode; use --snapshot-mode=rewrite with --test to update reviewed baselines.
echo Use a module mode to build only that module.
echo Use rpc_compile to build only the RPC library while keeping test targets configured for later focused checks.
echo Use rpc_tests to build and run RPC tests without relinking the backend executable; process-launch tests need an existing backend.
echo Use analyzer_cli --start followed by analyzer CLI arguments to build and launch the analyzer benchmark tool.
echo Use all to build every target; add --test to run every registered test.
echo Scale and stress GoogleTests are filtered from CTest by default; add --include-stress-tests with --test to run them.
echo For one disabled Class Recovery case, use --run-disabled with --test and an explicit --gtest_filter.
echo Use --clean only when a clean rebuild is required.
echo Combine --test and --profile to run the selected tests under Intel VTune Profiler and export a hotspots CSV under build\vtune.
echo Add --gtest_filter=PATTERN to restrict GoogleTest cases; it also applies during profiled runs.
echo Set CMAKE_BUILD_PARALLEL_LEVEL to bound concurrent build jobs.
echo CTest defaults to 16 parallel test executables; set CTEST_PARALLEL_LEVEL to override it.
endlocal
exit /b 0
