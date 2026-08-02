cmake_minimum_required(VERSION 3.20)

if(NOT DEFINED CLIB_LIBRARY OR CLIB_LIBRARY STREQUAL "")
    message(FATAL_ERROR "CLIB_LIBRARY is required")
endif()
if(NOT EXISTS "${CLIB_LIBRARY}")
    message(FATAL_ERROR "CLIB_LIBRARY does not exist: ${CLIB_LIBRARY}")
endif()
if(NOT DEFINED CLIB_PLATFORM OR CLIB_PLATFORM STREQUAL "")
    message(FATAL_ERROR "CLIB_PLATFORM is required")
endif()

set(
    expected_symbols
    c_ascii_from_double
    c_ascii_from_int64
    c_ascii_from_uint64
    c_ascii_to_double
    c_ascii_to_int64
    c_ascii_to_uint64
    c_array_append
    c_base64_decode
    c_base64_encode
    c_array_clear
    c_array_copy
    c_array_data
    c_array_data_mutable
    c_array_element_size
    c_array_free
    c_array_get
    c_array_get_mutable
    c_array_insert
    c_array_new
    c_array_new_capacity
    c_array_new_take
    c_array_prepend
    c_array_remove
    c_array_remove_fast
    c_array_remove_range
    c_array_reserve
    c_array_resize
    c_array_size
    c_array_to_data
    c_byte_array_append
    c_byte_array_capacity
    c_byte_array_clear
    c_byte_array_copy
    c_byte_array_data
    c_byte_array_data_mutable
    c_byte_array_free
    c_byte_array_get
    c_byte_array_insert
    c_byte_array_new
    c_byte_array_new_capacity
    c_byte_array_new_take
    c_byte_array_prepend
    c_byte_array_remove
    c_byte_array_remove_fast
    c_byte_array_remove_range
    c_byte_array_reserve
    c_byte_array_resize
    c_byte_array_size
    c_byte_array_to_bytes
    c_byte_array_to_data
    c_bytes_data
    c_bytes_compare
    c_bytes_equal
    c_bytes_hash
    c_bytes_new
    c_bytes_new_static
    c_bytes_new_take
    c_bytes_new_with_destroy
    c_bytes_ref
    c_bytes_region
    c_bytes_size
    c_bytes_slice
    c_bytes_unref
    c_charset_convert
    c_bytes_unref_to_data
    c_calloc
    c_malloc0
    c_checksum_hmac_sha256
    c_checksum_sha256
    c_error_cause
    c_error_clear
    c_error_code
    c_error_copy
    c_error_domain
    c_error_free
    c_error_matches
    c_error_message
    c_error_new
    c_environment_get
    c_environment_set
    c_environment_unset
    c_path_is_absolute
    c_path_join
    c_file_read_all
    c_file_write_all
    c_file_write_all_atomic
    c_file_size
    c_directory_list
    c_directory_create
    c_directory_create_parents
    c_directory_remove
    c_file_mapping_open
    c_file_mapping_data
    c_file_mapping_size
    c_file_mapping_free
    c_channel_open
    c_channel_read
    c_channel_write
    c_channel_close
    c_context_new
    c_context_invoke
    c_context_invoke_priority
    c_context_iteration
    c_context_iteration_timeout
    c_context_pending
    c_context_free
    c_main_loop_new
    c_main_loop_run
    c_main_loop_run_timeout
    c_main_loop_quit
    c_main_loop_free
    c_source_new_idle
    c_source_new_timeout
    c_source_new_periodic
    c_source_new_signal
    c_source_new_readable
    c_source_new_writable
    c_source_new_child
    c_source_destroy
    c_source_set_priority
    c_timezone_current_offset
    c_process_spawn
    c_process_spawn_with_environment
    c_process_spawn_with_pipes
    c_process_write_stdin
    c_process_read_stdout
    c_process_read_stderr
    c_process_read_stdout_timeout
    c_process_read_stderr_timeout
    c_process_close_stdin
    c_process_close_stdout
    c_process_close_stderr
    c_process_wait
    c_process_wait_timeout
    c_process_terminate
    c_process_is_running
    c_process_free
    c_error_propagate
    c_error_set
    c_error_wrap
    c_direct_equal
    c_direct_hash
    c_dataset_destroy
    c_dataset_foreach
    c_dataset_get_data
    c_dataset_remove_data
    c_dataset_set_data
    c_dataset_set_data_full
    c_free
    c_glob_match
    c_hook_append
    c_hook_append_check
    c_hook_destroy
    c_hook_id
    c_hook_list_free
    c_hook_list_invoke
    c_hook_list_invoke_check
    c_hook_list_new
    c_hook_ref
    c_hook_unref
    c_hostname_validate
    c_idna_to_ascii
    c_idna_to_unicode
    c_idna_uts46_to_ascii
    c_idna_uts46_to_unicode
    c_sort
    c_binary_search
    c_node_append
    c_node_child_position
    c_node_copy
    c_node_copy_deep
    c_node_data
    c_node_depth
    c_node_first_child
    c_node_free
    c_node_insert
    c_node_is_ancestor
    c_node_max_depth
    c_node_new
    c_node_next
    c_node_n_children
    c_node_nth_child
    c_node_n_nodes
    c_node_parent
    c_node_prepend
    c_node_previous
    c_node_root
    c_node_set_data
    c_node_traverse
    c_node_unlink
    c_sequence_append
    c_sequence_clear
    c_sequence_free
    c_sequence_get
    c_sequence_insert
    c_sequence_insert_sorted
    c_sequence_is_empty
    c_sequence_lower_bound
    c_sequence_move_range
    c_sequence_new
    c_sequence_prepend
    c_sequence_remove
    c_sequence_remove_range
    c_sequence_replace
    c_sequence_size
    c_sequence_sort
    c_sequence_steal
    c_sequence_swap
    c_sequence_upper_bound
    c_sequence_visit
    c_sequence_iterator_at
    c_sequence_iterator_first
    c_sequence_iterator_free
    c_sequence_iterator_get
    c_sequence_iterator_insert_after
    c_sequence_iterator_insert_before
    c_sequence_iterator_last
    c_sequence_iterator_new
    c_sequence_iterator_next
    c_sequence_iterator_position
    c_sequence_iterator_previous
    c_sequence_iterator_remove
    c_sequence_iterator_replace
    c_sequence_iterator_steal
    c_forward_list_clear
    c_forward_list_copy
    c_forward_list_find
    c_forward_list_find_with
    c_forward_list_free
    c_forward_list_front
    c_forward_list_front_node
    c_forward_list_insert_after
    c_forward_list_is_empty
    c_forward_list_new
    c_forward_list_node_data
    c_forward_list_node_next
    c_forward_list_pop_front
    c_forward_list_push_back
    c_forward_list_push_front
    c_forward_list_remove
    c_forward_list_remove_all
    c_forward_list_remove_node
    c_forward_list_reverse
    c_forward_list_size
    c_forward_list_steal_node
    c_forward_list_visit
    c_hash_table_add
    c_hash_table_clear
    c_hash_table_contains
    c_hash_table_copy
    c_hash_table_find
    c_hash_table_free
    c_hash_table_insert
    c_hash_table_is_empty
    c_hash_table_lookup
    c_hash_table_new
    c_hash_table_remove
    c_hash_table_remove_all
    c_hash_table_remove_if
    c_hash_table_replace
    c_hash_table_size
    c_hash_table_steal
    c_hash_table_steal_all
    c_hash_table_steal_if
    c_hash_table_visit
    c_hash_iterator_free
    c_hash_iterator_new
    c_hash_iterator_next
    c_hash_iterator_remove
    c_hash_iterator_replace
    c_hash_iterator_steal
    c_list_back
    c_list_back_node
    c_list_clear
    c_list_copy
    c_list_find
    c_list_find_with
    c_list_free
    c_list_front
    c_list_front_node
    c_list_insert_after
    c_list_insert_before
    c_list_is_empty
    c_list_new
    c_list_node_data
    c_list_node_next
    c_list_node_previous
    c_list_pop_back
    c_list_pop_front
    c_list_push_back
    c_list_push_front
    c_list_remove
    c_list_remove_all
    c_list_remove_node
    c_list_reverse
    c_list_size
    c_list_steal_node
    c_list_visit
    c_strdup_printf
    c_strdup_vprintf
    c_malloc
    c_malloc_array
    c_calloc_array
    c_memdup
    c_memzero
    c_pointer_array_append
    c_pointer_array_clear
    c_pointer_array_copy
    c_pointer_array_data
    c_pointer_array_extend
    c_pointer_array_extend_take
    c_pointer_array_find
    c_pointer_array_find_with
    c_pointer_array_free
    c_pointer_array_get
    c_pointer_array_insert
    c_pointer_array_new
    c_pointer_array_new_capacity
    c_pointer_array_new_take
    c_pointer_array_remove
    c_pointer_array_remove_fast
    c_pointer_array_remove_range
    c_pointer_array_reserve
    c_pointer_array_resize
    c_pointer_array_size
    c_pointer_array_steal
    c_pointer_array_steal_fast
    c_pointer_array_to_data
    c_pointer_array_visit
    c_quark_from_static_string
    c_quark_from_string
    c_quark_to_string
    c_quark_try_string
    c_queue_clear
    c_queue_copy
    c_queue_drop_at
    c_queue_drop_back
    c_queue_drop_front
    c_queue_find
    c_queue_find_with
    c_queue_free
    c_queue_is_empty
    c_queue_new
    c_queue_peek_at
    c_queue_peek_back
    c_queue_peek_front
    c_queue_pop_at
    c_queue_pop_back
    c_queue_pop_front
    c_queue_push_at
    c_queue_push_back
    c_queue_push_front
    c_queue_remove
    c_queue_remove_all
    c_queue_reverse
    c_queue_size
    c_queue_visit
    c_regex_free
    c_regex_match
    c_regex_match_captures
    c_regex_new
    c_scanner_free
    c_scanner_is_finished
    c_scanner_new
    c_scanner_next
    c_shell_parse_argv
    c_shell_quote
    c_shell_unquote
    c_markup_escape_text
    c_markup_parse
    c_key_file_free
    c_key_file_get_string
    c_key_file_has_group
    c_key_file_has_key
    c_key_file_load
    c_key_file_new
    c_key_file_set_string
    c_key_file_to_data
    c_bookmark_file_add_item
    c_bookmark_file_free
    c_bookmark_file_get_description
    c_bookmark_file_get_title
    c_bookmark_file_has_item
    c_bookmark_file_load
    c_bookmark_file_new
    c_bookmark_file_set_description
    c_bookmark_file_set_title
    c_bookmark_file_to_data
    c_option_parse
    c_mo_catalog_free
    c_mo_catalog_load
    c_mo_catalog_new
    c_mo_catalog_translate
    c_mo_catalog_translate_plural
    c_plural_index
    c_log_emit
    c_assert_check
    c_variant_get_boolean
    c_variant_get_child
    c_variant_get_int64
    c_variant_n_children
    c_variant_get_string
    c_variant_get_uint64
    c_variant_new_boolean
    c_variant_new_array
    c_variant_new_int64
    c_variant_new_string
    c_variant_new_tuple
    c_variant_new_uint64
    c_variant_ref
    c_variant_type
    c_variant_unref
    c_variant_builder_add
    c_variant_builder_end
    c_variant_builder_free
    c_variant_builder_new
    c_variant_iterator_free
    c_variant_iterator_new
    c_variant_iterator_next
    c_variant_from_binary
    c_variant_from_text
    c_variant_to_binary
    c_variant_to_text
    c_spin_lock_init
    c_spin_lock_lock
    c_spin_lock_try_lock
    c_spin_lock_unlock
    c_once_init
    c_once_call
    c_async_queue_new
    c_async_queue_free
    c_async_queue_push
    c_async_queue_try_pop
    c_async_queue_pop
    c_async_queue_pop_timeout
    c_async_queue_length
    c_async_queue_close
    c_async_queue_is_closed
    c_tls_key_new
    c_tls_key_free
    c_tls_get
    c_tls_set
    c_thread_self
    c_thread_equal
    c_thread_new
    c_thread_join
    c_thread_join_timeout
    c_thread_free
    c_thread_pool_new
    c_thread_pool_new_with_result
    c_time_monotonic_us
    c_time_real_us
    c_thread_pool_push
    c_thread_pool_push_priority
    c_thread_pool_pending
    c_thread_pool_cancel_pending
    c_thread_pool_close
    c_thread_pool_join
    c_thread_pool_join_timeout
    c_thread_pool_get_failure
    c_thread_pool_free
    c_random_free
    c_random_int_range
    c_random_new
    c_random_next_uint32
    c_random_next_uint64
    c_uuid_format
    c_uuid_generate_v4
    c_uuid_parse
    c_uri_parse
    c_uri_percent_decode
    c_uri_percent_encode
    c_utf8_decode
    c_utf8_encode
    c_utf8_count
    c_utf8_validate
    c_utf8_next
    c_utf8_previous
    c_utf8_grapheme_next
    c_utf8_word_next
    c_utf8_sentence_next
    c_utf8_validate_with_error
    c_unicode_is_noncharacter
    c_unicode_is_scalar
    c_unicode_is_whitespace
    c_unicode_is_pattern_whitespace
    c_unicode_is_bidi_control
    c_unicode_is_deprecated
    c_unicode_is_logical_order_exception
    c_unicode_is_prepended_concatenation_mark
    c_unicode_is_hex_digit
    c_unicode_is_regional_indicator
    c_unicode_is_unified_ideograph
    c_unicode_is_radical
    c_unicode_is_ideographic
    c_unicode_is_dash
    c_unicode_is_ascii_hex_digit
    c_unicode_is_hyphen
    c_unicode_is_quotation_mark
    c_unicode_is_modifier_combining_mark
    c_unicode_is_other_id_start
    c_unicode_is_other_id_continue
    c_unicode_is_other_default_ignorable
    c_unicode_is_ids_binary_operator
    c_unicode_is_ids_trinary_operator
    c_unicode_is_ids_unary_operator
    c_unicode_is_other_uppercase
    c_unicode_is_other_lowercase
    c_unicode_is_soft_dotted
    c_unicode_is_extended_pictographic
    c_unicode_is_id_compat_math_start
    c_unicode_is_id_compat_math_continue
    c_unicode_is_extender
    c_unicode_is_other_grapheme_extend
    c_unicode_is_sentence_terminal
    c_unicode_category
    c_unicode_to_uppercase
    c_unicode_to_lowercase
    c_unicode_to_titlecase
    c_unicode_is_pattern_syntax
    c_unicode_is_terminal_punctuation
    c_unicode_is_other_math
    c_unicode_is_other_alphabetic
    c_unicode_is_diacritic
    c_unicode_combining_class
    c_unicode_decompose
    c_unicode_compose
    c_unicode_normalize
    c_unicode_line_break_class
    c_unicode_east_asian_width
    c_unicode_bidi_class
    c_unicode_script
    c_unicode_grapheme_break_class
    c_unicode_indic_conjunct_break_class
    c_unicode_word_break_class
    c_unicode_sentence_break_class
    c_unicode_is_control
    c_unicode_is_format
    c_unicode_is_private_use
    c_unicode_get_digit_value
    c_unicode_is_line_break
    c_unicode_is_variation_selector
    c_unicode_is_join_control
    c_unicode_is_default_ignorable
    c_ref_count_compare
    c_ref_count_dec
    c_ref_count_inc
    c_ref_count_init
    c_ref_string_data
    c_ref_string_equal
    c_ref_string_intern
    c_ref_string_length
    c_ref_string_new
    c_ref_string_new_length
    c_ref_string_ref
    c_ref_string_unref
    c_realloc
    c_realloc_array
    c_atomic_ref_count_compare
    c_atomic_ref_count_dec
    c_atomic_ref_count_inc
    c_atomic_ref_count_init
    c_atomic_rc_box_alloc
    c_atomic_rc_box_alloc_zero
    c_atomic_rc_box_duplicate
    c_atomic_rc_box_ref
    c_atomic_rc_box_size
    c_atomic_rc_box_unref
    c_atomic_rc_box_unref_full
    c_rc_box_alloc
    c_rc_box_alloc_zero
    c_rc_box_duplicate
    c_rc_box_ref
    c_rc_box_size
    c_rc_box_unref
    c_rc_box_unref_full
    c_size_add_checked
    c_size_multiply_checked
    c_str_compare
    c_str_equal
    c_str_hash
    c_str_join
    c_str_split
    c_strdup
    c_strndup
    c_string_view_compare
    c_string_view_ends_with
    c_string_view_equal
    c_string_view_find
    c_string_view_from_cstr
    c_string_view_from_data
    c_string_view_rfind
    c_string_view_starts_with
    c_string_view_subview
    c_string_view_to_cstr
    c_string_view_trim_ascii
    c_tree_clear
    c_tree_contains
    c_tree_free
    c_tree_height
    c_tree_insert
    c_tree_is_empty
    c_tree_lookup
    c_tree_new
    c_tree_remove
    c_tree_replace
    c_tree_size
    c_tree_steal
    c_tree_visit
    c_tree_iterator_first
    c_tree_iterator_free
    c_tree_iterator_get
    c_tree_iterator_last
    c_tree_iterator_lower_bound
    c_tree_iterator_new
    c_tree_iterator_next
    c_tree_iterator_previous
    c_tree_iterator_remove
    c_tree_iterator_replace
    c_tree_iterator_seek
    c_tree_iterator_steal
    c_tree_iterator_upper_bound
    c_string_append
    c_string_append_char
    c_string_append_length
    c_string_append_printf
    c_string_append_vprintf
    c_string_array_append
    c_string_array_append_many
    c_string_array_append_take
    c_string_array_clear
    c_string_array_copy
    c_string_array_free
    c_string_array_get
    c_string_array_join
    c_string_array_new
    c_string_array_reserve
    c_string_array_size
    c_string_array_to_strv
    c_string_pool_clear
    c_string_pool_free
    c_string_pool_insert
    c_string_pool_insert_length
    c_string_pool_intern
    c_string_pool_intern_length
    c_string_pool_new
    c_string_ascii_lower
    c_string_ascii_upper
    c_string_assign
    c_string_assign_length
    c_string_capacity
    c_string_clear
    c_string_compare
    c_string_copy
    c_string_data
    c_string_equal
    c_string_erase
    c_string_free
    c_string_free_to_bytes
    c_string_free_to_data
    c_string_hash
    c_string_insert
    c_string_insert_char
    c_string_insert_length
    c_string_new
    c_string_new_capacity
    c_string_new_length
    c_string_new_take
    c_string_overwrite
    c_string_overwrite_length
    c_string_prepend
    c_string_prepend_length
    c_string_printf
    c_string_replace
    c_string_reserve
    c_string_resize
    c_string_size
    c_string_view
    c_string_vprintf
    c_strv_copy
    c_strv_free
    c_uint32_add_checked
    c_uint32_multiply_checked
    c_uint64_add_checked
    c_uint64_multiply_checked
    c_version_major
    c_version_minor
    c_version_patch
    c_version_string
)
list(SORT expected_symbols)

