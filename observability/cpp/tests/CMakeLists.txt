if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(recode_observability_tests)
    target_sources(recode_observability_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES telemetry_tests.cppm
    )
    target_link_libraries(recode_observability_tests PRIVATE ReCode::Core ReCode::Observability GTest::gtest_main)
    target_compile_features(recode_observability_tests PRIVATE cxx_std_23)
    add_test(NAME recode_observability_tests COMMAND recode_observability_tests)
    # Context and provider contract checks use only local SDK state and should remain quick and deterministic.
    set_tests_properties(recode_observability_tests PROPERTIES TIMEOUT 60)

    add_executable(recode_observability_disabled_tests)
    target_sources(recode_observability_disabled_tests PRIVATE
        FILE_SET cxx_modules TYPE CXX_MODULES FILES telemetry_disabled_tests.cppm
    )
    target_link_libraries(recode_observability_disabled_tests PRIVATE
        ReCode::Core ReCode::Observability GTest::gtest_main
    )
    target_compile_features(recode_observability_disabled_tests PRIVATE cxx_std_23)
    add_test(NAME recode_observability_disabled_tests COMMAND recode_observability_disabled_tests)
    # A separate process tests startup-time opt-out without disturbing enabled-provider tests.
    set_tests_properties(recode_observability_disabled_tests PROPERTIES
        TIMEOUT 60
        ENVIRONMENT_MODIFICATION "RECODE_DISABLE_TELEMETRY=unset:"
    )
endif()
