#include "array.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct _CArray
{
    unsigned char* data;
    size_t         size;
    size_t         capacity;
    size_t         elementSize;
    CDestroyNotify destroy;
    CRefCount      refCount;
    bool           zeroTerminated;
};

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public API order. */
CArray* c_array_new_capacity (size_t elementSize, size_t capacity, CDestroyNotify destroy)
{
    CArray* array;

    if (elementSize == 0) {
        errno = EINVAL;
        return NULL;
    }
    array = (CArray*)c_calloc (1, sizeof (*array));
    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    array->elementSize = elementSize;
    array->destroy = destroy;
    c_ref_count_init (&array->refCount);
    if (c_array_reserve (array, capacity) != 0) {
        c_free (array);
        return NULL;
    }
    return array;
}

CArray* c_array_new (size_t elementSize, CDestroyNotify destroy)
{
    return c_array_new_capacity (elementSize, 0, destroy);
}

CArray* c_array_new_full (bool zeroTerminated, size_t elementSize, CDestroyNotify destroy)
{
    CArray* array = c_array_new_capacity (elementSize, 0, destroy);
    if (array != NULL) {
        array->zeroTerminated = zeroTerminated;
        if (zeroTerminated && c_array_reserve (array, 1) != 0) {
            c_array_free (array);
            return NULL;
        }
    }
    return array;
}

bool c_array_is_zero_terminated (const CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return false;
    }
    return array->zeroTerminated;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public API order. */
CArray* c_array_new_take (void* data, size_t size, size_t elementSize, CDestroyNotify destroy)
{
    size_t  bytes;
    CArray* array;

    if (elementSize == 0 || (data == NULL && size != 0) || c_size_multiply_checked (size, elementSize, &bytes) != 0) {
        if (elementSize == 0 || (data == NULL && size != 0)) {
            errno = EINVAL;
        }
        return NULL;
    }
    (void)bytes;
    array = (CArray*)c_malloc (sizeof (*array));
    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    array->data = (unsigned char*)data;
    array->size = size;
    array->capacity = size;
    array->elementSize = elementSize;
    array->destroy = destroy;
    c_ref_count_init (&array->refCount);
    array->zeroTerminated = false;
    return array;
}

void c_array_clear (CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return;
    }
    if (array->destroy != NULL) {
        size_t index;

        for (index = 0; index < array->size; ++index) {
            array->destroy (array->data + index * array->elementSize);
        }
    }
    array->size = 0;
    if (array->zeroTerminated && array->data != NULL)
        memset (array->data, 0, array->elementSize);
}

void c_array_free (CArray* array)
{
    c_array_unref (array);
}

CArray* c_array_ref (CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&array->refCount);
    return array;
}

void c_array_unref (CArray* array)
{
    if (array == NULL) {
        return;
    }
    if (!c_ref_count_dec (&array->refCount))
        return;
    c_array_clear (array);
    c_free (array->data);
    c_free (array);
}

size_t c_array_size (const CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->size;
}

size_t c_array_element_size (const CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->elementSize;
}

const void* c_array_data (const CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return array->data;
}

// cppcheck-suppress constParameterPointer
void* c_array_data_mutable (CArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return array->data;
}

const void* c_array_get (const CArray* array, size_t index)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    return array->data + index * array->elementSize;
}

// cppcheck-suppress constParameterPointer
void* c_array_get_mutable (CArray* array, size_t index)
{
    return (void*)c_array_get (array, index);
}

int c_array_reserve (CArray* array, size_t capacity)
{
    size_t         newCapacity;
    size_t         bytes;
    unsigned char* data;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity <= array->capacity) {
        if (array->zeroTerminated && array->data != NULL)
            memset (array->data + array->size * array->elementSize, 0, array->elementSize);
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
    if (array->zeroTerminated && c_size_add_checked (newCapacity, 1, &newCapacity) != 0) {
        return -1;
    }
    if (c_size_multiply_checked (newCapacity, array->elementSize, &bytes) != 0) {
        return -1;
    }
    data = (unsigned char*)c_realloc (array->data, bytes);
    if (data == NULL) {
        errno = ENOMEM;
        return -1;
    }
    array->data = data;
    array->capacity = newCapacity;
    if (array->zeroTerminated)
        memset (array->data + array->size * array->elementSize, 0, array->elementSize);
    return 0;
}

int c_array_resize (CArray* array, size_t size)
{
    size_t oldSize;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    oldSize = array->size;
    if (size < oldSize) {
        return c_array_remove_range (array, size, oldSize - size);
    }
    if (c_array_reserve (array, size) != 0) {
        return -1;
    }
    if (size > oldSize) {
        memset (array->data + oldSize * array->elementSize, 0, (size - oldSize) * array->elementSize);
    }
    array->size = size;
    if (array->zeroTerminated)
        memset (array->data + array->size * array->elementSize, 0, array->elementSize);
    return 0;
}

