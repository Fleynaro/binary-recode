find_package(nlohmann_json CONFIG REQUIRED)

add_library(recode_class_recovery STATIC)
add_library(ReCode::ClassRecovery ALIAS recode_class_recovery)
target_sources(recode_class_recovery
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
        FILES
            src/class_recovery_service.cppm
            src/semantic_type_constraints.cppm
            src/semantic_snapshot_codec.cppm
)
target_compile_features(recode_class_recovery PUBLIC cxx_std_23)
target_link_libraries(recode_class_recovery PUBLIC
    ReCode::Core
    ReCode::GlobalDfg
    ReCode::RuntimeTelemetry
    nlohmann_json::nlohmann_json
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
