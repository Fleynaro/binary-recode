if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(recode_runtime_tests)
    target_sources(recode_runtime_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES
            analysis_scheduler_runtime_tests.cppm
            analysis_input_tests.cppm
            cache_budget_tests.cppm
            event_history_description_tests.cppm
            event_projection_runtime_tests.cppm
            event_store_runtime_tests.cppm
            decompilation_index_runtime_tests.cppm
            decompilation_snapshot_runtime_tests.cppm
            instruction_chunk_tests.cppm
            object_store_runtime_tests.cppm
            external_input_currentness_tests.cppm
            fixed_result_analyzer.cppm
            persistence_child_process.cppm
            project_model_runtime_tests.cppm
            retained_blob_runtime_tests.cppm
            runtime_tests.cppm
            sqlite_ram_mode_tests.cppm
            task_queue_runtime_tests.cppm
            worker_pool_runtime_tests.cppm
    )
    target_link_libraries(recode_runtime_tests PRIVATE ReCode::Runtime ReCode::PeLoader ReCode::SleighRuntime
        ReCode::Observability ReCode::TestReportSnapshots GTest::gtest_main)
    target_compile_features(recode_runtime_tests PRIVATE cxx_std_23)
    target_compile_definitions(recode_runtime_tests PRIVATE
        RECODE_RUNTIME_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        RECODE_RUNTIME_TEST_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-reports/runtime"
        RECODE_INSTRUCTION_CHUNK_SELF_PATH="$<TARGET_FILE:recode_runtime_tests>"
    )
    recode_add_gtest_test(recode_runtime_tests recode_runtime_tests
        STRESS_EXCLUSIONS
            "RuntimeDependencyIndex.TwoHundredThousandFunctionLookupUsesBoundedPages"
            "RuntimeDependencyIndex.SourceFileReverseLookupPagesFortyThousandTypesWithoutProjectScan"
    )
    # This target contains the full persistence/query regression suite (214 cases); allow its bounded recovery
    # fixtures to finish even when CTest runs the registered executables serially.
    set_tests_properties(recode_runtime_tests PROPERTIES TIMEOUT 300)
endif()
