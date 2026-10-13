if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(recode_runtime_tests)
    # The aggregate runtime test module exceeds MSVC's default COFF section count in optimized configurations.
    if(MSVC)
        target_compile_options(recode_runtime_tests PRIVATE /bigobj)
    endif()
    target_sources(recode_runtime_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES
            call_target_currentness_tests.cppm
            analysis_input_tests.cppm
            event_history_description_tests.cppm
            external_input_currentness_tests.cppm
            hypothesis_durability_tests.cppm
            hypothesis_report_contract_tests.cppm
            runtime_tests.cppm
    )
    target_link_libraries(recode_runtime_tests PRIVATE ReCode::Runtime ReCode::Observability ReCode::TestReportSnapshots GTest::gtest_main)
    target_compile_features(recode_runtime_tests PRIVATE cxx_std_23)
    if(MSVC)
        # The shared runtime test module can exceed MSVC's default COFF section count after scheduler contract updates.
        target_compile_options(recode_runtime_tests PRIVATE /bigobj)
    endif()
    target_compile_definitions(recode_runtime_tests PRIVATE
        RECODE_RUNTIME_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        RECODE_HYPOTHESIS_TEST_REPORT_DIR="${CMAKE_CURRENT_BINARY_DIR}/test-reports/hypothesis/runtime"
    )
    add_test(NAME recode_runtime_tests COMMAND recode_runtime_tests)
    # Bound persistence fixtures that launch a child process or exercise recovery from incomplete writes.
    set_tests_properties(recode_runtime_tests PROPERTIES TIMEOUT 120)
endif()
