if(NOT DEFINED CLIB_TOOL_NAME OR CLIB_TOOL_NAME STREQUAL "")
    message(FATAL_ERROR "CLIB_TOOL_NAME is required")
endif()
message(
    FATAL_ERROR
    "${CLIB_TOOL_NAME} was not found; install it and reconfigure clib"
)
