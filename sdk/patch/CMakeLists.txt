cmake_minimum_required(VERSION 3.28)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(ReCodePatchSDK LANGUAGES CXX)
    include(CTest)
endif()

if(NOT DEFINED RECODE_PATCH_BUILD_TESTS)
    set(RECODE_PATCH_BUILD_TESTS "${BUILD_TESTING}")
endif()

if(NOT DEFINED RECODE_PATCH_BUILD_TEST_RUNTIME)
    set(RECODE_PATCH_BUILD_TEST_RUNTIME "${RECODE_PATCH_BUILD_TESTS}")
endif()

if(NOT WIN32)
    message(STATUS "ReCode Patch runtime currently supports Windows targets only")
    return()
endif()

find_package(minhook CONFIG REQUIRED)

if(NOT TARGET ReCode::Std)
    get_filename_component(PATCH_MSVC_ARCH_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(PATCH_MSVC_HOST_BIN "${PATCH_MSVC_ARCH_BIN}" DIRECTORY)
    get_filename_component(PATCH_MSVC_BIN "${PATCH_MSVC_HOST_BIN}" DIRECTORY)
    get_filename_component(PATCH_MSVC_TOOLSET "${PATCH_MSVC_BIN}" DIRECTORY)
    set(PATCH_STD_MODULE "${PATCH_MSVC_TOOLSET}/modules/std.ixx")
    if(NOT EXISTS "${PATCH_STD_MODULE}")
        message(FATAL_ERROR "The MSVC std module was not found at ${PATCH_STD_MODULE}")
    endif()
    add_library(recode_patch_std STATIC)
    target_sources(recode_patch_std PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${PATCH_MSVC_TOOLSET}/modules"
        FILES "${PATCH_STD_MODULE}"
    )
    add_library(ReCode::Std ALIAS recode_patch_std)
    target_compile_features(recode_patch_std PUBLIC cxx_std_23)
endif()

add_library(recode_patch_sdk STATIC)
target_sources(recode_patch_sdk PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        target_address.cppm
        hook_descriptor.cppm
        hook_registry.cppm
        hook_registration.cppm
        snapshot_test_context.cppm
        patch_runtime.cppm
        patch.cppm
)
add_library(ReCode::PatchSDK ALIAS recode_patch_sdk)
target_compile_features(recode_patch_sdk PUBLIC cxx_std_23)
target_compile_definitions(recode_patch_sdk PUBLIC UNICODE _UNICODE)
target_include_directories(recode_patch_sdk PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)
target_link_libraries(recode_patch_sdk PUBLIC ReCode::Std minhook::minhook)

# Keep JSON parsing and snapshot setup out of the injected DLL unless a test executable requests it.
if(RECODE_PATCH_BUILD_TEST_RUNTIME)
    find_package(nlohmann_json CONFIG REQUIRED)
    add_library(recode_patch_test_runtime STATIC)
    target_sources(recode_patch_test_runtime PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES snapshot_schema_adapter.cppm snapshot_test_runtime.cppm
    )
    add_library(ReCode::PatchTestRuntime ALIAS recode_patch_test_runtime)
    target_compile_features(recode_patch_test_runtime PUBLIC cxx_std_23)
    target_link_libraries(recode_patch_test_runtime PUBLIC ReCode::PatchSDK ReCode::Std nlohmann_json::nlohmann_json)
endif()

if(RECODE_PATCH_BUILD_TESTS AND BUILD_TESTING)
    add_subdirectory(tests)
endif()
