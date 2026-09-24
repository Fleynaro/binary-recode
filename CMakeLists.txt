cmake_minimum_required(VERSION 3.28)

project(ReCode VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CTest)

add_subdirectory(core)
add_subdirectory(runtime)
add_subdirectory(services)
add_subdirectory(runtime/project)
add_subdirectory(tests)
add_subdirectory(bindings)
add_subdirectory(runtime/rpc)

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
endif()
