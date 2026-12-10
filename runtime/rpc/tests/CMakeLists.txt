find_package(GTest CONFIG REQUIRED)

option(RECODE_RPC_TEST_BUILD_BACKEND
    "Build the backend executable as a prerequisite of the RPC integration test target"
    ON
)

add_executable(recode_runtime_rpc_tests)
# Large RPC integration modules can exceed MSVC's default COFF section count in optimized configurations.
if(MSVC)
    target_compile_options(recode_runtime_rpc_tests PRIVATE /bigobj)
endif()
target_sources(recode_runtime_rpc_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}/services/test_snapshots/tests/integration"
    FILES
        # Isolated protocol, rendering, policy and adapter contracts with shared unit-test imports.
        unit/debugger_json_tests.cppm
        unit/debugger_pcode_tests.cppm
        unit/function_listing_tests.cppm
        unit/generated_function_artifact_tests.cppm
        unit/generated_source_repository_tests.cppm
        unit/http_protocol_tests.cppm
        unit/json_tests.cppm
        unit/project_endpoint_tests.cppm
        unit/rpc_tests.cppm
        unit/runtime_patch_artifact_tests.cppm
        unit/runtime_patch_test_directory.cppm
        unit/scoped_rpc_project.cppm
        unit/trace_recording_tests.cppm
        unit/transport_server_tests.cppm
        # Real-backend scenarios and their shared integration fixture/support modules.
        integration/backend_service_analysis_tests.cppm
        integration/backend_service_debugger_tests.cppm
        integration/backend_service_integration_tests.cppm
        integration/backend_service_pcode_snapshot_tests.cppm
        integration/backend_service_project_tests.cppm
        integration/backend_service_program_analysis_tests.cppm
        integration/backend_service_query_tests.cppm
        integration/backend_service_report_tests.cppm
        integration/backend_service_runtime_patch_tests.cppm
        integration/backend_service_search_tests.cppm
        integration/backend_service_source_artifact_tests.cppm
        integration/backend_service_source_map_tests.cppm
        integration/backend_service_source_mutation_tests.cppm
        integration/backend_service_trace_tests.cppm
        integration/backend_service_transport_tests.cppm
        integration/backend_service_type_edit_tests.cppm
        integration/backend_service_source_file_tests.cppm
        integration/backend_service_type_model_tests.cppm
        integration/integration_attach_target.cppm
        integration/integration_debug_session_cleanup.cppm
        integration/integration_http_rpc_client.cppm
        integration/integration_listing_breakpoint_cleanup.cppm
        integration/integration_project_directory.cppm
        integration/integration_runtime_patch_directory.cppm
        integration/integration_runtime_patch_handle.cppm
        integration/integration_runtime_patch_process.cppm
        integration/integration_test_helpers.cppm
        integration/pdb_symbol_resolver.cppm
        # This service-owned scenario stays in the RPC executable because it drives the real backend and TTD RPC.
        "${CMAKE_SOURCE_DIR}/services/test_snapshots/tests/integration/backend_service_snapshot_tests.cppm"
)
target_link_libraries(recode_runtime_rpc_tests PRIVATE
    ReCode::RuntimeRpc
    ReCode::PatchTestRuntime
    ReCode::TestReportSnapshots
    analyzer_pdb_universal
    analyzer_demangler_microsoft
    GTest::gtest_main
)
target_compile_features(recode_runtime_rpc_tests PRIVATE cxx_std_23)
target_compile_definitions(recode_runtime_rpc_tests PRIVATE
    RECODE_RUNTIME_RPC_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration_core.exe"
    RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
    RECODE_RUNTIME_RPC_GZF_FIXTURE_PATH="${CMAKE_SOURCE_DIR}/tests/data/test_analyzers_integration.exe.gzf"
    RECODE_RUNTIME_RPC_SNAPSHOT_GOLDEN_DIR="${CMAKE_SOURCE_DIR}/services/test_snapshots/tests/integration/snapshots"
    RECODE_RUNTIME_RPC_SNAPSHOT_TEST_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/snapshots/rpc"
    RECODE_RUNTIME_RPC_BACKEND_PATH="$<TARGET_FILE:recode-backend>"
    RECODE_RUNTIME_RPC_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
    RECODE_RUNTIME_RPC_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"
)
# Relinking after the checked-in PE changes reruns the post-build fixture copy, preventing stale RPC integration inputs.
set_property(TARGET recode_runtime_rpc_tests APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.exe"
    "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.pdb"
    "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.exe"
    "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.pdb"
)
if(RECODE_RPC_TEST_BUILD_BACKEND)
    add_dependencies(recode_runtime_rpc_tests recode-backend)
