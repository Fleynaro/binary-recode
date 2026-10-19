# Register this analyzer's implementation, source dependencies and phase companions.
add_subdirectory(dependencies)

target_sources(analyzers_new_shared PUBLIC FILE_SET function_start_search_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/PossibleDelayedFunctionCreator.cppm
    src/FunctionStartAnalyzer.cppm
    src/FunctionStartPreFuncAnalyzer.cppm
    src/FunctionStartFuncAnalyzer.cppm
    src/FunctionStartPostAnalyzer.cppm
    src/FunctionStartDataPostAnalyzer.cppm
)