if(CLIB_PLATFORM STREQUAL "Windows")
    if(NOT DEFINED CLIB_DUMPBIN OR CLIB_DUMPBIN STREQUAL "")
        message(FATAL_ERROR "CLIB_DUMPBIN is required on Windows")
    endif()
    execute_process(
        COMMAND "${CLIB_DUMPBIN}" /nologo /exports "${CLIB_LIBRARY}"
        RESULT_VARIABLE tool_result
        OUTPUT_VARIABLE tool_output
        ERROR_VARIABLE tool_error
    )
elseif(CLIB_PLATFORM STREQUAL "Darwin")
    if(NOT DEFINED CLIB_NM OR CLIB_NM STREQUAL "")
        message(FATAL_ERROR "CLIB_NM is required on macOS")
    endif()
    execute_process(
        COMMAND "${CLIB_NM}" -gU "${CLIB_LIBRARY}"
        RESULT_VARIABLE tool_result
        OUTPUT_VARIABLE tool_output
        ERROR_VARIABLE tool_error
    )
else()
    if(NOT DEFINED CLIB_NM OR CLIB_NM STREQUAL "")
        message(FATAL_ERROR "CLIB_NM is required on Linux and Android")
    endif()
    execute_process(
        COMMAND "${CLIB_NM}" -D --defined-only "${CLIB_LIBRARY}"
        RESULT_VARIABLE tool_result
        OUTPUT_VARIABLE tool_output
        ERROR_VARIABLE tool_error
    )
