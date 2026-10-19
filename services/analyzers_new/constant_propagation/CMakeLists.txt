# These real analyzer bodies require the translated symbolic engine and its context.
add_subdirectory(dependencies)

target_sources(analyzers_new_shared PUBLIC
    FILE_SET constant_propagation_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        src/ConstantPropagationAnalyzer.cppm
        src/X86Analyzer.cppm
)
