# Register actual command dependencies for the independently ported analyzers.
target_sources(analyzers_new_shared PUBLIC
    FILE_SET analyzers_new_command_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        AddReferenceCmd.cppm
        AddLabelCmd.cppm
        ClearFlowAndRepairCmd.cppm
        CreateDataCmd.cppm
        CreateStringCmd.cppm
        CompoundBackgroundCommand.cppm
        DisassembleCommand.cppm
        CreateFunctionCmd.cppm
        CreateThunkFunctionCmd.cppm
        OverlappingFunctionException.cppm
)
