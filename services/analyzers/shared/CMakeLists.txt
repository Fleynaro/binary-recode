find_package(glaze CONFIG REQUIRED)
set_property(TARGET analyzer_shared PROPERTY CXX_SCAN_FOR_MODULES ON)
target_sources(analyzer_shared PRIVATE
    src/analyzer_context_cache.cpp
    src/analyzer_manager_cache.cpp
)

target_sources(analyzer_shared
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES FILES
            src/analyzer.cppm
            src/analyzer_types.cppm
            src/analyzer_cancellation_token.cppm
            src/analyzer_base.cppm
            src/analyzer_context.cppm
            src/analyzer_execution_trace.cppm
            src/analyzer_registry.cppm
            src/analyzer_manager.cppm
            src/non_returning_support.cppm
)
target_link_libraries(analyzer_shared PUBLIC ReCode::Observability PRIVATE glaze::glaze)

add_subdirectory(test_support)
add_subdirectory(tests)
