find_package(GTest CONFIG REQUIRED)
find_package(ZLIB REQUIRED)

add_executable(class_recovery_tests)
target_sources(class_recovery_tests
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests
        FILES
            class_recovery_tests.cppm
            class_recovery_identity_collision_tests.cppm
            class_recovery_fixture_oracle.cppm
            class_recovery_service_call_test_helpers.cppm
            class_recovery_mega_integration_tests.cppm
            class_recovery_packed_integration_tests.cppm
            class_recovery_abi_integration_tests.cppm
            class_recovery_dispatch_integration_tests.cppm
            class_recovery_pool_lifetime_integration_tests.cppm
            class_recovery_lifetime_integration_tests.cppm
            class_recovery_decoy_integration_tests.cppm
            class_recovery_virtual_family_integration_tests.cppm
            class_recovery_target_overlay_integration_tests.cppm
            class_recovery_shared_handler_integration_tests.cppm
            class_recovery_opaque_callback_integration_tests.cppm
            class_recovery_memory_epoch_tests.cppm
            class_recovery_memory_state_route_tests.cppm
            class_recovery_stress_tests.cppm
            class_recovery_type_capability_tests.cppm
            class_recovery_regular_type_graph_tests.cppm
            class_recovery_dependency_resume_tests.cppm
            class_recovery_packed_demand_integration_tests.cppm
            class_recovery_snapshot_codec_tests.cppm
            class_recovery_snapshot_codec_exception_tests.cppm
            class_recovery_compact_snapshot_tests.cppm
            class_recovery_snapshot_input_validation_tests.cppm
            class_recovery_snapshot_store_tests.cppm
            ../../global_dfg/tests/global_dfg_test_support.cppm
            ../../global_dfg/tests/global_dfg_report_generator.cppm
)
target_link_libraries(class_recovery_tests PRIVATE
    ReCode::ClassRecovery
    ReCode::GlobalDfg
    ReCode::Core
    ReCode::Observability
    ReCode::TestReportSnapshots
    GTest::gtest_main
    ZLIB::ZLIB
)
target_link_libraries(class_recovery_tests PRIVATE Psapi)
target_compile_features(class_recovery_tests PRIVATE cxx_std_23)
if(MSVC)
    # This aggregate module test translation unit exceeds the COFF section limit under current MSVC without bigobj.
    target_compile_options(class_recovery_tests PRIVATE /bigobj)
endif()
target_compile_definitions(class_recovery_tests PRIVATE
    RECODE_CLASS_RECOVERY_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/class_recovery"
    RECODE_CLASS_RECOVERY_GOLDEN_REPORT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/reports"
    RECODE_GLOBAL_DFG_REPORT_PATH="${CMAKE_BINARY_DIR}/test-reports/global_dfg"
    RECODE_GLOBAL_DFG_GOLDEN_REPORT_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests/reports"
)
recode_add_gtest_test(class_recovery_tests class_recovery_tests
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
    STRESS_EXCLUSIONS
        "ClassRecoveryScale.ThousandFunctionInventoryEncodesCompactSnapshot"
        "ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity"
        "ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer"
        "ClassRecoveryScale.HundredThousandCallerSitesFeedSharedHandler"
        "ClassRecoveryScale.TenThousandVirtualTargetsKeepBoundedCandidatesAndResidual"
        "ClassRecoveryScale.FiveThousandCallsitesKeepThreeMayTargetsAndResidual"
        "ClassRecoveryScale.TwoThousandMutuallyRecursiveFunctionsConvergeAndRetractFinalGroundedInput"
        "ClassRecoveryScale.TwoHundredThousandFunctionInventoryKeepsPerCallContexts"
)

