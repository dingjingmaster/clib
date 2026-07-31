function(clib_add_dual_test test_name source)
    foreach(linkage IN ITEMS static shared)
        set(target_name "${test_name}_${linkage}")
        add_executable(${target_name} "${source}")
        target_link_libraries(${target_name} PRIVATE "clib::${linkage}")
        clib_apply_runtime(${target_name})
        set_target_properties(
            ${target_name}
            PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS OFF
        )
        add_test(NAME "${target_name}" COMMAND ${target_name})
    endforeach()
endfunction()

clib_add_dual_test(version test-version.c)
clib_add_dual_test(memory test-memory.c)
