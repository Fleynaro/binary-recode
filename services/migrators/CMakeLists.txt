add_subdirectory(ghidra)

add_custom_target(recode_migrators)
add_dependencies(recode_migrators ghidra_gzf_migrator)

if(BUILD_TESTING)
    add_custom_target(recode_migrator_tests DEPENDS ghidra_gzf_migrator_tests)
endif()
