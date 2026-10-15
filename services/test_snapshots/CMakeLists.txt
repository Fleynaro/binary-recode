find_package(nlohmann_json CONFIG REQUIRED)

add_library(recode_test_snapshots STATIC)
target_sources(recode_test_snapshots PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        schema_binder.cppm
        state_capture.cppm
        state_delta.cppm
        snapshot_json.cppm
        snapshot_recorder.cppm
        high_pcode_schema.cppm
)
add_library(ReCode::TestSnapshots ALIAS recode_test_snapshots)
target_link_libraries(recode_test_snapshots PUBLIC
    ReCode::Core
    ReCode::Std
    ReCode::Observability
    nlohmann_json::nlohmann_json
)
target_compile_features(recode_test_snapshots PUBLIC cxx_std_23)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