static const void* c_array_prepare_source (const CArray* array, const void* elements, size_t bytes, void** temporary)
{
    uintptr_t begin;
    uintptr_t end;
    uintptr_t source;

    *temporary = NULL;
    if (elements == NULL && bytes != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (elements == NULL || array->data == NULL) {
        return elements;
    }
    begin = (uintptr_t)array->data;
    end = (uintptr_t)(array->data + array->size * array->elementSize);
    source = (uintptr_t)elements;
    if (source < begin || source > end) {
        return elements;
    }
    if ((size_t)(end - source) < bytes) {
        errno = ERANGE;
        return NULL;
    }
    if (bytes == 0) {
        return elements;
    }
    *temporary = c_memdup (elements, bytes);
    if (*temporary == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    return *temporary;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): index and count have distinct roles. */
int c_array_insert (CArray* array, size_t index, const void* elements, size_t count)
{
    size_t      bytes;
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
    if (c_size_multiply_checked (count, array->elementSize, &bytes) != 0) {
        return -1;
    }
    if (count == 0) {
        return 0;
    }
    source = c_array_prepare_source (array, elements, bytes, &temporary);
    if (source == NULL && bytes != 0) {
        return -1;
    }
    if (c_size_add_checked (array->size, count, &newSize) != 0 || c_array_reserve (array, newSize) != 0) {
        c_free (temporary);
        return -1;
    }
    memmove (array->data + (index + count) * array->elementSize, array->data + index * array->elementSize,
             (array->size - index) * array->elementSize);
    if (bytes != 0) {
        memcpy (array->data + index * array->elementSize, source, bytes);
    }
    array->size = newSize;
    if (array->zeroTerminated)
        memset (array->data + array->size * array->elementSize, 0, array->elementSize);
    c_free (temporary);
    return 0;
}

int c_array_append (CArray* array, const void* elements, size_t count)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_array_insert (array, array->size, elements, count);
}

int c_array_prepend (CArray* array, const void* elements, size_t count)
{
    return c_array_insert (array, 0, elements, count);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public API order. */
int c_array_remove_range (CArray* array, size_t index, size_t count)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index > array->size || count > array->size - index) {
        errno = ERANGE;
        return -1;
    }
    if (count == 0) {
        return 0;
    }
    if (array->destroy != NULL) {
        size_t offset;

        for (offset = 0; offset < count; ++offset) {
            array->destroy (array->data + (index + offset) * array->elementSize);
        }
    }
    memmove (array->data + index * array->elementSize, array->data + (index + count) * array->elementSize,
             (array->size - index - count) * array->elementSize);
    array->size -= count;
    if (array->zeroTerminated)
        memset (array->data + array->size * array->elementSize, 0, array->elementSize);
    return 0;
}

int c_array_remove (CArray* array, size_t index)
{
    return c_array_remove_range (array, index, 1);
}

int c_array_remove_fast (CArray* array, size_t index)
{
    size_t last;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return -1;
    }
    last = array->size - 1;
    if (array->destroy != NULL) {
        array->destroy (array->data + index * array->elementSize);
    }
    if (index != last) {
        memcpy (array->data + index * array->elementSize, array->data + last * array->elementSize, array->elementSize);
    }
    array->size = last;
    if (array->zeroTerminated)
        memset (array->data + array->size * array->elementSize, 0, array->elementSize);
    return 0;
}

CArray* c_array_copy (const CArray* array, CElementCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    CArray* result;
    size_t  index;

    if (array == NULL || (copy == NULL && (array->destroy != NULL || destroy != NULL))) {
        errno = EINVAL;
        return NULL;
    }
    result = c_array_new_full (array->zeroTerminated, array->elementSize, destroy);
    if (result == NULL) {
        return NULL;
    }
    if (c_array_reserve (result, array->size) != 0) {
        c_array_free (result);
        return NULL;
    }
    if (copy == NULL) {
        if (array->size != 0) {
            memcpy (result->data, array->data, array->size * array->elementSize);
        }
        result->size = array->size;
        return result;
    }
    for (index = 0; index < array->size; ++index) {
        void* destination = result->data + index * result->elementSize;

        memset (destination, 0, result->elementSize);
        if (copy (array->data + index * array->elementSize, destination, userData) != 0) {
            result->size = index;
            c_array_free (result);
            return NULL;
        }
        result->size = index + 1;
    }
    return result;
}

int c_array_to_data (CArray* array, void** data, size_t* size)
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

int c_array_sort (CArray* array, CCompareFunc compare)
{
    if (array == NULL || compare == NULL) {
        errno = EINVAL;
        return -1;
    }
    qsort (array->data, array->size, array->elementSize, compare);
    return 0;
}

bool c_array_binary_search (const CArray* array, const void* target, CCompareFunc compare, size_t* index)
{
    size_t lower;
    size_t upper;

    if (array == NULL || target == NULL || compare == NULL) {
        errno = EINVAL;
        return false;
    }
    lower = 0;
    upper = array->size;
    while (lower < upper) {
        size_t midpoint = lower + (upper - lower) / 2u;
        int    result = compare (array->data + midpoint * array->elementSize, target);

        if (result == 0) {
            if (index != NULL)
                *index = midpoint;
            return true;
        }
        if (result < 0)
            lower = midpoint + 1u;
        else
            upper = midpoint;
    }
    if (index != NULL)
        *index = lower;
    return false;
}

void c_array_foreach (CArray* array, CVisitFunc visit, void* userData)
{
    size_t index;
    if (array == NULL || visit == NULL) {
        errno = EINVAL;
        return;
    }
    for (index = 0; index < array->size; ++index)
        visit (array->data + index * array->elementSize, userData);
}
