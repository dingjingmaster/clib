#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX hostname declaration. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "system-info.h"

#include "environment.h"
#include "file.h"
#include "memory.h"
#include "path.h"

#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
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

int c_system_get_os_info (const char* key, char** value)
{
#if defined(_WIN32)
    (void)key;
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    const char* paths[] = {"/etc/os-release", "/usr/lib/os-release"};
    char*       data = NULL;
    size_t      size = 0;
    size_t      pathIndex;
    size_t      lineStart;
    size_t      lineEnd;

    if (key == NULL || key[0] == '\0' || strchr (key, '=') != NULL || strchr (key, '\n') != NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (pathIndex = 0; pathIndex < sizeof (paths) / sizeof (paths[0]); ++pathIndex) {
        if (c_file_read_all (paths[pathIndex], (void**)&data, &size) == 0)
            break;
        if (errno != ENOENT)
            return -1;
    }
    if (pathIndex == sizeof (paths) / sizeof (paths[0])) {
        errno = ENOENT;
        return -1;
    }
    lineStart = 0;
    while (lineStart < size) {
        size_t equals;
        size_t valueStart;
        size_t valueEnd;

        lineEnd = lineStart;
        while (lineEnd < size && data[lineEnd] != '\n')
            ++lineEnd;
        equals = lineStart;
        while (equals < lineEnd && data[equals] != '=')
            ++equals;
        if (equals != lineEnd && equals - lineStart == strlen (key) &&
            memcmp (data + lineStart, key, equals - lineStart) == 0) {
            valueStart = equals + 1;
            valueEnd = lineEnd;
            if (valueEnd > valueStart && data[valueEnd - 1] == '\r')
                --valueEnd;
            if (valueEnd - valueStart >= 2 && ((data[valueStart] == '"' && data[valueEnd - 1] == '"') ||
                                               (data[valueStart] == '\'' && data[valueEnd - 1] == '\''))) {
                ++valueStart;
                --valueEnd;
            }
            *value = c_strndup (data + valueStart, valueEnd - valueStart);
            c_free (data);
            return *value == NULL ? -1 : 0;
        }
        lineStart = lineEnd == size ? size : lineEnd + 1;
    }
    c_free (data);
    errno = ENOENT;
    return -1;
#endif
}

int c_system_get_user_special_dir (const char* name, char** value)
{
#if defined(_WIN32)
    (void)name;
    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    static const char* names[] = {"DESKTOP",  "DOCUMENTS",   "DOWNLOAD",  "MUSIC",
                                  "PICTURES", "PUBLICSHARE", "TEMPLATES", "VIDEOS"};
    char               variable[64];
    char*              configHome;
    char*              home;
    char*              configPath;
    char*              data = NULL;
    size_t             dataSize = 0;
    size_t             index;
    size_t             lineStart;

    if (name == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < sizeof (names) / sizeof (names[0]); ++index)
        if (strcmp (name, names[index]) == 0)
            break;
    if (index == sizeof (names) / sizeof (names[0])) {
        errno = EINVAL;
        return -1;
    }
    (void)snprintf (variable, sizeof (variable), "XDG_%s_DIR", name);
    configHome = c_environment_get ("XDG_CONFIG_HOME");
    if (configHome != NULL && configHome[0] == '\0') {
        c_free (configHome);
        configHome = NULL;
        errno = ENOENT;
    }
    if (configHome == NULL) {
        if (errno != ENOENT)
            return -1;
        if (c_system_get_home_dir (&home) != 0)
            return -1;
        configHome = c_path_join (home, ".config");
        c_free (home);
        if (configHome == NULL)
            return -1;
    }
    configPath = c_path_join (configHome, "user-dirs.dirs");
    c_free (configHome);
    if (configPath == NULL)
        return -1;
    if (c_file_read_all (configPath, (void**)&data, &dataSize) != 0) {
        c_free (configPath);
        return -1;
    }
    c_free (configPath);
    lineStart = 0;
    while (lineStart < dataSize) {
        size_t lineEnd = lineStart;
        size_t equals;
        size_t valueStart;
        size_t valueEnd;

        while (lineEnd < dataSize && data[lineEnd] != '\n')
            ++lineEnd;
        equals = lineStart;
        while (equals < lineEnd && data[equals] != '=')
            ++equals;
        if (equals - lineStart == strlen (variable) && memcmp (data + lineStart, variable, equals - lineStart) == 0 &&
            equals < lineEnd) {
            valueStart = equals + 1;
            valueEnd = lineEnd;
            if (valueEnd > valueStart && data[valueEnd - 1] == '\r')
                --valueEnd;
            if (valueEnd - valueStart >= 2 && data[valueStart] == '"' && data[valueEnd - 1] == '"') {
                ++valueStart;
                --valueEnd;
            }
            if (valueEnd - valueStart >= 5 && memcmp (data + valueStart, "$HOME", 5) == 0 &&
                (valueEnd - valueStart == 5 || data[valueStart + 5] == '/')) {
                char* suffix;

                if (c_system_get_home_dir (&home) != 0) {
                    c_free (data);
                    return -1;
                }
                suffix = c_strndup (
                    data + valueStart + 5 + ((valueStart + 5 < valueEnd && data[valueStart + 5] == '/') ? 1 : 0),
                    valueEnd - valueStart - 5 - ((valueStart + 5 < valueEnd && data[valueStart + 5] == '/') ? 1 : 0));
                configPath = suffix == NULL ? NULL : c_path_join (home, suffix);
                c_free (suffix);
                c_free (home);
                c_free (data);
                if (configPath == NULL)
                    return -1;
                *value = configPath;
                return 0;
            }
            *value = c_strndup (data + valueStart, valueEnd - valueStart);
            c_free (data);
            return *value == NULL ? -1 : 0;
        }
        lineStart = lineEnd == dataSize ? dataSize : lineEnd + 1;
    }
    c_free (data);
    errno = ENOENT;
    return -1;
#endif
}
