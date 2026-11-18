if(NOT DEFINED RECODE_APP OR NOT DEFINED RECODE_APP_SMOKE_STDIN)
    message(FATAL_ERROR "The recode_app smoke test requires an executable and an empty stdin fixture.")
endif()

# Closes the persistent JSON-RPC server's stdin and exercises its graceful telemetry flush on EOF.
execute_process(
    COMMAND "${RECODE_APP}"
    INPUT_FILE "${RECODE_APP_SMOKE_STDIN}"
    # Backend shutdown may flush and stop up to three independent OpenTelemetry providers. Each has a bounded
    # five-second flush plus five-second shutdown phase, so allow that documented aggregate budget plus startup.
    TIMEOUT 40
    RESULT_VARIABLE app_result
    OUTPUT_VARIABLE app_output
    ERROR_VARIABLE app_error
)
if(NOT "${app_result}" STREQUAL "0")
    message(FATAL_ERROR "The backend EOF smoke failed (${app_result}). stdout=${app_output} stderr=${app_error}")
endif()
