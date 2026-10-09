find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(opentelemetry-cpp CONFIG REQUIRED COMPONENTS api sdk exporters_otlp_http)

# Embed only stable build metadata so operators can identify a process image without a machine path.
execute_process(
    COMMAND git rev-parse --short=12 HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE RECODE_BUILD_REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(NOT RECODE_BUILD_REVISION)
    set(RECODE_BUILD_REVISION "unknown")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(RECODE_BUILD_CONFIGURATION "unknown")
else()
    set(RECODE_BUILD_CONFIGURATION "${CMAKE_BUILD_TYPE}")
endif()

add_library(recode_runtime_telemetry STATIC)
target_sources(recode_runtime_telemetry PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES telemetry.cppm telemetry/types.cppm
)
add_library(ReCode::RuntimeTelemetry ALIAS recode_runtime_telemetry)
target_link_libraries(recode_runtime_telemetry PUBLIC
    ReCode::Core
    ReCode::Std
    opentelemetry-cpp::api
    opentelemetry-cpp::trace
    opentelemetry-cpp::logs
    opentelemetry-cpp::metrics
    opentelemetry-cpp::resources
    opentelemetry-cpp::otlp_http_exporter
    opentelemetry-cpp::otlp_http_log_record_exporter
    opentelemetry-cpp::otlp_http_metric_exporter
)
target_compile_features(recode_runtime_telemetry PUBLIC cxx_std_23)
target_compile_definitions(recode_runtime_telemetry PRIVATE
    "RECODE_BUILD_VERSION=\"${PROJECT_VERSION}\""
    "RECODE_BUILD_REVISION=\"${RECODE_BUILD_REVISION}\""
    "RECODE_BUILD_CONFIGURATION=\"${RECODE_BUILD_CONFIGURATION}\""
)

add_subdirectory(workers)

set(RECODE_RUNTIME_MODULES
    storage/retained_blob_store.cppm
    event_bus/event_bus.cppm
    event_store/event_store.cppm
    event_store/event_codec.cppm
    event_store/append_only_log.cppm
    event_store/replay.cppm
    storage/sqlite_connection.cppm
    storage/sqlite/statement.cppm
    storage/reference_projection.cppm
    storage/sqlite_projection_store.cppm
    projections/software_model/query.cppm
    projections/software_model/model_fingerprint.cppm
    projections/software_model_projection.cppm
    projections/analysis_projection.cppm
    projections/diagnostics_projection.cppm
    projections/projection_coordinator.cppm
    projections/projections.cppm
    hypotheses/field_lift_validation.cppm
    hypotheses/hypothesis_store.cppm
    hypotheses/hypothesis_resolver.cppm
    analysis/analyzer_registry.cppm
    analysis/trigger_coalescer.cppm
    analysis/analysis_scheduler.cppm
    analysis/read_set_currentness.cppm
    analysis/analysis.cppm
    analysis/analysis_snapshot.cppm
    analysis/trigger_index.cppm
    analysis/analysis_run.cppm
    resources/resource_manager.cppm
    resources/resource_lease.cppm
    resources/sla_cache.cppm
    resources/compiler_spec_cache.cppm
    resources/fid_cache.cppm
    runtime.cppm
    dispatcher/command_contract.cppm
)

add_library(recode_runtime STATIC)
target_sources(recode_runtime
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${RECODE_RUNTIME_MODULES}
)
add_library(ReCode::Runtime ALIAS recode_runtime)
target_link_libraries(recode_runtime PUBLIC ReCode::Core ReCode::RuntimeWorkers unofficial::sqlite3::sqlite3)
target_compile_features(recode_runtime PUBLIC cxx_std_23)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
