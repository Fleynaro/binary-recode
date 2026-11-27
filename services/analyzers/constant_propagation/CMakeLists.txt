# Each analyzer owns this source and test registration boundary.

add_library(analyzer_constant_propagation STATIC)
target_sources(analyzer_constant_propagation PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES FILES src/constant_propagation.cppm)
target_link_libraries(analyzer_constant_propagation PUBLIC ReCode::AnalyzerShared)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_constant_propagation_tests)
    target_sources(analyzer_constant_propagation_tests PRIVATE FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/constant_propagation_tests.cppm)
    target_link_libraries(analyzer_constant_propagation_tests PRIVATE analyzer_constant_propagation analyzer_disassemble_entry_points analyzer_reference analyzer_subroutine_references analyzer_shared_return_calls analyzer_x86_constant_reference ReCode::AnalyzerTestSupport GTest::gtest_main)
    target_compile_features(analyzer_constant_propagation_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_constant_propagation_tests COMMAND analyzer_constant_propagation_tests)
endif()
