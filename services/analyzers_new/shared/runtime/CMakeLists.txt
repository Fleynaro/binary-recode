target_sources(analyzers_new_shared PUBLIC
    FILE_SET analyzer_new_runtime_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        InMemoryReference.cppm
        InMemoryReferenceManager.cppm
        InMemoryOptions.cppm
        InMemoryAddressFactory.cppm
        ProcessorContextDefaults.cppm
        InMemoryServices.cppm
        InMemoryInstruction.cppm
        InMemoryFunctions.cppm
        InMemoryListing.cppm
        InMemoryPeStructureDataType.cppm
        InMemoryProgram.cppm
        runtime.cppm
)
