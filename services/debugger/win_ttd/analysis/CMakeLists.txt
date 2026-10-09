find_package(nlohmann_json CONFIG REQUIRED)

add_library(recode_win_ttd_analysis STATIC)
target_sources(recode_win_ttd_analysis PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES FILES
    function_call_analyzer.cppm
    trace_test_snapshot_abi.cppm
    trace_test_snapshot_interpreter.cppm
    trace_test_snapshot_json.cppm
    trace_test_snapshot_model.cppm
    trace_test_snapshot_proof.cppm
    trace_test_snapshot_replay.cppm
    trace_test_snapshot_extractor.cppm
)
add_library(ReCode::WinTtdAnalysis ALIAS recode_win_ttd_analysis)
target_link_libraries(recode_win_ttd_analysis PUBLIC ReCode::Core ReCode::Std ReCode::RuntimeTelemetry nlohmann_json::nlohmann_json)
target_compile_features(recode_win_ttd_analysis PUBLIC cxx_std_23)

if(MSVC)
    # The replay module owns the bounded TTD callback state machine and can exceed COFF's default section count.
    target_compile_options(recode_win_ttd_analysis PRIVATE /bigobj)
endif()

if(RECODE_HAS_TTD_REPLAY)
    target_compile_definitions(recode_win_ttd_analysis PUBLIC RECODE_HAS_TTD_REPLAY)
    target_link_libraries(recode_win_ttd_analysis PRIVATE Microsoft.TimeTravelDebugging.Apis::TTDReplay)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
