# Keep source-compatible call-fixup model and registry modules in the shared analyzer target.
find_package(pugixml CONFIG REQUIRED)
target_link_libraries(analyzers_new_shared PUBLIC pugixml::pugixml)
target_sources(analyzers_new_shared PUBLIC
    FILE_SET analyzer_new_compiler_injection_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        InjectPayloadCallfixup.cppm
        CompilerPcodeInjectLibrary.cppm
)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