endif()
add_dependencies(recode_runtime_rpc_tests recode-debugger-worker)
add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:recode-debugger-worker>"
        "$<TARGET_FILE_DIR:recode_runtime_rpc_tests>/recode-debugger-worker.exe"
    COMMENT "Copying the private debugger worker beside the RPC integration test"
)
if(WIN32)
    # Resolve the imported target locally so the test can stage the active configuration's DLL beside its fixture.
    find_package(minhook CONFIG REQUIRED)
    add_executable(recode_runtime_program_analysis_fixture fixtures/program_analysis_call_flow_fixture.cpp)
    target_compile_features(recode_runtime_program_analysis_fixture PRIVATE cxx_std_23)
    # Keep a small, complete caller/callee PE and PDB for cold interprocedural DFG RPC coverage.
    target_compile_options(recode_runtime_program_analysis_fixture PRIVATE /Od /Ob0 /Oy- /Zi)
    target_link_options(recode_runtime_program_analysis_fixture PRIVATE /DEBUG:FULL /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF)
    set_target_properties(recode_runtime_program_analysis_fixture PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fixtures"
        PDB_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fixtures"
    )

    add_executable(recode_runtime_patch_debuggee fixtures/runtime_patch_debuggee.cpp)
    target_compile_features(recode_runtime_patch_debuggee PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_patch_debuggee PRIVATE UNICODE _UNICODE)
    # Keep PDBs for this small debugger fixture even in globally PDB-free builds; one RPC test needs its source data.
    target_compile_options(recode_runtime_patch_debuggee PRIVATE /Od /Ob0 /Oy- /Zi)
    target_link_options(recode_runtime_patch_debuggee PRIVATE /DEBUG:FULL)

    add_library(recode_runtime_patch_test_dll SHARED)
    target_sources(recode_runtime_patch_test_dll PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES fixtures/runtime_patch_test_dll.cppm
    )
    target_link_libraries(recode_runtime_patch_test_dll PRIVATE ReCode::PatchSDK)
    target_compile_features(recode_runtime_patch_test_dll PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_patch_test_dll PRIVATE UNICODE _UNICODE)
    # This injected module also needs source symbols for the PDB boundary test; keep the exception fixture-local.
    target_compile_options(recode_runtime_patch_test_dll PRIVATE /Od /Ob0 /Oy- /Zi)
    target_link_options(recode_runtime_patch_test_dll PRIVATE /DEBUG:FULL)

    add_library(recode_runtime_patch_analyzer_test_dll SHARED)
    target_sources(recode_runtime_patch_analyzer_test_dll PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES fixtures/runtime_patch_analyzer_test_dll.cppm
    )
    target_link_libraries(recode_runtime_patch_analyzer_test_dll PRIVATE ReCode::PatchSDK)
    target_compile_features(recode_runtime_patch_analyzer_test_dll PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_patch_analyzer_test_dll PRIVATE UNICODE _UNICODE)

    add_executable(recode_rpc_attach_debuggee fixtures/debugger_attach_debuggee.cpp)
    target_compile_features(recode_rpc_attach_debuggee PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_rpc_tests PRIVATE
        RECODE_RUNTIME_RPC_PROGRAM_ANALYSIS_FIXTURE_PATH="$<TARGET_FILE:recode_runtime_program_analysis_fixture>"
        RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/debugger_debuggee.exe"
        RECODE_RUNTIME_RPC_ATTACH_FIXTURE_PATH="$<TARGET_FILE:recode_rpc_attach_debuggee>"
        RECODE_RUNTIME_PATCH_DEBUGGEE_PATH="$<TARGET_FILE:recode_runtime_patch_debuggee>"
        RECODE_RUNTIME_PATCH_DLL_PATH="$<TARGET_FILE:recode_runtime_patch_test_dll>"
        RECODE_RUNTIME_PATCH_DEBUGGEE_SOURCE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/runtime_patch_debuggee.cpp"
        RECODE_RUNTIME_PATCH_DLL_SOURCE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/runtime_patch_test_dll.cppm"
        RECODE_RUNTIME_PATCH_ANALYZER_DLL_PATH="$<TARGET_FILE:recode_runtime_patch_analyzer_test_dll>"
        RECODE_RUNTIME_PATCH_MINHOOK_RUNTIME_PATH="$<TARGET_FILE:minhook::minhook>"
    )
    add_dependencies(recode_runtime_rpc_tests
        recode_runtime_program_analysis_fixture
        recode_rpc_attach_debuggee
        recode_runtime_patch_debuggee
        recode_runtime_patch_test_dll
        recode_runtime_patch_analyzer_test_dll
        recode_patch_sdk_tests
        recode_patch_sdk_runtime_tests
    )
