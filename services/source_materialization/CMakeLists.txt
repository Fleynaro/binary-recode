add_library(recode_source_materialization STATIC)
target_sources(recode_source_materialization PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src"
    FILES
        src/cpp/generated_global_symbol.cppm
        src/cpp/type_rendering.cppm
        src/cpp/text_builder.cppm
        src/cpp/source_text_rewriter.cppm
        src/cpp/structure_method_planner.cppm
        src/cpp/source_map_builder.cppm
        src/cpp/function_source_map_builder.cppm
        src/cpp/function_signature_recovery.cppm
        src/cpp/generated_source_layout_scanner.cppm
        src/cpp/type_dependency_closure.cppm
        src/cpp/global_symbol_merger.cppm
        src/cpp/global_symbol_resolver.cppm
        src/cpp/global_symbol_policy.cppm
        src/cpp/global_shard_ownership.cppm
        src/cpp/global_shard_planner.cppm
        src/cpp/global_source_map_builder.cppm
        src/cpp/global_initializer_planner.cppm
        src/cpp/import_definition_files.cppm
        src/cpp/high_pcode_projector.cppm
        src/cpp/materialization_service.cppm
        src/cpp/source_materialization.cppm
        src/masm/masm_materialization.cppm
        src/masm/data_section_materialization.cppm
        src/masm/reference_resolver.cppm
        src/masm/msvc_name_mangler.cppm
)
add_library(ReCode::SourceMaterialization ALIAS recode_source_materialization)
target_link_libraries(recode_source_materialization PUBLIC ReCode::Core ReCode::Observability)
target_compile_features(recode_source_materialization PUBLIC cxx_std_23)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(source_materialization_tests)
    target_sources(source_materialization_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/tests"
        FILES tests/function_source_composer_tests.cppm
              tests/type_rendering_tests.cppm
              tests/source_text_rewriter_tests.cppm
              tests/source_map_builder_tests.cppm
              tests/high_pcode_projector_tests.cppm
              tests/structure_method_planner_tests.cppm
              tests/function_signature_recovery_tests.cppm
              tests/generated_source_layout_scanner_tests.cppm
              tests/type_dependency_closure_tests.cppm
              tests/global_source_map_builder_tests.cppm
              tests/global_symbol_merger_tests.cppm
              tests/global_symbol_resolver_tests.cppm
              tests/global_symbol_policy_tests.cppm
              tests/global_shard_ownership_tests.cppm
              tests/global_shard_planner_tests.cppm
              tests/global_initializer_planner_tests.cppm
              tests/import_definition_files_tests.cppm
              tests/materialization_service_tests.cppm
              tests/masm/masm_materialization_tests.cppm
              tests/masm/data_section_materialization_tests.cppm
    )
    target_link_libraries(source_materialization_tests PRIVATE
        ReCode::SourceMaterialization
        GTest::gtest_main
    )
    target_compile_features(source_materialization_tests PRIVATE cxx_std_23)
    add_test(NAME source_materialization_tests COMMAND source_materialization_tests)
endif()
