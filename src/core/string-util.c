#include "string-util.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

char* c_strdup (const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_strndup (text, strlen (text));
}

char* c_strndup (const char* text, size_t maxLength)
{
    size_t length;
    size_t capacity;
    char*  copy;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = 0;
    while (length < maxLength && text[length] != '\0') {
        ++length;
    }
    if (c_size_add_checked (length, 1, &capacity) != 0) {
        return NULL;
    }
    copy = (char*)c_malloc (capacity);
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    memcpy (copy, text, length);
    copy[length] = '\0';
    return copy;
}

size_t c_str_hash (const void* text)
{
    const unsigned char* cursor = (const unsigned char*)text;
    size_t               hash = (size_t)2166136261u;

    if (text == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (*cursor != '\0') {
        hash ^= *cursor++;
        hash *= (size_t)16777619u;
    }
    return hash;
}

bool c_str_equal (const void* left, const void* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return strcmp ((const char*)left, (const char*)right) == 0;
}

int c_str_compare (const char* left, const char* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return (int)(unsigned char)*left - (int)(unsigned char)*right;
}

void c_strv_free (char** values, size_t count)
{
    size_t index;

    if (values == NULL) {
        return;
    }
    for (index = 0; index < count; ++index) {
        c_free (values[index]);
    }
    c_free ((void*)values);
}

char** c_strv_copy (const char* const* values, size_t count)
{
    size_t index;
    size_t capacity;
    char** copy;

    if (values == NULL && count != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (count, 1, &capacity) != 0) {
        return NULL;
    }
    copy = (char**)c_calloc_array (capacity, sizeof (*copy));
    if (copy == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        if (values[index] == NULL) {
            errno = EINVAL;
            c_strv_free (copy, index);
            return NULL;
        }
        copy[index] = c_strdup (values[index]);
        if (copy[index] == NULL) {
            c_strv_free (copy, index);
            return NULL;
        }
    }
    return copy;
}

char** c_str_split (const char* text, const char* delimiter, size_t maxParts, size_t* count)
{
    size_t      delimiterSize;
    size_t      partCount;
    size_t      capacity;
    size_t      index;
    const char* begin;
    const char* end;
    const char* position;
    char**      parts;

    if (text == NULL || delimiter == NULL || delimiter[0] == '\0' || count == NULL) {
        errno = EINVAL;
        return NULL;
    }
    delimiterSize = strlen (delimiter);
    partCount = 1;
    position = text;
    while ((maxParts == 0 || partCount < maxParts) && (position = strstr (position, delimiter)) != NULL) {
        ++partCount;
        position += delimiterSize;
    }
    if (c_size_add_checked (partCount, 1, &capacity) != 0) {
        return NULL;
    }
    parts = (char**)c_calloc_array (capacity, sizeof (*parts));
    if (parts == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    begin = text;
    for (index = 0; index + 1 < partCount; ++index) {
        end = strstr (begin, delimiter);
        parts[index] = c_strndup (begin, (size_t)(end - begin));
        if (parts[index] == NULL) {
            c_strv_free (parts, index);
            return NULL;
        }
        begin = end + delimiterSize;
    }
    parts[index] = c_strdup (begin);
    if (parts[index] == NULL) {
        c_strv_free (parts, index);
        return NULL;
    }
    *count = partCount;
    return parts;
}

char* c_str_join (const char* separator, const char* const* values, size_t count)
{
    size_t index;
    size_t separatorSize;
    size_t totalSize = 0;
    size_t capacity;
    char*  result;
    char*  output;

    if (separator == NULL || (values == NULL && count != 0)) {
        errno = EINVAL;
        return NULL;
    }
    separatorSize = strlen (separator);
    for (index = 0; index < count; ++index) {
        size_t valueSize;

        if (values[index] == NULL) {
            errno = EINVAL;
            return NULL;
        }
        valueSize = strlen (values[index]);
        if (c_size_add_checked (totalSize, valueSize, &totalSize) != 0) {
            return NULL;
        }
        if (index != 0 && c_size_add_checked (totalSize, separatorSize, &totalSize) != 0) {
            return NULL;
        }
    }
    if (c_size_add_checked (totalSize, 1, &capacity) != 0) {
        return NULL;
    }
    result = (char*)c_malloc (capacity);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    output = result;
    for (index = 0; index < count; ++index) {
        size_t valueSize = strlen (values[index]);

        if (index != 0) {
            memcpy (output, separator, separatorSize);
            output += separatorSize;
        }
        memcpy (output, values[index], valueSize);
        output += valueSize;
    }
    *output = '\0';
    return result;
}
