#if !defined(_WIN32)
#ifndef _DARWIN_C_SOURCE
#define _DARWIN_C_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L
#endif

#include "directory.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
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

struct _CDirectory
{
#if defined(_WIN32)
    HANDLE           handle;
    WIN32_FIND_DATAA data;
    char*            pattern;
    bool             first;
    bool             finished;
#else
    DIR* handle;
#endif
};

CDirectory* c_directory_open (const char* path)
{
    CDirectory* directory;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return NULL;
    }
    directory = (CDirectory*)c_calloc (1, sizeof (*directory));
    if (directory == NULL) {
        return NULL;
    }
#if defined(_WIN32)
    {
        char*  pattern;
        size_t pathSize = strlen (path);

        pattern = (char*)c_malloc (pathSize + 3);
        if (pattern == NULL) {
            c_free (directory);
            return NULL;
        }
        memcpy (pattern, path, pathSize);
        if (pathSize != 0 && path[pathSize - 1] != '\\' && path[pathSize - 1] != '/') {
            pattern[pathSize++] = '\\';
        }
        pattern[pathSize++] = '*';
        pattern[pathSize] = '\0';
        directory->handle = FindFirstFileA (pattern, &directory->data);
        if (directory->handle == INVALID_HANDLE_VALUE) {
            c_free (pattern);
            c_free (directory);
            errno = ENOENT;
            return NULL;
        }
        directory->pattern = pattern;
        directory->first = true;
    }
#else
    directory->handle = opendir (path);
    if (directory->handle == NULL) {
        c_free (directory);
        return NULL;
    }
#endif
    return directory;
}

