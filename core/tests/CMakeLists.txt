if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(core_domain_tests struct_field_record_tests.cpp array_hypothesis_tests.cpp)
    target_sources(core_domain_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES
            domain_tests.cppm
            event_codec_tests.cppm
            function_test_snapshot_tests.cppm
            abi_calling_convention_tests.cppm
            contract_value_tests.cppm
            data_type_tests.cppm
            high_pcode_graph_tests.cppm
            memory_expression_tests.cppm
            condition_expression_tests.cppm
            type_relation_tests.cppm
            struct_field_tests.cppm
            type_aggregate_tests.cppm
            type_aggregate_materializer_tests.cppm
            pcode_semantics_tests.cppm
            semantic_page_access_tests.cppm
    )
    target_link_libraries(core_domain_tests PRIVATE ReCode::Core GTest::gtest_main)
    target_compile_features(core_domain_tests PRIVATE cxx_std_23)
    target_compile_definitions(core_domain_tests PRIVATE
        RECODE_CORE_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        RECODE_HYPOTHESIS_CORE_REPORT_DIR="${CMAKE_CURRENT_BINARY_DIR}/test-reports/hypothesis/core"
    )
    add_test(NAME core_domain_tests COMMAND core_domain_tests)
    # Keep portable contract and graph-invariant tests bounded in CTest.
    set_tests_properties(core_domain_tests PROPERTIES TIMEOUT 60)
endif()
