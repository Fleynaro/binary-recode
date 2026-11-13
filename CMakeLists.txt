cmake_minimum_required(VERSION 3.28)

project(ReCode VERSION 0.1.0 LANGUAGES CXX)

# Keep the ignored developer-local logging settings beside the backend executable, where startup resolves them.
if(EXISTS "${CMAKE_SOURCE_DIR}/.env")
    configure_file("${CMAKE_SOURCE_DIR}/.env" "${CMAKE_BINARY_DIR}/.env" COPYONLY)
elseif(EXISTS "${CMAKE_BINARY_DIR}/.env")
    file(REMOVE "${CMAKE_BINARY_DIR}/.env")
endif()

# Resolve only this boolean build setting from the process environment or root .env.
# Reading one named key avoids evaluating unrelated local credentials or shell expressions.
set(_recode_disable_pdb_raw "")
set(_recode_disable_pdb_source "default")
if(DEFINED ENV{RECODE_DISABLE_PDB})
    set(_recode_disable_pdb_raw "$ENV{RECODE_DISABLE_PDB}")
    set(_recode_disable_pdb_source "process environment")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/.env")
    file(STRINGS "${CMAKE_SOURCE_DIR}/.env" _recode_disable_pdb_entries
        REGEX "^[ \t]*(export[ \t]+)?RECODE_DISABLE_PDB[ \t]*="
    )
    list(LENGTH _recode_disable_pdb_entries _recode_disable_pdb_entry_count)
    if(_recode_disable_pdb_entry_count GREATER 1)
        message(FATAL_ERROR "Root .env contains multiple RECODE_DISABLE_PDB assignments; keep exactly one.")
    elseif(_recode_disable_pdb_entry_count EQUAL 1)
        list(GET _recode_disable_pdb_entries 0 _recode_disable_pdb_entry)
        string(REGEX REPLACE "^[ \t]*(export[ \t]+)?RECODE_DISABLE_PDB[ \t]*=[ \t]*" ""
            _recode_disable_pdb_raw "${_recode_disable_pdb_entry}"
        )
        string(REGEX REPLACE "[ \t]+#.*$" "" _recode_disable_pdb_raw "${_recode_disable_pdb_raw}")
        string(STRIP "${_recode_disable_pdb_raw}" _recode_disable_pdb_raw)
        set(_recode_disable_pdb_source "root .env")
    endif()
endif()
if(_recode_disable_pdb_source STREQUAL "default")
    set(_recode_disable_pdb_raw "0")
endif()
if(_recode_disable_pdb_raw MATCHES "^\"(.*)\"$")
    set(_recode_disable_pdb_raw "${CMAKE_MATCH_1}")
elseif(_recode_disable_pdb_raw MATCHES "^'(.*)'$")
    set(_recode_disable_pdb_raw "${CMAKE_MATCH_1}")
endif()
string(TOLOWER "${_recode_disable_pdb_raw}" _recode_disable_pdb_normalized)
if(_recode_disable_pdb_normalized MATCHES "^(1|true|yes|on)$")
    set(_recode_disable_pdb_value ON)
elseif(_recode_disable_pdb_normalized MATCHES "^(0|false|no|off)$")
    set(_recode_disable_pdb_value OFF)
else()
    message(FATAL_ERROR
        "RECODE_DISABLE_PDB from ${_recode_disable_pdb_source} must be one of "
        "1/true/yes/on or 0/false/no/off."
    )
endif()
set(RECODE_DISABLE_PDB "${_recode_disable_pdb_value}" CACHE BOOL
    "Disable MSVC compiler and linker PDB generation" FORCE
)

