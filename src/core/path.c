#include "path.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/path-buf.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#else
#include <unistd.h>
#endif

bool c_path_is_absolute (const char* path)
{
    if (path == NULL || path[0] == '\0') {
        return false;
    }
#if defined(_WIN32)
    return (path[0] >= 'A' && path[0] <= 'Z' && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) ||
           (path[0] >= 'a' && path[0] <= 'z' && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) ||
           (path[0] == '\\' && path[1] == '\\');
#else
    return path[0] == '/';
#endif
}

const char* c_path_skip_root (const char* path)
{
    if (path == NULL || path[0] == '\0')
        return NULL;
#if defined(_WIN32)
    if (((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':' &&
        (path[2] == '\\' || path[2] == '/')) {
        return path + 3;
    }
    if ((path[0] == '\\' || path[0] == '/') && (path[1] == '\\' || path[1] == '/')) {
        const char* cursor = path + 2;

        while (*cursor != '\0' && *cursor != '\\' && *cursor != '/')
            ++cursor;
        if (*cursor == '\0')
            return NULL;
        while (*cursor == '\\' || *cursor == '/')
            ++cursor;
        while (*cursor != '\0' && *cursor != '\\' && *cursor != '/')
            ++cursor;
        if (*cursor == '\0')
            return NULL;
        while (*cursor == '\\' || *cursor == '/')
            ++cursor;
        return cursor;
    }
    if (path[0] == '\\' || path[0] == '/')
        return path + 1;
    return NULL;
#else
    if (path[0] != '/')
        return NULL;
    while (*path == '/')
        ++path;
    return path;
#endif
}

char* c_path_join (const char* left, const char* right)
{
    size_t leftSize;
    size_t rightSize;
    size_t separatorSize;
    size_t rightOffset;
    size_t resultSize;
    char*  result;

    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return NULL;
    }
    leftSize = strlen (left);
    rightSize = strlen (right);
    if (leftSize == 0) {
        result = (char*)c_malloc (rightSize + 1);
        if (result == NULL) {
            return NULL;
        }
        memcpy (result, right, rightSize + 1);
        return result;
    }
    if (rightSize == 0) {
        result = (char*)c_malloc (leftSize + 1);
        if (result == NULL) {
            return NULL;
        }
        memcpy (result, left, leftSize + 1);
        return result;
    }
#if defined(_WIN32)
    separatorSize =
        ((left[leftSize - 1] == '\\' || left[leftSize - 1] == '/') || right[0] == '\\' || right[0] == '/') ? 0 : 1;
#else
    separatorSize = (left[leftSize - 1] == '/' || right[0] == '/') ? 0 : 1;
#endif
    rightOffset = separatorSize == 0 && (left[leftSize - 1] == '/' || left[leftSize - 1] == '\\') &&
                          (right[0] == '/' || right[0] == '\\')
                      ? 1
                      : 0;
    if (c_size_add_checked (leftSize, separatorSize, &resultSize) != 0 ||
        c_size_add_checked (resultSize, rightSize - rightOffset, &resultSize) != 0 ||
        c_size_add_checked (resultSize, 1, &resultSize) != 0) {
        return NULL;
    }
    result = (char*)c_malloc (resultSize);
    if (result == NULL) {
        return NULL;
    }
    memcpy (result, left, leftSize);
    if (separatorSize != 0) {
#if defined(_WIN32)
        result[leftSize] = '\\';
#else
        result[leftSize] = '/';
#endif
    }
    memcpy (result + leftSize + separatorSize, right + rightOffset, rightSize - rightOffset + 1);
    return result;
}

static bool c_path_is_separator (char value)
{
#if defined(_WIN32)
    return value == '/' || value == '\\';
#else
    return value == '/';
#endif
}

static char* c_path_copy_range (const char* path, size_t start, size_t end)
{
    char* result;

    result = (char*)c_malloc (end - start + 1);
    if (result == NULL)
        return NULL;
    memcpy (result, path + start, end - start);
    result[end - start] = '\0';
    return result;
}

char* c_path_basename (const char* path)
{
    size_t length;
    size_t end;
    size_t start;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = strlen (path);
    if (length == 0)
        return c_strdup (".");
    end = length;
    while (end > 0 && c_path_is_separator (path[end - 1]))
        --end;
    if (end == 0) {
        if (c_path_is_separator (path[0]))
            return c_path_copy_range (path, 0, 1);
        return c_strdup (".");
    }
#if defined(_WIN32)
    if (end == 2 && path[1] == ':' && ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')))
        return c_path_copy_range (path, 0, end);
#endif
    start = end;
    while (start > 0 && !c_path_is_separator (path[start - 1]))
        --start;
    return c_path_copy_range (path, start, end);
}

char* c_path_dirname (const char* path)
{
    size_t length;
    size_t end;
    size_t separator;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = strlen (path);
    if (length == 0)
        return c_strdup (".");
    end = length;
    while (end > 0 && c_path_is_separator (path[end - 1]))
        --end;
    if (end == 0)
        return c_path_copy_range (path, 0, 1);
#if defined(_WIN32)
    if (end == 2 && path[1] == ':' && ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')))
        return c_path_copy_range (path, 0, end);
#endif
    separator = end;
    while (separator > 0 && !c_path_is_separator (path[separator - 1]))
        --separator;
    if (separator == 0)
        return c_strdup (".");
    while (separator > 1 && c_path_is_separator (path[separator - 1]))
        --separator;
#if defined(_WIN32)
    if (separator == 2 && path[1] == ':')
        ++separator;
#endif
    return c_path_copy_range (path, 0, separator);
}

char* c_build_path (const char* separator, const char* first, ...)
{
    va_list     arguments;
    char*       result;
    const char* part;

    if (separator == NULL || first == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = c_strdup (first);
    if (result == NULL)
        return NULL;
    va_start (arguments, first);
    while ((part = va_arg (arguments, const char*)) != NULL) {
        size_t resultSize = strlen (result);
        size_t separatorSize = strlen (separator);
        size_t partSize = strlen (part);
        char*  expanded = (char*)c_realloc (result, resultSize + separatorSize + partSize + 1);
        if (expanded == NULL) {
            c_free (result);
            va_end (arguments);
            return NULL;
        }
        memcpy (expanded + resultSize, separator, separatorSize);
        memcpy (expanded + resultSize + separatorSize, part, partSize + 1);
        result = expanded;
    }
    va_end (arguments);
    return result;
}

char* c_build_filename (const char* first, ...)
{
    va_list     arguments;
    char*       result;
    const char* part;

    if (first == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = c_strdup (first);
    if (result == NULL)
        return NULL;
    va_start (arguments, first);
    while ((part = va_arg (arguments, const char*)) != NULL) {
        char* joined = c_path_join (result, part);
        if (joined == NULL) {
            c_free (result);
            va_end (arguments);
            return NULL;
        }
        c_free (result);
        result = joined;
    }
    va_end (arguments);
    return result;
}

char* c_build_pathv (const char* separator, const char* const* elements)
{
    char*  result;
    size_t index;

    if (separator == NULL || elements == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (elements[0] == NULL)
        return c_strdup ("");
    result = c_strdup (elements[0]);
    if (result == NULL)
        return NULL;
    for (index = 1; elements[index] != NULL; ++index) {
        size_t resultSize = strlen (result);
        size_t separatorSize = strlen (separator);
        size_t elementSize = strlen (elements[index]);
        char*  expanded;

        if (resultSize > SIZE_MAX - separatorSize || resultSize + separatorSize > SIZE_MAX - elementSize - 1u) {
            c_free (result);
            errno = ERANGE;
            return NULL;
        }
        expanded = (char*)c_realloc (result, resultSize + separatorSize + elementSize + 1u);
        if (expanded == NULL) {
            c_free (result);
            return NULL;
        }
        memcpy (expanded + resultSize, separator, separatorSize);
        memcpy (expanded + resultSize + separatorSize, elements[index], elementSize + 1u);
        result = expanded;
    }
    return result;
}

char* c_build_filenamev (const char* const* elements)
{
    char*  result;
    size_t index;

    if (elements == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (elements[0] == NULL)
        return c_strdup ("");
    result = c_strdup (elements[0]);
    if (result == NULL)
        return NULL;
    for (index = 1; elements[index] != NULL; ++index) {
        char* joined = c_path_join (result, elements[index]);

        if (joined == NULL) {
            c_free (result);
            return NULL;
        }
        c_free (result);
        result = joined;
    }
    return result;
}

char* c_path_canonicalize (const char* path, const char* relativeTo)
{
    char*     base = NULL;
    char*     combined = NULL;
    char*     result = NULL;
    CPathBuf* pathBuffer;

    if (path == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_path_is_absolute (path)) {
        combined = c_strdup (path);
    } else if (relativeTo != NULL) {
        combined = c_path_join (relativeTo, path);
    } else {
        char stackBuffer[4096];

#if defined(_WIN32)
        if (_getcwd (stackBuffer, sizeof (stackBuffer)) == NULL)
#else
        if (getcwd (stackBuffer, sizeof (stackBuffer)) == NULL)
#endif
            return NULL;
        base = c_strdup (stackBuffer);
        if (base == NULL)
            return NULL;
        combined = c_path_join (base, path);
    }
    c_free (base);
    if (combined == NULL)
        return NULL;
    pathBuffer = c_path_buf_new (combined);
    c_free (combined);
    if (pathBuffer == NULL)
        return NULL;
    if (c_path_buf_normalize (pathBuffer) != 0) {
        c_path_buf_free (pathBuffer);
        return NULL;
    }
    result = c_strdup (c_path_buf_get (pathBuffer));
    c_path_buf_free (pathBuffer);
    return result;
}
