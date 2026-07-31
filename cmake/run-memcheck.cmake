foreach(required_var IN ITEMS
        CLIB_VALGRIND
        CLIB_BINARY_DIR
        CLIB_CTEST_COMMAND)
    if(NOT DEFINED ${required_var} OR "${${required_var}}" STREQUAL "")
        message(FATAL_ERROR "Missing ${required_var}")
    endif()
endforeach()
if(NOT EXISTS "${CLIB_VALGRIND}")
    message(
        FATAL_ERROR
        "Valgrind was not found; install it and reconfigure clib"
    )
endif()

execute_process(
    COMMAND
        "${CLIB_CTEST_COMMAND}"
        -T MemCheck
        -L memory
        --output-on-failure
    WORKING_DIRECTORY "${CLIB_BINARY_DIR}"
    RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "CTest MemCheck failed with exit code ${result}")
endif()
