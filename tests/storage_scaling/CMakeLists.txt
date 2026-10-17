add_library(recode_storage_scale_fixture STATIC)
target_sources(recode_storage_scale_fixture PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        fixture_generator.cppm
        windows_metrics.cppm
)
target_link_libraries(recode_storage_scale_fixture PUBLIC ReCode::Core)
target_compile_features(recode_storage_scale_fixture PUBLIC cxx_std_23)

add_executable(recode_storage_scale_benchmark benchmark_main.cpp)
target_link_libraries(recode_storage_scale_benchmark PRIVATE ReCode::Runtime recode_storage_scale_fixture Psapi)
target_compile_features(recode_storage_scale_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_storage_scale_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
    RECODE_STORAGE_SCALE_BUILD_CONFIG="$<CONFIG>"
)

add_executable(recode_event_dedup_benchmark event_dedup_benchmark.cpp)
target_link_libraries(recode_event_dedup_benchmark PRIVATE ReCode::Runtime recode_storage_scale_fixture Psapi)
target_compile_features(recode_event_dedup_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_event_dedup_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
)

add_executable(recode_projection_apply_benchmark projection_apply_benchmark.cpp)
target_link_libraries(recode_projection_apply_benchmark PRIVATE ReCode::Runtime recode_storage_scale_fixture Psapi)
target_compile_features(recode_projection_apply_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_projection_apply_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
)

add_executable(recode_instruction_chunk_benchmark instruction_chunk_benchmark.cpp)
target_link_libraries(recode_instruction_chunk_benchmark PRIVATE
    ReCode::Runtime
    ReCode::PeLoader
    ReCode::SleighRuntime
    recode_storage_scale_fixture
    Psapi
)
target_compile_features(recode_instruction_chunk_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_instruction_chunk_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
    RECODE_STORAGE_SCALE_BUILD_CONFIG="$<CONFIG>"
    RECODE_INSTRUCTION_CHUNK_BENCH_SELF_PATH="$<TARGET_FILE:recode_instruction_chunk_benchmark>"
)

add_executable(recode_listing_chunk_import_benchmark listing_chunk_import_benchmark.cpp)
target_link_libraries(recode_listing_chunk_import_benchmark PRIVATE ReCode::Runtime)
target_compile_features(recode_listing_chunk_import_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_listing_chunk_import_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
)

add_executable(recode_legacy_listing_migration_benchmark legacy_listing_migration_benchmark.cpp)
target_link_libraries(recode_legacy_listing_migration_benchmark PRIVATE
    ReCode::Runtime
    ReCode::RuntimeProject
    recode_storage_scale_fixture
    Psapi
)
target_compile_features(recode_legacy_listing_migration_benchmark PRIVATE cxx_std_23)
target_compile_definitions(recode_legacy_listing_migration_benchmark PRIVATE
    RECODE_STORAGE_SCALE_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/storage-scaling"
)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(storage_scale_fixture_tests)
    target_sources(storage_scale_fixture_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES fixture_tests.cppm
    )
    target_link_libraries(storage_scale_fixture_tests PRIVATE
        recode_storage_scale_fixture
        ReCode::Runtime
        GTest::gtest_main
    )
    target_compile_features(storage_scale_fixture_tests PRIVATE cxx_std_23)
    add_test(NAME storage_scale_fixture_tests COMMAND storage_scale_fixture_tests)
endif()
