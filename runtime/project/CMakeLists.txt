add_library(recode_runtime_project STATIC)
target_sources(recode_runtime_project PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/../api"
        "${CMAKE_CURRENT_SOURCE_DIR}/../dispatcher" "${CMAKE_CURRENT_SOURCE_DIR}/../program_analysis"
    FILES
        project_config.cppm
        ../program_analysis/source_provider.cppm
        ../program_analysis/object_body_store.cppm
        ../program_analysis/analysis_catalog.cppm
        ../program_analysis/graph_page_codec.cppm
        ../program_analysis/graph_page_store.cppm
        ../program_analysis/graph_repository.cppm
        ../program_analysis/machine_data_provider.cppm
        ../program_analysis/process_memory_sampler.cppm
        ../program_analysis/psm_build_admission.cppm
        ../program_analysis/source_identity.cppm
        input_manifest.cppm
        project_state.cppm
        loading/primary_binary_loader.cppm
        analysis/analysis_coordinator.cppm
        analysis/legacy_analysis_adapter.cppm
        project_session.cppm
        project_manager.cppm
        runtime_core.cppm
        ../api/project_facade.cppm
        ../api/api.cppm
        ../dispatcher/command_dispatcher.cppm
        ../dispatcher/dispatcher.cppm
        ../dispatcher/handlers.cppm
        project.cppm
)
add_library(ReCode::RuntimeProject ALIAS recode_runtime_project)
target_link_libraries(recode_runtime_project PUBLIC
    ReCode::Runtime
    ReCode::PeLoaderService
    ReCode::Sleigh
    ReCode::DecompilerService
    ReCode::FunctionIdService
    ReCode::AnalyzerServices
    ReCode::Analyzer
    ReCode::GlobalDfg
    ReCode::ClassRecovery
)
if(WIN32)
    target_link_libraries(recode_runtime_project PRIVATE Psapi)
endif()
target_compile_features(recode_runtime_project PUBLIC cxx_std_23)
if(MSVC)
    # The project session owns a large inline module interface; this format limit is required for its generated object.
    target_compile_options(recode_runtime_project PRIVATE /bigobj)
endif()
if(DEFINED ENV{RECODE_SOURCE_ROOT})
    file(TO_CMAKE_PATH "$ENV{RECODE_SOURCE_ROOT}/services/sleigh/specifications" RECODE_SLEIGH_RUNTIME_SPECIFICATION_DIR)
    target_compile_definitions(recode_runtime_project PUBLIC
        SLEIGH_RUNTIME_SPECIFICATION_DIR="${RECODE_SLEIGH_RUNTIME_SPECIFICATION_DIR}"
    )
else()
    target_compile_definitions(recode_runtime_project PUBLIC
        SLEIGH_RUNTIME_SPECIFICATION_DIR="${CMAKE_SOURCE_DIR}/services/sleigh/specifications"
    )
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
