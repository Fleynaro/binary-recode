find_package(GTest CONFIG REQUIRED)

add_executable(recode_patch_sdk_tests)
target_sources(recode_patch_sdk_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES patch_sdk_tests.cppm
)
target_link_libraries(recode_patch_sdk_tests PRIVATE ReCode::PatchSDK ReCode::PatchTestRuntime GTest::gtest_main)
target_compile_features(recode_patch_sdk_tests PRIVATE cxx_std_23)
add_test(NAME recode_patch_sdk_tests COMMAND recode_patch_sdk_tests)
set_tests_properties(recode_patch_sdk_tests PROPERTIES TIMEOUT 60)

add_executable(recode_patch_sdk_runtime_tests)
target_sources(recode_patch_sdk_runtime_tests PRIVATE
    FILE_SET cxx_modules TYPE CXX_MODULES FILES patch_sdk_runtime_tests.cppm
)
target_link_libraries(recode_patch_sdk_runtime_tests PRIVATE ReCode::PatchSDK GTest::gtest_main)
target_compile_features(recode_patch_sdk_runtime_tests PRIVATE cxx_std_23)
target_compile_options(recode_patch_sdk_runtime_tests PRIVATE /Od /Ob0)
add_test(NAME recode_patch_sdk_runtime_tests COMMAND recode_patch_sdk_runtime_tests)
set_tests_properties(recode_patch_sdk_runtime_tests PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE)