# PDB-free builds avoid compiler symbol databases and strip CMake's default linker debug switches.
# This leaves optimized RelWithDebInfo code enabled while removing the large sidecar files.
if(MSVC AND RECODE_DISABLE_PDB)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "")
    set(_recode_linker_flag_variables)
    foreach(_recode_linker_kind IN ITEMS EXE SHARED MODULE)
        list(APPEND _recode_linker_flag_variables "CMAKE_${_recode_linker_kind}_LINKER_FLAGS")
        foreach(_recode_configuration IN ITEMS DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
            list(APPEND _recode_linker_flag_variables
                "CMAKE_${_recode_linker_kind}_LINKER_FLAGS_${_recode_configuration}"
            )
        endforeach()
    endforeach()
    foreach(_recode_linker_flag_variable IN LISTS _recode_linker_flag_variables)
        if(DEFINED ${_recode_linker_flag_variable})
            string(REGEX REPLACE "(^|[ \t])/[Dd][Ee][Bb][Uu][Gg](:[^ \t]*)?" ""
                _recode_linker_flags "${${_recode_linker_flag_variable}}"
            )
            string(STRIP "${_recode_linker_flags}" _recode_linker_flags)
            set(${_recode_linker_flag_variable} "${_recode_linker_flags}")
        endif()
    endforeach()
    message(STATUS "MSVC PDB generation disabled by RECODE_DISABLE_PDB (${_recode_disable_pdb_source})")
endif()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

option(RECODE_ENABLE_STRESS_TESTS
    "Include opt-in scale and stress GoogleTests in registered backend test runs"
    OFF
)

function(recode_add_gtest_test test_name target_name)
    set(one_value_arguments WORKING_DIRECTORY)
    set(multi_value_arguments STRESS_EXCLUSIONS)
    cmake_parse_arguments(RECODE_GTEST "" "${one_value_arguments}" "${multi_value_arguments}" ${ARGN})
    if(NOT TARGET "${target_name}")
        message(FATAL_ERROR "recode_add_gtest_test received unknown target '${target_name}'.")
    endif()
    list(JOIN RECODE_GTEST_STRESS_EXCLUSIONS ":" _stress_exclusion_filter)

    add_test(NAME "${test_name}"
        COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_GTEST_EXECUTABLE=$<TARGET_FILE:${target_name}>"
            "-DRECODE_GTEST_ENABLE_STRESS_TESTS=${RECODE_ENABLE_STRESS_TESTS}"
            "-DRECODE_GTEST_STRESS_EXCLUSIONS=${_stress_exclusion_filter}"
            -P "${CMAKE_SOURCE_DIR}/scripts/run_gtest_with_optional_stress.cmake"
    )
    if(RECODE_GTEST_WORKING_DIRECTORY)
        set_tests_properties("${test_name}" PROPERTIES WORKING_DIRECTORY "${RECODE_GTEST_WORKING_DIRECTORY}")
    endif()
endfunction()

set(RECODE_TEST_SNAPSHOT_MODE "VERIFY" CACHE STRING
    "Test Markdown snapshot behavior: VERIFY creates missing baselines and compares existing ones; REWRITE replaces baselines"
)
set_property(CACHE RECODE_TEST_SNAPSHOT_MODE PROPERTY STRINGS VERIFY REWRITE)
string(TOUPPER "${RECODE_TEST_SNAPSHOT_MODE}" RECODE_TEST_SNAPSHOT_MODE_NORMALIZED)
if(NOT RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "VERIFY" AND
   NOT RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "REWRITE")
    message(FATAL_ERROR "RECODE_TEST_SNAPSHOT_MODE must be VERIFY or REWRITE; got '${RECODE_TEST_SNAPSHOT_MODE}'.")
endif()

option(RECODE_ENABLE_VTUNE_PROFILING
    "Enable Intel VTune Profiler support for the selected CTest suite"
    OFF
)
set(RECODE_VTUNE_PROFILE_MODE "all" CACHE STRING
    "Build mode label used to name Intel VTune result files"
)
set(RECODE_VTUNE_TEST_FILTER "" CACHE STRING
    "Optional CTest regular expression used by Intel VTune profiling"
)
set(RECODE_VTUNE_GTEST_FILTER "" CACHE STRING
    "Optional GoogleTest case filter used by Intel VTune profiling"
)
set(RECODE_VTUNE_TEST_ENV "" CACHE STRING
    "Optional environment assignment passed to the profiled CTest run"
)
mark_as_advanced(RECODE_VTUNE_PROFILE_MODE RECODE_VTUNE_TEST_FILTER RECODE_VTUNE_GTEST_FILTER RECODE_VTUNE_TEST_ENV)

if(RECODE_ENABLE_VTUNE_PROFILING)
    find_program(RECODE_VTUNE_EXECUTABLE
        NAMES vtune.exe vtune
        HINTS ENV PATH
        NO_DEFAULT_PATH
        DOC "Path to the Intel VTune Profiler command-line executable"
    )

    if(NOT RECODE_VTUNE_EXECUTABLE)
        find_program(RECODE_VTUNE_EXECUTABLE
            NAMES vtune.exe vtune
            HINTS "C:/Program Files (x86)/Intel/oneAPI/vtune/latest/bin64"
            NO_DEFAULT_PATH
            DOC "Path to the Intel VTune Profiler command-line executable"
        )
    endif()

    if(NOT RECODE_VTUNE_EXECUTABLE OR NOT EXISTS "${RECODE_VTUNE_EXECUTABLE}")
        message(FATAL_ERROR
            "Intel VTune Profiler was requested but vtune.exe was not found. "
            "Add its bin64 directory to PATH or install it under "
            "C:/Program Files (x86)/Intel/oneAPI/vtune/latest/bin64."
        )
    endif()

    message(STATUS "Intel VTune Profiler: ${RECODE_VTUNE_EXECUTABLE}")
endif()

add_subdirectory(core)
if(BUILD_TESTING)
    set(RECODE_TEST_SNAPSHOT_MODE "VERIFY" CACHE STRING
        "Markdown golden snapshot mode: VERIFY compares reports, REWRITE deliberately replaces baselines")
    set_property(CACHE RECODE_TEST_SNAPSHOT_MODE PROPERTY STRINGS VERIFY REWRITE)
    string(TOUPPER "${RECODE_TEST_SNAPSHOT_MODE}" RECODE_TEST_SNAPSHOT_MODE_NORMALIZED)
    if(NOT RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "VERIFY" AND
       NOT RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "REWRITE")
        message(FATAL_ERROR "RECODE_TEST_SNAPSHOT_MODE must be VERIFY or REWRITE; got '${RECODE_TEST_SNAPSHOT_MODE}'.")
    endif()

    # A single test-only module owns report writing and golden comparison semantics across test targets.
    add_library(recode_test_report_snapshots STATIC)
    add_library(ReCode::TestReportSnapshots ALIAS recode_test_report_snapshots)
    target_sources(recode_test_report_snapshots PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES FILES tests/report_snapshots.cppm
    )
    target_link_libraries(recode_test_report_snapshots PUBLIC ReCode::Std)
    target_compile_features(recode_test_report_snapshots PUBLIC cxx_std_23)
    if(RECODE_TEST_SNAPSHOT_MODE_NORMALIZED STREQUAL "REWRITE")
        target_compile_definitions(recode_test_report_snapshots PRIVATE RECODE_TEST_SNAPSHOT_MODE_REWRITE=1)
    else()
        target_compile_definitions(recode_test_report_snapshots PRIVATE RECODE_TEST_SNAPSHOT_MODE_REWRITE=0)
    endif()
endif()
if(WIN32)
    # Build the user SDK as an independent Windows target; backend targets do not link it.
    add_subdirectory(sdk/patch)
endif()
# Shared telemetry and structured logging serve runtime, services, and debugger consumers.
add_subdirectory(observability/cpp)
add_subdirectory(runtime)
add_subdirectory(services)
add_subdirectory(runtime/project)
# The architecture integration target exercises the production RPC facade, so define RuntimeRpc before that target.
add_subdirectory(runtime/rpc)
add_subdirectory(tests)
add_subdirectory(bindings)

add_executable(recode_app src/main.cpp)
target_link_libraries(recode_app PRIVATE
    hello_service
    ReCode::DecompilerFrontend
    ReCode::Analyzer
)

if(BUILD_TESTING)
    # Supply EOF to the long-running stdio server so its normal shutdown path can be tested.
    set(RECODE_APP_SMOKE_STDIN "${CMAKE_CURRENT_BINARY_DIR}/recode_app_smoke_stdin.txt")
    file(WRITE "${RECODE_APP_SMOKE_STDIN}" "")
    add_test(NAME recode_app_smoke
        COMMAND "${CMAKE_COMMAND}"
            "-DRECODE_APP=$<TARGET_FILE:recode_app>"
            "-DRECODE_APP_SMOKE_STDIN=${RECODE_APP_SMOKE_STDIN}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/recode_app_smoke.cmake"
    )
    set_tests_properties(recode_app_smoke PROPERTIES TIMEOUT 15)

    # Includes every registered GoogleTest executable in the documented all-target test workflow.
    function(recode_collect_test_targets directory output_variable)
        get_property(local_targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
        set(collected_targets)
        foreach(target IN LISTS local_targets)
            get_target_property(target_type "${target}" TYPE)
            if(target_type STREQUAL "EXECUTABLE" AND target MATCHES "_tests$")
                list(APPEND collected_targets "${target}")
            endif()
        endforeach()
        get_property(subdirectories DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
        foreach(subdirectory IN LISTS subdirectories)
            recode_collect_test_targets("${subdirectory}" child_targets)
            list(APPEND collected_targets ${child_targets})
        endforeach()
        set(${output_variable} "${collected_targets}" PARENT_SCOPE)
    endfunction()

    recode_collect_test_targets("${CMAKE_CURRENT_SOURCE_DIR}" RECODE_TEST_EXECUTABLES)
    list(APPEND RECODE_TEST_EXECUTABLES decompiler_cli)
    list(REMOVE_DUPLICATES RECODE_TEST_EXECUTABLES)
    add_custom_target(recode_all_test_executables DEPENDS ${RECODE_TEST_EXECUTABLES})

    if(RECODE_ENABLE_VTUNE_PROFILING)
        add_custom_target(recode_profile_tests
            COMMAND "${CMAKE_COMMAND}"
                "-DRECODE_VTUNE_EXECUTABLE=${RECODE_VTUNE_EXECUTABLE}"
                "-DRECODE_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
                "-DRECODE_VTUNE_BUILD_DIR=${CMAKE_BINARY_DIR}"
                "-DRECODE_VTUNE_PROFILE_MODE=${RECODE_VTUNE_PROFILE_MODE}"
                "-DRECODE_VTUNE_TEST_FILTER=${RECODE_VTUNE_TEST_FILTER}"
                "-DRECODE_VTUNE_GTEST_FILTER=${RECODE_VTUNE_GTEST_FILTER}"
                "-DRECODE_VTUNE_TEST_ENV=${RECODE_VTUNE_TEST_ENV}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_vtune_tests.cmake"
            USES_TERMINAL
            COMMENT "Running the selected CTest suite under Intel VTune Profiler"
            VERBATIM
        )
    endif()
endif()
