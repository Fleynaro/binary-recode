find_package(nlohmann_json CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)

set(RECODE_DECOMPILER_INTERFACE_MODULE
    src/ghidra_decompiler.cppm
    src/interface_foundation.cppm
    src/interface_serialization.cppm
    src/interface_address.cppm
    src/interface_pcode.cppm
    src/interface_memory.cppm
    src/interface_datatypes.cppm
    src/interface_rendering.cppm
    src/interface_dataflow.cppm
    src/interface_prototypes.cppm
    src/interface_analysis.cppm
    src/interface_runtime.cppm
    src/interface_actions.cppm
    src/block_switch.cppm
    src/grammar.cppm
    src/graph.cppm
    src/signature.cppm
    src/paramid.cppm
)

set(RECODE_DECOMPILER_IMPLEMENTATION_MODULES
    src/address.cppm
    src/blockaction.cppm
    src/cast.cppm
    src/comment.cppm
    src/cover.cppm
    src/database.cppm
    src/dynamic.cppm
    src/emulate.cppm
    src/emulateutil.cppm
    src/fspec.cppm
    src/jumptable.cppm
    src/marshal.cppm
    src/merge.cppm
    src/modelrules.cppm
    src/op.cppm
    src/override.cppm
    src/prettyprint.cppm
    src/printc.cppm
    src/printlanguage.cppm
    src/rangeutil.cppm
    src/space.cppm
    src/type.cppm
    src/typeop.cppm
    src/unionresolve.cppm
    src/varmap.cppm
    src/varnode.cppm
)

add_library(recode_decompiler STATIC)
add_library(ReCode::Decompiler ALIAS recode_decompiler)
set_target_properties(recode_decompiler PROPERTIES ARCHIVE_OUTPUT_NAME "recode_decompiler_engine")
if(MSVC)
    set_target_properties(recode_decompiler PROPERTIES COMPILE_PDB_NAME "recode_decompiler_engine")
endif()
target_sources(recode_decompiler
    PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src"
        FILES ${RECODE_DECOMPILER_INTERFACE_MODULE}
    PRIVATE ${RECODE_DECOMPILER_IMPLEMENTATION_MODULES}
)
target_link_libraries(recode_decompiler PRIVATE pugixml::pugixml ReCode::RuntimeTelemetry PUBLIC ReCode::Std)
target_include_directories(recode_decompiler PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(recode_decompiler PUBLIC cxx_std_23)

add_library(recode_decompiler_frontend STATIC)
add_library(ReCode::DecompilerFrontend ALIAS recode_decompiler_frontend)
target_sources(recode_decompiler_frontend
    PUBLIC FILE_SET cxx_modules TYPE CXX_MODULES FILES src/decompiler.cppm
    PRIVATE src/decompiler_impl.cppm
)
target_include_directories(recode_decompiler_frontend PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(recode_decompiler_frontend PUBLIC cxx_std_23)
target_link_libraries(recode_decompiler_frontend PUBLIC ReCode::Core ReCode::Decompiler ReCode::SleighRuntime
                                                            PRIVATE nlohmann_json::nlohmann_json pugixml::pugixml
                                                                    ReCode::RuntimeTelemetry)

add_executable(decompiler_cli cli/decompiler_cli.cppm)
set_target_properties(decompiler_cli PROPERTIES OUTPUT_NAME "recode_decompiler")
target_link_libraries(decompiler_cli PRIVATE ReCode::DecompilerFrontend)
target_compile_features(decompiler_cli PRIVATE cxx_std_23)

if(BUILD_TESTING)
    add_test(NAME decompiler_cli_help COMMAND decompiler_cli --help)
    set_tests_properties(decompiler_cli_help PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    add_subdirectory(tests)
endif()

add_library(recode_decompiler_service STATIC)
target_sources(recode_decompiler_service PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
        decompiler_service.cppm
        decompiler_types.cppm
        provider_adapters.cppm
        decompilation_result.cppm
)
add_library(ReCode::DecompilerService ALIAS recode_decompiler_service)
target_link_libraries(recode_decompiler_service PUBLIC
    ReCode::Core ReCode::RuntimeWorkers ReCode::DecompilerFrontend
)
target_compile_features(recode_decompiler_service PUBLIC cxx_std_23)
