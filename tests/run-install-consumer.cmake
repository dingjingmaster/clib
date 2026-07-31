cmake_minimum_required(VERSION 3.20)

foreach(required_var IN ITEMS
        CLIB_SOURCE_DIR
        CLIB_BINARY_DIR
        CLIB_TEST_ROOT
        CLIB_GENERATOR
        CLIB_CONFIG)
    if(NOT DEFINED ${required_var})
        message(FATAL_ERROR "Missing ${required_var}")
    endif()
endforeach()

file(REAL_PATH "${CLIB_BINARY_DIR}" binary_root)
cmake_path(
    ABSOLUTE_PATH CLIB_TEST_ROOT
    BASE_DIRECTORY "${binary_root}"
    NORMALIZE
    OUTPUT_VARIABLE test_root
)
if(EXISTS "${test_root}")
    file(REAL_PATH "${test_root}" test_root)
endif()
string(FIND "${test_root}/" "${binary_root}/" root_position)
if(NOT root_position EQUAL 0 OR test_root STREQUAL binary_root)
    message(FATAL_ERROR "Install consumer root must be inside the build tree")
endif()

set(prefix "${test_root}/prefix")
set(consumer_build "${test_root}/consumer-build")
file(REMOVE_RECURSE "${prefix}" "${consumer_build}")

function(run_checked)
    execute_process(
        COMMAND ${ARGV}
        RESULT_VARIABLE result
        OUTPUT_VARIABLE stdout
        ERROR_VARIABLE stderr
    )
    if(NOT result EQUAL 0)
        message(
            FATAL_ERROR
            "Command failed (${result}): ${ARGV}\n${stdout}\n${stderr}"
        )
    endif()
endfunction()

set(
    config_args
    -S "${CLIB_SOURCE_DIR}/tests/consumer"
    -B "${consumer_build}"
    -G "${CLIB_GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
)
set(build_config_args)
set(ctest_config_args)
if(NOT CLIB_CONFIG STREQUAL "")
    list(APPEND build_config_args --config "${CLIB_CONFIG}")
    list(APPEND ctest_config_args -C "${CLIB_CONFIG}")
endif()

run_checked(
    "${CMAKE_COMMAND}" --install "${CLIB_BINARY_DIR}"
    --prefix "${prefix}" ${build_config_args}
)
run_checked("${CMAKE_COMMAND}" ${config_args})
run_checked(
    "${CMAKE_COMMAND}" --build "${consumer_build}"
    ${build_config_args}
)
if(WIN32)
    set(ENV{PATH} "${prefix}/bin;$ENV{PATH}")
endif()
run_checked(
    "${CMAKE_CTEST_COMMAND}" --test-dir "${consumer_build}"
    ${ctest_config_args} --output-on-failure
)
