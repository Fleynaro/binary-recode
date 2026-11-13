find_package(GTest CONFIG REQUIRED)

add_executable(global_dfg_tests)
if(MSVC)
    # The aggregated Global DFG integration module can exceed MSVC's default COFF section-count limit.
    target_compile_options(global_dfg_tests PRIVATE /bigobj)
endif()
target_sources(global_dfg_tests
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        FILES
            global_dfg_test_support.cppm
            global_dfg_report_generator.cppm
            global_dfg_tests.cppm
            global_dfg_integration_tests.cppm
            global_dfg_bit_range_integration_tests.cppm
            global_dfg_boundary_integration_tests.cppm
            simple_class_recovery/class_recovery_contracts.cppm
            simple_class_recovery/class_recovery.cppm
            simple_class_recovery/class_recovery_integration_tests.cppm
            simple_class_recovery/class_recovery_boundary_integration_tests.cppm
)
target_link_libraries(global_dfg_tests PRIVATE ReCode::GlobalDfg ReCode::Core ReCode::Observability
                                               ReCode::TestReportSnapshots GTest::gtest_main)
target_compile_features(global_dfg_tests PRIVATE cxx_std_23)
target_compile_definitions(global_dfg_tests PRIVATE
    RECODE_GLOBAL_DFG_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/global_dfg"
    RECODE_GLOBAL_DFG_GOLDEN_REPORT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/reports"
    RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/simple_class_recovery"
    RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/simple_class_recovery/reports"
    RECODE_GLOBAL_DFG_BUILD_CONFIGURATION="$<CONFIG>"
)
target_link_libraries(global_dfg_tests PRIVATE Psapi)

recode_add_gtest_test(global_dfg_tests global_dfg_tests
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../.."
    STRESS_EXCLUSIONS
        "GlobalDfgScale.*:GlobalDfgCallBoundary.LargeMutualRecursionSolvesAndRetractsInputSummary:GlobalDfgReturnRelaySummaries.ResolvesTenThousandRelaysAndKeepsRepeatedCallSitesSeparate"
)
