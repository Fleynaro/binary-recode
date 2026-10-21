find_package(nlohmann_json CONFIG REQUIRED)

add_library(recode_global_dfg STATIC)
add_library(ReCode::GlobalDfg ALIAS recode_global_dfg)
target_sources(recode_global_dfg
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
        FILES
            src/global_dfg_builder.cppm
            src/global_dfg_function_body_store.cppm
            src/global_dfg_snapshot_codec.cppm
            src/global_dfg_service.cppm
)
target_compile_features(recode_global_dfg PUBLIC cxx_std_23)
if(MSVC)
    # The global solver's graph, call-component, and traversal interfaces exceed the default COFF section ceiling.
    target_compile_options(recode_global_dfg PRIVATE /bigobj)
endif()
target_link_libraries(recode_global_dfg PUBLIC ReCode::Core ReCode::RuntimeTelemetry ReCode::Std
                                              nlohmann_json::nlohmann_json)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
