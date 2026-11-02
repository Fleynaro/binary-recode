find_package(nlohmann_json CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(ZLIB REQUIRED)

add_library(recode_class_recovery STATIC)
add_library(ReCode::ClassRecovery ALIAS recode_class_recovery)
target_sources(recode_class_recovery
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src
        FILES
            src/class_recovery_service.cppm
            src/semantic_node_identity_collision_index.cppm
            src/semantic_packed_value_flow.cppm
            src/semantic_bit_mapping.cppm
            src/semantic_type_constraints.cppm
            src/semantic_regular_type_graph.cppm
            src/semantic_snapshot_codec.cppm
            src/semantic_query_index_spill.cppm
            src/semantic_snapshot_quota_ledger.cppm
            src/semantic_snapshot_store.cppm
            src/semantic_source_manifest.cppm
)
target_compile_features(recode_class_recovery PUBLIC cxx_std_23)
if(BUILD_TESTING)
    # Keep deterministic filesystem-failure injection out of production service builds.
    target_compile_definitions(recode_class_recovery PRIVATE RECODE_CLASS_RECOVERY_TESTING=1)
endif()
if(MSVC)
    # The analyzer's contract implementation combines many independently instrumented query and solver stages.
    # Large-object COFF support keeps incremental service growth below the default section-count ceiling.
    target_compile_options(recode_class_recovery PRIVATE /bigobj)
endif()
target_link_libraries(recode_class_recovery PUBLIC
    ReCode::Core
    ReCode::GlobalDfg
    ReCode::RuntimeTelemetry
    nlohmann_json::nlohmann_json
    unofficial::sqlite3::sqlite3
    PRIVATE
    ZLIB::ZLIB
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
