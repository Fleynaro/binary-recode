find_package(nlohmann_json CONFIG REQUIRED)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
add_executable(analyzers_new_cli EXCLUDE_FROM_ALL main.cpp analyzer_cli.cpp)
target_link_libraries(analyzers_new_cli PRIVATE
    ReCode::AnalyzersNewShared ReCode::Observability ReCode::PeLoaderService ReCode::Sleigh
    ReCode::RuntimeWorkers OpenSSL::Crypto nlohmann_json::nlohmann_json
)
target_compile_features(analyzers_new_cli PRIVATE cxx_std_23)
set_target_properties(analyzers_new_cli PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME analyzers_new_contracts
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/verify_contracts.py"
            --native "$<TARGET_FILE:analyzers_new_cli>"
            --output "${CMAKE_BINARY_DIR}/analyzers_new/contracts"
    )
    set_tests_properties(analyzers_new_contracts PROPERTIES TIMEOUT 180)
    add_test(NAME analyzers_new_msg_telemetry
        COMMAND "$<TARGET_FILE:analyzers_new_cli>" --msg-telemetry-contract
    )
    set_tests_properties(analyzers_new_msg_telemetry PROPERTIES TIMEOUT 30)
    add_test(NAME analyzers_new_native_pipeline
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/verify_native_run.py"
            --native "$<TARGET_FILE:analyzers_new_cli>"
            --input "${PROJECT_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.exe"
            --output "${CMAKE_BINARY_DIR}/analyzers_new/pipeline-smoke"
    )
    set_tests_properties(analyzers_new_native_pipeline PROPERTIES TIMEOUT 150)
endif()
