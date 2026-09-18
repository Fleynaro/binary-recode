find_package(GTest CONFIG REQUIRED)

add_executable(recode_runtime_rpc_tests)
target_sources(recode_runtime_rpc_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES rpc_tests.cppm
)
target_link_libraries(recode_runtime_rpc_tests PRIVATE ReCode::RuntimeRpc GTest::gtest_main)
target_compile_features(recode_runtime_rpc_tests PRIVATE cxx_std_23)
add_test(NAME recode_runtime_rpc_tests COMMAND recode_runtime_rpc_tests)
