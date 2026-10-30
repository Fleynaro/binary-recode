# Each analyzer owns this source and test registration boundary.

add_library(analyzer_reference STATIC)
target_sources(analyzer_reference PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES FILES src/reference.cppm)
target_link_libraries(analyzer_reference PUBLIC ReCode::AnalyzerShared)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_reference_tests)
    target_sources(analyzer_reference_tests PRIVATE FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/reference_tests.cppm)
    target_link_libraries(analyzer_reference_tests PRIVATE analyzer_reference analyzer_ascii_strings analyzer_disassemble_entry_points analyzer_external_entry_references analyzer_function_start_search analyzer_constant_propagation analyzer_subroutine_references analyzer_shared_return_calls ReCode::AnalyzerTestSupport GTest::gtest_main)
    target_compile_features(analyzer_reference_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_reference_tests COMMAND analyzer_reference_tests)
endif()
