# Adds an executable for canonical read-only function units and excludes Edit Function build copies.
if(NOT RECODE_BUILD_READONLY_SOURCES_ONLY)
    message(FATAL_ERROR "Configure this target through build_materialized_sources.bat.")
endif()
if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "Read-only materialized source builds require Windows and the MSVC C++ toolchain.")
endif()

set(RECODE_MATERIALIZED_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
file(GLOB_RECURSE RECODE_MATERIALIZED_FUNCTION_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions/*.cpp"
)
set(RECODE_MATERIALIZED_FUNCTION_SOURCES)
foreach(function_source IN LISTS RECODE_MATERIALIZED_FUNCTION_CANDIDATES)
    file(RELATIVE_PATH function_relative_path "${RECODE_MATERIALIZED_ROOT}" "${function_source}")
    file(TO_CMAKE_PATH "${function_relative_path}" function_relative_path)
    # Edit Function copies live below functions/<FUN>/build and belong only to the separate Patch DLL target.
    if(NOT function_relative_path MATCHES "(^|/)build/")
        list(APPEND RECODE_MATERIALIZED_FUNCTION_SOURCES "${function_source}")
    endif()
endforeach()
if(NOT RECODE_MATERIALIZED_FUNCTION_SOURCES)
    message(FATAL_ERROR "No materialized function sources were found under recode/functions.")
endif()

# Compile every generated type header in its own translation unit so orphaned types are validated too.
file(GLOB_RECURSE RECODE_MATERIALIZED_TYPE_HEADERS CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/types/*.h"
)
set(RECODE_MATERIALIZED_TYPE_SOURCES)
foreach(type_header IN LISTS RECODE_MATERIALIZED_TYPE_HEADERS)
    file(RELATIVE_PATH type_relative_path "${RECODE_MATERIALIZED_ROOT}" "${type_header}")
    file(TO_CMAKE_PATH "${type_relative_path}" type_relative_path)
    set(type_source "${CMAKE_CURRENT_BINARY_DIR}/materialized-type-headers/${type_relative_path}.cpp")
    get_filename_component(type_source_directory "${type_source}" DIRECTORY)
    file(MAKE_DIRECTORY "${type_source_directory}")
    file(WRITE "${type_source}" "// Generated header compile check.\n#include \"${type_relative_path}\"\n")
    list(APPEND RECODE_MATERIALIZED_TYPE_SOURCES "${type_source}")
endforeach()
list(LENGTH RECODE_MATERIALIZED_TYPE_HEADERS RECODE_MATERIALIZED_TYPE_HEADER_COUNT)
message(STATUS "Compiling ${RECODE_MATERIALIZED_TYPE_HEADER_COUNT} standalone materialized type headers.")

# Keep a declaration-only target available so type, global, and function headers can be checked without parsing any
# recovered function bodies. It is excluded from ALL because the executable target already compiles type headers and
# large materialized projects should pay for the extra function-header pass only when explicitly requested.
file(GLOB_RECURSE RECODE_MATERIALIZED_FUNCTION_HEADERS CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions/*.h"
)
set(RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES)
foreach(function_header IN LISTS RECODE_MATERIALIZED_FUNCTION_HEADERS)
    file(RELATIVE_PATH function_header_relative_path "${RECODE_MATERIALIZED_ROOT}" "${function_header}")
    file(TO_CMAKE_PATH "${function_header_relative_path}" function_header_relative_path)
    # Edit Function headers are not part of the canonical read-only materialized source project.
    if(NOT function_header_relative_path MATCHES "(^|/)build/")
        set(function_header_source
            "${CMAKE_CURRENT_BINARY_DIR}/materialized-function-headers/${function_header_relative_path}.cpp")
        get_filename_component(function_header_source_directory "${function_header_source}" DIRECTORY)
        file(MAKE_DIRECTORY "${function_header_source_directory}")
        file(WRITE "${function_header_source}"
            "// Generated function-header compile check.\n#include \"${function_header_relative_path}\"\n")
        list(APPEND RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES "${function_header_source}")
    endif()
endforeach()

file(GLOB_RECURSE RECODE_MATERIALIZED_GLOBAL_HEADERS CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/globals/*.h"
)
set(RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES)
foreach(global_header IN LISTS RECODE_MATERIALIZED_GLOBAL_HEADERS)
    file(RELATIVE_PATH global_header_relative_path "${RECODE_MATERIALIZED_ROOT}" "${global_header}")
    file(TO_CMAKE_PATH "${global_header_relative_path}" global_header_relative_path)
    set(global_header_source
        "${CMAKE_CURRENT_BINARY_DIR}/materialized-global-headers/${global_header_relative_path}.cpp")
    get_filename_component(global_header_source_directory "${global_header_source}" DIRECTORY)
    file(MAKE_DIRECTORY "${global_header_source_directory}")
    file(WRITE "${global_header_source}"
        "// Generated global-header compile check.\n#include \"${global_header_relative_path}\"\n")
    list(APPEND RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES "${global_header_source}")
endforeach()

add_library(ReCodeMaterializedHeaders OBJECT
    ${RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES}
    ${RECODE_MATERIALIZED_TYPE_SOURCES}
    ${RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES}
)
set_target_properties(ReCodeMaterializedHeaders PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_compile_features(ReCodeMaterializedHeaders PRIVATE cxx_std_23)
target_compile_definitions(ReCodeMaterializedHeaders PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(ReCodeMaterializedHeaders PRIVATE /bigobj)
target_include_directories(ReCodeMaterializedHeaders PRIVATE "${RECODE_MATERIALIZED_ROOT}")
set_property(TARGET ReCodeMaterializedHeaders PROPERTY CXX_SCAN_FOR_MODULES OFF)

# Generated global headers currently contain declarations without initial values. Materialize matching
# zero-initialized storage as bounded per-shard translation units so the executable can link every function.
set(RECODE_MATERIALIZED_GLOBAL_SOURCES)
set(RECODE_MATERIALIZED_GLOBAL_DEFINITION_COUNT 0)
foreach(global_header IN LISTS RECODE_MATERIALIZED_GLOBAL_HEADERS)
    file(READ "${global_header}" global_header_text)
    string(REPLACE "\r\n" "\n" global_header_text "${global_header_text}")
    # Keep imported API slots as zero-initialized data. Recovered bodies call them through the generic x64 IAT
    # adapter, avoiding Windows SDK declarations that conflict with materialized Ghidra types.
    string(REGEX MATCHALL "(^|\n)extern[ \t]+[^;\n]+" global_declarations "${global_header_text}")
    list(LENGTH global_declarations global_file_definition_count)
    math(EXPR RECODE_MATERIALIZED_GLOBAL_DEFINITION_COUNT
        "${RECODE_MATERIALIZED_GLOBAL_DEFINITION_COUNT} + ${global_file_definition_count}")
    string(REGEX REPLACE "(^|\n)extern[ \t]+([^;\n]+);" "\\1extern \\2{};" global_header_text "${global_header_text}")
    # A Ghidra zero-length array means its extent is unknown; use one storage element for a valid C++ definition.
    string(REGEX REPLACE "\\[\\][ \t]*\\{\\};" "[1]{};" global_header_text "${global_header_text}")
    string(REPLACE "#pragma once" "" global_header_text "${global_header_text}")

    file(RELATIVE_PATH global_relative_path "${RECODE_MATERIALIZED_ROOT}" "${global_header}")
    file(TO_CMAKE_PATH "${global_relative_path}" global_relative_path)
    string(REGEX REPLACE "\\.h$" ".cpp" global_relative_source "${global_relative_path}")
    set(global_source "${CMAKE_CURRENT_BINARY_DIR}/materialized-global-storage/${global_relative_source}")
    get_filename_component(global_source_directory "${global_source}" DIRECTORY)
    file(MAKE_DIRECTORY "${global_source_directory}")
    file(WRITE "${global_source}"
        "// Generated from ${global_relative_path}; declaration-only globals have zero-initialized storage.\n${global_header_text}\n")
    list(APPEND RECODE_MATERIALIZED_GLOBAL_SOURCES "${global_source}")
endforeach()

if(RECODE_MATERIALIZED_GLOBAL_DEFINITION_COUNT GREATER 0)
    message(STATUS
        "Materialized ${RECODE_MATERIALIZED_GLOBAL_DEFINITION_COUNT} global storage definitions with zero initialization; initial binary values are not present in the generated headers.")
endif()

add_executable(ReCodeMaterializedSources
    ${RECODE_MATERIALIZED_FUNCTION_SOURCES}
    ${RECODE_MATERIALIZED_TYPE_SOURCES}
    ${RECODE_MATERIALIZED_GLOBAL_SOURCES}
    "${CMAKE_CURRENT_LIST_DIR}/recode_materialized_entry.cpp"
)
target_compile_features(ReCodeMaterializedSources PRIVATE cxx_std_23)
target_compile_definitions(ReCodeMaterializedSources PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(ReCodeMaterializedSources PRIVATE /bigobj)
target_include_directories(ReCodeMaterializedSources PRIVATE "${RECODE_MATERIALIZED_ROOT}")
target_link_libraries(ReCodeMaterializedSources PRIVATE user32 ntdll)
set_property(TARGET ReCodeMaterializedSources PROPERTY CXX_SCAN_FOR_MODULES OFF)

# Function bodies share native aliases and the generated IAT adapter through one MSVC precompiled header.
# Standalone type/global header translation units skip it so dependencies cannot be satisfied accidentally by PCH.
set(RECODE_MATERIALIZED_FUNCTION_PCH "${CMAKE_CURRENT_BINARY_DIR}/materialized-function-pch.h")
file(WRITE "${RECODE_MATERIALIZED_FUNCTION_PCH}" "#pragma once\n")
foreach(common_header "types/primitives.h" "types/ghidra/_root/typedefs.h")
    if(EXISTS "${RECODE_MATERIALIZED_ROOT}/${common_header}")
        file(APPEND "${RECODE_MATERIALIZED_FUNCTION_PCH}" "#include \"${common_header}\"\n")
    endif()
endforeach()
target_precompile_headers(ReCodeMaterializedSources PRIVATE "${RECODE_MATERIALIZED_FUNCTION_PCH}")
set_source_files_properties(${RECODE_MATERIALIZED_TYPE_SOURCES} ${RECODE_MATERIALIZED_GLOBAL_SOURCES}
    "${CMAKE_CURRENT_LIST_DIR}/recode_materialized_entry.cpp" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
set_target_properties(ReCodeMaterializedSources PROPERTIES
    OUTPUT_NAME ReCodeMaterializedSources
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
    PDB_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)
foreach(configuration Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${configuration}" configuration_upper)
    set_target_properties(ReCodeMaterializedSources PROPERTIES
        "RUNTIME_OUTPUT_DIRECTORY_${configuration_upper}" "${CMAKE_SOURCE_DIR}/bin"
        "PDB_OUTPUT_DIRECTORY_${configuration_upper}" "${CMAKE_SOURCE_DIR}/bin"
    )
endforeach()