endif()
add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/fixtures"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration_core.exe"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.pdb"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration_core.pdb"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.pdb"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.pdb"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/debugger/win_dbg_eng/tests/data/debugger_debuggee.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/debugger_debuggee.exe"
    COMMENT "Copying the real RPC integration fixture to a stable test path"
)
if(WIN32 AND TTD_RUNTIME_DIR AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplay.dll" AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll")
    add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TTD_RUNTIME_DIR}/TTDReplay.dll" "$<TARGET_FILE_DIR:recode_runtime_rpc_tests>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll" "$<TARGET_FILE_DIR:recode_runtime_rpc_tests>"
        COMMENT "Copying the optional TTD runtime beside the RPC integration tests"
    )
endif()
# The integration fixture gives each process a unique project root, so GoogleTest can partition this large suite
# across a bounded number of independent processes. This keeps the full backend suite from being dominated by one
# serial 400+ second CTest entry while preserving one execution of every registered test.
set(RECODE_RUNTIME_RPC_TEST_SHARD_COUNT 4)
set(RECODE_RUNTIME_RPC_TEST_SHARD_EXCLUDED_FILTER "BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints")
string(APPEND RECODE_RUNTIME_RPC_TEST_SHARD_EXCLUDED_FILTER
    ":BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive"
    ":BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData"
    ":BackendServiceIntegrationTest.GeneratedFunctionLayoutDisplaysItsQualifiedCppName"
    ":BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration"
    ":BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen"
    ":BackendServiceIntegrationTest.ProgramAnalysisRpcResolvesPersistedCallindAfterReopen"
    ":BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput")
if(NOT RECODE_ENABLE_STRESS_TESTS)
    string(APPEND RECODE_RUNTIME_RPC_TEST_SHARD_EXCLUDED_FILTER
        ":RuntimeRpcGeneratedSourceRepository.BuildsBoundedTrigramIndexForMigrationScaleGlobals")
endif()
foreach(shard_index RANGE 0 3)
    if(shard_index EQUAL 0)
        set(shard_test_name recode_runtime_rpc_tests)
    else()
        set(shard_test_name recode_runtime_rpc_tests_shard_${shard_index})
    endif()
    add_test(NAME ${shard_test_name} COMMAND "${CMAKE_COMMAND}"
        "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
        "-DRECODE_RPC_TEST_MODE=shard"
        "-DRECODE_RPC_TEST_SHARD_EXCLUDED_FILTER=${RECODE_RUNTIME_RPC_TEST_SHARD_EXCLUDED_FILTER}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
    )
    set_tests_properties(${shard_test_name} PROPERTIES
        ENVIRONMENT "GTEST_TOTAL_SHARDS=${RECODE_RUNTIME_RPC_TEST_SHARD_COUNT};GTEST_SHARD_INDEX=${shard_index}"
        # Keep a finite 30-minute bound per process in case a native scenario stops progressing.
        TIMEOUT 1800
    )
