# Purpose: Select and compile the generated program from its materialized-source manifest. The selector owns the
# boundary between recovered functions, type and library support, PE-section MASM, and intentionally omitted globals;
# it also compiles each selected header independently so missing declarations and include paths surface as diagnostics.
if(NOT RECODE_BUILD_READONLY_SOURCES_ONLY)
    message(FATAL_ERROR "Configure this target through build_materialized_sources.bat.")
endif()
if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "Read-only materialized source builds require Windows and the MSVC C++ toolchain.")
endif()

set(RECODE_MATERIALIZED_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(RECODE_MATERIALIZED_CONFIG "${CMAKE_SOURCE_DIR}/materialized_sources.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${RECODE_MATERIALIZED_CONFIG}")
set(RECODE_MATERIALIZED_MODE "all")
set(RECODE_MATERIALIZED_INCLUDE_ALL_HEADERS TRUE)
set(RECODE_MATERIALIZED_ENTRY_POINT "")
set(RECODE_MATERIALIZED_RULE_COUNT 0)

# A missing project config is a legacy-compatible request for a complete build; a present malformed config is an
# actionable error so a typo cannot silently compile a different source set than the user selected.
if(EXISTS "${RECODE_MATERIALIZED_CONFIG}")
    file(READ "${RECODE_MATERIALIZED_CONFIG}" RECODE_MATERIALIZED_CONFIG_JSON)
    string(JSON RECODE_MATERIALIZED_MODE ERROR_VARIABLE mode_error
        GET "${RECODE_MATERIALIZED_CONFIG_JSON}" mode)
    if(NOT mode_error STREQUAL "NOTFOUND")
        message(FATAL_ERROR "${RECODE_MATERIALIZED_CONFIG} must contain a string property named 'mode'.")
    endif()
    if(NOT RECODE_MATERIALIZED_MODE MATCHES "^(all|types|selected)$")
        message(FATAL_ERROR "Unsupported materialized source mode '${RECODE_MATERIALIZED_MODE}'; use all, types, or selected.")
    endif()

    string(JSON headers_type ERROR_VARIABLE headers_type_error
        TYPE "${RECODE_MATERIALIZED_CONFIG_JSON}" includeAllHeaders)
    if(NOT headers_type_error STREQUAL "NOTFOUND" OR NOT headers_type STREQUAL "BOOLEAN")
        message(FATAL_ERROR "${RECODE_MATERIALIZED_CONFIG} must contain a boolean property named 'includeAllHeaders'.")
    endif()
    string(JSON RECODE_MATERIALIZED_INCLUDE_ALL_HEADERS
        GET "${RECODE_MATERIALIZED_CONFIG_JSON}" includeAllHeaders)

    string(JSON entry_point_type ERROR_VARIABLE entry_point_type_error
        TYPE "${RECODE_MATERIALIZED_CONFIG_JSON}" entryPoint)
    if(entry_point_type_error STREQUAL "NOTFOUND")
        if(NOT entry_point_type STREQUAL "STRING")
            message(FATAL_ERROR "${RECODE_MATERIALIZED_CONFIG} entryPoint must be a string when provided.")
        endif()
        string(JSON RECODE_MATERIALIZED_ENTRY_POINT GET "${RECODE_MATERIALIZED_CONFIG_JSON}" entryPoint)
        if(NOT RECODE_MATERIALIZED_ENTRY_POINT STREQUAL "" AND
            NOT RECODE_MATERIALIZED_ENTRY_POINT MATCHES "^[A-Za-z_?$@][A-Za-z0-9_?$@.]*$")
            message(FATAL_ERROR
                "${RECODE_MATERIALIZED_CONFIG} entryPoint must be an unquoted MSVC linker symbol name.")
        endif()
    endif()

    string(JSON rules_type ERROR_VARIABLE rules_type_error
        TYPE "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules)
    if(NOT rules_type_error STREQUAL "NOTFOUND" OR NOT rules_type STREQUAL "ARRAY")
        message(FATAL_ERROR "${RECODE_MATERIALIZED_CONFIG} must contain an array property named 'pathRules'.")
    endif()
    string(JSON RECODE_MATERIALIZED_RULE_COUNT LENGTH "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules)
    if(RECODE_MATERIALIZED_RULE_COUNT GREATER 0)
        math(EXPR last_rule_index "${RECODE_MATERIALIZED_RULE_COUNT} - 1")
        foreach(rule_index RANGE 0 ${last_rule_index})
            string(JSON rule_path ERROR_VARIABLE rule_path_error
                GET "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} path)
            string(JSON rule_action ERROR_VARIABLE rule_action_error
                GET "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} action)
            if(NOT rule_path_error STREQUAL "NOTFOUND" OR NOT rule_action_error STREQUAL "NOTFOUND")
                message(FATAL_ERROR "Every pathRules entry must contain string properties 'path' and 'action'.")
            endif()
            if(NOT rule_action MATCHES "^(include|exclude)$")
                message(FATAL_ERROR "Unsupported materialized path action '${rule_action}'; use include or exclude.")
            endif()
            string(JSON rule_extensions_type ERROR_VARIABLE rule_extensions_error
                TYPE "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} extensions)
            if(rule_extensions_error STREQUAL "NOTFOUND")
                if(NOT rule_extensions_type STREQUAL "ARRAY")
                    message(FATAL_ERROR "A pathRules extensions property must be an array.")
                endif()
                string(JSON rule_extensions_count LENGTH "${RECODE_MATERIALIZED_CONFIG_JSON}"
                    pathRules ${rule_index} extensions)
                if(rule_extensions_count LESS 1 OR rule_extensions_count GREATER 4)
                    message(FATAL_ERROR "A pathRules extensions array must contain one to four supported extensions.")
                endif()
                math(EXPR last_extension_index "${rule_extensions_count} - 1")
                foreach(extension_index RANGE 0 ${last_extension_index})
                    string(JSON rule_extension ERROR_VARIABLE rule_extension_error
                        GET "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} extensions ${extension_index})
                    if(NOT rule_extension_error STREQUAL "NOTFOUND" OR
                        NOT rule_extension MATCHES "^\\.(h|cpp|asm|inc)$")
                        message(FATAL_ERROR "pathRules extensions support only .h, .cpp, .asm, and .inc.")
                    endif()
                endforeach()
            endif()
            file(TO_CMAKE_PATH "${rule_path}" normalized_rule_path)
            if(normalized_rule_path STREQUAL "" OR IS_ABSOLUTE "${normalized_rule_path}" OR
                normalized_rule_path MATCHES "^[A-Za-z]:" OR
                normalized_rule_path MATCHES "(^|/)\.\.?(/|$)" OR
                normalized_rule_path MATCHES "(^|/)build(/|$)")
                message(FATAL_ERROR "Materialized path rule '${rule_path}' must be a safe path relative to recode/.")
            endif()
        endforeach()
    endif()
else()
    message(STATUS "${RECODE_MATERIALIZED_CONFIG} is absent; using fallback mode 'all'.")
endif()

if(RECODE_MATERIALIZED_MODE STREQUAL "all")
    message(STATUS "Materialized source selection mode: all")
elseif(RECODE_MATERIALIZED_MODE STREQUAL "types")
    message(STATUS "Materialized source selection mode: types only (function bodies excluded)")
else()
    message(STATUS
        "Materialized source selection mode: selected (includeAllHeaders=${RECODE_MATERIALIZED_INCLUDE_ALL_HEADERS})")
endif()

function(recode_materialized_rule_action relative_path default_action output_action)
    # The most specific matching rule wins; later rules win only when they target the same path depth.
    set(best_depth -1)
    set(chosen_action "${default_action}")
    get_filename_component(candidate_extension "${relative_path}" EXT)
    if(RECODE_MATERIALIZED_RULE_COUNT GREATER 0)
        math(EXPR last_rule_index "${RECODE_MATERIALIZED_RULE_COUNT} - 1")
        foreach(rule_index RANGE 0 ${last_rule_index})
            string(JSON rule_path GET "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} path)
            string(JSON rule_action GET "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} action)
            string(JSON rule_extensions_type ERROR_VARIABLE rule_extensions_error
                TYPE "${RECODE_MATERIALIZED_CONFIG_JSON}" pathRules ${rule_index} extensions)
            if(rule_extensions_error STREQUAL "NOTFOUND")
                string(JSON rule_extensions_count LENGTH "${RECODE_MATERIALIZED_CONFIG_JSON}"
                    pathRules ${rule_index} extensions)
                set(extension_matches FALSE)
                math(EXPR last_extension_index "${rule_extensions_count} - 1")
                foreach(extension_index RANGE 0 ${last_extension_index})
                    string(JSON rule_extension GET "${RECODE_MATERIALIZED_CONFIG_JSON}"
                        pathRules ${rule_index} extensions ${extension_index})
                    if(rule_extension STREQUAL candidate_extension)
                        set(extension_matches TRUE)
                    endif()
                endforeach()
                if(NOT extension_matches)
                    continue()
                endif()
            endif()
            file(TO_CMAKE_PATH "${rule_path}" normalized_rule_path)
            string(LENGTH "${normalized_rule_path}" rule_length)
            string(LENGTH "${relative_path}" candidate_length)
            if(candidate_length LESS rule_length)
                continue()
            endif()
            string(SUBSTRING "${relative_path}" 0 ${rule_length} candidate_prefix)
            set(matches_rule FALSE)
            if(candidate_prefix STREQUAL normalized_rule_path)
                if(candidate_length EQUAL rule_length)
                    set(matches_rule TRUE)
                else()
                    string(SUBSTRING "${relative_path}" ${rule_length} 1 boundary)
                    if(boundary STREQUAL "/")
                        set(matches_rule TRUE)
                    endif()
                endif()
            endif()
            if(matches_rule)
                string(REPLACE "/" ";" rule_segments "${normalized_rule_path}")
                list(LENGTH rule_segments rule_depth)
                if(rule_depth GREATER_EQUAL best_depth)
                    set(best_depth ${rule_depth})
                    set(chosen_action "${rule_action}")
                endif()
            endif()
        endforeach()
    endif()
    set(${output_action} "${chosen_action}" PARENT_SCOPE)
endfunction()

function(recode_materialized_is_selected relative_path is_type_header output_selected)
    # The types mode is a hard boundary: path rules may filter types but cannot pull function or global files in.
    set(selected FALSE)
    if(relative_path MATCHES "\\.asm$")
        # MASM variants are opt-in. Selecting one suppresses its same-base C++ counterpart below.
        set(selected FALSE)
    elseif(RECODE_MATERIALIZED_MODE STREQUAL "all")
        set(selected TRUE)
    elseif(RECODE_MATERIALIZED_MODE STREQUAL "types")
        if(is_type_header)
            set(selected TRUE)
        endif()
    elseif(RECODE_MATERIALIZED_INCLUDE_ALL_HEADERS AND relative_path MATCHES "\\.h$")
        set(selected TRUE)
    endif()

    if(NOT RECODE_MATERIALIZED_MODE STREQUAL "types" OR is_type_header)
        recode_materialized_rule_action("${relative_path}" "${selected}" chosen_action)
        if(chosen_action STREQUAL "include")
            set(selected TRUE)
        elseif(chosen_action STREQUAL "exclude")
            set(selected FALSE)
        endif()
    endif()
    set(${output_selected} "${selected}" PARENT_SCOPE)
endfunction()

function(recode_materialized_make_header_translation_unit header category output_source)
    # Each selected header is compiled in an isolated TU so dependencies cannot be accidentally supplied by PCH.
    file(RELATIVE_PATH header_relative_path "${RECODE_MATERIALIZED_ROOT}" "${header}")
    file(TO_CMAKE_PATH "${header_relative_path}" header_relative_path)
    # Preserve the original header path in the include directive, while using a deterministic, unique, short
    # translation-unit filename. Mirroring deeply nested generated paths can push MSVC past its MAX_PATH boundary.
    string(SHA256 header_path_hash "${header_relative_path}")
    set(header_source
        "${CMAKE_CURRENT_BINARY_DIR}/materialized-${category}-headers/${header_path_hash}.cpp")
    get_filename_component(header_source_directory "${header_source}" DIRECTORY)
    file(MAKE_DIRECTORY "${header_source_directory}")
    file(WRITE "${header_source}"
        "// Generated standalone compile check for ${header_relative_path}.\n#include \"${header_relative_path}\"\n")
    set(${output_source} "${header_source}" PARENT_SCOPE)
endfunction()

function(recode_materialized_collect_masm_include_dependencies source output_dependencies)
    # Visual Studio's MASM task does not infer INCLUDE dependencies from source text. Walk literal includes
    # recursively so changes to any generated include rebuild the owning object on every supported generator.
    set(pending_sources "${source}")
    set(visited_sources "${source}")
    set(include_dependencies)

    while(pending_sources)
        list(POP_FRONT pending_sources including_source)
        if(NOT EXISTS "${including_source}")
            continue()
        endif()

        file(STRINGS "${including_source}" include_lines
            REGEX "^[ \t]*[Ii][Nn][Cc][Ll][Uu][Dd][Ee][ \t]+")
        get_filename_component(including_directory "${including_source}" DIRECTORY)
        foreach(include_line IN LISTS include_lines)
            string(REGEX REPLACE "^[ \t]*[Ii][Nn][Cc][Ll][Uu][Dd][Ee][ \t]+" "" include_argument "${include_line}")
            if(include_argument MATCHES "^\"([^\"]+)\"")
                set(include_path "${CMAKE_MATCH_1}")
            elseif(include_argument MATCHES "^([^ \t;]+)")
                set(include_path "${CMAKE_MATCH_1}")
            else()
                # Macro-based include names are left to MASM's own include search path.
                continue()
            endif()

            string(REPLACE "\\" "/" include_path "${include_path}")
            if(IS_ABSOLUTE "${include_path}")
                set(include_candidates "${include_path}")
            else()
                # Generated data-section sources commonly use a root-relative INCLUDE such as asm/foo.inc.
                set(include_candidates
                    "${including_directory}/${include_path}"
                    "${RECODE_MATERIALIZED_ROOT}/${include_path}")
            endif()

            foreach(include_candidate IN LISTS include_candidates)
                if(EXISTS "${include_candidate}" AND NOT IS_DIRECTORY "${include_candidate}")
                    get_filename_component(include_dependency "${include_candidate}" ABSOLUTE)
                    file(TO_CMAKE_PATH "${include_dependency}" include_dependency)
                    list(FIND visited_sources "${include_dependency}" visited_index)
                    if(visited_index EQUAL -1)
                        list(APPEND visited_sources "${include_dependency}")
                        list(APPEND pending_sources "${include_dependency}")
                        list(APPEND include_dependencies "${include_dependency}")
                    endif()
                    break()
                endif()
            endforeach()
        endforeach()
    endwhile()

    set(${output_dependencies} "${include_dependencies}" PARENT_SCOPE)
endfunction()

file(GLOB_RECURSE RECODE_MATERIALIZED_FUNCTION_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions/*.cpp"
    "${RECODE_MATERIALIZED_ROOT}/classes/*.cpp"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_TYPE_DEFINITION_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/types/*.cpp"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_LIBRARY_SOURCE_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/libs/*.cpp"
)
file(GLOB RECODE_MATERIALIZED_AGGREGATE_FUNCTION_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions.cpp"
)
list(APPEND RECODE_MATERIALIZED_FUNCTION_CANDIDATES ${RECODE_MATERIALIZED_AGGREGATE_FUNCTION_CANDIDATES})
file(GLOB_RECURSE RECODE_MATERIALIZED_FUNCTION_HEADER_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions/*.h"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_CLASS_HEADER_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/classes/*.h"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_TYPE_HEADER_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/types/*.h"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_LIBRARY_HEADER_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/libs/*.h"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_GLOBAL_HEADER_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/globals/*.h"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_GLOBAL_DEFINITION_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/globals/*.cpp"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_ASM_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/asm/*.asm"
    "${RECODE_MATERIALIZED_ROOT}/functions/*.asm"
    "${RECODE_MATERIALIZED_ROOT}/classes/*.asm"
    "${RECODE_MATERIALIZED_ROOT}/globals/*.asm"
    "${RECODE_MATERIALIZED_ROOT}/types/*.asm"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_ASM_INCLUDE_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/asm/*.inc"
)
file(GLOB_RECURSE RECODE_MATERIALIZED_MASM_INCLUDE_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/*.inc"
)
file(GLOB RECODE_MATERIALIZED_AGGREGATE_ASM_CANDIDATES CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
    "${RECODE_MATERIALIZED_ROOT}/functions.asm"
)
list(APPEND RECODE_MATERIALIZED_ASM_CANDIDATES ${RECODE_MATERIALIZED_AGGREGATE_ASM_CANDIDATES})

set(RECODE_MATERIALIZED_FUNCTION_SOURCES)
foreach(function_source IN LISTS RECODE_MATERIALIZED_FUNCTION_CANDIDATES)
    file(RELATIVE_PATH function_relative_path "${RECODE_MATERIALIZED_ROOT}" "${function_source}")
    file(TO_CMAKE_PATH "${function_relative_path}" function_relative_path)
    # Edit Function copies live below any namespace's functions/.../build tree and belong only to the Patch DLL target.
    if(NOT function_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${function_relative_path}" FALSE source_selected)
        if(source_selected)
            list(APPEND RECODE_MATERIALIZED_FUNCTION_SOURCES "${function_source}")
        endif()
    endif()
endforeach()

# MASM include files are selected manifest inputs and project-visible dependencies, never standalone compiler units.
set(RECODE_MATERIALIZED_ASM_INCLUDE_SOURCES)
foreach(asm_include IN LISTS RECODE_MATERIALIZED_ASM_INCLUDE_CANDIDATES)
    file(RELATIVE_PATH asm_include_relative_path "${RECODE_MATERIALIZED_ROOT}" "${asm_include}")
    file(TO_CMAKE_PATH "${asm_include_relative_path}" asm_include_relative_path)
    if(NOT asm_include_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${asm_include_relative_path}" FALSE asm_include_selected)
        if(asm_include_selected)
            set_source_files_properties("${asm_include}" PROPERTIES HEADER_FILE_ONLY TRUE)
            list(APPEND RECODE_MATERIALIZED_ASM_INCLUDE_SOURCES "${asm_include}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES)
foreach(type_definition IN LISTS RECODE_MATERIALIZED_TYPE_DEFINITION_CANDIDATES)
    file(RELATIVE_PATH type_definition_relative_path "${RECODE_MATERIALIZED_ROOT}" "${type_definition}")
    file(TO_CMAKE_PATH "${type_definition_relative_path}" type_definition_relative_path)
    # Type implementations are part of the recovered program in all mode, while types-only mode remains declaration-only.
    recode_materialized_is_selected("${type_definition_relative_path}" FALSE type_definition_selected)
    if(type_definition_selected)
        list(APPEND RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES "${type_definition}")
    endif()
endforeach()

set(RECODE_MATERIALIZED_LIBRARY_SOURCES)
foreach(library_source IN LISTS RECODE_MATERIALIZED_LIBRARY_SOURCE_CANDIDATES)
    file(RELATIVE_PATH library_relative_path "${RECODE_MATERIALIZED_ROOT}" "${library_source}")
    file(TO_CMAKE_PATH "${library_relative_path}" library_relative_path)
    # Project-local support implementations must link with recovered functions and their declarations.
    recode_materialized_is_selected("${library_relative_path}" FALSE library_source_selected)
    if(library_source_selected)
        list(APPEND RECODE_MATERIALIZED_LIBRARY_SOURCES "${library_source}")
    endif()
endforeach()

set(RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES)
foreach(global_definition_source IN LISTS RECODE_MATERIALIZED_GLOBAL_DEFINITION_CANDIDATES)
    file(RELATIVE_PATH global_definition_relative_path "${RECODE_MATERIALIZED_ROOT}" "${global_definition_source}")
    file(TO_CMAKE_PATH "${global_definition_relative_path}" global_definition_relative_path)
    if(NOT global_definition_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${global_definition_relative_path}" FALSE source_selected)
        if(source_selected)
            list(APPEND RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES "${global_definition_source}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_ASM_SOURCES)
foreach(asm_source IN LISTS RECODE_MATERIALIZED_ASM_CANDIDATES)
    file(RELATIVE_PATH asm_relative_path "${RECODE_MATERIALIZED_ROOT}" "${asm_source}")
    file(TO_CMAKE_PATH "${asm_relative_path}" asm_relative_path)
    if(NOT asm_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${asm_relative_path}" FALSE asm_selected)
        if(asm_selected)
            list(APPEND RECODE_MATERIALIZED_ASM_SOURCES "${asm_source}")
            # The Visual Studio MASM task does not create intermediate directories for ObjectFileName paths.
            # CMake normally mirrors the source tree below $(IntDir), which makes every nested MASM source fail
            # with A1000 when its output directory has not already been created. Keep assembly objects flat and
            # deterministic; a full SHA-256 avoids collisions when many functions share the same filename.
            string(SHA256 asm_object_hash "${asm_relative_path}")
            recode_materialized_collect_masm_include_dependencies(
                "${asm_source}" asm_include_dependencies)
            # Reconfigure when a source changes its INCLUDE graph, and when an included file changes its own
            # nested INCLUDE graph. Visual Studio consumes AdditionalDependencies for MASM; OBJECT_DEPENDS also
            # carries the same edges to Ninja and Makefile generators.
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                "${asm_source}" ${asm_include_dependencies})
            set(asm_vs_settings "ObjectFileName=$(IntDir)materialized-${asm_object_hash}.obj")
            if(asm_include_dependencies)
                string(JOIN "\\;" asm_include_dependency_list ${asm_include_dependencies})
                list(APPEND asm_vs_settings "AdditionalDependencies=${asm_include_dependency_list}")
                set_source_files_properties("${asm_source}" PROPERTIES
                    OBJECT_DEPENDS "${asm_include_dependencies}"
                    VS_SETTINGS "${asm_vs_settings}")
            else()
                set_source_files_properties("${asm_source}" PROPERTIES
                    VS_SETTINGS "${asm_vs_settings}")
            endif()
            string(REGEX REPLACE "\\.asm$" ".cpp" cpp_relative_path "${asm_relative_path}")
            set(cpp_sibling "${RECODE_MATERIALIZED_ROOT}/${cpp_relative_path}")
            # Generated function MASM companions replace their same-base function implementations. Global MASM
            # companions do not define storage; their same-base C++ files still own the generated global definitions.
            list(REMOVE_ITEM RECODE_MATERIALIZED_FUNCTION_SOURCES "${cpp_sibling}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES)
foreach(function_header IN LISTS RECODE_MATERIALIZED_FUNCTION_HEADER_CANDIDATES
    RECODE_MATERIALIZED_CLASS_HEADER_CANDIDATES)
    file(RELATIVE_PATH function_header_relative_path "${RECODE_MATERIALIZED_ROOT}" "${function_header}")
    file(TO_CMAKE_PATH "${function_header_relative_path}" function_header_relative_path)
    # Editable-function build copies are Patch SDK inputs, not canonical read-only headers.
    if(NOT function_header_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${function_header_relative_path}" FALSE header_selected)
        if(header_selected)
            recode_materialized_make_header_translation_unit(
                "${function_header}" "function" function_header_source)
            list(APPEND RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES "${function_header_source}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_TYPE_SOURCES)
foreach(type_header IN LISTS RECODE_MATERIALIZED_TYPE_HEADER_CANDIDATES)
    file(RELATIVE_PATH type_relative_path "${RECODE_MATERIALIZED_ROOT}" "${type_header}")
    file(TO_CMAKE_PATH "${type_relative_path}" type_relative_path)
    if(NOT type_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${type_relative_path}" TRUE header_selected)
        if(header_selected)
            recode_materialized_make_header_translation_unit(
                "${type_header}" "type" type_source)
            list(APPEND RECODE_MATERIALIZED_TYPE_SOURCES "${type_source}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_LIBRARY_HEADER_SOURCES)
foreach(library_header IN LISTS RECODE_MATERIALIZED_LIBRARY_HEADER_CANDIDATES)
    file(RELATIVE_PATH library_relative_path "${RECODE_MATERIALIZED_ROOT}" "${library_header}")
    file(TO_CMAKE_PATH "${library_relative_path}" library_relative_path)
    if(NOT library_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${library_relative_path}" FALSE header_selected)
        if(header_selected)
            recode_materialized_make_header_translation_unit(
                "${library_header}" "library" library_header_source)
            list(APPEND RECODE_MATERIALIZED_LIBRARY_HEADER_SOURCES "${library_header_source}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES)
foreach(global_header IN LISTS RECODE_MATERIALIZED_GLOBAL_HEADER_CANDIDATES)
    file(RELATIVE_PATH global_relative_path "${RECODE_MATERIALIZED_ROOT}" "${global_header}")
    file(TO_CMAKE_PATH "${global_relative_path}" global_relative_path)
    if(NOT global_relative_path MATCHES "(^|/)build/")
        recode_materialized_is_selected("${global_relative_path}" FALSE header_selected)
        if(header_selected)
            recode_materialized_make_header_translation_unit(
                "${global_header}" "global" global_header_source)
            list(APPEND RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES "${global_header_source}")
        endif()
    endif()
endforeach()

set(RECODE_MATERIALIZED_HEADER_SOURCES
    ${RECODE_MATERIALIZED_FUNCTION_HEADER_SOURCES}
    ${RECODE_MATERIALIZED_TYPE_SOURCES}
    ${RECODE_MATERIALIZED_LIBRARY_HEADER_SOURCES}
    ${RECODE_MATERIALIZED_GLOBAL_HEADER_SOURCES}
)
set(RECODE_MATERIALIZED_FILE_COUNT 0)
foreach(selected_sources
    RECODE_MATERIALIZED_FUNCTION_SOURCES
    RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES
    RECODE_MATERIALIZED_LIBRARY_SOURCES
    RECODE_MATERIALIZED_HEADER_SOURCES
    RECODE_MATERIALIZED_ASM_SOURCES
    RECODE_MATERIALIZED_ASM_INCLUDE_SOURCES
)
    list(LENGTH ${selected_sources} selected_source_count)
    math(EXPR RECODE_MATERIALIZED_FILE_COUNT
        "${RECODE_MATERIALIZED_FILE_COUNT} + ${selected_source_count}")
endforeach()
if(RECODE_MATERIALIZED_FILE_COUNT EQUAL 0)
    message(FATAL_ERROR "The configured materialized-source selection contains no read-only .h, .cpp, .asm, or .inc files.")
endif()

message(STATUS
    "Selected ${RECODE_MATERIALIZED_FILE_COUNT} read-only .h/.cpp/.asm/.inc files for ${RECODE_MATERIALIZED_MODE} mode.")

set(RECODE_MATERIALIZED_HAS_CXX_SOURCES FALSE)
if(RECODE_MATERIALIZED_FUNCTION_SOURCES OR RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES OR
    RECODE_MATERIALIZED_LIBRARY_SOURCES OR RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES OR
    RECODE_MATERIALIZED_HEADER_SOURCES)
    set(RECODE_MATERIALIZED_HAS_CXX_SOURCES TRUE)
endif()
set(RECODE_MATERIALIZED_ASM_ONLY FALSE)
set(RECODE_MATERIALIZED_ENTRY_SOURCE "${CMAKE_CURRENT_LIST_DIR}/recode_materialized_entry.cpp")
if(RECODE_MATERIALIZED_ASM_SOURCES AND NOT RECODE_MATERIALIZED_HAS_CXX_SOURCES)
    # An ASM-only selection still needs the same missing-main fallback as the mixed C++ target. The build script
    # stages it under recode/asm so the manifest selects it with the other permitted assembly sources.
    set(RECODE_MATERIALIZED_ASM_ONLY TRUE)
    set(RECODE_MATERIALIZED_ENTRY_SOURCE "${RECODE_MATERIALIZED_ROOT}/asm/recode_materialized_entry.asm")
    if(NOT EXISTS "${RECODE_MATERIALIZED_ENTRY_SOURCE}")
        message(FATAL_ERROR "The MASM-only manifest build requires the staged recode/asm/recode_materialized_entry.asm fallback.")
    endif()
    if(NOT "${RECODE_MATERIALIZED_ENTRY_SOURCE}" IN_LIST RECODE_MATERIALIZED_ASM_SOURCES)
        message(FATAL_ERROR "The MASM-only manifest must select recode/asm/recode_materialized_entry.asm; no implicit ASM sources are added.")
    endif()
    message(STATUS "Materialized source selection is MASM-only; the executable will compile no .h or .cpp files.")
endif()
set(RECODE_MATERIALIZED_EXTRA_ENTRY_SOURCES "${RECODE_MATERIALIZED_ENTRY_SOURCE}")
if(RECODE_MATERIALIZED_ASM_ONLY)
    # The MASM fallback is already present in the manifest-selected ASM source list.
    set(RECODE_MATERIALIZED_EXTRA_ENTRY_SOURCES "")
elseif("${RECODE_MATERIALIZED_ROOT}/asm/recode_materialized_entry.asm" IN_LIST RECODE_MATERIALIZED_ASM_SOURCES)
    # A mixed C++/MASM manifest may deliberately select every assembly candidate. When it includes the MASM
    # placeholder, use that fallback entry and do not inject a second C++ placeholder main.
    set(RECODE_MATERIALIZED_EXTRA_ENTRY_SOURCES "")
    message(STATUS "The selected MASM fallback entry supplies the placeholder main for the mixed target.")
endif()

# Header checks are optional and absent in MASM-only mode. Avoid creating an empty object library when the manifest
# selects only implementations.
if(RECODE_MATERIALIZED_HEADER_SOURCES)
    add_library(ReCodeMaterializedHeaders OBJECT
        ${RECODE_MATERIALIZED_HEADER_SOURCES}
    )
    set_target_properties(ReCodeMaterializedHeaders PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_compile_features(ReCodeMaterializedHeaders PRIVATE cxx_std_23)
    target_compile_definitions(ReCodeMaterializedHeaders PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(ReCodeMaterializedHeaders PRIVATE /bigobj)
    target_include_directories(ReCodeMaterializedHeaders PRIVATE "${RECODE_MATERIALIZED_ROOT}")
    set_property(TARGET ReCodeMaterializedHeaders PROPERTY CXX_SCAN_FOR_MODULES OFF)
endif()

# Global headers contain declarations; their generated definition translation units are compiled and linked once.
if(RECODE_MATERIALIZED_ASM_SOURCES)
    enable_language(ASM_MASM)
endif()

add_executable(ReCodeMaterializedSources
    ${RECODE_MATERIALIZED_FUNCTION_SOURCES}
    ${RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES}
    ${RECODE_MATERIALIZED_LIBRARY_SOURCES}
    ${RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES}
    ${RECODE_MATERIALIZED_ASM_SOURCES}
    ${RECODE_MATERIALIZED_ASM_INCLUDE_SOURCES}
    ${RECODE_MATERIALIZED_HEADER_SOURCES}
    ${RECODE_MATERIALIZED_EXTRA_ENTRY_SOURCES}
)
set_property(TARGET ReCodeMaterializedSources PROPERTY LINKER_LANGUAGE CXX)

# Build one MSVC import library for every project-generated DLL definition file and link those libraries into the
# recovered executable. DEF files live beside their corresponding generated DLL headers under recode/libs/.
file(GLOB_RECURSE RECODE_MATERIALIZED_DEF_FILES CONFIGURE_DEPENDS
    "${RECODE_MATERIALIZED_ROOT}/libs/*.def")
set(RECODE_MATERIALIZED_IMPORT_LIBRARIES)
set(RECODE_MATERIALIZED_IMPORT_LIBRARY_OUTPUTS)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(RECODE_MATERIALIZED_DEF_MACHINE X64)
else()
    set(RECODE_MATERIALIZED_DEF_MACHINE X86)
endif()
foreach(def_file IN LISTS RECODE_MATERIALIZED_DEF_FILES)
    get_filename_component(def_stem "${def_file}" NAME_WE)
    set(import_library "${CMAKE_CURRENT_BINARY_DIR}/generated_import_libraries/${def_stem}.lib")
    add_custom_command(
        OUTPUT "${import_library}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/generated_import_libraries"
        COMMAND "${CMAKE_AR}" /nologo "/def:${def_file}" "/machine:${RECODE_MATERIALIZED_DEF_MACHINE}"
                "/out:${import_library}"
        DEPENDS "${def_file}"
        COMMENT "Generating import library for ${def_stem}.dll"
        VERBATIM
    )
    list(APPEND RECODE_MATERIALIZED_IMPORT_LIBRARIES "${import_library}")
    list(APPEND RECODE_MATERIALIZED_IMPORT_LIBRARY_OUTPUTS "${import_library}")
endforeach()
if(RECODE_MATERIALIZED_IMPORT_LIBRARY_OUTPUTS)
    add_custom_target(ReCodeMaterializedImportLibraries DEPENDS ${RECODE_MATERIALIZED_IMPORT_LIBRARY_OUTPUTS})
    add_dependencies(ReCodeMaterializedSources ReCodeMaterializedImportLibraries)
    target_link_libraries(ReCodeMaterializedSources PRIVATE ${RECODE_MATERIALIZED_IMPORT_LIBRARIES})
endif()

set(RECODE_RUNNABLE_ENTRY_SOURCE "" CACHE FILEPATH
    "Explicit translation unit providing main for the strict recovered-source target")
if(RECODE_RUNNABLE_ENTRY_SOURCE)
    if(NOT EXISTS "${RECODE_RUNNABLE_ENTRY_SOURCE}" OR IS_DIRECTORY "${RECODE_RUNNABLE_ENTRY_SOURCE}")
        message(FATAL_ERROR "RECODE_RUNNABLE_ENTRY_SOURCE must name an existing source file providing main.")
    endif()
    add_executable(ReCodeRunnableSources EXCLUDE_FROM_ALL
        ${RECODE_MATERIALIZED_FUNCTION_SOURCES}
        ${RECODE_MATERIALIZED_TYPE_DEFINITION_SOURCES}
        ${RECODE_MATERIALIZED_LIBRARY_SOURCES}
        ${RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES}
        ${RECODE_MATERIALIZED_ASM_SOURCES}
        ${RECODE_MATERIALIZED_HEADER_SOURCES}
        "${RECODE_RUNNABLE_ENTRY_SOURCE}")
    target_compile_features(ReCodeRunnableSources PRIVATE cxx_std_23)
    target_compile_definitions(ReCodeRunnableSources PRIVATE
        UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN RECODE_STRICT_MATERIALIZED_EXECUTION)
    target_compile_options(ReCodeRunnableSources PRIVATE /bigobj /we4359 /we4700 /we4715)
    target_include_directories(ReCodeRunnableSources PRIVATE "${RECODE_MATERIALIZED_ROOT}")
    target_link_libraries(ReCodeRunnableSources PRIVATE user32 ntdll)
    set_target_properties(ReCodeRunnableSources PROPERTIES
        CXX_SCAN_FOR_MODULES OFF
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
endif()
if(RECODE_MATERIALIZED_HAS_CXX_SOURCES)
    target_compile_features(ReCodeMaterializedSources PRIVATE cxx_std_23)
    target_compile_definitions(ReCodeMaterializedSources PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(ReCodeMaterializedSources PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/bigobj>)
endif()
# Generated MASM uses source-root-relative INCLUDE directives (for example, asm\rdata_part_2.inc).
# Keep the materialized root on the target include path even when the manifest selects no C++ sources.
target_include_directories(ReCodeMaterializedSources PRIVATE "${RECODE_MATERIALIZED_ROOT}")
target_link_libraries(ReCodeMaterializedSources PRIVATE user32 ntdll)
# Recovered functions can include implementations of CRT entry points from the original binary. A static CRT
# would pull its own objects with the same strong symbols into this validation executable; use the DLL runtime for
# this target so generated definitions remain linkable while every selected translation unit is still checked.
# Some CRT imports still share a strong symbol with the recovered implementation, so permit those duplicates in this
# non-executed compile-validation image; normal source and header diagnostics remain errors.
set_property(TARGET ReCodeMaterializedSources PROPERTY MSVC_RUNTIME_LIBRARY
    "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
if(RECODE_MATERIALIZED_ASM_ONLY)
    # MASM objects do not carry the CRT default-library directive that a C++ object normally contributes. Select the
    # target's dynamic CRT explicitly so its normal startup reaches a recovered main or the fallback shim. Duplicate
    # definitions remain hard link errors in this mode; forcing an image would conceal real symbol conflicts.
    target_link_options(ReCodeMaterializedSources PRIVATE
        "$<$<CONFIG:Debug>:/DEFAULTLIB:MSVCRTD>"
        "$<$<NOT:$<CONFIG:Debug>>:/DEFAULTLIB:MSVCRT>")
else()
    # Mixed read-only source builds may define CRT identities already provided by the selected dynamic runtime.
    target_link_options(ReCodeMaterializedSources PRIVATE /FORCE:MULTIPLE)
endif()
if(NOT RECODE_MATERIALIZED_ENTRY_POINT STREQUAL "")
    target_link_options(ReCodeMaterializedSources PRIVATE "/ENTRY:${RECODE_MATERIALIZED_ENTRY_POINT}")
    message(STATUS "Materialized executable entry point: ${RECODE_MATERIALIZED_ENTRY_POINT}")
endif()
set_property(TARGET ReCodeMaterializedSources PROPERTY CXX_SCAN_FOR_MODULES OFF)

# Recovered function TUs share native aliases and the generated IAT adapter through one MSVC precompiled header.
set(RECODE_MATERIALIZED_FUNCTION_PCH "${CMAKE_CURRENT_BINARY_DIR}/materialized-function-pch.h")
file(WRITE "${RECODE_MATERIALIZED_FUNCTION_PCH}" "#pragma once\n")
foreach(common_header "types/builtins.h" "types/ghidra/_root/typedefs.h")
    if(EXISTS "${RECODE_MATERIALIZED_ROOT}/${common_header}")
        file(APPEND "${RECODE_MATERIALIZED_FUNCTION_PCH}" "#include \"${common_header}\"\n")
    endif()
endforeach()
if(RECODE_MATERIALIZED_HAS_CXX_SOURCES)
    target_precompile_headers(ReCodeMaterializedSources PRIVATE "${RECODE_MATERIALIZED_FUNCTION_PCH}")
endif()
if(RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES)
    set_source_files_properties(${RECODE_MATERIALIZED_GLOBAL_DEFINITION_SOURCES}
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()
set_source_files_properties(${RECODE_MATERIALIZED_HEADER_SOURCES}
    "${CMAKE_CURRENT_LIST_DIR}/recode_materialized_entry.cpp" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
if(RECODE_MATERIALIZED_ASM_SOURCES)
    set_source_files_properties(${RECODE_MATERIALIZED_ASM_SOURCES} PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()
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
