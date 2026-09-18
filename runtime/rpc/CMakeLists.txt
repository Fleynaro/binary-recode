set(RECODE_RUNTIME_RPC_MODULES
    json.cppm
    transport.cppm
    server.cppm
    backend_service.cppm
)

add_library(recode_runtime_rpc STATIC)
target_sources(recode_runtime_rpc PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES ${RECODE_RUNTIME_RPC_MODULES}
)
add_library(ReCode::RuntimeRpc ALIAS recode_runtime_rpc)
target_link_libraries(recode_runtime_rpc PUBLIC ReCode::RuntimeProject)
target_compile_features(recode_runtime_rpc PUBLIC cxx_std_23)

add_executable(ghidra-backend main.cpp)
target_link_libraries(ghidra-backend PRIVATE ReCode::RuntimeRpc)
target_compile_features(ghidra-backend PRIVATE cxx_std_23)
set_target_properties(ghidra-backend PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING)
    add_test(NAME ghidra_backend_smoke COMMAND ghidra-backend)
    add_subdirectory(tests)
endif()
