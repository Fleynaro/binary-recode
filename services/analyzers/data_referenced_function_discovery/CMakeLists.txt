add_library(analyzer_data_referenced_function_discovery STATIC)
target_sources(analyzer_data_referenced_function_discovery PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES src/data_referenced_function_discovery.cppm)
target_link_libraries(analyzer_data_referenced_function_discovery PUBLIC ReCode::AnalyzerShared)
target_compile_features(analyzer_data_referenced_function_discovery PUBLIC cxx_std_23)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_data_referenced_function_discovery_tests)
    target_sources(analyzer_data_referenced_function_discovery_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/data_referenced_function_discovery_tests.cppm)
    target_link_libraries(analyzer_data_referenced_function_discovery_tests PRIVATE
        analyzer_data_referenced_function_discovery ReCode::AnalyzerTestSupport GTest::gtest_main)
    target_compile_features(analyzer_data_referenced_function_discovery_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_data_referenced_function_discovery_tests
        COMMAND analyzer_data_referenced_function_discovery_tests)
endif()
