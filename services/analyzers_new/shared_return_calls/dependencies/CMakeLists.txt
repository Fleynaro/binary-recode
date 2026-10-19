# Keep SharedReturnAnalyzer's Go eligibility predicate as a direct, local module dependency.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET shared_return_dependency_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        GoRttiMapper.cppm
)
