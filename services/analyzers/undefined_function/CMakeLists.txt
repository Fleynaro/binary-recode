# Undefined-function coverage is a late legacy analyzer with isolated fixture coverage.
add_library(analyzer_undefined_function STATIC)
target_sources(analyzer_undefined_function PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES src/undefined_function_coverage.cppm)
target_link_libraries(analyzer_undefined_function PUBLIC ReCode::AnalyzerShared)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_undefined_function_tests)
    target_sources(analyzer_undefined_function_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/undefined_function_coverage_tests.cppm)
    target_link_libraries(analyzer_undefined_function_tests PRIVATE
        analyzer_undefined_function ReCode::AnalyzerTestSupport GTest::gtest_main)
    target_compile_features(analyzer_undefined_function_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_undefined_function_tests COMMAND analyzer_undefined_function_tests)
endif()
