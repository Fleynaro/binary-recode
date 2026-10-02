find_package(GTest CONFIG REQUIRED)

add_executable(recode_runtime_rpc_tests)
target_sources(recode_runtime_rpc_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES rpc_tests.cppm backend_service_integration_tests.cppm debugger_pcode_tests.cppm project_endpoint_tests.cppm trace_recording_tests.cppm
)
target_link_libraries(recode_runtime_rpc_tests PRIVATE ReCode::RuntimeRpc GTest::gtest_main)
target_compile_features(recode_runtime_rpc_tests PRIVATE cxx_std_23)
target_compile_definitions(recode_runtime_rpc_tests PRIVATE
    RECODE_RUNTIME_RPC_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
    RECODE_RUNTIME_RPC_BACKEND_PATH="$<TARGET_FILE:recode-backend>"
    RECODE_RUNTIME_RPC_CXX_COMPILER="${CMAKE_CXX_COMPILER}"
)
# Relinking after the checked-in PE changes reruns the post-build fixture copy, preventing stale RPC integration inputs.
set_property(TARGET recode_runtime_rpc_tests APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.exe"
)
add_dependencies(recode_runtime_rpc_tests recode-backend)
add_dependencies(recode_runtime_rpc_tests recode-debugger-worker)
add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:recode-debugger-worker>"
        "$<TARGET_FILE_DIR:recode_runtime_rpc_tests>/recode-debugger-worker.exe"
    COMMENT "Copying the private debugger worker beside the RPC integration test"
)
if(WIN32)
    add_executable(recode_rpc_attach_debuggee debugger_attach_debuggee.cpp)
    target_compile_features(recode_rpc_attach_debuggee PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_rpc_tests PRIVATE
        RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/debugger_debuggee.exe"
        RECODE_RUNTIME_RPC_ATTACH_FIXTURE_PATH="$<TARGET_FILE:recode_rpc_attach_debuggee>"
    )
    add_dependencies(recode_runtime_rpc_tests recode_rpc_attach_debuggee)
endif()
add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/fixtures"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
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
add_test(NAME recode_runtime_rpc_tests COMMAND recode_runtime_rpc_tests)
set_tests_properties(recode_runtime_rpc_tests PROPERTIES
    TIMEOUT 900
    RESOURCE_LOCK win_debugger_runtime
)
