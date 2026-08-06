#include <clib/directory.h>
#include <clib/environment.h>
#include <clib/memory.h>
#include <clib/path.h>
#include <clib/string-util.h>
#include <clib/system-info.h>
#include <clib/utils.h>

#include <assert.h>
#include <errno.h>
#include <string.h>

static void test_set_environment (const char* name, const char* value)
{
    if (value == NULL)
        assert (c_environment_unset (name) == 0);
    else
        assert (c_environment_set (name, value, true) == 0);
}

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
        char*  savedLanguage = c_environment_get ("LANGUAGE");
        char*  savedLcAll = c_environment_get ("LC_ALL");
        char*  savedLcCustom = c_environment_get ("CLIB_TEST_LANGUAGE_CATEGORY");
        char*  savedLang = c_environment_get ("LANG");

        assert (c_system_get_language_names (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_system_get_language_names (&values, NULL) == 0 && c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
        assert (c_get_language_names (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_language_names (&values, NULL) == 0 && c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
        assert (c_system_get_locale_variants ("en_GB.UTF-8@euro", &values, &count) == 0 && count == 8);
        assert (strcmp (values[0], "en_GB.UTF-8@euro") == 0 && strcmp (values[7], "en") == 0);
        c_strv_free (values, count);
        assert (c_system_get_locale_variants ("en_GB.UTF-8@euro", &values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 8);
        assert (strcmp (values[0], "en_GB.UTF-8@euro") == 0 && strcmp (values[7], "en") == 0);
        c_strfreev (values);
        assert (c_get_locale_variants ("en_GB.UTF-8@euro", &values, &count) == 0 && count == 8);
        assert (strcmp (values[0], "en_GB.UTF-8@euro") == 0 && strcmp (values[7], "en") == 0);
        c_strv_free (values, count);
        assert (c_get_locale_variants ("en_GB.UTF-8@euro", &values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 8);
        c_strfreev (values);
        test_set_environment ("LANGUAGE", NULL);
        test_set_environment ("LC_ALL", NULL);
        test_set_environment ("LANG", NULL);
        test_set_environment ("CLIB_TEST_LANGUAGE_CATEGORY", "fr_CA.UTF-8");
        assert (c_system_get_language_names_with_category ("CLIB_TEST_LANGUAGE_CATEGORY", &values, &count) == 0 &&
                count == 5);
        assert (strcmp (values[0], "fr_CA.UTF-8") == 0 && strcmp (values[1], "fr_CA") == 0 &&
                strcmp (values[2], "fr.UTF-8") == 0 && strcmp (values[3], "fr") == 0 && strcmp (values[4], "C") == 0);
        c_strv_free (values, count);
        assert (c_get_language_names_with_category ("CLIB_TEST_LANGUAGE_CATEGORY", &values, &count) == 0 && count == 5);
        c_strv_free (values, count);
        assert (c_get_language_names_with_category ("CLIB_TEST_LANGUAGE_CATEGORY", &values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 5);
        c_strfreev (values);
        test_set_environment ("CLIB_TEST_LANGUAGE_CATEGORY", NULL);
        assert (c_system_get_language_names_with_category ("CLIB_TEST_LANGUAGE_CATEGORY", &values, &count) == 0 &&
                count == 1 && strcmp (values[0], "C") == 0);
        c_strv_free (values, count);
        assert (c_system_get_language_names_with_category ("CLIB_TEST_LANGUAGE_CATEGORY", &values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) == 1 && strcmp (values[0], "C") == 0);
        c_strfreev (values);
        test_set_environment ("LANGUAGE", savedLanguage);
        test_set_environment ("LC_ALL", savedLcAll);
        test_set_environment ("CLIB_TEST_LANGUAGE_CATEGORY", savedLcCustom);
        test_set_environment ("LANG", savedLang);
        c_free (savedLanguage);
        c_free (savedLcAll);
        c_free (savedLcCustom);
        c_free (savedLang);
    }
    assert (c_system_get_host_name (&value) == 0 && value[0] != '\0');
    c_free (value);
    {
        int count;

        assert (c_system_get_num_processors (&count) == 0 && count >= 1);
        assert (c_get_num_processors (&count) == 0 && count >= 1);
        errno = 0;
        assert (c_system_get_num_processors (NULL) == -1 && errno == EINVAL);
    }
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
        assert (c_system_get_system_data_dirs (&values, NULL) == 0 && c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
        assert (c_get_system_data_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_system_data_dirs (&values, NULL) == 0 && c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
        assert (c_system_get_system_config_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_system_get_system_config_dirs (&values, NULL) == 0 &&
                c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
        assert (c_get_system_config_dirs (&values, &count) == 0 && count != 0);
        c_strv_free (values, count);
        assert (c_get_system_config_dirs (&values, NULL) == 0 && c_strv_length ((const char* const*)values) != 0);
        c_strfreev (values);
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
        {
            char* savedHome = c_environment_get ("HOME");
            char* savedConfigHome = c_environment_get ("XDG_CONFIG_HOME");
            char* temporaryRoot = NULL;
            char* temporaryHome = NULL;
            char* temporaryConfig = NULL;
            char* expected = NULL;

            assert (c_directory_create_temp (&temporaryRoot) == 0);
            temporaryHome = c_path_join (temporaryRoot, "home");
            temporaryConfig = c_path_join (temporaryRoot, "config");
            expected = c_path_join (temporaryHome, "Desktop");
            assert (temporaryHome != NULL && temporaryConfig != NULL && expected != NULL);
            assert (c_directory_create_parents (temporaryHome) == 0);
            assert (c_directory_create_parents (temporaryConfig) == 0);
            test_set_environment ("HOME", temporaryHome);
            test_set_environment ("XDG_CONFIG_HOME", temporaryConfig);
            assert (c_system_get_user_special_dir ("DESKTOP", &special) == 0 && strcmp (special, expected) == 0);
            c_free (special);
            test_set_environment ("HOME", savedHome);
            test_set_environment ("XDG_CONFIG_HOME", savedConfigHome);
            c_free (savedHome);
            c_free (savedConfigHome);
            c_free (temporaryHome);
            c_free (temporaryConfig);
            c_free (expected);
            assert (c_directory_remove_recursive (temporaryRoot) == 0);
            c_free (temporaryRoot);
        }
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
    assert (c_system_set_program_name_once ("clib-once") == true);
    assert (c_system_get_program_name (&value) == 0 && strcmp (value, "clib-once") == 0);
    c_free (value);
    assert (c_system_set_program_name_once ("clib-once-ignored") == false);
    assert (c_get_program_name (&value) == 0 && strcmp (value, "clib-once") == 0);
    c_free (value);
    assert (c_set_program_name (NULL) == 0);
    assert (c_set_program_name_once (NULL) == true);
    errno = 0;
    assert (c_get_program_name (&value) == -1 && errno == ENOENT);
    assert (c_set_program_name ("clib-test") == 0);
    assert (c_set_program_name_once ("clib-once-ignored") == false);
    assert (c_get_program_name (&value) == 0 && strcmp (value, "clib-test") == 0);
    c_free (value);
    assert (c_set_program_name (NULL) == 0);
    errno = 0;
    assert (c_system_set_program_name_once ("") == false && errno == EINVAL);
    errno = 0;
    assert (c_system_set_program_name ("") == -1 && errno == EINVAL);
    assert (c_system_find_program_in_path ("sh", &value) == 0 && value[0] != '\0');
    c_free (value);
    assert (c_system_get_current_dir (&value) == 0);
#if defined(_WIN32)
    {
        char* expected = c_path_join (value, ".\\system_info_static.exe");
        char* found;
        assert (expected != NULL);
        assert (c_system_find_program_in_path (".\\system_info_static.exe", &found) == 0 &&
                strcmp (found, expected) == 0);
        c_free (found);
        c_free (expected);
    }
#else
    {
        char* expected = c_path_join (value, "./system_info_static");
        char* found;
        assert (expected != NULL);
        assert (c_system_find_program_in_path ("./system_info_static", &found) == 0 && strcmp (found, expected) == 0);
        c_free (found);
        c_free (expected);
    }
#endif
    c_free (value);
    errno = 0;
    assert (c_system_find_program_in_path ("clib-program-that-does-not-exist", &value) == -1 && errno == ENOENT);
    errno = 0;
    assert (c_system_get_home_dir (NULL) == -1 && errno == EINVAL);
    return 0;
}
