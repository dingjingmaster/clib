function(clib_add_missing_tool_target target tool_name)
    add_custom_target(
        ${target}
        COMMAND
            "${CMAKE_COMMAND}"
            "-DCLIB_TOOL_NAME=${tool_name}"
            -P "${PROJECT_SOURCE_DIR}/cmake/require-tool.cmake"
        VERBATIM
    )
endfunction()

find_program(CLIB_CLANG_TIDY clang-tidy)
if(CLIB_CLANG_TIDY)
    add_custom_target(
        clang-tidy-check
        COMMAND
            "${CLIB_CLANG_TIDY}"
            "-p=${PROJECT_BINARY_DIR}"
            ${CLIB_ANALYSIS_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(clang-tidy-check clang-tidy)
endif()

find_program(CLIB_CPPCHECK cppcheck)
if(CLIB_CPPCHECK)
    add_custom_target(
        cppcheck-check
        COMMAND
            "${CLIB_CPPCHECK}"
            --std=c99
            --enable=warning,style,performance,portability
            --check-level=exhaustive
            --inline-suppr
            --error-exitcode=1
            "-I${PROJECT_BINARY_DIR}/include"
            ${CLIB_ANALYSIS_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(cppcheck-check cppcheck)
endif()

add_custom_target(analyze DEPENDS clang-tidy-check cppcheck-check)

find_program(CLIB_CLANG_FORMAT clang-format)
if(CLIB_CLANG_FORMAT)
    add_custom_target(
        format-check
        COMMAND
            "${CLIB_CLANG_FORMAT}"
            --dry-run
            --Werror
            ${CLIB_FORMAT_FILES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        VERBATIM
    )
else()
    clib_add_missing_tool_target(format-check clang-format)
endif()
