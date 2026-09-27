if(NOT DEFINED RECODE_VTUNE_EXECUTABLE OR NOT EXISTS "${RECODE_VTUNE_EXECUTABLE}")
    message(FATAL_ERROR "A valid RECODE_VTUNE_EXECUTABLE is required to profile tests.")
endif()
if(NOT DEFINED RECODE_CTEST_COMMAND OR NOT EXISTS "${RECODE_CTEST_COMMAND}")
    message(FATAL_ERROR "A valid RECODE_CTEST_COMMAND is required to profile tests.")
endif()
if(NOT DEFINED RECODE_VTUNE_BUILD_DIR OR NOT IS_DIRECTORY "${RECODE_VTUNE_BUILD_DIR}")
    message(FATAL_ERROR "A valid RECODE_VTUNE_BUILD_DIR is required to profile tests.")
endif()

string(TIMESTAMP RECODE_VTUNE_TIMESTAMP "%Y%m%d-%H%M%S" UTC)
string(RANDOM LENGTH 6 ALPHABET 0123456789abcdef RECODE_VTUNE_SUFFIX)
set(RECODE_VTUNE_OUTPUT_DIR "${RECODE_VTUNE_BUILD_DIR}/vtune")
set(RECODE_VTUNE_RUN_ID "${RECODE_VTUNE_PROFILE_MODE}-${RECODE_VTUNE_TIMESTAMP}-${RECODE_VTUNE_SUFFIX}")
set(RECODE_VTUNE_RESULT_DIR "${RECODE_VTUNE_OUTPUT_DIR}/${RECODE_VTUNE_RUN_ID}")
set(RECODE_VTUNE_REPORT "${RECODE_VTUNE_OUTPUT_DIR}/${RECODE_VTUNE_RUN_ID}-hotspots.csv")
file(TO_NATIVE_PATH "${RECODE_VTUNE_RESULT_DIR}" RECODE_VTUNE_RESULT_DIR_NATIVE)
file(TO_NATIVE_PATH "${RECODE_VTUNE_REPORT}" RECODE_VTUNE_REPORT_NATIVE)
file(MAKE_DIRECTORY "${RECODE_VTUNE_OUTPUT_DIR}")
message(STATUS "VTune result directory: ${RECODE_VTUNE_RESULT_DIR_NATIVE}")

set(RECODE_VTUNE_COMMAND
    "${RECODE_VTUNE_EXECUTABLE}"
    -collect hotspots
    -knob sampling-mode=sw
    -follow-child
    # Leave the debuggee launched by the DbgEng test under DbgEng's control, while profiling the test executable itself.
    -strategy win_dbg_eng_tests.exe:trace:notrace
    -result-dir "${RECODE_VTUNE_RESULT_DIR_NATIVE}"
    --
    "${CMAKE_COMMAND}" -E env CTEST_OUTPUT_ON_FAILURE=1
)
if(DEFINED RECODE_VTUNE_GTEST_FILTER AND NOT RECODE_VTUNE_GTEST_FILTER STREQUAL "")
    list(APPEND RECODE_VTUNE_COMMAND "GTEST_FILTER=${RECODE_VTUNE_GTEST_FILTER}")
endif()
if(DEFINED RECODE_VTUNE_TEST_ENV AND NOT RECODE_VTUNE_TEST_ENV STREQUAL "")
    list(APPEND RECODE_VTUNE_COMMAND "${RECODE_VTUNE_TEST_ENV}")
endif()
list(APPEND RECODE_VTUNE_COMMAND
    "${RECODE_CTEST_COMMAND}"
    --test-dir "${RECODE_VTUNE_BUILD_DIR}"
    --parallel
)
if(DEFINED RECODE_VTUNE_TEST_FILTER AND NOT RECODE_VTUNE_TEST_FILTER STREQUAL "")
    list(APPEND RECODE_VTUNE_COMMAND -R "${RECODE_VTUNE_TEST_FILTER}")
endif()

# VTune must follow CTest's child processes so it samples the GoogleTest binaries rather than only the CTest driver.
execute_process(
    COMMAND ${RECODE_VTUNE_COMMAND}
    WORKING_DIRECTORY "${RECODE_VTUNE_BUILD_DIR}"
    RESULT_VARIABLE RECODE_VTUNE_TEST_RESULT
)
if(NOT "${RECODE_VTUNE_TEST_RESULT}" STREQUAL "0")
    message(STATUS
        "VTune or the selected CTest suite returned '${RECODE_VTUNE_TEST_RESULT}'; attempting to export any collected data."
    )
endif()

execute_process(
    COMMAND "${RECODE_VTUNE_EXECUTABLE}"
        -report hotspots
        -result-dir "${RECODE_VTUNE_RESULT_DIR_NATIVE}"
        -group-by function
        -report-output "${RECODE_VTUNE_REPORT_NATIVE}"
        -format csv
        -csv-delimiter comma
    WORKING_DIRECTORY "${RECODE_VTUNE_BUILD_DIR}"
    RESULT_VARIABLE RECODE_VTUNE_REPORT_RESULT
)
if(NOT "${RECODE_VTUNE_REPORT_RESULT}" STREQUAL "0")
    message(FATAL_ERROR
        "VTune collected test data but failed to export the hotspots CSV with result '${RECODE_VTUNE_REPORT_RESULT}'."
    )
endif()

message(STATUS "VTune result data: ${RECODE_VTUNE_RESULT_DIR}")
message(STATUS "VTune hotspots CSV: ${RECODE_VTUNE_REPORT}")

if(NOT "${RECODE_VTUNE_TEST_RESULT}" STREQUAL "0")
    message(FATAL_ERROR
        "VTune collected data and exported the hotspots CSV, but the selected CTest suite or collection failed with result '${RECODE_VTUNE_TEST_RESULT}'."
    )
endif()
