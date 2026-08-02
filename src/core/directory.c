#include "directory.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static int c_directory_compare (const void* left, const void* right)
{
    const char* const* leftValue = (const char* const*)left;
    const char* const* rightValue = (const char* const*)right;

    return c_str_compare (*leftValue, *rightValue);
}

int c_directory_create (const char* path)
{
    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _mkdir (path);
#else
    return mkdir (path, 0700);
#endif
}

int c_directory_remove (const char* path)
{
    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    return _rmdir (path);
#else
    return rmdir (path);
#endif
}

char** c_directory_list (const char* path, size_t* count)
{
    char** values = NULL;
    size_t size = 0;

    if (path == NULL || count == NULL) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32)
    {
        WIN32_FIND_DATAA data;
        HANDLE           handle;
        char*            pattern;
        size_t           pathSize = strlen (path);

        pattern = (char*)c_malloc (pathSize + 3);
        if (pattern == NULL) {
            errno = ENOMEM;
            return NULL;
        }
        memcpy (pattern, path, pathSize);
        if (pathSize != 0 && path[pathSize - 1] != '\\' && path[pathSize - 1] != '/') {
            pattern[pathSize++] = '\\';
        }
        pattern[pathSize++] = '*';
        pattern[pathSize] = '\0';
        handle = FindFirstFileA (pattern, &data);
        c_free (pattern);
        if (handle == INVALID_HANDLE_VALUE) {
            errno = ENOENT;
            return NULL;
        }
        do {
            char* value;

            if (strcmp (data.cFileName, ".") == 0 || strcmp (data.cFileName, "..") == 0) {
                continue;
            }
            value = c_strdup (data.cFileName);
            if (value == NULL) {
                c_strv_free (values, size);
                FindClose (handle);
                return NULL;
            }
            {
                char** resized = (char**)c_realloc_array (values, size + 1, sizeof (*values));

                if (resized == NULL) {
                    c_free (value);
                    c_strv_free (values, size);
                    FindClose (handle);
                    return NULL;
                }
                values = resized;
            }
            values[size++] = value;
        } while (FindNextFileA (handle, &data));
        FindClose (handle);
    }
#else
    {
        DIR*           directory = opendir (path);
        struct dirent* entry;

        if (directory == NULL) {
            return NULL;
        }
        while ((entry = readdir (directory)) != NULL) {
            char* value;

            if (strcmp (entry->d_name, ".") == 0 || strcmp (entry->d_name, "..") == 0) {
                continue;
            }
            value = c_strdup (entry->d_name);
            if (value == NULL) {
                c_strv_free (values, size);
                closedir (directory);
                return NULL;
            }
            {
                char** resized = (char**)c_realloc_array (values, size + 1, sizeof (*values));

                if (resized == NULL) {
                    c_free (value);
                    c_strv_free (values, size);
                    closedir (directory);
                    return NULL;
                }
                values = resized;
            }
            values[size++] = value;
        }
        if (closedir (directory) != 0) {
            c_strv_free (values, size);
            return NULL;
        }
    }
#endif
    if (size > 1) {
        qsort (values, size, sizeof (*values), c_directory_compare);
    }
    *count = size;
    return values;
}
