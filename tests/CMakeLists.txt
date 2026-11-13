function(clib_add_dual_test test_name source)
    foreach(linkage IN ITEMS static shared)
        set(target_name "${test_name}_${linkage}")
        add_executable(${target_name} "${source}")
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
        add_test(NAME "${target_name}" COMMAND ${target_name})
    endforeach()
endfunction()

clib_add_dual_test(version test-version.c)
clib_add_dual_test(bytes test-bytes.c)
clib_add_dual_test(checksum test-checksum.c)
clib_add_dual_test(memory test-memory.c)
clib_add_dual_test(utility test-utility.c)
clib_add_dual_test(checked_math test-checked-math.c)
clib_add_dual_test(error test-error.c)
clib_add_dual_test(environment test-environment.c)
clib_add_dual_test(path test-path.c)
clib_add_dual_test(file test-file.c)
clib_add_dual_test(directory test-directory.c)
clib_add_dual_test(directory_iterator test-directory-iterator.c)
clib_add_dual_test(file_mapping test-file-mapping.c)
clib_add_dual_test(channel test-channel.c)
clib_add_dual_test(timezone test-timezone.c)
clib_add_dual_test(process test-process.c)
clib_add_dual_test(process_lock test-process-lock.c)
clib_add_dual_test(context test-context.c)
clib_add_dual_test(main_loop test-main-loop.c)
clib_add_dual_test(source test-source.c)
clib_add_dual_test(unix test-unix.c)
clib_add_dual_test(quark test-quark.c)
clib_add_dual_test(quark_thread test-quark-thread.c)
clib_add_dual_test(random test-random.c)
clib_add_dual_test(uuid test-uuid.c)
clib_add_dual_test(utf8 test-utf8.c)
clib_add_dual_test(unicode test-unicode.c)
clib_add_dual_test(ref_count test-ref-count.c)
clib_add_dual_test(ref_string test-ref-string.c)
clib_add_dual_test(rc_box test-rc-box.c)
clib_add_dual_test(string_view test-string-view.c)
clib_add_dual_test(string_util test-string-util.c)
clib_add_dual_test(strv_builder test-strv-builder.c)
clib_add_dual_test(string test-string.c)
clib_add_dual_test(string_chunk test-string-chunk.c)
clib_add_dual_test(string_array test-string-array.c)
clib_add_dual_test(string_pool test-string-pool.c)
clib_add_dual_test(format test-format.c)
clib_add_dual_test(glob test-glob.c)
clib_add_dual_test(hostname test-hostname.c)
clib_add_dual_test(idna test-idna.c)
clib_add_dual_test(regex test-regex.c)
clib_add_dual_test(uri test-uri.c)
clib_add_dual_test(scanner test-scanner.c)
clib_add_dual_test(shell test-shell.c)
clib_add_dual_test(markup test-markup.c)
clib_add_dual_test(key_file test-key-file.c)
clib_add_dual_test(bookmark_file test-bookmark-file.c)
clib_add_dual_test(option test-option.c)
clib_add_dual_test(mo test-mo.c)
clib_add_dual_test(plural test-plural.c)
clib_add_dual_test(log test-log.c)
clib_add_dual_test(ipc test-ipc.c)
clib_add_dual_test(assert test-assert.c)
clib_add_dual_test(backtrace test-backtrace.c)
clib_add_dual_test(system_info test-system-info.c)
clib_add_dual_test(debug test-debug.c)
clib_add_dual_test(variant test-variant.c)
clib_add_dual_test(variant_type test-variant-type.c)
clib_add_dual_test(variant_builder test-variant-builder.c)
clib_add_dual_test(variant_dict test-variant-dict.c)
clib_add_dual_test(variant_iterator test-variant-iterator.c)
clib_add_dual_test(variant_serialize test-variant-serialize.c)
clib_add_dual_test(variant_serialize_fuzz test-variant-serialize-fuzz.c)
clib_add_dual_test(json test-json.c)
clib_add_dual_test(date_time_extended test-date-time-extended.c)
clib_add_dual_test(variant_fuzz test-variant-fuzz.c)
clib_add_dual_test(spin_lock test-spin-lock.c)
clib_add_dual_test(atomic test-atomic.c)
clib_add_dual_test(bit_lock test-bit-lock.c)
clib_add_dual_test(bit test-bit.c)
clib_add_dual_test(sync test-sync.c)
clib_add_dual_test(timer test-timer.c)
clib_add_dual_test(date test-date.c)
clib_add_dual_test(date_time test-date-time.c)
clib_add_dual_test(time_zone test-time-zone.c)
clib_add_dual_test(path_buf test-path-buf.c)
clib_add_dual_test(wakeup test-wakeup.c)
clib_add_dual_test(poll test-poll.c)
clib_add_dual_test(once test-once.c)
clib_add_dual_test(async_queue test-async-queue.c)
clib_add_dual_test(tls test-tls.c)
clib_add_dual_test(thread test-thread.c)
clib_add_dual_test(thread_pool test-thread-pool.c)
clib_add_dual_test(time test-time.c)
clib_add_dual_test(ascii test-ascii.c)
clib_add_dual_test(array test-array.c)
clib_add_dual_test(base64 test-base64.c)
clib_add_dual_test(byte_array test-byte-array.c)
clib_add_dual_test(forward_list test-forward-list.c)
clib_add_dual_test(slist test-slist.c)
clib_add_dual_test(stdio test-stdio.c)
clib_add_dual_test(test test-test.c)
clib_add_dual_test(hash_table test-hash-table.c)
clib_add_dual_test(hash_iterator test-hash-iterator.c)
clib_add_dual_test(tree test-tree.c)
clib_add_dual_test(tree_iterator test-tree-iterator.c)
clib_add_dual_test(sequence test-sequence.c)
clib_add_dual_test(sequence_iterator test-sequence-iterator.c)
clib_add_dual_test(node test-node.c)
clib_add_dual_test(dataset test-dataset.c)
clib_add_dual_test(dataset_thread test-dataset-thread.c)
clib_add_dual_test(hook test-hook.c)
clib_add_dual_test(algorithm test-algorithm.c)
target_include_directories(sequence_static PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_include_directories(sequence_shared PRIVATE "${PROJECT_SOURCE_DIR}/src")
clib_add_dual_test(list test-list.c)
clib_add_dual_test(queue test-queue.c)
clib_add_dual_test(pointer_array test-pointer-array.c)
find_package(Threads REQUIRED)
foreach(linkage IN ITEMS static shared)
    target_link_libraries(quark_thread_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(dataset_thread_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(spin_lock_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(bit_lock_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(sync_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(once_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(async_queue_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(tls_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(thread_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(thread_pool_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(ref_count_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(ref_string_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(rc_box_${linkage} PRIVATE Threads::Threads)
    target_link_libraries(bytes_${linkage} PRIVATE Threads::Threads)
endforeach()
add_executable(internal_atomic test-internal-atomic.c)
target_include_directories(internal_atomic PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(internal_atomic PRIVATE clib::static Threads::Threads)
clib_apply_runtime(internal_atomic)
clib_apply_warnings(internal_atomic)
clib_apply_sanitizers(internal_atomic)
set_target_properties(
    internal_atomic
    PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
)
add_test(NAME internal_atomic COMMAND internal_atomic)
set_tests_properties(
    bytes_static
    bytes_shared
    error_static
    error_shared
    memory_static
    memory_shared
    rc_box_static
    rc_box_shared
    ref_string_static
    ref_string_shared
    PROPERTIES LABELS memory
)

foreach(header IN ITEMS
        ascii
        array
        base64
        byte-array
        checked-math
        bytes
        checksum
        clib
        error
        environment
        path
        file
        directory
        directory-iterator
        file_mapping
        channel
        timezone
        process
        process-lock
        context
        main-loop
        source
        unix
        stdio
        test
        format
        glib-compat
        glob
        pattern
        hostname
        idna
        regex
        uri
        scanner
        shell
        markup
        key_file
        bookmark_file
        option
        mo
        plural
        log
        ipc
        assert
        backtrace
        system-info
        utils
        hmac
        mapped-file
        slice
        trash-stack
        variant
        variant-type
        variant_builder
        variant_dict
        variant_iterator
        variant_serialize
        json
        spin_lock
        atomic
        bit_lock
        cond
        mutex
        rec-mutex
        rw-lock
        timer
        date
        date-time
        time-zone
        path-buf
        wakeup
        poll
        once
        async_queue
        tls
        thread
        thread_pool
        time
        forward-list
        hash-table
        hash-iterator
        tree
        tree-iterator
        sequence
        sequence-iterator
        node
        dataset
        hook
        algorithm
        bit
        debug
        list
        macro
        memory
        pointer-array
        quark
        queue
        random
        uuid
        utf8
        unicode
        rc-box
        ref-count
        ref-string
        string-util
        strv-builder
        string-chunk
        string-view
        string
        string-array
        string-pool
        types
        utility
        version)
    set(target_name "header_${header}")
    add_executable(${target_name} "headers/${header}.c")
    target_link_libraries(${target_name} PRIVATE clib::static)
    clib_apply_warnings(${target_name})
    clib_apply_sanitizers(${target_name})
    set_target_properties(
        ${target_name}
        PROPERTIES
            C_STANDARD 99
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
    )
    add_test(NAME "${target_name}" COMMAND ${target_name})
endforeach()

foreach(linkage IN ITEMS static shared)
    set(target_name "consumer_cpp_${linkage}")
    add_executable(${target_name} consumer-cpp.cpp)
    target_link_libraries(${target_name} PRIVATE "clib::${linkage}")
    clib_apply_runtime(${target_name})
    clib_apply_warnings(${target_name})
    clib_apply_sanitizers(${target_name})
    set_target_properties(
        ${target_name}
        PROPERTIES
            CXX_STANDARD 11
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
    )
    add_test(NAME "${target_name}" COMMAND ${target_name})
endforeach()

if(MSVC)
    find_program(CLIB_DUMPBIN dumpbin)
    if(NOT CLIB_DUMPBIN)
        message(FATAL_ERROR "dumpbin is required when BUILD_TESTING=ON")
    endif()
endif()

add_test(
    NAME exports_shared
    COMMAND
        "${CMAKE_COMMAND}"
        "-DCLIB_LIBRARY=$<TARGET_FILE:clib_shared>"
        "-DCLIB_PLATFORM=${CMAKE_SYSTEM_NAME}"
        "-DCLIB_NM=${CMAKE_NM}"
        "-DCLIB_DUMPBIN=${CLIB_DUMPBIN}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check-exports.cmake"
)

add_test(
    NAME install_consumer
    COMMAND
        "${CMAKE_COMMAND}"
        "-DCLIB_SOURCE_DIR=${PROJECT_SOURCE_DIR}"
        "-DCLIB_BINARY_DIR=${PROJECT_BINARY_DIR}"
        "-DCLIB_TEST_ROOT=${PROJECT_BINARY_DIR}/install-consumer"
        "-DCLIB_GENERATOR=${CMAKE_GENERATOR}"
        "-DCLIB_CONFIG=$<CONFIG>"
        "-DCLIB_SHARED_DIR=$<TARGET_FILE_DIR:clib_shared>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/run-install-consumer.cmake"
)