endif()

if(NOT tool_result EQUAL 0)
    message(
        FATAL_ERROR
        "Export inspection failed with ${tool_result}:\n${tool_error}"
    )
endif()

string(REPLACE "\r\n" "\n" tool_output "${tool_output}")
string(REPLACE "\r" "\n" tool_output "${tool_output}")
string(REPLACE "\n" ";" output_lines "${tool_output}")

set(actual_symbols)
foreach(line IN LISTS output_lines)
    set(symbol "")
    if(CLIB_PLATFORM STREQUAL "Windows")
        if(
            line MATCHES
            "^[ \t]*[0-9]+[ \t]+[0-9A-Fa-f]+[ \t]+[0-9A-Fa-f]+[ \t]+([^ \t=]+)"
        )
            set(symbol "${CMAKE_MATCH_1}")
        endif()
    elseif(line MATCHES "[ \t]([^ \t]+)$")
        set(symbol "${CMAKE_MATCH_1}")
    endif()

    if(NOT symbol STREQUAL "")
        string(REGEX REPLACE "@.*$" "" symbol "${symbol}")
        if(CLIB_PLATFORM STREQUAL "Darwin")
            string(REGEX REPLACE "^_" "" symbol "${symbol}")
        endif()
        list(APPEND actual_symbols "${symbol}")
    endif()
