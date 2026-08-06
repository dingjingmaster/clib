#include "utils.h"

#include "system-info.h"

#define C_UTILS_FORWARD(name, target)                                                                                  \
    int name (char** value)                                                                                            \
    {                                                                                                                  \
        return target (value);                                                                                         \
    }

C_UTILS_FORWARD (c_get_user_name, c_system_get_user_name)
C_UTILS_FORWARD (c_get_real_name, c_system_get_real_name)
C_UTILS_FORWARD (c_get_home_dir, c_system_get_home_dir)
C_UTILS_FORWARD (c_get_host_name, c_system_get_host_name)
C_UTILS_FORWARD (c_get_tmp_dir, c_system_get_temp_dir)
C_UTILS_FORWARD (c_get_current_dir, c_system_get_current_dir)
C_UTILS_FORWARD (c_get_codeset, c_system_get_codeset)
C_UTILS_FORWARD (c_get_locale, c_system_get_locale)
C_UTILS_FORWARD (c_get_console_charset, c_system_get_console_charset)
C_UTILS_FORWARD (c_get_user_data_dir, c_system_get_user_data_dir)
C_UTILS_FORWARD (c_get_user_config_dir, c_system_get_user_config_dir)
C_UTILS_FORWARD (c_get_user_cache_dir, c_system_get_user_cache_dir)
C_UTILS_FORWARD (c_get_user_runtime_dir, c_system_get_user_runtime_dir)
C_UTILS_FORWARD (c_get_user_state_dir, c_system_get_user_state_dir)

#undef C_UTILS_FORWARD

#define C_UTILS_FORWARD_STRV(name, target)                                                                             \
    int name (char*** values, size_t* count)                                                                           \
    {                                                                                                                  \
        return target (values, count);                                                                                 \
    }

C_UTILS_FORWARD_STRV (c_get_system_data_dirs, c_system_get_system_data_dirs)
C_UTILS_FORWARD_STRV (c_get_system_config_dirs, c_system_get_system_config_dirs)
C_UTILS_FORWARD_STRV (c_get_language_names, c_system_get_language_names)

#undef C_UTILS_FORWARD_STRV

int c_get_num_processors (int* value)
{
    return c_system_get_num_processors (value);
}

int c_get_charset (char** value, bool* isUtf8)
{
    return c_system_get_charset (value, isUtf8);
}

int c_get_os_info (const char* key, char** value)
{
    return c_system_get_os_info (key, value);
}

int c_get_user_special_dir (const char* name, char** value)
{
    return c_system_get_user_special_dir (name, value);
}

int c_get_locale_variants (const char* locale, char*** values, size_t* count)
{
    return c_system_get_locale_variants (locale, values, count);
}

int c_get_language_names_with_category (const char* category, char*** values, size_t* count)
{
    return c_system_get_language_names_with_category (category, values, count);
}

int c_get_program_name (char** value)
{
    return c_system_get_program_name (value);
}

int c_set_program_name (const char* name)
{
    return c_system_set_program_name (name);
}

bool c_set_program_name_once (const char* name)
{
    return c_system_set_program_name_once (name);
}

int c_get_application_name (char** value)
{
    return c_system_get_application_name (value);
}

int c_set_application_name (const char* name)
{
    return c_system_set_application_name (name);
}

int c_find_program_in_path (const char* program, char** path)
{
    return c_system_find_program_in_path (program, path);
}
