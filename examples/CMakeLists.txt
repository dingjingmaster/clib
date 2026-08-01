foreach(example IN ITEMS bytes containers dataset error hash-table hook memory node ref-string sequence string-builder tree)
    foreach(linkage IN ITEMS static shared)
        set(target_name "example_${example}_${linkage}")
        add_executable(${target_name} "${example}.c")
        target_link_libraries(${target_name} PRIVATE "clib::${linkage}")
        clib_apply_runtime(${target_name})
        clib_apply_warnings(${target_name})
        clib_apply_sanitizers(${target_name})
        set_target_properties(
            ${target_name}
            PROPERTIES
                C_STANDARD 99
                C_STANDARD_REQUIRED ON
                C_EXTENSIONS OFF
        )
        if(BUILD_TESTING)
            add_test(NAME "${target_name}" COMMAND ${target_name})
            set_tests_properties(
                "${target_name}"
                PROPERTIES LABELS "${example};memory"
            )
        endif()
    endforeach()
endforeach()
