#if !defined(_WIN32)
/* NOLINTNEXTLINE(bugprone-reserved-identifier): POSIX environment declarations. */
#define _POSIX_C_SOURCE 200809L
#endif

#include "environment.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <stdlib.h>
#endif

static bool c_environment_valid_name (const char* name)
{
    return name != NULL && name[0] != '\0' && strchr (name, '=') == NULL;
}

char* c_environment_get (const char* name)
{
    if (!c_environment_valid_name (name)) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    {
        DWORD size = 256;
        char* buffer = (char*)c_malloc (size);

        if (buffer == NULL) {
            return NULL;
        }
        for (;;) {
            DWORD result = GetEnvironmentVariableA (name, buffer, size);

            if (result == 0) {
                if (GetLastError () == ERROR_ENVVAR_NOT_FOUND) {
                    c_free (buffer);
                    errno = ENOENT;
                    return NULL;
                }
                buffer[0] = '\0';
                return buffer;
            }
            if (result < size) {
                return buffer;
            }
            size = result + 1;
            {
                char* resized = (char*)c_realloc (buffer, size);

                if (resized == NULL) {
                    c_free (buffer);
                    return NULL;
                }
                buffer = resized;
            }
        }
    }
#else
    {
        const char* value = getenv (name);

        if (value == NULL) {
            errno = ENOENT;
            return NULL;
        }
        return c_strdup (value);
    }
#endif
}

int c_environment_set (const char* name, const char* value, bool overwrite)
{
    if (!c_environment_valid_name (name) || value == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (!overwrite) {
        char  marker;
        DWORD result;

        SetLastError (ERROR_SUCCESS);
        result = GetEnvironmentVariableA (name, &marker, 1);
        if (result != 0 || GetLastError () != ERROR_ENVVAR_NOT_FOUND) {
            return 0;
        }
    }
    if (!SetEnvironmentVariableA (name, value)) {
        errno = EIO;
        return -1;
    }
    return 0;
#else
    return setenv (name, value, overwrite ? 1 : 0);
#endif
}

int c_environment_unset (const char* name)
{
    if (!c_environment_valid_name (name)) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    if (!SetEnvironmentVariableA (name, NULL)) {
        if (GetLastError () == ERROR_ENVVAR_NOT_FOUND) {
            return 0;
        }
        errno = EIO;
        return -1;
    }
    return 0;
#else
    return unsetenv (name);
#endif
}
