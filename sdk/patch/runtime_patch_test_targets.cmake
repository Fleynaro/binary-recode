# Module purpose: This SDK-owned CMake fragment adds an optional standalone GoogleTest executable from editable
# function implementations and their generated test modules. It excludes patch_entry.cpp and runtime hook setup so
# recorded invocations execute without target-process initialization or DLL injection.
if(RECODE_BUILD_RUNTIME_PATCH_TESTS)
    file(GLOB_RECURSE recode_function_test_module_candidates CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE
        "${RECODE_ROOT}/functions/*.cppm"
    )
    set(recode_snapshot_test_modules)
    foreach(test_module IN LISTS recode_function_test_module_candidates)
        file(RELATIVE_PATH test_module_relative_path "${RECODE_ROOT}" "${test_module}")
        file(TO_CMAKE_PATH "${test_module_relative_path}" test_module_relative_path)
        if(test_module_relative_path MATCHES "(^|/)build/tests/[^/]+\\.cppm$")
            list(APPEND recode_snapshot_test_modules "${test_module}")
        endif()
    endforeach()
    if(NOT recode_snapshot_test_modules)
        message(FATAL_ERROR "No generated snapshot test modules were found under functions/**/build/tests/*.cppm. Use ReCode: Create tests first.")
    endif()
    find_package(GTest CONFIG REQUIRED)
    add_executable(ReCodePatchSnapshotTests ${recode_patch_sources})
    target_sources(ReCodePatchSnapshotTests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${RECODE_ROOT}"
        FILES ${recode_snapshot_test_modules}
    )
    target_link_libraries(ReCodePatchSnapshotTests PRIVATE
        ReCode::PatchSDK
        ReCode::PatchTestRuntime
        GTest::gtest_main
    )
    target_include_directories(ReCodePatchSnapshotTests PRIVATE
        "${RECODE_ROOT}"
        "${RECODE_ROOT}/.."
        "${RECODE_ROOT}/sdk/patch/include"
        "${RECODE_ROOT}/types"
    )
    target_compile_features(ReCodePatchSnapshotTests PRIVATE cxx_std_23)
    target_compile_definitions(ReCodePatchSnapshotTests PRIVATE UNICODE _UNICODE)
    # The shared workflow preset uses Release for vcpkg compatibility, so keep this isolated executable unoptimized
    # without changing the injected DLL or normal user targets. PDB-dependent symbol data is opt-in per build.
    target_compile_options(ReCodePatchSnapshotTests PRIVATE /Od /Ob0 /Oy-)
    if(NOT RECODE_DISABLE_PDB)
        target_compile_options(ReCodePatchSnapshotTests PRIVATE /Zi)
        target_link_options(ReCodePatchSnapshotTests PRIVATE /DEBUG:FULL)
    endif()
    set_target_properties(ReCodePatchSnapshotTests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${RECODE_ROOT}/build/bin/tests"
        PDB_OUTPUT_DIRECTORY "${RECODE_ROOT}/build/bin/tests"
        COMPILE_PDB_OUTPUT_DIRECTORY "${RECODE_ROOT}/build/bin/tests"
        COMPILE_PDB_NAME "ReCodePatchSnapshotTests-compile"
    )
    foreach(configuration Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${configuration}" configuration_upper)
        set_target_properties(ReCodePatchSnapshotTests PROPERTIES
            "RUNTIME_OUTPUT_DIRECTORY_${configuration_upper}" "${RECODE_ROOT}/build/bin/tests"
            "PDB_OUTPUT_DIRECTORY_${configuration_upper}" "${RECODE_ROOT}/build/bin/tests"
            "COMPILE_PDB_OUTPUT_DIRECTORY_${configuration_upper}" "${RECODE_ROOT}/build/bin/tests"
        )
    endforeach()
    add_test(NAME ReCodePatchSnapshotTests COMMAND ReCodePatchSnapshotTests)
    set_tests_properties(ReCodePatchSnapshotTests PROPERTIES TIMEOUT 120)
endif()
