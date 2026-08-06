#include "byte-array.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

struct _CByteArray
{
    unsigned char* data;
    size_t         size;
    size_t         capacity;
    CRefCount      refCount;
};

CByteArray* c_byte_array_new_capacity (size_t capacity)
{
    CByteArray* array = (CByteArray*)c_calloc (1, sizeof (*array));

    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    c_ref_count_init (&array->refCount);
    if (c_byte_array_reserve (array, capacity) != 0) {
        c_free (array);
        return NULL;
    }
    return array;
}

CByteArray* c_byte_array_new (void)
{
    return c_byte_array_new_capacity (0);
}

CByteArray* c_byte_array_new_take (unsigned char* data, size_t size)
{
    CByteArray* array;

    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    array = (CByteArray*)c_malloc (sizeof (*array));
    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    array->data = data;
    array->size = size;
    array->capacity = size;
    c_ref_count_init (&array->refCount);
    return array;
}

void c_byte_array_free (CByteArray* array)
{
    c_byte_array_unref (array);
}

CByteArray* c_byte_array_ref (CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&array->refCount);
    return array;
}

void c_byte_array_unref (CByteArray* array)
{
    if (array == NULL) {
        return;
    }
    if (!c_ref_count_dec (&array->refCount))
        return;
    c_free (array->data);
    c_free (array);
}

CByteArray* c_byte_array_copy (const CByteArray* array)
{
    CByteArray* result;

    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    result = c_byte_array_new_capacity (array->size);
    if (result == NULL) {
        return NULL;
    }
    if (array->size != 0) {
        memcpy (result->data, array->data, array->size);
    }
    result->size = array->size;
    return result;
}

size_t c_byte_array_size (const CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->size;
}

size_t c_byte_array_capacity (const CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->capacity;
}

const unsigned char* c_byte_array_data (const CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return array->data;
}

// cppcheck-suppress constParameterPointer
unsigned char* c_byte_array_data_mutable (CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return array->data;
}

const unsigned char* c_byte_array_get (const CByteArray* array, size_t index)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    return array->data + index;
}

bool c_byte_array_find (const CByteArray* array, const void* needle, size_t size, size_t* index)
{
    size_t offset;

    if (array == NULL || (needle == NULL && size != 0)) {
        errno = EINVAL;
        return false;
    }
    if (size == 0) {
        if (index != NULL)
            *index = 0;
        return true;
    }
    if (size > array->size) {
        return false;
    }
    for (offset = 0; offset <= array->size - size; ++offset) {
        if (memcmp (array->data + offset, needle, size) == 0) {
            if (index != NULL)
                *index = offset;
            return true;
        }
    }
    return false;
}

int c_byte_array_reserve (CByteArray* array, size_t capacity)
{
    size_t         newCapacity;
    unsigned char* data;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity <= array->capacity) {
        return 0;
    }
    newCapacity = array->capacity < 16 ? 16 : array->capacity;
    while (newCapacity < capacity) {
        size_t doubled;

        if (c_size_multiply_checked (newCapacity, 2, &doubled) != 0) {
            return -1;
        }
        newCapacity = doubled;
    }
    data = (unsigned char*)c_realloc (array->data, newCapacity);
    if (data == NULL) {
        errno = ENOMEM;
        return -1;
    }
    array->data = data;
    array->capacity = newCapacity;
    return 0;
}

int c_byte_array_resize (CByteArray* array, size_t size)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_byte_array_reserve (array, size) != 0) {
        return -1;
    }
    if (size > array->size) {
        memset (array->data + array->size, 0, size - array->size);
    }
    array->size = size;
    return 0;
}

static const void* c_byte_array_prepare_source (const CByteArray* array, const void* data, size_t size,
                                                void** temporary)
{
    uintptr_t begin;
    uintptr_t end;
    uintptr_t source;

    *temporary = NULL;
    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (data == NULL || array->data == NULL) {
        return data;
    }
    begin = (uintptr_t)array->data;
    end = (uintptr_t)(array->data + array->size);
    source = (uintptr_t)data;
    if (source < begin || source > end) {
        return data;
    }
    if ((size_t)(end - source) < size) {
        errno = ERANGE;
        return NULL;
    }
    if (size == 0) {
        return data;
    }
    *temporary = c_memdup (data, size);
    if (*temporary == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    return *temporary;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): index and size have distinct roles. */
int c_byte_array_insert (CByteArray* array, size_t index, const void* data, size_t size)
{
    size_t      newSize;
    void*       temporary;
    const void* source;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index > array->size) {
        errno = ERANGE;
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    source = c_byte_array_prepare_source (array, data, size, &temporary);
    if (source == NULL) {
        return -1;
    }
    if (c_size_add_checked (array->size, size, &newSize) != 0 || c_byte_array_reserve (array, newSize) != 0) {
        c_free (temporary);
        return -1;
    }
    memmove (array->data + index + size, array->data + index, array->size - index);
    memcpy (array->data + index, source, size);
    array->size = newSize;
    c_free (temporary);
    return 0;
}

int c_byte_array_append (CByteArray* array, const void* data, size_t size)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_byte_array_insert (array, array->size, data, size);
}

int c_byte_array_extend (CByteArray* array, const void* data, size_t size)
{
    return c_byte_array_append (array, data, size);
}

int c_byte_array_prepend (CByteArray* array, const void* data, size_t size)
{
    return c_byte_array_insert (array, 0, data, size);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): index and size have distinct roles. */
int c_byte_array_remove_range (CByteArray* array, size_t index, size_t size)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index > array->size || size > array->size - index) {
        errno = ERANGE;
        return -1;
    }
    if (size == 0) {
        return 0;
    }
    memmove (array->data + index, array->data + index + size, array->size - index - size);
    array->size -= size;
    return 0;
}

int c_byte_array_remove (CByteArray* array, size_t index)
{
    return c_byte_array_remove_range (array, index, 1);
}

int c_byte_array_remove_fast (CByteArray* array, size_t index)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return -1;
    }
    --array->size;
    array->data[index] = array->data[array->size];
    return 0;
}

void c_byte_array_clear (CByteArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return;
    }
    array->size = 0;
}

int c_byte_array_to_data (CByteArray* array, unsigned char** data, size_t* size)
{
    if (array == NULL || data == NULL || size == NULL || !c_ref_count_compare (&array->refCount, 1)) {
        errno = EINVAL;
        return -1;
    }
    *data = array->data;
    *size = array->size;
    c_free (array);
    return 0;
}

int c_byte_array_steal (CByteArray* array, unsigned char** data, size_t* size)
{
    return c_byte_array_to_data (array, data, size);
}

CBytes* c_byte_array_to_bytes (CByteArray* array)
{
    CBytes* bytes;

    if (array == NULL || !c_ref_count_compare (&array->refCount, 1)) {
        errno = EINVAL;
        return NULL;
    }
    bytes = c_bytes_new_take (array->data, array->size);
    if (bytes == NULL) {
        return NULL;
    }
    c_free (array);
    return bytes;
}
