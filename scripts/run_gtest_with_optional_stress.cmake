if(NOT DEFINED RECODE_GTEST_EXECUTABLE OR NOT EXISTS "${RECODE_GTEST_EXECUTABLE}")
    message(FATAL_ERROR "The registered GoogleTest executable is missing: '${RECODE_GTEST_EXECUTABLE}'.")
endif()

set(_requested_filter "$ENV{GTEST_FILTER}")
if(_requested_filter STREQUAL "")
    set(_requested_filter "*")
endif()

string(FIND "${_requested_filter}" "-" _negative_separator)
if(_negative_separator LESS 0)
    set(_positive_filter "${_requested_filter}")
    set(_negative_filter "")
else()
    string(SUBSTRING "${_requested_filter}" 0 "${_negative_separator}" _positive_filter)
    math(EXPR _negative_start "${_negative_separator} + 1")
    string(SUBSTRING "${_requested_filter}" "${_negative_start}" -1 _negative_filter)
endif()
if(_positive_filter STREQUAL "")
    set(_positive_filter "*")
endif()

if(NOT RECODE_GTEST_ENABLE_STRESS_TESTS AND NOT "${RECODE_GTEST_STRESS_EXCLUSIONS}" STREQUAL "")
    if(NOT _negative_filter STREQUAL "")
        string(APPEND _negative_filter ":")
    endif()
    string(APPEND _negative_filter "${RECODE_GTEST_STRESS_EXCLUSIONS}")
endif()

set(_effective_filter "${_positive_filter}")
if(NOT _negative_filter STREQUAL "")
    string(APPEND _effective_filter "-${_negative_filter}")
endif()

execute_process(
    COMMAND "${RECODE_GTEST_EXECUTABLE}" "--gtest_filter=${_effective_filter}"
    RESULT_VARIABLE _test_result
)
if(NOT "${_test_result}" STREQUAL "0")
    message(FATAL_ERROR "GoogleTest '${RECODE_GTEST_EXECUTABLE}' failed with result '${_test_result}'.")
endif()
