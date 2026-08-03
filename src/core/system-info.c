#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX hostname declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "system-info.h"

#include "environment.h"
#include "memory.h"
#include "path.h"

#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

static int c_system_get_environment (const char* name, char** value)
{
    char* result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_environment_get (name);
    if (result == NULL)
        return -1;
    *value = result;
    return 0;
}

int c_system_get_user_name (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("USERNAME", value);
#else
    return c_system_get_environment ("USER", value);
#endif
}

int c_system_get_home_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("USERPROFILE", value);
#else
    return c_system_get_environment ("HOME", value);
#endif
}

int c_system_get_temp_dir (char** value)
{
#if defined(_WIN32)
    char*  result;
    DWORD  required;
    size_t capacity = 256;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        result = c_malloc (capacity);
        if (result == NULL)
            return -1;
        required = GetTempPathA ((DWORD)capacity, result);
        if (required == 0) {
            c_free (result);
            errno = EIO;
            return -1;
        }
        if (required < capacity) {
            *value = result;
            return 0;
        }
        c_free (result);
        if (capacity > (size_t)UINT32_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        capacity *= 2;
    }
#else
    if (c_system_get_environment ("TMPDIR", value) == 0)
        return 0;
    if (errno != ENOENT)
        return -1;
    *value = c_strdup ("/tmp");
    return *value == NULL ? -1 : 0;
#endif
}

int c_system_get_host_name (char** value)
{
#if defined(_WIN32)
    char  buffer[256];
    DWORD size = (DWORD)sizeof (buffer);

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!GetComputerNameA (buffer, &size)) {
        errno = EIO;
        return -1;
    }
    *value = c_malloc (size + 1);
    if (*value == NULL)
        return -1;
    memcpy (*value, buffer, size);
    (*value)[size] = '\0';
    return 0;
#else
    char buffer[256];

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (gethostname (buffer, sizeof (buffer)) != 0) {
        errno = EIO;
        return -1;
    }
    buffer[sizeof (buffer) - 1] = '\0';
    *value = c_strdup (buffer);
    return *value == NULL ? -1 : 0;
#endif
}

static int c_system_get_user_directory (const char* variable, const char* fallback, char** value)
{
    char* home;
    char* configured;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    configured = c_environment_get (variable);
    if (configured != NULL) {
        if (configured[0] != '\0') {
            *value = configured;
            return 0;
        }
        c_free (configured);
    } else if (errno != ENOENT) {
        return -1;
    }
#if defined(_WIN32)
    (void)fallback;
    errno = ENOENT;
    return -1;
#else
    if (c_system_get_home_dir (&home) != 0)
        return -1;
    configured = c_path_join (home, fallback);
    c_free (home);
    if (configured == NULL)
        return -1;
    *value = configured;
    return 0;
#endif
}

int c_system_get_user_data_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("APPDATA", value);
#else
    return c_system_get_user_directory ("XDG_DATA_HOME", ".local/share", value);
#endif
}

int c_system_get_user_config_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("APPDATA", value);
#else
    return c_system_get_user_directory ("XDG_CONFIG_HOME", ".config", value);
#endif
}

int c_system_get_user_cache_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("LOCALAPPDATA", value);
#else
    return c_system_get_user_directory ("XDG_CACHE_HOME", ".cache", value);
#endif
}

int c_system_get_user_runtime_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_temp_dir (value);
#else
    return c_system_get_environment ("XDG_RUNTIME_DIR", value);
#endif
}

int c_system_get_user_state_dir (char** value)
{
#if defined(_WIN32)
    return c_system_get_environment ("LOCALAPPDATA", value);
#else
    return c_system_get_user_directory ("XDG_STATE_HOME", ".local/state", value);
#endif
}

static int c_system_get_directory_list (const char* variable, const char* fallback, const char* separator,
                                        char*** values, size_t* count)
{
    char*  text;
    char** result;

    if (values == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    text = c_environment_get (variable);
    if (text == NULL) {
        if (errno != ENOENT)
            return -1;
        text = c_strdup (fallback);
        if (text == NULL)
            return -1;
    }
    if (text[0] == '\0') {
        c_free (text);
        text = c_strdup (fallback);
        if (text == NULL)
            return -1;
    }
    result = c_str_split (text, separator, 0, count);
    c_free (text);
    if (result == NULL)
        return -1;
    *values = result;
    return 0;
}

int c_system_get_system_data_dirs (char*** values, size_t* count)
{
#if defined(_WIN32)
    return c_system_get_directory_list ("PROGRAMDATA", "C:\\ProgramData", ";", values, count);
#else
    return c_system_get_directory_list ("XDG_DATA_DIRS", "/usr/local/share:/usr/share", ":", values, count);
#endif
}

int c_system_get_system_config_dirs (char*** values, size_t* count)
{
#if defined(_WIN32)
    return c_system_get_directory_list ("PROGRAMDATA", "C:\\ProgramData", ";", values, count);
#else
    return c_system_get_directory_list ("XDG_CONFIG_DIRS", "/etc/xdg", ":", values, count);
#endif
}
