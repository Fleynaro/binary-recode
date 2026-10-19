# Register the real entry analyzer once shared engine dependencies are available.
target_sources(analyzers_new_shared PUBLIC FILE_SET disassemble_entry_point_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/EntryPointAnalyzer.cppm
)
