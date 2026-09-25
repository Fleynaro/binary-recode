set(RECODE_RUNTIME_RPC_MODULES
    json.cppm
    transport.cppm
    server.cppm
    http_server.cppm
    backend_service.cppm
)

# Captures the UTC configure time so every production executable identifies the
# backend binary that the frontend is currently connected to.
string(TIMESTAMP RECODE_BACKEND_BUILD_TIMESTAMP "%Y-%m-%dT%H:%M:%SZ" UTC)

add_library(recode_runtime_rpc STATIC)
target_sources(recode_runtime_rpc PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES ${RECODE_RUNTIME_RPC_MODULES}
)
add_library(ReCode::RuntimeRpc ALIAS recode_runtime_rpc)
target_link_libraries(recode_runtime_rpc PUBLIC ReCode::RuntimeProject)
if(WIN32)
    target_link_libraries(recode_runtime_rpc PUBLIC ws2_32)
endif()
target_compile_features(recode_runtime_rpc PUBLIC cxx_std_23)
target_compile_definitions(recode_runtime_rpc PUBLIC
    RECODE_BACKEND_BUILD_TIMESTAMP="${RECODE_BACKEND_BUILD_TIMESTAMP}"
)

add_executable(recode-backend main.cpp)
target_link_libraries(recode-backend PRIVATE ReCode::RuntimeRpc)
target_compile_features(recode-backend PRIVATE cxx_std_23)
set_target_properties(recode-backend PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
