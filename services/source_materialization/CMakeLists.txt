add_library(recode_source_materialization STATIC)
target_sources(recode_source_materialization PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src"
    FILES
        src/generated_global_symbol.cppm
        src/type_rendering.cppm
        src/text_builder.cppm
        src/source_text_rewriter.cppm
        src/structure_method_planner.cppm
        src/source_map_builder.cppm
        src/function_source_map_builder.cppm
        src/function_signature_recovery.cppm
        src/generated_source_layout_scanner.cppm
        src/type_dependency_closure.cppm
        src/global_symbol_merger.cppm
        src/global_symbol_resolver.cppm
        src/global_symbol_policy.cppm
        src/global_shard_ownership.cppm
        src/global_shard_planner.cppm
        src/global_source_map_builder.cppm
        src/high_pcode_projector.cppm
        src/materialization_service.cppm
        src/source_materialization.cppm
)
add_library(ReCode::SourceMaterialization ALIAS recode_source_materialization)
target_link_libraries(recode_source_materialization PUBLIC ReCode::Core)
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
              tests/materialization_service_tests.cppm
    )
    target_link_libraries(source_materialization_tests PRIVATE
        ReCode::SourceMaterialization
        GTest::gtest_main
    )
    target_compile_features(source_materialization_tests PRIVATE cxx_std_23)
    recode_add_gtest_test(source_materialization_tests source_materialization_tests
        STRESS_EXCLUSIONS "TypeDependencyClosure.RejectsClosuresOverFiftyThousandUniqueTypesBeforeQuerying"
    )
endif()
