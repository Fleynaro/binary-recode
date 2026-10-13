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

# Track Git's moving HEAD/ref files so incremental builds refresh revision metadata after commits.
execute_process(
    COMMAND git rev-parse --git-path HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE RECODE_GIT_HEAD_PATH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
execute_process(
    COMMAND git symbolic-ref --quiet HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE RECODE_GIT_HEAD_REF
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
set(RECODE_BUILD_REVISION_INPUTS)
if(RECODE_GIT_HEAD_PATH AND EXISTS "${RECODE_GIT_HEAD_PATH}")
    list(APPEND RECODE_BUILD_REVISION_INPUTS "${RECODE_GIT_HEAD_PATH}")
endif()
if(RECODE_GIT_HEAD_REF)
    execute_process(
        COMMAND git rev-parse --git-path "${RECODE_GIT_HEAD_REF}"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        OUTPUT_VARIABLE RECODE_GIT_HEAD_REF_PATH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    if(RECODE_GIT_HEAD_REF_PATH AND EXISTS "${RECODE_GIT_HEAD_REF_PATH}")
        list(APPEND RECODE_BUILD_REVISION_INPUTS "${RECODE_GIT_HEAD_REF_PATH}")
    endif()
endif()
execute_process(
    COMMAND git rev-parse --git-path packed-refs
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    OUTPUT_VARIABLE RECODE_GIT_PACKED_REFS_PATH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)
if(RECODE_GIT_PACKED_REFS_PATH AND EXISTS "${RECODE_GIT_PACKED_REFS_PATH}")
    list(APPEND RECODE_BUILD_REVISION_INPUTS "${RECODE_GIT_PACKED_REFS_PATH}")
endif()
if(RECODE_BUILD_REVISION_INPUTS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${RECODE_BUILD_REVISION_INPUTS})
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(RECODE_BUILD_CONFIGURATION "unknown")
else()
    set(RECODE_BUILD_CONFIGURATION "${CMAKE_BUILD_TYPE}")
endif()

add_library(recode_observability STATIC)
target_sources(recode_observability PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES telemetry.cppm types.cppm
)
add_library(ReCode::Observability ALIAS recode_observability)
target_link_libraries(recode_observability PUBLIC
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
target_compile_features(recode_observability PUBLIC cxx_std_23)
target_compile_definitions(recode_observability PRIVATE
    "RECODE_BUILD_VERSION=\"${PROJECT_VERSION}\""
    "RECODE_BUILD_REVISION=\"${RECODE_BUILD_REVISION}\""
    "RECODE_BUILD_CONFIGURATION=\"${RECODE_BUILD_CONFIGURATION}\""
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()