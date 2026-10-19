# Compile the actual extraction helper and analyzer, once shared runtime closure permits it.
target_sources(analyzers_new_shared PUBLIC FILE_SET create_address_table_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
    src/AddressTable.cppm
    src/AddressTableAnalyzer.cppm
)
