# Register the complete translated instruction-reference analyzer source.
target_sources(analyzers_new_shared PUBLIC FILE_SET instruction_reference_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/OperandReferenceAnalyzer.cppm
)
