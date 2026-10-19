target_sources(analyzers_new_shared PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        src/AnalysisPriority.cppm
        src/AnalyzerType.cppm
        src/PriorityQueue.cppm
        src/SourceType.cppm
        src/RefType.cppm
        src/FlowType.cppm
        src/DataRefType.cppm
        src/ReferenceTypes.cppm
        src/UsrException.cppm
        src/CancelledException.cppm
        src/DuplicateNameException.cppm
        src/InvalidInputException.cppm
        src/CancelledListener.cppm
        src/TaskMonitor.cppm
        src/StubTaskMonitor.cppm
        src/TaskMonitorAdapter.cppm
        src/Task.cppm
        src/Command.cppm
        src/BackgroundCommand.cppm
        src/Commands.cppm
        src/JavaHashSet.cppm
        src/MessageLog.cppm
        src/HelpLocation.cppm
        src/AnalyzerTelemetry.cppm
        src/Msg.cppm
        src/Analyzer.cppm
        src/AbstractAnalyzer.cppm
        src/Analyzers.cppm
)

add_subdirectory(model)
add_subdirectory(semantics)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
