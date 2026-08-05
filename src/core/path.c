#include "path.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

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
