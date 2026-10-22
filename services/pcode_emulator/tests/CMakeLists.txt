find_package(GTest CONFIG REQUIRED)

add_executable(pcode_emulator_tests)
target_sources(pcode_emulator_tests PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES pcode_emulator_tests.cppm
)
target_link_libraries(pcode_emulator_tests PRIVATE ReCode::PcodeEmulator GTest::gtest_main)
target_compile_features(pcode_emulator_tests PRIVATE cxx_std_23)

add_test(NAME pcode_emulator_tests COMMAND pcode_emulator_tests)
