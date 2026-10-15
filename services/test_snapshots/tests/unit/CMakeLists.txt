find_package(GTest CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_library(test_snapshot_fixtures STATIC)
target_sources(test_snapshot_fixtures PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        fixture_functions.cppm
)
target_compile_features(test_snapshot_fixtures PUBLIC cxx_std_23)
target_link_libraries(test_snapshot_fixtures PUBLIC ReCode::Std)

add_executable(test_snapshot_fixture fixture_main.cpp)
target_link_libraries(test_snapshot_fixture PRIVATE test_snapshot_fixtures ReCode::Std)
target_compile_features(test_snapshot_fixture PRIVATE cxx_std_23)

add_executable(schema_snapshot_tests)
target_sources(schema_snapshot_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_SOURCE_DIR}/services/decompiler/tests"
        FILES
        snapshot_test_support.cppm
        snapshot_recorder_tests.cppm
        high_pcode_schema_tests.cppm
        "${CMAKE_SOURCE_DIR}/services/decompiler/tests/decompiler_test_support.cppm"
)
target_link_libraries(schema_snapshot_tests PRIVATE
    ReCode::TestSnapshots
    ReCode::DecompilerService
    ReCode::DecompilerFrontend
    ReCode::SleighRuntime
    test_snapshot_fixtures
    GTest::gtest_main
    GTest::gtest
    nlohmann_json::nlohmann_json
)
target_compile_features(schema_snapshot_tests PRIVATE cxx_std_23)
target_compile_definitions(schema_snapshot_tests PRIVATE
    RECODE_TEST_SNAPSHOT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/snapshots"
    RECODE_TEST_SNAPSHOT_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/snapshots"
    RECODE_TEST_SNAPSHOT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/services/test_snapshots/schemas"
)
if(RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "REWRITE")
    target_compile_definitions(schema_snapshot_tests PRIVATE RECODE_TEST_SNAPSHOT_MODE_REWRITE=1)
else()
    target_compile_definitions(schema_snapshot_tests PRIVATE RECODE_TEST_SNAPSHOT_MODE_REWRITE=0)
endif()

add_test(NAME schema_snapshot_tests COMMAND schema_snapshot_tests)
add_test(NAME test_snapshot_fixture COMMAND test_snapshot_fixture)
set_tests_properties(schema_snapshot_tests test_snapshot_fixture PROPERTIES TIMEOUT 60)
