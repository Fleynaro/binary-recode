# Runtime algorithms join the shared native-port target, independently of old analyzers.
add_subdirectory(dependencies)

target_sources(analyzers_new_shared PUBLIC
    FILE_SET shared_return_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        src/SharedReturnAnalysisCmd.cppm
        src/SharedReturnAnalyzer.cppm
)
