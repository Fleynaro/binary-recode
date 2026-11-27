add_library(analyzer_non_returning_functions_known STATIC)
target_sources(analyzer_non_returning_functions_known
    PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES FILES src/non_returning_functions_known.cppm
)
target_link_libraries(analyzer_non_returning_functions_known PUBLIC ReCode::AnalyzerShared)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_non_returning_functions_known_tests)
    target_sources(analyzer_non_returning_functions_known_tests
        PRIVATE FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/non_returning_functions_known_tests.cppm
    )
    target_link_libraries(analyzer_non_returning_functions_known_tests PRIVATE
        analyzer_non_returning_functions_known
        analyzer_non_returning_functions_discovered
        analyzer_call_fixup_installer
        analyzer_constant_propagation
        analyzer_disassemble_entry_points
        analyzer_reference
        analyzer_subroutine_references
        ReCode::AnalyzerTestSupport
        GTest::gtest_main
    )
    target_compile_features(analyzer_non_returning_functions_known_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_non_returning_functions_known_tests COMMAND analyzer_non_returning_functions_known_tests)
endif()