endforeach()
# These whole-project scenarios wait for asynchronous indexing/source work and inspect startup telemetry. Keep them
# outside the concurrent RPC shards so unrelated heavyweight test processes cannot starve those bounded waits.
add_test(NAME recode_runtime_rpc_project_migration_test
    COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
            "-DRECODE_RPC_TEST_MODE=single"
            "-DRECODE_RPC_TEST_SINGLE_FILTER=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
)
set_tests_properties(recode_runtime_rpc_project_migration_test PROPERTIES
    RUN_SERIAL TRUE
    TIMEOUT 1800
)
add_test(NAME recode_runtime_rpc_listing_change_type_test
    COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
            "-DRECODE_RPC_TEST_MODE=single"
            "-DRECODE_RPC_TEST_SINGLE_FILTER=BackendServiceIntegrationTest.ListingChangeTypePersistsAndDecoratesMappedHeaderData"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
)
set_tests_properties(recode_runtime_rpc_listing_change_type_test PROPERTIES
    RUN_SERIAL TRUE
    TIMEOUT 1800
)
add_test(NAME recode_runtime_rpc_function_layout_test
    COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
            "-DRECODE_RPC_TEST_MODE=single"
            "-DRECODE_RPC_TEST_SINGLE_FILTER=BackendServiceIntegrationTest.GeneratedFunctionLayoutDisplaysItsQualifiedCppName"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
)
set_tests_properties(recode_runtime_rpc_function_layout_test PROPERTIES
    RUN_SERIAL TRUE
    TIMEOUT 1800
)
# Program-analysis scenarios share one suite-scoped BackendService when run in a GoogleTest process. They switch
# fixture images and publish durable analysis generations, so keep each scenario in its own process to prevent a
# preceding scenario's reopened project/task state from changing the next scenario's status assertions.
function(recode_add_serial_program_analysis_rpc_test ctest_name gtest_filter)
    add_test(NAME ${ctest_name}
        COMMAND "${CMAKE_COMMAND}"
                "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
                "-DRECODE_RPC_TEST_MODE=single"
                "-DRECODE_RPC_TEST_SINGLE_FILTER=${gtest_filter}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
    )
    set_tests_properties(${ctest_name} PROPERTIES RUN_SERIAL TRUE TIMEOUT 1800)
endfunction()
recode_add_serial_program_analysis_rpc_test(
    recode_runtime_rpc_program_analysis_dfg_test
    BackendServiceIntegrationTest.ProgramAnalysisRpcPublishesAndReportsDurableDfgOnlyGeneration)
recode_add_serial_program_analysis_rpc_test(
    recode_runtime_rpc_program_analysis_value_flow_test
    BackendServiceIntegrationTest.ProgramAnalysisRpcValueFlowTraversesPublishedGenerationAfterReopen)
recode_add_serial_program_analysis_rpc_test(
    recode_runtime_rpc_program_analysis_callind_test
    BackendServiceIntegrationTest.ProgramAnalysisRpcResolvesPersistedCallindAfterReopen)
recode_add_serial_program_analysis_rpc_test(
    recode_runtime_rpc_program_analysis_psm_test
    BackendServiceIntegrationTest.ProgramAnalysisRpcBuildsAndPublishesPsmAfterItsDfgInput)
add_test(NAME recode_runtime_rpc_debugger_test
    COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_RPC_TEST_EXECUTABLE=$<TARGET_FILE:recode_runtime_rpc_tests>"
            "-DRECODE_RPC_TEST_MODE=single"
            "-DRECODE_RPC_TEST_SINGLE_FILTER=BackendServiceIntegrationTest.DebuggerSupportsConcurrentLaunchAttachAndBreakpoints"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_gtest_test.cmake"
)
set_tests_properties(recode_runtime_rpc_debugger_test PROPERTIES
    # This native debugger scenario is sensitive to concurrent process/resource pressure; run it after all other tests.
    RUN_SERIAL TRUE
    TIMEOUT 1800
)
