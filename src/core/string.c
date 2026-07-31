#include "string.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

struct _CString
{
    char*  data;
    size_t size;
    size_t capacity;
};

static bool c_string_source_overlaps (const CString* string, const char* data)
{
    uintptr_t begin;
    uintptr_t end;
    uintptr_t source;

    if (data == NULL) {
        return false;
    }
    begin = (uintptr_t)string->data;
    end = (uintptr_t)(string->data + string->size);
    source = (uintptr_t)data;
    return source >= begin && source <= end;
}

static const char* c_string_prepare_source (const CString* string, const char* data, size_t size, char** temporary)
{
    *temporary = NULL;
    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (!c_string_source_overlaps (string, data) || size == 0) {
        return data;
    }
    if ((size_t)((string->data + string->size) - data) < size) {
        errno = ERANGE;
        return NULL;
    }
    *temporary = (char*)c_memdup (data, size);
    if (*temporary == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    return *temporary;
}

CString* c_string_new_capacity (size_t capacity)
{
    size_t   allocationSize;
    CString* string;

    if (c_size_add_checked (capacity, 1, &allocationSize) != 0) {
        return NULL;
    }
    string = (CString*)c_malloc (sizeof (*string));
    if (string == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    string->data = (char*)c_malloc (allocationSize);
    if (string->data == NULL) {
        c_free (string);
        errno = ENOMEM;
        return NULL;
    }
    string->data[0] = '\0';
    string->size = 0;
    string->capacity = capacity;
    return string;
}

CString* c_string_new_length (const char* data, size_t size)
{
    CString* string;

    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    string = c_string_new_capacity (size);
    if (string == NULL) {
        return NULL;
    }
    if (size != 0) {
        memcpy (string->data, data, size);
    }
    string->data[size] = '\0';
    string->size = size;
    return string;
}

CString* c_string_new (const char* text)
{
    return text == NULL ? c_string_new_capacity (0) : c_string_new_length (text, strlen (text));
}

CString* c_string_new_take (char* data, size_t size)
{
    CString* string;

    if (data == NULL || data[size] != '\0') {
        errno = EINVAL;
        return NULL;
    }
    string = (CString*)c_malloc (sizeof (*string));
    if (string == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    string->data = data;
    string->size = size;
    string->capacity = size;
    return string;
}

CString* c_string_copy (const CString* string)
{
    if (string == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_string_new_length (string->data, string->size);
}

void c_string_free (CString* string)
{
    if (string == NULL) {
        return;
    }
    c_free (string->data);
    c_free (string);
}

int c_string_free_to_data (CString* string, char** data, size_t* size)
{
    if (string == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    *data = string->data;
    *size = string->size;
    c_free (string);
    return 0;
}

CBytes* c_string_free_to_bytes (CString* string)
{
    CBytes* bytes;

    if (string == NULL) {
        errno = EINVAL;
        return NULL;
    }
    bytes = c_bytes_new_take (string->data, string->size);
    if (bytes == NULL) {
        return NULL;
    }
    c_free (string);
    return bytes;
}

const char* c_string_data (const CString* string)
{
    if (string == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return string->data;
}

size_t c_string_size (const CString* string)
{
    if (string == NULL) {
        errno = EINVAL;
        return 0;
    }
    return string->size;
}

size_t c_string_capacity (const CString* string)
{
    if (string == NULL) {
        errno = EINVAL;
        return 0;
    }
    return string->capacity;
}

CStringView c_string_view (const CString* string)
{
    if (string == NULL) {
        CStringView empty = {NULL, 0};
        errno = EINVAL;
        return empty;
    }
    return c_string_view_from_data (string->data, string->size);
}

int c_string_reserve (CString* string, size_t capacity)
{
    size_t newCapacity;
    size_t allocationSize;
    char*  data;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity <= string->capacity) {
        return 0;
    }
    newCapacity = string->capacity < 16 ? 16 : string->capacity;
    while (newCapacity < capacity) {
        size_t doubled;

        if (c_size_multiply_checked (newCapacity, 2, &doubled) != 0) {
            newCapacity = capacity;
            break;
        }
        newCapacity = doubled;
    }
    if (c_size_add_checked (newCapacity, 1, &allocationSize) != 0) {
        return -1;
    }
    data = (char*)c_realloc (string->data, allocationSize);
    if (data == NULL) {
        errno = ENOMEM;
        return -1;
    }
    string->data = data;
    string->capacity = newCapacity;
    return 0;
}

int c_string_resize (CString* string, size_t size)
{
    size_t oldSize;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    oldSize = string->size;
    if (c_string_reserve (string, size) != 0) {
        return -1;
    }
    if (size > oldSize) {
        memset (string->data + oldSize, 0, size - oldSize);
    }
    string->size = size;
    string->data[size] = '\0';
    return 0;
}

void c_string_clear (CString* string)
{
    if (string == NULL) {
        errno = EINVAL;
        return;
    }
    string->size = 0;
    string->data[0] = '\0';
}

int c_string_insert_length (CString* string, size_t offset, const char* data, size_t size)
{
    size_t      newSize;
    char*       temporary;
    const char* source;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset > string->size) {
        errno = ERANGE;
        return -1;
    }
    source = c_string_prepare_source (string, data, size, &temporary);
    if (source == NULL && size != 0) {
        return -1;
    }
    if (c_size_add_checked (string->size, size, &newSize) != 0 || c_string_reserve (string, newSize) != 0) {
        c_free (temporary);
        return -1;
    }
    memmove (string->data + offset + size, string->data + offset, string->size - offset + 1);
    if (size != 0) {
        memcpy (string->data + offset, source, size);
    }
    string->size = newSize;
    c_free (temporary);
    return 0;
}

int c_string_assign_length (CString* string, const char* data, size_t size)
{
    char*       temporary;
    const char* source;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    source = c_string_prepare_source (string, data, size, &temporary);
    if (source == NULL && size != 0) {
        return -1;
    }
    if (c_string_reserve (string, size) != 0) {
        c_free (temporary);
        return -1;
    }
    if (size != 0) {
        memcpy (string->data, source, size);
    }
    string->size = size;
    string->data[size] = '\0';
    c_free (temporary);
    return 0;
}

int c_string_assign (CString* string, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_assign_length (string, text, strlen (text));
}

int c_string_append_length (CString* string, const char* data, size_t size)
{
    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_insert_length (string, string->size, data, size);
}

int c_string_append (CString* string, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_append_length (string, text, strlen (text));
}

int c_string_append_char (CString* string, char value)
{
    return c_string_append_length (string, &value, 1);
}

int c_string_prepend_length (CString* string, const char* data, size_t size)
{
    return c_string_insert_length (string, 0, data, size);
}

int c_string_prepend (CString* string, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_prepend_length (string, text, strlen (text));
}

int c_string_insert (CString* string, size_t offset, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_insert_length (string, offset, text, strlen (text));
}

int c_string_insert_char (CString* string, size_t offset, char value)
{
    return c_string_insert_length (string, offset, &value, 1);
}

int c_string_erase (CString* string, size_t offset, size_t size)
{
    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset > string->size || size > string->size - offset) {
        errno = ERANGE;
        return -1;
    }
    memmove (string->data + offset, string->data + offset + size, string->size - offset - size + 1);
    string->size -= size;
    return 0;
}

int c_string_overwrite_length (CString* string, size_t offset, const char* data, size_t size)
{
    size_t      end;
    size_t      newSize;
    char*       temporary;
    const char* source;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (offset > string->size) {
        errno = ERANGE;
        return -1;
    }
    source = c_string_prepare_source (string, data, size, &temporary);
    if (source == NULL && size != 0) {
        return -1;
    }
    if (c_size_add_checked (offset, size, &end) != 0) {
        c_free (temporary);
        return -1;
    }
    newSize = end > string->size ? end : string->size;
    if (c_string_reserve (string, newSize) != 0) {
        c_free (temporary);
        return -1;
    }
    if (size != 0) {
        memcpy (string->data + offset, source, size);
    }
    string->size = newSize;
    string->data[newSize] = '\0';
    c_free (temporary);
    return 0;
}

int c_string_overwrite (CString* string, size_t offset, const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_string_overwrite_length (string, offset, text, strlen (text));
}

static size_t c_string_replace_count (CStringView source, CStringView find, size_t limit)
{
    size_t count = 0;
    size_t offset = 0;

    if (find.size == 0) {
        return limit == 0 || limit > source.size + 1 ? source.size + 1 : limit;
    }
    while ((limit == 0 || count < limit) && offset <= source.size - find.size) {
        size_t match = c_string_view_find (source, find, offset);

        if (match == SIZE_MAX) {
            break;
        }
        ++count;
        offset = match + find.size;
    }
    return count;
}

int c_string_replace (CString* string, CStringView find, CStringView replacement, size_t limit, size_t* replacements)
{
    CStringView source;
    size_t      count;
    size_t      removed;
    size_t      added;
    size_t      newSize;
    size_t      sourceOffset = 0;
    size_t      outputOffset = 0;
    size_t      index;
    CString*    result;

    if (string == NULL || replacements == NULL || (find.data == NULL && find.size != 0) ||
        (replacement.data == NULL && replacement.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    source = c_string_view (string);
    if (find.size > source.size) {
        count = 0;
    } else {
        count = c_string_replace_count (source, find, limit);
    }
    if (c_size_multiply_checked (count, find.size, &removed) != 0 ||
        c_size_multiply_checked (count, replacement.size, &added) != 0 || removed > source.size ||
        c_size_add_checked (source.size - removed, added, &newSize) != 0) {
        return -1;
    }
    result = c_string_new_capacity (newSize);
    if (result == NULL) {
        return -1;
    }
    for (index = 0; index < count; ++index) {
        size_t match = find.size == 0 ? sourceOffset : c_string_view_find (source, find, sourceOffset);
        size_t prefixSize = match - sourceOffset;

        memcpy (result->data + outputOffset, source.data + sourceOffset, prefixSize);
        outputOffset += prefixSize;
        if (replacement.size != 0) {
            memcpy (result->data + outputOffset, replacement.data, replacement.size);
            outputOffset += replacement.size;
        }
        sourceOffset = match + find.size;
        if (find.size == 0 && sourceOffset < source.size) {
            result->data[outputOffset++] = source.data[sourceOffset++];
        }
    }
    if (sourceOffset < source.size) {
        memcpy (result->data + outputOffset, source.data + sourceOffset, source.size - sourceOffset);
        outputOffset += source.size - sourceOffset;
    }
    result->size = outputOffset;
    result->data[outputOffset] = '\0';
    c_free (string->data);
    string->data = result->data;
    string->size = result->size;
    string->capacity = result->capacity;
    c_free (result);
    *replacements = count;
    return 0;
}

bool c_string_equal (const CString* left, const CString* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return left->size == right->size && (left->size == 0 || memcmp (left->data, right->data, left->size) == 0);
}

int c_string_compare (const CString* left, const CString* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    return c_string_view_compare (c_string_view (left), c_string_view (right));
}

size_t c_string_hash (const CString* string)
{
    size_t index;
    size_t hash = (size_t)2166136261u;

    if (string == NULL) {
        errno = EINVAL;
        return 0;
    }
    for (index = 0; index < string->size; ++index) {
        hash ^= (unsigned char)string->data[index];
        hash *= (size_t)16777619u;
    }
    return hash;
}

int c_string_ascii_lower (CString* string)
{
    size_t index;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < string->size; ++index) {
        if (string->data[index] >= 'A' && string->data[index] <= 'Z') {
            string->data[index] = (char)(string->data[index] - 'A' + 'a');
        }
    }
    return 0;
}

int c_string_ascii_upper (CString* string)
{
    size_t index;

    if (string == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < string->size; ++index) {
        if (string->data[index] >= 'a' && string->data[index] <= 'z') {
            string->data[index] = (char)(string->data[index] - 'a' + 'A');
        }
    }
    return 0;
}
