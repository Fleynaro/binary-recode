set(RECODE_CORE_MODULES
    core.cppm
    domain/digest.cppm
    domain/domain.cppm
    domain/identifiers.cppm
    domain/namespace_identity.cppm
    domain/fact_state.cppm
    domain/diagnostics.cppm
    domain/bytes.cppm
    domain/address_space.cppm
    domain/address.cppm
    domain/address_range.cppm
    domain/address_factory.cppm
    domain/listing_bookmark.cppm
    domain/binary.cppm
    domain/relocation.cppm
    domain/storage_location.cppm
    domain/abi_calling_convention.cppm
    domain/register.cppm
    domain/scalar.cppm
    domain/pcode_opcode.cppm
    domain/pcode.cppm
    domain/low_pcode.cppm
    domain/operand.cppm
    domain/flow.cppm
    domain/instruction.cppm
    domain/instruction_reference.cppm
    domain/basic_block.cppm
    domain/function_signature.cppm
    domain/function.cppm
    domain/memory_region.cppm
    domain/symbol.cppm
    domain/reference.cppm
    domain/data_type.cppm
    domain/generated_global_symbol.cppm
    domain/generated_source.cppm
    domain/source_materialization.cppm
    domain/source_map_entry.cppm
    domain/source_materialized_file.cppm
    domain/source_materialization_input.cppm
    domain/source_materialization_output.cppm
    domain/source_materialization_high_pcode.cppm
    domain/data_object.cppm
    domain/analysis_fact.cppm
    domain/architecture.cppm
    domain/processor_context.cppm
    domain/decoded_instruction.cppm
    domain/variable.cppm
    domain/function_id.cppm
    domain/decompilation.cppm
    domain/debugger.cppm
    domain/debugger_execution.cppm
    domain/runtime_library.cppm
    domain/replay.cppm
    domain/trace_recording.cppm
    domain/trace_analysis.cppm
    domain/snapshot_identity.cppm
    domain/test_snapshot_schema.cppm
    domain/schema_function_snapshot.cppm
    contracts/contracts.cppm
    contracts/operation.cppm
    contracts/bsim.cppm
    contracts/memory_provider.cppm
    contracts/architecture_provider.cppm
    contracts/project_query.cppm
    contracts/source_materialization.cppm
    contracts/pcode_decoder.cppm
    contracts/pe_loader.cppm
    contracts/decompiler.cppm
    contracts/global_dfg.cppm
    contracts/semantic_table.cppm
    contracts/semantic_row_page_store.cppm
    contracts/semantic_paged_row_view.cppm
    contracts/semantic_virtual_table_metadata.cppm
    contracts/semantic_shared_profile.cppm
    contracts/semantic_function_manifest.cppm
    contracts/semantic_function_manifest_table.cppm
    contracts/semantic_program_data_record_table.cppm
    contracts/semantic_program_data_manifest.cppm
    contracts/class_recovery.cppm
    contracts/function_id.cppm
    contracts/function_id_database.cppm
    contracts/analyzer.cppm
    contracts/command.cppm
    contracts/event_store.cppm
    contracts/projection.cppm
    contracts/event_bus.cppm
    contracts/resource_manager.cppm
    contracts/debugger_execution.cppm
    contracts/debugger.cppm
    contracts/virtual_machine.cppm
    contracts/runtime_library_loader.cppm
    contracts/trace_recorder.cppm
    contracts/trace_analysis.cppm
    contracts/test_snapshot_recorder.cppm
    contracts/migration.cppm
    events/events.cppm
    events/schema_registry.cppm
    events/event.cppm
    events/project_events.cppm
    events/memory_events.cppm
    events/data_object_events.cppm
    events/code_events.cppm
    events/reference_events.cppm
    events/function_events.cppm
    events/symbol_events.cppm
    events/type_events.cppm
    events/namespace_events.cppm
    events/generated_source_events.cppm
    events/analysis_events.cppm
    events/migration_events.cppm
    events/bookmark_events.cppm
)

find_package(OpenSSL REQUIRED COMPONENTS Crypto)

if(MSVC)
    get_filename_component(CORE_MSVC_ARCH_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(CORE_MSVC_HOST_BIN "${CORE_MSVC_ARCH_BIN}" DIRECTORY)
    get_filename_component(CORE_MSVC_BIN "${CORE_MSVC_HOST_BIN}" DIRECTORY)
    get_filename_component(CORE_MSVC_TOOLSET "${CORE_MSVC_BIN}" DIRECTORY)
    set(CORE_STD_MODULE "${CORE_MSVC_TOOLSET}/modules/std.ixx")
    if(NOT EXISTS "${CORE_STD_MODULE}")
        message(FATAL_ERROR "MSVC std module was not found at ${CORE_STD_MODULE}")
    endif()
endif()

add_library(recode_std STATIC)
if(MSVC)
    target_sources(recode_std
        PUBLIC
            FILE_SET cxx_modules TYPE CXX_MODULES
            BASE_DIRS "${CORE_MSVC_TOOLSET}/modules"
            FILES "${CORE_STD_MODULE}"
    )
endif()
add_library(ReCode::Std ALIAS recode_std)
target_compile_features(recode_std PUBLIC cxx_std_23)

add_library(recode_core STATIC)
target_sources(recode_core PRIVATE
    events/reference_events_impl.cpp
)
set_property(TARGET recode_core PROPERTY CXX_SCAN_FOR_MODULES ON)
target_sources(recode_core
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES ${RECODE_CORE_MODULES}
)
add_library(ReCode::Core ALIAS recode_core)
target_compile_features(recode_core PUBLIC cxx_std_23)
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(recode_core PUBLIC ReCode::Std OpenSSL::Crypto nlohmann_json::nlohmann_json)

if(MSVC)
    target_compile_options(recode_core PRIVATE /W3)
else()
    target_compile_options(recode_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
