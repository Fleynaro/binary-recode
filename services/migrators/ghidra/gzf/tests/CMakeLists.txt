find_package(GTest CONFIG REQUIRED)

add_executable(ghidra_gzf_migrator_tests)
target_sources(ghidra_gzf_migrator_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES gzf_migrator_tests.cppm
)
target_link_libraries(ghidra_gzf_migrator_tests PRIVATE ghidra_gzf_migrator GTest::gtest_main)
target_compile_features(ghidra_gzf_migrator_tests PRIVATE cxx_std_23)
target_compile_definitions(ghidra_gzf_migrator_tests PRIVATE
    GZF_TEST_FIXTURE_PATH="${CMAKE_SOURCE_DIR}/tests/data/test_analyzers_integration.exe.gzf"
)
recode_add_gtest_test(ghidra_gzf_migrator_tests ghidra_gzf_migrator_tests
    STRESS_EXCLUSIONS "GzfArchiveReaderTest.LargeArchiveStreamingExtractionDiagnostic"
)