# Keep compact page-store tests isolated from the large integration-test module so adding storage-family coverage does
# not increase MSVC's already high compiler-memory and internal-error pressure on that translation unit.
add_executable(class_recovery_query_index_spill_tests)
target_sources(class_recovery_query_index_spill_tests
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES class_recovery_query_index_spill_indirect_tests.cppm
)
target_link_libraries(class_recovery_query_index_spill_tests PRIVATE
    ReCode::ClassRecovery
    ReCode::Core
    ReCode::Observability
    GTest::gtest_main
)
target_compile_features(class_recovery_query_index_spill_tests PRIVATE cxx_std_23)
add_test(NAME class_recovery_query_index_spill_tests COMMAND class_recovery_query_index_spill_tests)
set_tests_properties(class_recovery_query_index_spill_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

# Keep content-qualified provenance validation independent of the large aggregate PSM translation unit.
add_executable(class_recovery_source_node_tests)
target_sources(class_recovery_source_node_tests
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests
        FILES
            class_recovery_source_node_tests.cppm
            ../../global_dfg/tests/global_dfg_test_support.cppm
)
target_link_libraries(class_recovery_source_node_tests PRIVATE
    ReCode::ClassRecovery
    ReCode::GlobalDfg
    ReCode::Core
    ReCode::Observability
    GTest::gtest_main
)
target_compile_features(class_recovery_source_node_tests PRIVATE cxx_std_23)
add_test(NAME class_recovery_source_node_tests COMMAND class_recovery_source_node_tests)
set_tests_properties(class_recovery_source_node_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

# Keep the real-loader identity integration independent of the large aggregate PSM test translation unit.
add_executable(class_recovery_loader_identity_tests)
target_sources(class_recovery_loader_identity_tests
    PUBLIC
        FILE_SET cxx_modules TYPE CXX_MODULES
        BASE_DIRS
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests
        FILES
            class_recovery_loader_identity_integration_tests.cppm
            ../../global_dfg/tests/global_dfg_test_support.cppm
)
target_link_libraries(class_recovery_loader_identity_tests PRIVATE
    ReCode::ClassRecovery
    ReCode::GlobalDfg
    ReCode::Core
    ReCode::Observability
    ReCode::PeLoaderService
    GTest::gtest_main
)
target_compile_features(class_recovery_loader_identity_tests PRIVATE cxx_std_23)
target_compile_definitions(class_recovery_loader_identity_tests PRIVATE
    PE_LOADER_TEST_FIXTURE="${CMAKE_SOURCE_DIR}/services/pe_loader/tests/data/test.exe"
)
add_test(NAME class_recovery_loader_identity_tests COMMAND class_recovery_loader_identity_tests)
set_tests_properties(class_recovery_loader_identity_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

# Mermaid diagrams are product-facing report output, so validate their real grammar after the C++ test writes them.
# Keep Node optional for native builds that do not install the test-only npm dependency tree.
find_program(RECODE_NODE_EXECUTABLE NAMES node)
set(RECODE_MERMAID_VALIDATOR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/mermaid_validation")
if(RECODE_NODE_EXECUTABLE AND
   EXISTS "${RECODE_MERMAID_VALIDATOR_DIR}/node_modules/mermaid/package.json" AND
   EXISTS "${RECODE_MERMAID_VALIDATOR_DIR}/node_modules/jsdom/package.json")
    add_test(NAME class_recovery_mermaid_validation
        COMMAND "${RECODE_NODE_EXECUTABLE}"
            "${RECODE_MERMAID_VALIDATOR_DIR}/validate_mermaid_reports.mjs"
            "${CMAKE_BINARY_DIR}/test-reports/class_recovery"
            "${CMAKE_CURRENT_SOURCE_DIR}/reports"
            "${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests/reports"
            "${CMAKE_CURRENT_SOURCE_DIR}/../../global_dfg/tests/simple_class_recovery/reports"
    )
    set_tests_properties(class_recovery_mermaid_validation PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
        DEPENDS class_recovery_tests
    )
else()
    message(STATUS
        "Class Recovery Mermaid validation is disabled; install Node.js and run npm ci in "
        "${RECODE_MERMAID_VALIDATOR_DIR} to enable it.")
endif()
