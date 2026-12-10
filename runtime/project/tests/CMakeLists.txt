if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)

    add_executable(recode_project_tests)
    # The project integration module covers large replay and candidate-set scenarios that exceed MSVC's default COFF
    # section count as the acceptance suite grows.
    if(MSVC)
        target_compile_options(recode_project_tests PRIVATE /bigobj)
    endif()
    target_sources(recode_project_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/../../program_analysis/tests"
        FILES
            analysis_coordinator_retry_tests.cppm
            input_manifest_tests.cppm
            project_tests.cppm
            software_model_reference_tests.cppm
            machine_data_provider_tests.cppm
            ../../program_analysis/tests/object_body_store_tests.cppm
            ../../program_analysis/tests/graph_page_store_tests.cppm
            ../../program_analysis/tests/analysis_catalog_tests.cppm
            ../../program_analysis/tests/process_memory_sampler_tests.cppm
        ../../program_analysis/tests/psm_build_admission_tests.cppm
        ../../program_analysis/tests/source_identity_tests.cppm
        ../../program_analysis/tests/analysis_catalog_crash_tests.cppm
    )
    target_link_libraries(recode_project_tests PRIVATE ReCode::RuntimeProject ReCode::TestReportSnapshots GTest::gtest_main)
    target_compile_features(recode_project_tests PRIVATE cxx_std_23)
    target_compile_definitions(recode_project_tests PRIVATE
        RECODE_PROJECT_FIXTURE_DIR="${CMAKE_SOURCE_DIR}"
        RECODE_PROJECT_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        PE_INPUT_MANIFEST_TEST_FIXTURE="${CMAKE_SOURCE_DIR}/services/pe_loader/tests/data/test.exe"
    )
    add_test(NAME recode_project_tests COMMAND recode_project_tests)
endif()
