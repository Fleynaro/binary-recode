if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)

    # The no-PDB F10 binary must be reproducible from source in clean worktrees, so build it in the preserved build tree.
    set(HYPOTHESIS_F10_FIXTURE_DIR "${CMAKE_BINARY_DIR}/test-fixtures")
    set(HYPOTHESIS_F10_FIXTURE_EXECUTABLE "${HYPOTHESIS_F10_FIXTURE_DIR}/hypothesis_f10_fixture.exe")
    set(HYPOTHESIS_F10_FIXTURE_SCRIPT "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/build_hypothesis_f10_fixture.bat")
    add_custom_command(
        OUTPUT "${HYPOTHESIS_F10_FIXTURE_EXECUTABLE}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${HYPOTHESIS_F10_FIXTURE_DIR}"
        COMMAND "${HYPOTHESIS_F10_FIXTURE_SCRIPT}" "${HYPOTHESIS_F10_FIXTURE_DIR}"
        DEPENDS
            "${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/hypothesis_f10_fixture.cpp"
            "${HYPOTHESIS_F10_FIXTURE_SCRIPT}"
        VERBATIM
        COMMENT "Building the independent no-PDB hypothesis F10 acceptance fixture"
    )
    add_custom_target(recode_hypothesis_f10_fixture DEPENDS "${HYPOTHESIS_F10_FIXTURE_EXECUTABLE}")

    add_executable(recode_project_tests)
    # The project integration module covers large replay and candidate-set scenarios that exceed MSVC's default COFF
    # section count as the acceptance suite grows.
    if(MSVC)
        target_compile_options(recode_project_tests PRIVATE /bigobj)
    endif()
    target_sources(recode_project_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES
            analysis_coordinator_retry_tests.cppm
            project_tests.cppm
            project_migration_tests.cppm
            software_model_reference_tests.cppm
    )
    target_link_libraries(recode_project_tests PRIVATE ReCode::RuntimeProject ReCode::TestReportSnapshots GTest::gtest_main)
    target_compile_features(recode_project_tests PRIVATE cxx_std_23)
    target_compile_definitions(recode_project_tests PRIVATE
        RECODE_PROJECT_FIXTURE_DIR="${CMAKE_SOURCE_DIR}"
        RECODE_HYPOTHESIS_F10_FIXTURE_PATH="${HYPOTHESIS_F10_FIXTURE_EXECUTABLE}"
        RECODE_PROJECT_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        RECODE_PROJECT_TEST_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/hypothesis/project"
    )
    add_dependencies(recode_project_tests recode_hypothesis_f10_fixture)
    add_test(NAME recode_project_tests COMMAND recode_project_tests)
endif()
