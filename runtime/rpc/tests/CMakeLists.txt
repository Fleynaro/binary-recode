find_package(GTest CONFIG REQUIRED)

add_executable(recode_runtime_rpc_tests)
target_sources(recode_runtime_rpc_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES rpc_tests.cppm backend_service_integration_tests.cppm
)
target_link_libraries(recode_runtime_rpc_tests PRIVATE ReCode::RuntimeRpc GTest::gtest_main)
target_compile_features(recode_runtime_rpc_tests PRIVATE cxx_std_23)
target_compile_definitions(recode_runtime_rpc_tests PRIVATE
    RECODE_RUNTIME_RPC_FIXTURE_PATH="${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
    RECODE_RUNTIME_RPC_BACKEND_PATH="$<TARGET_FILE:ghidra-backend>"
)
add_dependencies(recode_runtime_rpc_tests ghidra-backend)
add_custom_command(TARGET recode_runtime_rpc_tests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/fixtures"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/fixtures/test_analyzers_integration.exe"
    COMMENT "Copying the real RPC integration fixture to a stable test path"
)
add_test(NAME recode_runtime_rpc_tests COMMAND recode_runtime_rpc_tests)
