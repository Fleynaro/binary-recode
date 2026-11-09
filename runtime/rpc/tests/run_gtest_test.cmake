if(NOT DEFINED RECODE_RPC_TEST_EXECUTABLE OR NOT EXISTS "${RECODE_RPC_TEST_EXECUTABLE}")
    message(FATAL_ERROR "RECODE_RPC_TEST_EXECUTABLE must name an existing GoogleTest executable.")
endif()

set(user_filter "$ENV{GTEST_FILTER}")

if(RECODE_RPC_TEST_MODE STREQUAL "shard")
    if(NOT DEFINED RECODE_RPC_TEST_SHARD_EXCLUDED_FILTER OR RECODE_RPC_TEST_SHARD_EXCLUDED_FILTER STREQUAL "")
        message(FATAL_ERROR "A shard exclusion filter is required.")
    endif()

    if(user_filter STREQUAL "")
        set(positive_filter "*")
        set(negative_filter "")
    else()
        string(FIND "${user_filter}" "-" separator_index)
        if(separator_index EQUAL -1)
            set(positive_filter "${user_filter}")
            set(negative_filter "")
        else()
            if(separator_index EQUAL 0)
                set(positive_filter "*")
            else()
                string(SUBSTRING "${user_filter}" 0 ${separator_index} positive_filter)
            endif()
            math(EXPR negative_start "${separator_index} + 1")
            string(SUBSTRING "${user_filter}" ${negative_start} -1 negative_filter)
        endif()
    endif()

    if(positive_filter STREQUAL "")
        set(positive_filter "*")
    endif()
    if(negative_filter STREQUAL "")
        set(combined_filter "${positive_filter}-${RECODE_RPC_TEST_SHARD_EXCLUDED_FILTER}")
    else()
        set(combined_filter "${positive_filter}-${negative_filter}:${RECODE_RPC_TEST_SHARD_EXCLUDED_FILTER}")
    endif()

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "GTEST_FILTER=${combined_filter}" "${RECODE_RPC_TEST_EXECUTABLE}"
        RESULT_VARIABLE test_result
    )
elseif(RECODE_RPC_TEST_MODE STREQUAL "single")
    if(NOT DEFINED RECODE_RPC_TEST_SINGLE_FILTER OR RECODE_RPC_TEST_SINGLE_FILTER STREQUAL "")
        message(FATAL_ERROR "A single-test GoogleTest filter is required.")
    endif()

    if(NOT user_filter STREQUAL "")
        execute_process(
            COMMAND "${RECODE_RPC_TEST_EXECUTABLE}" --gtest_list_tests
            OUTPUT_VARIABLE filtered_test_list
            RESULT_VARIABLE list_result
        )
        if(NOT "${list_result}" STREQUAL "0")
            message(FATAL_ERROR "GoogleTest could not list tests for filter '${user_filter}' (exit ${list_result}).")
        endif()
        string(FIND "${filtered_test_list}" "${RECODE_RPC_TEST_SINGLE_FILTER}" selected_test_index)
        if(selected_test_index EQUAL -1)
            message(STATUS "The active GoogleTest filter does not select ${RECODE_RPC_TEST_SINGLE_FILTER}; skipping it.")
            return()
        endif()
    endif()

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "GTEST_FILTER=${RECODE_RPC_TEST_SINGLE_FILTER}" "${RECODE_RPC_TEST_EXECUTABLE}"
        RESULT_VARIABLE test_result
    )
else()
    message(FATAL_ERROR "Unsupported RECODE_RPC_TEST_MODE '${RECODE_RPC_TEST_MODE}'.")
endif()

if(NOT "${test_result}" STREQUAL "0")
    message(FATAL_ERROR "GoogleTest executable failed with exit code '${test_result}'.")
endif()
