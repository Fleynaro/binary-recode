# Register real translated analyzer modules in the shared independent runtime.
target_sources(analyzers_new_shared PUBLIC FILE_SET subroutine_reference_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/FunctionAnalyzer.cppm
    src/CreateThunkAnalyzer.cppm
)
