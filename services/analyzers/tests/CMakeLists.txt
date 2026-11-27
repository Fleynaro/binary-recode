find_package(nlohmann_json CONFIG REQUIRED)
add_executable(analyzer_cli EXCLUDE_FROM_ALL cli/main.cpp)
target_sources(analyzer_cli PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        cli/analyzer_cli_config.cppm
        cli/analyzer_cli_differential.cppm
        cli/analyzer_cli_oracle.cppm
        cli/analyzer_cli_progress.cppm
        cli/analyzer_cli_runner.cppm
)
# The profile module imports core model IFCs directly, so list their provider target explicitly for Ninja's module
# dependency graph instead of relying on the analyzer library's transitive link closure.
target_link_libraries(analyzer_cli PRIVATE analyzer ReCode::Core nlohmann_json::nlohmann_json)
target_compile_features(analyzer_cli PRIVATE cxx_std_23)
set_target_properties(analyzer_cli PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
# Configure-time copies keep the executable's named profiles and schema current even when only JSON inputs change.
foreach(profile_name IN ITEMS all default minimal differential_minimal)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cli/${profile_name}.json"
        "${CMAKE_BINARY_DIR}/${profile_name}.json"
        COPYONLY
    )
endforeach()
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cli/analyzer_config.schema.json"
    "${CMAKE_BINARY_DIR}/analyzer_config.schema.json"
    COPYONLY
)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(analyzer_global_integration_tests)
    target_sources(analyzer_global_integration_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES analyzer_global_integration_tests.cppm
    )
    target_link_libraries(analyzer_global_integration_tests PRIVATE
        analyzer
        ReCode::AnalyzerTestSupport
        GTest::gtest_main
    )
    target_compile_features(analyzer_global_integration_tests PRIVATE cxx_std_23)
    add_test(NAME analyzer_global_integration_tests COMMAND analyzer_global_integration_tests)
endif()
