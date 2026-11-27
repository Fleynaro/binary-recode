if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(architecture_end_to_end_tests)
    target_sources(architecture_end_to_end_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES end_to_end_tests.cppm report_generator.cppm
    )
    target_link_libraries(architecture_end_to_end_tests PRIVATE
        ReCode::RuntimeProject
        ReCode::RuntimeRpc
        ReCode::TestReportSnapshots
        GTest::gtest_main
    )
    target_compile_features(architecture_end_to_end_tests PRIVATE cxx_std_23)
    target_compile_definitions(architecture_end_to_end_tests PRIVATE
        RECODE_INTEGRATION_ROOT="${CMAKE_SOURCE_DIR}"
        # The report generator clears its output parent, so keep this test isolated from parallel report writers.
        RECODE_INTEGRATION_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/full-pipeline/full_pipeline_report.md"
        RECODE_INTEGRATION_NATIVE_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/native-function-report-generation"
        RECODE_INTEGRATION_GOLDEN_REPORT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/reports/FullPeRuntimePipelineProducesProjectionAndReport.md"
    )
    add_test(NAME architecture_end_to_end_tests COMMAND architecture_end_to_end_tests)
    # RuntimeRpc imports TTDReplay even when this scenario exercises only analysis and reports.
    if(WIN32
       AND TTD_RUNTIME_DIR
       AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplay.dll"
       AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll"
    )
        add_custom_command(TARGET architecture_end_to_end_tests POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${TTD_RUNTIME_DIR}/TTDReplay.dll"
                "$<TARGET_FILE_DIR:architecture_end_to_end_tests>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll"
                "$<TARGET_FILE_DIR:architecture_end_to_end_tests>"
            COMMENT "Copying the optional TTD runtime beside architecture integration tests"
        )
    endif()
    # The report-generation case analyzes the full fixture and materializes one report per local function. Keep this
    # high-load snapshot workload isolated from concurrently running backend shards so native ABI/type recovery and
    # its oracle comparison observe a settled, reproducible project state.
    set_tests_properties(architecture_end_to_end_tests PROPERTIES RUN_SERIAL TRUE TIMEOUT 1800)
endif()
