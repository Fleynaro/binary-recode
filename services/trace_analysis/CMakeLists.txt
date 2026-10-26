find_package(nlohmann_json CONFIG REQUIRED)

add_library(recode_trace_analysis STATIC)
target_sources(recode_trace_analysis PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        trace_analysis_service.cppm
        trace_analysis_json.cppm
        trace_analysis_operations.cppm
)
add_library(ReCode::TraceAnalysis ALIAS recode_trace_analysis)
target_link_libraries(recode_trace_analysis PUBLIC
    ReCode::Core
    ReCode::Std
    nlohmann_json::nlohmann_json
)
target_compile_features(recode_trace_analysis PUBLIC cxx_std_23)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
