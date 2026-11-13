find_package(GTest CONFIG REQUIRED)

add_executable(trace_analysis_tests)
target_sources(trace_analysis_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        trace_analysis_tests.cppm
)
target_link_libraries(trace_analysis_tests PRIVATE
    ReCode::TraceAnalysis
    ReCode::Core
    ReCode::Std
    GTest::gtest_main
)
target_compile_features(trace_analysis_tests PRIVATE cxx_std_23)

recode_add_gtest_test(trace_analysis_tests trace_analysis_tests
    STRESS_EXCLUSIONS "TraceInvocationSets.HandlesOneMillionRowsWithLinearMergeOperations"
)
set_tests_properties(trace_analysis_tests PROPERTIES TIMEOUT 180)
