#ifndef CLIB_UTILS_H
#define CLIB_UTILS_H

#include <clib/macro.h>

#include <stdbool.h>
#include <stddef.h>

C_BEGIN_EXTERN_C

C_API int  c_get_user_name (char** value);
C_API int  c_get_real_name (char** value);
C_API int  c_get_home_dir (char** value);
C_API int  c_get_host_name (char** value);
C_API int  c_get_num_processors (int* value);
C_API int  c_get_tmp_dir (char** value);
C_API int  c_get_current_dir (char** value);
C_API int  c_get_codeset (char** value);
C_API int  c_get_locale (char** value);
C_API int  c_get_charset (char** value, bool* isUtf8);
C_API int  c_get_console_charset (char** value);
C_API int  c_get_language_names (char*** values, size_t* count);
C_API int  c_get_language_names_with_category (const char* category, char*** values, size_t* count);
C_API int  c_get_locale_variants (const char* locale, char*** values, size_t* count);
C_API int  c_get_user_data_dir (char** value);
C_API int  c_get_user_config_dir (char** value);
C_API int  c_get_user_cache_dir (char** value);
C_API int  c_get_user_runtime_dir (char** value);
C_API int  c_get_user_state_dir (char** value);
C_API int  c_get_system_data_dirs (char*** values, size_t* count);
C_API int  c_get_system_config_dirs (char*** values, size_t* count);
C_API int  c_get_os_info (const char* key, char** value);
C_API int  c_get_user_special_dir (const char* name, char** value);
C_API int  c_get_program_name (char** value);
C_API int  c_set_program_name (const char* name);
C_API bool c_set_program_name_once (const char* name);
C_API int  c_get_application_name (char** value);
C_API int  c_set_application_name (const char* name);
C_API int  c_find_program_in_path (const char* program, char** path);

C_END_EXTERN_C

#endif
