function(clib_apply_sanitizers target)
    get_target_property(target_type ${target} TYPE)
    if(
        target_type STREQUAL "STATIC_LIBRARY"
        OR target_type STREQUAL "SHARED_LIBRARY"
    )
        set(link_scope PUBLIC)
    else()
        set(link_scope PRIVATE)
    endif()

    if(MSVC)
        if(CLIB_ENABLE_TSAN)
            message(FATAL_ERROR "TSan is not supported by the MSVC configuration")
        endif()
        if(CLIB_ENABLE_UBSAN)
            message(FATAL_ERROR "UBSan is not supported by the MSVC configuration")
        endif()
        if(CLIB_ENABLE_ASAN)
            target_compile_options(${target} PRIVATE /fsanitize=address)
            target_link_options(${target} ${link_scope} /fsanitize=address)
        endif()
        return()
    endif()

    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        if(CLIB_ENABLE_ASAN OR CLIB_ENABLE_TSAN OR CLIB_ENABLE_UBSAN)
            message(
                FATAL_ERROR
                "Selected compiler does not have a configured sanitizer backend"
            )
        endif()
        return()
    endif()

    set(sanitizers)
    if(CLIB_ENABLE_ASAN AND CLIB_ENABLE_TSAN)
        message(FATAL_ERROR "ASan and TSan cannot be enabled together")
    endif()
    if(CLIB_ENABLE_ASAN)
        list(APPEND sanitizers address)
    endif()
    if(CLIB_ENABLE_TSAN)
        list(APPEND sanitizers thread)
    endif()
    if(CLIB_ENABLE_UBSAN)
        list(APPEND sanitizers undefined)
    endif()
    if(sanitizers)
        list(JOIN sanitizers "," sanitizer_list)
        target_compile_options(
            ${target}
            PRIVATE
                "-fsanitize=${sanitizer_list}"
                -fno-omit-frame-pointer
        )
        target_link_options(
            ${target}
            ${link_scope}
                "-fsanitize=${sanitizer_list}"
                -fno-omit-frame-pointer
        )
    endif()
endfunction()
