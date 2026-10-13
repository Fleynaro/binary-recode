find_package(nlohmann_json CONFIG REQUIRED)
add_executable(analyzer_cli EXCLUDE_FROM_ALL cli/main.cpp)
target_sources(analyzer_cli PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        cli/analyzer_cli_config.cppm
        cli/analyzer_cli_oracle.cppm
        cli/analyzer_cli_progress.cppm
        cli/analyzer_cli_runner.cppm
)
target_link_libraries(analyzer_cli PRIVATE analyzer nlohmann_json::nlohmann_json)
target_compile_features(analyzer_cli PRIVATE cxx_std_23)
set_target_properties(analyzer_cli PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_custom_command(TARGET analyzer_cli POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/cli/all.json"
        "$<TARGET_FILE_DIR:analyzer_cli>/all.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/cli/default.json"
        "$<TARGET_FILE_DIR:analyzer_cli>/default.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/cli/minimal.json"
        "$<TARGET_FILE_DIR:analyzer_cli>/minimal.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/cli/analyzer_config.schema.json"
        "$<TARGET_FILE_DIR:analyzer_cli>/analyzer_config.schema.json"
    VERBATIM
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