int c_directory_next (CDirectory* directory, const char** name)
{
    if (directory == NULL || name == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    while (!directory->finished) {
        if (!directory->first && !FindNextFileA (directory->handle, &directory->data)) {
            directory->finished = true;
            if (GetLastError () != ERROR_NO_MORE_FILES) {
                errno = EIO;
                return -1;
            }
            return 0;
        }
        directory->first = false;
        if (strcmp (directory->data.cFileName, ".") == 0 || strcmp (directory->data.cFileName, "..") == 0) {
            continue;
        }
        *name = directory->data.cFileName;
        return 1;
    }
    return 0;
#else
    for (;;) {
        struct dirent* entry;

        errno = 0;
        entry = readdir (directory->handle);
        if (entry == NULL) {
            return errno == 0 ? 0 : -1;
        }
        if (strcmp (entry->d_name, ".") == 0 || strcmp (entry->d_name, "..") == 0) {
            continue;
        }
        *name = entry->d_name;
        return 1;
    }
#endif
}

int c_directory_rewind (CDirectory* directory)
{
    if (directory == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    FindClose (directory->handle);
    directory->handle = FindFirstFileA (directory->pattern, &directory->data);
    if (directory->handle == INVALID_HANDLE_VALUE) {
        directory->finished = true;
        errno = EIO;
        return -1;
    }
    directory->first = true;
    directory->finished = false;
#else
    rewinddir (directory->handle);
#endif
    return 0;
}

void c_directory_free (CDirectory* directory)
{
    if (directory == NULL) {
        return;
    }
#if defined(_WIN32)
    FindClose (directory->handle);
    c_free (directory->pattern);
#else
    closedir (directory->handle);
#endif
    c_free (directory);
}

static int c_directory_compare (const void* left, const void* right)
{
    const char* const* leftValue = (const char* const*)left;
    const char* const* rightValue = (const char* const*)right;

    return c_str_compare (*leftValue, *rightValue);
}

int c_directory_create (const char* path)
{
    return c_directory_create_with_mode (path, 0700U);
}

int c_directory_create_with_mode (const char* path, unsigned int mode)
{
    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    (void)mode;
    return _mkdir (path);
#else
    return mkdir (path, (mode_t)mode);
#endif
}

static int c_directory_ensure (const char* path, unsigned int mode)
{
    if (c_directory_create_with_mode (path, mode) == 0) {
        return 0;
    }
    if (errno != EEXIST) {
        return -1;
    }
#if defined(_WIN32)
    {
        DWORD attributes = GetFileAttributesA (path);

        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            return 0;
        }
    }
#else
    {
        struct stat status;

        if (stat (path, &status) == 0 && S_ISDIR (status.st_mode)) {
            return 0;
        }
    }
#endif
    errno = EEXIST;
    return -1;
}

int c_directory_create_parents (const char* path)
{
    return c_directory_create_parents_with_mode (path, 0700U);
}

int c_directory_create_parents_with_mode (const char* path, unsigned int mode)
{
    char* buffer;
    char* cursor;

    if (path == NULL || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }
    buffer = c_strdup (path);
    if (buffer == NULL) {
        return -1;
    }
    for (cursor = buffer; *cursor != '\0'; ++cursor) {
#if defined(_WIN32)
        bool separator = *cursor == '\\' || *cursor == '/';
#else
        bool separator = *cursor == '/';
#endif

        if (separator) {
            char saved = *cursor;

            *cursor = '\0';
#if defined(_WIN32)
            if (!(cursor == buffer + 2 && buffer[1] == ':') && buffer[0] != '\0' &&
                c_directory_ensure (buffer, mode) != 0) {
#else
            if (buffer[0] != '\0' && c_directory_ensure (buffer, mode) != 0) {
#endif
                c_free (buffer);
                return -1;
            }
            *cursor = saved;
        }
    }
    if (c_directory_ensure (buffer, mode) != 0) {
        c_free (buffer);
        return -1;
    }
    c_free (buffer);
    return 0;
}

int c_directory_create_temp (char** path)
{
    if (path == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32)
    {
        char         temporaryPath[MAX_PATH + 1];
        char*        candidate;
        DWORD        pathSize;
        static LONG  counter;
        size_t       prefixSize;
        unsigned int attempt;

        pathSize = GetTempPathA ((DWORD)sizeof (temporaryPath), temporaryPath);
        if (pathSize == 0 || pathSize >= sizeof (temporaryPath)) {
            errno = EIO;
            return -1;
        }
        prefixSize = (size_t)pathSize;
        if (temporaryPath[prefixSize - 1] != '\\' && temporaryPath[prefixSize - 1] != '/') {
            temporaryPath[prefixSize++] = '\\';
            temporaryPath[prefixSize] = '\0';
        }
        candidate = (char*)c_malloc (prefixSize + 32);
        if (candidate == NULL) {
            return -1;
        }
        for (attempt = 0; attempt < 100; ++attempt) {
            unsigned long value = (unsigned long)InterlockedIncrement (&counter);

            if (snprintf (candidate, prefixSize + 32, "%sclib-dir-%lu", temporaryPath, value) < 0) {
                c_free (candidate);
                errno = EIO;
                return -1;
            }
            if (CreateDirectoryA (candidate, NULL) != 0) {
                *path = candidate;
                return 0;
            }
            if (GetLastError () != ERROR_ALREADY_EXISTS) {
                c_free (candidate);
                errno = EIO;
                return -1;
            }
        }
        c_free (candidate);
        errno = EEXIST;
        return -1;
    }
#else
    {
        static const char suffix[] = "clib-dir-XXXXXX";
        const char*       temporaryPath = getenv ("TMPDIR");
        char*             candidate;
        size_t            pathSize;
        size_t            suffixSize = sizeof (suffix);

        if (temporaryPath == NULL || temporaryPath[0] == '\0') {
            temporaryPath = "/tmp";
        }
        pathSize = strlen (temporaryPath);
        if (pathSize > SIZE_MAX - suffixSize - 2) {
            errno = ENAMETOOLONG;
            return -1;
        }
        candidate = (char*)c_malloc (pathSize + suffixSize + 2);
        if (candidate == NULL) {
            return -1;
        }
        memcpy (candidate, temporaryPath, pathSize);
        if (pathSize != 0 && candidate[pathSize - 1] != '/') {
            candidate[pathSize++] = '/';
        }
        memcpy (candidate + pathSize, suffix, suffixSize);
        if (mkdtemp (candidate) == NULL) {
            c_free (candidate);
            return -1;
        }
        *path = candidate;
        return 0;
    }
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

static bool c_directory_path_safe (const char* path)
{
    const char* cursor;
    const char* component;
    size_t      length;
    if (path == NULL || path[0] == '\0')
        return false;
    length = strlen (path);
    while (length > 1 && (path[length - 1] == '/' || path[length - 1] == '\\'))
        --length;
#if defined(_WIN32)
    if (length == 1 && (path[0] == '/' || path[0] == '\\'))
        return false;
    if (length == 2 && path[1] == ':' && ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')))
        return false;
#else
    if (length == 1 && path[0] == '/')
        return false;
#endif
    component = path;
    for (cursor = path; cursor <= path + length; ++cursor) {
        bool delimiter = cursor == path + length || *cursor == '/' || *cursor == '\\' || *cursor == '\0';
        if (!delimiter)
            continue;
        if (cursor == component) {
            component = cursor + 1;
            continue;
        }
        if ((size_t)(cursor - component) == 1 && component[0] == '.')
            return false;
        if ((size_t)(cursor - component) == 2 && component[0] == '.' && component[1] == '.')
            return false;
        component = cursor + 1;
    }
    return true;
}

static char* c_directory_join (const char* parent, const char* name)
{
    size_t parentSize = strlen (parent);
    size_t nameSize = strlen (name);
    bool   separator = parentSize != 0 && parent[parentSize - 1] != '/' && parent[parentSize - 1] != '\\';
    size_t size;
    char*  result;
    if (parentSize > SIZE_MAX - nameSize - (separator ? 2 : 1)) {
        errno = EOVERFLOW;
        return NULL;
    }
    size = parentSize + nameSize + (separator ? 1 : 0);
    result = (char*)c_malloc (size + 1);
    if (result == NULL)
        return NULL;
    memcpy (result, parent, parentSize);
    if (separator)
        result[parentSize++] =
#if defined(_WIN32)
            '\\';
#else
            '/';
#endif
    memcpy (result + parentSize, name, nameSize);
    result[size] = '\0';
    return result;
}

#if defined(_WIN32)
static int c_directory_remove_recursive_impl (const char* path)
{
    WIN32_FIND_DATAA data;
    HANDLE           handle;
    char*            pattern;
    int              result = 0;
    pattern = c_directory_join (path, "*");
    if (pattern == NULL)
        return -1;
    handle = FindFirstFileA (pattern, &data);
    c_free (pattern);
    if (handle == INVALID_HANDLE_VALUE) {
        errno = ENOENT;
        return -1;
    }
    do {
        char* child;
        if (strcmp (data.cFileName, ".") == 0 || strcmp (data.cFileName, "..") == 0)
            continue;
        child = c_directory_join (path, data.cFileName);
        if (child == NULL) {
            result = -1;
            break;
        }
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 &&
            (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0)
            result = c_directory_remove_recursive_impl (child);
        else if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            result = RemoveDirectoryA (child) != 0 ? 0 : -1;
        else
            result = DeleteFileA (child) != 0 ? 0 : -1;
        c_free (child);
        if (result != 0) {
            errno = EIO;
            break;
        }
    } while (FindNextFileA (handle, &data));
    FindClose (handle);
    if (result == 0 && RemoveDirectoryA (path) == 0)
        result = -1;
    if (result != 0 && errno == 0)
        errno = EIO;
    return result;
}
#else
static int c_directory_remove_recursive_impl (const char* path)
{
    DIR*           directory;
    struct dirent* entry;
    int            result = 0;
    directory = opendir (path);
    if (directory == NULL)
        return -1;
    for (;;) {
        char*       child;
        struct stat status;
        errno = 0;
        entry = readdir (directory);
        if (entry == NULL)
            break;
        if (strcmp (entry->d_name, ".") == 0 || strcmp (entry->d_name, "..") == 0)
            continue;
        child = c_directory_join (path, entry->d_name);
        if (child == NULL) {
            result = -1;
            break;
        }
        if (lstat (child, &status) != 0)
            result = -1;
        else if (S_ISDIR (status.st_mode))
            result = c_directory_remove_recursive_impl (child);
        else
            result = unlink (child);
        c_free (child);
        if (result != 0)
            break;
    }
    if (result == 0 && errno != 0)
        result = -1;
    closedir (directory);
    if (result == 0 && rmdir (path) != 0)
        result = -1;
    return result;
}
#endif

int c_directory_remove_recursive (const char* path)
{
    if (!c_directory_path_safe (path)) {
        errno = EINVAL;
        return -1;
    }
    return c_directory_remove_recursive_impl (path);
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
