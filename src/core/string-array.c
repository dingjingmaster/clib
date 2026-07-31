#include "string-array.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>

struct _CStringArray
{
    char** values;
    size_t size;
    size_t capacity;
};

CStringArray* c_string_array_new (void)
{
    CStringArray* array = (CStringArray*)c_malloc (sizeof (*array));

    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    array->values = (char**)c_calloc (1, sizeof (*array->values));
    if (array->values == NULL) {
        c_free (array);
        errno = ENOMEM;
        return NULL;
    }
    array->size = 0;
    array->capacity = 0;
    return array;
}

void c_string_array_clear (CStringArray* array)
{
    size_t index;

    if (array == NULL) {
        errno = EINVAL;
        return;
    }
    for (index = 0; index < array->size; ++index) {
        c_free (array->values[index]);
        array->values[index] = NULL;
    }
    array->size = 0;
}

void c_string_array_free (CStringArray* array)
{
    if (array == NULL) {
        return;
    }
    c_string_array_clear (array);
    c_free ((void*)array->values);
    c_free (array);
}

size_t c_string_array_size (const CStringArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->size;
}

const char* c_string_array_get (const CStringArray* array, size_t index)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    return array->values[index];
}

int c_string_array_reserve (CStringArray* array, size_t capacity)
{
    size_t pointerCount;
    size_t newCapacity;
    char** values;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity <= array->capacity) {
        return 0;
    }
    newCapacity = array->capacity < 8 ? 8 : array->capacity;
    while (newCapacity < capacity) {
        size_t doubled;

        if (c_size_multiply_checked (newCapacity, 2, &doubled) != 0) {
            newCapacity = capacity;
            break;
        }
        newCapacity = doubled;
    }
    if (c_size_add_checked (newCapacity, 1, &pointerCount) != 0) {
        return -1;
    }
    values = (char**)c_realloc_array ((void*)array->values, pointerCount, sizeof (*values));
    if (values == NULL) {
        errno = ENOMEM;
        return -1;
    }
    array->values = values;
    array->capacity = newCapacity;
    array->values[array->size] = NULL;
    return 0;
}

int c_string_array_append_take (CStringArray* array, char* value)
{
    size_t newSize;

    if (array == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_size_add_checked (array->size, 1, &newSize) != 0 || c_string_array_reserve (array, newSize) != 0) {
        return -1;
    }
    array->values[array->size] = value;
    array->values[newSize] = NULL;
    array->size = newSize;
    return 0;
}

int c_string_array_append (CStringArray* array, const char* value)
{
    char* copy;

    if (array == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = c_strdup (value);
    if (copy == NULL) {
        return -1;
    }
    if (c_string_array_append_take (array, copy) != 0) {
        c_free (copy);
        return -1;
    }
    return 0;
}

int c_string_array_append_many (CStringArray* array, const char* const* values, size_t count)
{
    size_t newSize;
    size_t index;
    char** copies;

    if (array == NULL || (values == NULL && count != 0)) {
        errno = EINVAL;
        return -1;
    }
    copies = c_strv_copy (values, count);
    if (copies == NULL) {
        return -1;
    }
    if (c_size_add_checked (array->size, count, &newSize) != 0 || c_string_array_reserve (array, newSize) != 0) {
        c_strv_free (copies, count);
        return -1;
    }
    for (index = 0; index < count; ++index) {
        array->values[array->size + index] = copies[index];
    }
    array->size = newSize;
    array->values[newSize] = NULL;
    c_free ((void*)copies);
    return 0;
}

CStringArray* c_string_array_copy (const CStringArray* array)
{
    CStringArray* copy;

    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    copy = c_string_array_new ();
    if (copy == NULL) {
        return NULL;
    }
    if (c_string_array_append_many (copy, (const char* const*)array->values, array->size) != 0) {
        c_string_array_free (copy);
        return NULL;
    }
    return copy;
}

int c_string_array_to_strv (CStringArray* array, char*** values, size_t* count)
{
    if (array == NULL || values == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    *values = array->values;
    *count = array->size;
    c_free (array);
    return 0;
}

char* c_string_array_join (const CStringArray* array, const char* separator)
{
    if (array == NULL || separator == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_str_join (separator, (const char* const*)array->values, array->size);
}
