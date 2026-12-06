find_package(nlohmann_json CONFIG REQUIRED)

set(RECODE_RUNTIME_RPC_MODULES
    debugger/dto.cppm
    debugger/trace_sessions.cppm
    protocol/error.cppm
    protocol/methods.cppm
    protocol/parameters.cppm
    service/analysis.cppm
    service/backend_state.cppm
    service/backend_source_rpc.cppm
    service/dynamic_data_type_listing.cppm
    service/events.cppm
    service/functions.cppm
    service/listing_row.cppm
    service/listing.cppm
    service/project.cppm
    service/pcode_snapshot_rpc.cppm
    service/runtime_patch.cppm
    service/search.cppm
    service/task_queue.cppm
    service/decompilation_index.cppm
    service/snapshot_targets.cppm
    service/trace_recording_rpc.cppm
    service/trace_test_snapshot_rpc.cppm
    service/trace_analysis_rpc.cppm
    service/types.cppm
    service/source/artifact_change_set.cppm
    service/source/function_artifact_builder.cppm
    service/source/generated_function_artifact.cppm
    service/source/generated_global_symbol.cppm
    service/source/generated_source_repository.cppm
    service/source/generated_header_manifest.cppm
    service/source/mapping.cppm
    service/source/mutations.cppm
    service/source/project_metadata.cppm
    service/source/resolution.cppm
    service/source/text_builder.cppm
    service/source/tree.cppm
    service/source/type_rendering.cppm
    http/request_parser.cppm
    http/authentication.cppm
    json.cppm
    transport.cppm
    server.cppm
    http_server.cppm
    debugger_worker.cppm
    debugger_sessions.cppm
    high_pcode_simplifier.cppm
    snapshot_abi.cppm
    trace_recording.cppm
    analyzer_test_fixture.cppm
    backend_service.cppm
)

# Captures the UTC configure time so every production executable identifies the
# backend binary that the frontend is currently connected to.
string(TIMESTAMP RECODE_BACKEND_BUILD_TIMESTAMP "%Y-%m-%dT%H:%M:%SZ" UTC)
file(TO_CMAKE_PATH "${CMAKE_SOURCE_DIR}" RECODE_RUNTIME_RPC_SOURCE_ROOT_PATH)

add_library(recode_runtime_rpc STATIC)
target_sources(recode_runtime_rpc PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES ${RECODE_RUNTIME_RPC_MODULES}
    PRIVATE
        backend_service_refresh.cppm
        backend_source_rpc_tree.cppm
        backend_source_rpc_file_operations.cppm
        backend_source_rpc_structure.cppm
        backend_source_rpc_globals.cppm
        backend_source_rpc_publication.cppm
        backend_source_rpc_masm.cppm
        backend_source_rpc_masm_data_sections.cppm
        backend_source_rpc_project_catalog.cppm
        backend_source_rpc_function_artifacts.cppm
        backend_source_rpc_mapping.cppm
        backend_source_rpc_mutations.cppm
)
add_library(ReCode::RuntimeRpc ALIAS recode_runtime_rpc)
# RPC modules call the analyzer API directly, so its implementation target belongs in this target's link interface.
target_link_libraries(recode_runtime_rpc PUBLIC
    ReCode::Analyzer
    ReCode::SourceMaterialization
    ReCode::RuntimeProject
    ReCode::PcodeEmulator
    ghidra_gzf_migrator
    ReCode::WinDbgEng
    ReCode::WinTtdReplay
    ReCode::TtdRecorder
    ReCode::TestSnapshots
    ReCode::TraceAnalysis
)
target_link_libraries(recode_runtime_rpc PRIVATE nlohmann_json::nlohmann_json)
if(WIN32)
    target_link_libraries(recode_runtime_rpc PUBLIC ws2_32)
endif()
target_compile_features(recode_runtime_rpc PUBLIC cxx_std_23)
target_compile_definitions(recode_runtime_rpc PRIVATE
    RECODE_RUNTIME_RPC_SOURCE_ROOT="${RECODE_RUNTIME_RPC_SOURCE_ROOT_PATH}"
)
target_compile_definitions(recode_runtime_rpc PUBLIC
    RECODE_BACKEND_BUILD_TIMESTAMP="${RECODE_BACKEND_BUILD_TIMESTAMP}"
)

add_executable(recode-backend main.cpp)
target_link_libraries(recode-backend PRIVATE ReCode::RuntimeRpc)
target_compile_features(recode-backend PRIVATE cxx_std_23)
set_target_properties(recode-backend PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_executable(recode-debugger-worker debugger_worker_main.cpp)
target_link_libraries(recode-debugger-worker PRIVATE ReCode::RuntimeRpc)
target_compile_features(recode-debugger-worker PRIVATE cxx_std_23)
set_target_properties(recode-debugger-worker PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_dependencies(recode-backend recode-debugger-worker)
if(WIN32 AND TTD_RUNTIME_DIR AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplay.dll" AND EXISTS "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll")
    add_custom_command(TARGET recode-backend POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TTD_RUNTIME_DIR}/TTDReplay.dll" "$<TARGET_FILE_DIR:recode-backend>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${TTD_RUNTIME_DIR}/TTDReplayCPU.dll" "$<TARGET_FILE_DIR:recode-backend>"
        COMMENT "Copying the optional TTD runtime beside recode-backend"
    )
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
