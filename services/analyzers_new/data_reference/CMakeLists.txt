# Register the original data-notification companion class.
target_sources(analyzers_new_shared PUBLIC FILE_SET data_reference_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/DataOperandReferenceAnalyzer.cppm
)
