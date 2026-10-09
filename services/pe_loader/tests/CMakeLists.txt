find_package(GTest CONFIG REQUIRED)

add_executable(pe_loader_tests pe_loader_tests.cpp)
target_link_libraries(pe_loader_tests PRIVATE ReCode::PeLoader GTest::gtest_main)
target_compile_features(pe_loader_tests PRIVATE cxx_std_23)
target_compile_definitions(pe_loader_tests PRIVATE
    PE_LOADER_TEST_FIXTURE="${CMAKE_CURRENT_LIST_DIR}/data/test.exe"
)

add_test(NAME pe_loader_tests COMMAND pe_loader_tests)

add_executable(pe_loader_service_tests)
target_sources(pe_loader_service_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES pe_loader_service_tests.cppm
)
target_link_libraries(pe_loader_service_tests PRIVATE ReCode::PeLoaderService GTest::gtest_main)
target_compile_features(pe_loader_service_tests PRIVATE cxx_std_23)
target_compile_definitions(pe_loader_service_tests PRIVATE
    PE_LOADER_TEST_FIXTURE="${CMAKE_CURRENT_LIST_DIR}/data/test.exe"
    PE_LOADER_ANALYZER_FIXTURE="${CMAKE_SOURCE_DIR}/services/analyzers/tests/data/test_analyzers_integration_core.exe"
)
add_test(NAME pe_loader_service_tests COMMAND pe_loader_service_tests)
