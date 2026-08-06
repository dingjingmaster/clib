#include <clib/memory.h>
#include <clib/string-util.h>
#include <clib/system-info.h>
#include <clib/utils.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

int main (void)
{
    char* value;

    assert (c_system_get_user_name (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_real_name (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_home_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_temp_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_current_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_codeset (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_locale (&value) == 0 && value[0] != '\0');
    c_free (value);
    {
        bool isUtf8;

        assert (c_system_get_charset (&value, &isUtf8) == 0 && value[0] != '\0');
        c_free (value);
    }
    assert (c_system_get_console_charset (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_console_charset (&value) == 0 && value[0] != '\0');
    c_free (value);
    {
        char** values;
        size_t count;

        assert (c_system_get_language_names (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_language_names (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_system_get_locale_variants ("en_GB.UTF-8@euro", &values, &count) == 0 && count == 8);
        assert (strcmp (values[0], "en_GB.UTF-8@euro") == 0 && strcmp (values[7], "en") == 0);
        c_strv_free (values, count);
        assert (c_get_locale_variants ("en_GB.UTF-8@euro", &values, &count) == 0 && count == 8);
        assert (strcmp (values[0], "en_GB.UTF-8@euro") == 0 && strcmp (values[7], "en") == 0);
        c_strv_free (values, count);
    }
    assert (c_system_get_host_name (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_host_name (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_user_data_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_user_data_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_user_config_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_user_config_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_user_cache_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_user_cache_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_user_state_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_user_state_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
#if defined(_WIN32)
    assert (c_system_get_user_runtime_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_get_user_runtime_dir (&value) == 0 && value[0] != '\0');
    c_free (value);
#else
    if (c_system_get_user_runtime_dir (&value) == 0)
        c_free (value);
    else
        assert (errno == ENOENT);
    if (c_get_user_runtime_dir (&value) == 0)
        c_free (value);
    else
        assert (errno == ENOENT);
#endif
    {
        char** values;
        size_t count;

        assert (c_system_get_system_data_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_system_data_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_system_get_system_config_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_system_config_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
    }
    {
        char* osInfo;
#if defined(_WIN32)
        assert (c_system_get_os_info ("NAME", &osInfo) == -1 && errno == ENOTSUP);
#else
        assert (c_system_get_os_info ("NAME", &osInfo) == 0 && osInfo[0] != '\0');
        c_free (osInfo);
        assert (c_get_os_info ("NAME", &osInfo) == 0 && osInfo[0] != '\0');
        c_free (osInfo);
#endif
    }
    {
        char* special;
#if defined(_WIN32)
        assert (c_system_get_user_special_dir ("DESKTOP", &special) == -1 && errno == ENOTSUP);
#else
        if (c_system_get_user_special_dir ("DESKTOP", &special) == 0)
            c_free (special);
        else
            assert (errno == ENOENT);
        if (c_get_user_special_dir ("DESKTOP", &special) == 0)
            c_free (special);
        else
            assert (errno == ENOENT);
#endif
        errno = 0;
        assert (c_system_get_user_special_dir ("UNKNOWN", &special) == -1 && errno == EINVAL);
        errno = 0;
        assert (c_get_user_special_dir ("UNKNOWN", &special) == -1 && errno == EINVAL);
    }
    assert (c_system_set_program_name ("clib-test") == 0);
    assert (c_system_get_program_name (&value) == 0 && strcmp (value, "clib-test") == 0);
    c_free (value);
    assert (c_system_get_application_name (&value) == 0 && strcmp (value, "clib-test") == 0);
    c_free (value);
    assert (c_system_set_application_name ("clib-application") == 0);
    assert (c_system_get_application_name (&value) == 0 && strcmp (value, "clib-application") == 0);
    c_free (value);
    assert (c_system_set_application_name (NULL) == 0);
    assert (c_system_set_program_name (NULL) == 0);
    errno = 0;
    assert (c_system_get_program_name (&value) == -1 && errno == ENOENT);
    errno = 0;
    assert (c_system_set_program_name ("") == -1 && errno == EINVAL);
    assert (c_system_find_program_in_path ("sh", &value) == 0 && value[0] != '\0');
    c_free (value);
    errno = 0;
    assert (c_system_find_program_in_path ("clib-program-that-does-not-exist", &value) == -1 && errno == ENOENT);
    errno = 0;
    assert (c_system_get_home_dir (NULL) == -1 && errno == EINVAL);
    return 0;
}
