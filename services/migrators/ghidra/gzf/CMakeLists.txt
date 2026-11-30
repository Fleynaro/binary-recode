find_package(nlohmann_json CONFIG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

add_library(ghidra_gzf_migrator STATIC)
target_sources(ghidra_gzf_migrator PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        gzf_archive_reader.cppm
        gzf_packed_item_reader.cppm
        gzf_chained_buffer_reader.cppm
        gzf_database_reader.cppm
        gzf_bitfield_type_id.cppm
        gzf_dynamic_data_types.cppm
        gzf_source_file_grouping.cppm
        gzf_entity_extractor.cppm
        gzf_project_migrator.cppm
)
target_link_libraries(ghidra_gzf_migrator PUBLIC ReCode::Core ReCode::Std ReCode::Observability ReCode::SleighRuntime nlohmann_json::nlohmann_json PRIVATE ZLIB::ZLIB unofficial::sqlite3::sqlite3)
target_compile_features(ghidra_gzf_migrator PUBLIC cxx_std_23)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
