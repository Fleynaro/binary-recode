# Register source-backed disassembly primitives and supporting data utilities.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET analyzers_new_disassembly_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        CodeUnitInsertionException.cppm
        DataUtilities.cppm
        Disassembler.cppm
        PcodeOp.cppm
        PseudoDisassembler.cppm
        PseudoDisassemblerContext.cppm
)