endforeach()

list(REMOVE_DUPLICATES actual_symbols)
list(SORT actual_symbols)

set(allowed_elf_symbols __bss_start _edata _end _init _fini)
set(filtered_symbols)
set(unexpected_symbols)
foreach(symbol IN LISTS actual_symbols)
    list(FIND expected_symbols "${symbol}" expected_index)
    if(NOT expected_index EQUAL -1)
        list(APPEND filtered_symbols "${symbol}")
    elseif(CLIB_PLATFORM STREQUAL "Linux" OR CLIB_PLATFORM STREQUAL "Android")
        list(FIND allowed_elf_symbols "${symbol}" allowed_index)
        if(allowed_index EQUAL -1)
            list(APPEND unexpected_symbols "${symbol}")
        endif()
    else()
        list(APPEND unexpected_symbols "${symbol}")
    endif()
endforeach()
list(SORT filtered_symbols)
list(SORT unexpected_symbols)

if(NOT filtered_symbols STREQUAL expected_symbols OR unexpected_symbols)
    string(REPLACE ";" "\n  " expected_text "${expected_symbols}")
    string(REPLACE ";" "\n  " actual_text "${actual_symbols}")
    string(REPLACE ";" "\n  " unexpected_text "${unexpected_symbols}")
    message(
        FATAL_ERROR
        "Exported symbols do not match.\n"
        "Expected:\n  ${expected_text}\n"
        "Actual:\n  ${actual_text}\n"
        "Unexpected:\n  ${unexpected_text}"
    )
endif()

message(STATUS "Verified exported symbols: ${filtered_symbols}")
