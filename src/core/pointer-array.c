#include "pointer-array.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct _CPointerArray
{
    void**         data;
    size_t         size;
    size_t         capacity;
    CDestroyNotify destroy;
    CRefCount      refCount;
};

CPointerArray* c_pointer_array_new_capacity (size_t capacity, CDestroyNotify destroy)
{
    CPointerArray* array = (CPointerArray*)c_calloc (1, sizeof (*array));

    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    array->destroy = destroy;
    c_ref_count_init (&array->refCount);
    if (c_pointer_array_reserve (array, capacity) != 0) {
        c_free (array);
        return NULL;
    }
    if (array->data == NULL) {
        array->data = (void**)c_calloc (1, sizeof (*array->data));
        if (array->data == NULL) {
            c_free (array);
            errno = ENOMEM;
            return NULL;
        }
    }
    return array;
}

CPointerArray* c_pointer_array_new (CDestroyNotify destroy)
{
    return c_pointer_array_new_capacity (0, destroy);
}

CPointerArray* c_pointer_array_new_take (void** data, size_t count, CDestroyNotify destroy)
{
    CPointerArray* array;
    size_t         pointerCount;
    void**         terminated;

    if (data == NULL && count != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (count, 1, &pointerCount) != 0) {
        return NULL;
    }
    array = (CPointerArray*)c_malloc (sizeof (*array));
    if (array == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    terminated = (void**)c_realloc_array ((void*)data, pointerCount, sizeof (*terminated));
    if (terminated == NULL) {
        c_free (array);
        errno = ENOMEM;
        return NULL;
    }
    terminated[count] = NULL;
    array->data = terminated;
    array->size = count;
    array->capacity = count;
    array->destroy = destroy;
    c_ref_count_init (&array->refCount);
    return array;
}

void c_pointer_array_clear (CPointerArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return;
    }
    if (array->destroy != NULL) {
        size_t index;

        for (index = 0; index < array->size; ++index) {
            array->destroy (array->data[index]);
        }
    }
    array->size = 0;
    array->data[0] = NULL;
}

void c_pointer_array_free (CPointerArray* array)
{
    c_pointer_array_unref (array);
}

CPointerArray* c_pointer_array_ref (CPointerArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_ref_count_inc (&array->refCount);
    return array;
}

void c_pointer_array_unref (CPointerArray* array)
{
    if (array == NULL) {
        return;
    }
    if (!c_ref_count_dec (&array->refCount))
        return;
    c_pointer_array_clear (array);
    c_free ((void*)array->data);
    c_free (array);
}

size_t c_pointer_array_size (const CPointerArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return 0;
    }
    return array->size;
}

void* const* c_pointer_array_data (const CPointerArray* array)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return array->data;
}

void* c_pointer_array_get (const CPointerArray* array, size_t index)
{
    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    return array->data[index];
}

int c_pointer_array_reserve (CPointerArray* array, size_t capacity)
{
    size_t newCapacity;
    size_t pointerCount;
    void** data;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity <= array->capacity && array->data != NULL) {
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
    data = (void**)c_realloc_array ((void*)array->data, pointerCount, sizeof (*data));
    if (data == NULL) {
        errno = ENOMEM;
        return -1;
    }
    array->data = data;
    array->capacity = newCapacity;
    array->data[array->size] = NULL;
    return 0;
}

int c_pointer_array_resize (CPointerArray* array, size_t size)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (size < array->size) {
        return c_pointer_array_remove_range (array, size, array->size - size);
    }
    if (c_pointer_array_reserve (array, size) != 0) {
        return -1;
    }
    {
        size_t index;

        for (index = array->size; index < size; ++index) {
            array->data[index] = NULL;
        }
    }
    array->size = size;
    array->data[size] = NULL;
    return 0;
}

int c_pointer_array_insert (CPointerArray* array, size_t index, void* value)
{
    size_t newSize;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index > array->size) {
        errno = ERANGE;
        return -1;
    }
    if (c_size_add_checked (array->size, 1, &newSize) != 0 || c_pointer_array_reserve (array, newSize) != 0) {
        return -1;
    }
    memmove ((void*)&array->data[index + 1], (const void*)&array->data[index],
             (array->size - index + 1) * sizeof (*array->data));
    array->data[index] = value;
    array->size = newSize;
    return 0;
}

int c_pointer_array_append (CPointerArray* array, void* value)
{
    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_pointer_array_insert (array, array->size, value);
}

void* c_pointer_array_steal (CPointerArray* array, size_t index)
{
    void* value;

    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    value = array->data[index];
    memmove ((void*)&array->data[index], (const void*)&array->data[index + 1],
             (array->size - index) * sizeof (*array->data));
    --array->size;
    return value;
}

void* c_pointer_array_steal_fast (CPointerArray* array, size_t index)
{
    void* value;

    if (array == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return NULL;
    }
    value = array->data[index];
    --array->size;
    array->data[index] = array->data[array->size];
    array->data[array->size] = NULL;
    return value;
}

int c_pointer_array_remove (CPointerArray* array, size_t index)
{
    void* value;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return -1;
    }
    value = c_pointer_array_steal (array, index);
    if (array->destroy != NULL) {
        array->destroy (value);
    }
    return 0;
}

int c_pointer_array_remove_fast (CPointerArray* array, size_t index)
{
    void* value;

    if (array == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (index >= array->size) {
        errno = ERANGE;
        return -1;
    }
    value = c_pointer_array_steal_fast (array, index);
    if (array->destroy != NULL) {
        array->destroy (value);
    }
    return 0;
}

int c_pointer_array_remove_range (CPointerArray* array, size_t index, size_t count)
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
            array->destroy (array->data[index + offset]);
        }
    }
    memmove ((void*)&array->data[index], (const void*)&array->data[index + count],
             (array->size - index - count + 1) * sizeof (*array->data));
    array->size -= count;
    return 0;
}

bool c_pointer_array_find_with (const CPointerArray* array, const void* value, CEqualFunc equal, size_t* index)
{
    size_t position;
    if (array == NULL || equal == NULL) {
        errno = EINVAL;
        return false;
    }
    for (position = 0; position < array->size; ++position) {
        if (equal (array->data[position], value)) {
            if (index != NULL) {
                *index = position;
            }
            return true;
        }
    }
    return false;
}

bool c_pointer_array_find (const CPointerArray* array, const void* value, size_t* index)
{
    size_t position;
    if (array == NULL) {
        errno = EINVAL;
        return false;
    }
    for (position = 0; position < array->size; ++position) {
        if (array->data[position] == value) {
            if (index != NULL) {
                *index = position;
            }
            return true;
        }
    }
    return false;
}

int c_pointer_array_extend_take (CPointerArray* array, CPointerArray* source)
{
    size_t newSize;
    if (array == NULL || source == NULL || array == source || array->destroy != source->destroy) {
        errno = EINVAL;
        return -1;
    }
    if (c_size_add_checked (array->size, source->size, &newSize) != 0 ||
        c_pointer_array_reserve (array, newSize) != 0) {
        return -1;
    }
    memcpy ((void*)&array->data[array->size], (const void*)source->data, source->size * sizeof (*source->data));
    array->size = newSize;
    array->data[newSize] = NULL;
    c_free ((void*)source->data);
    c_free (source);
    return 0;
}

int c_pointer_array_extend (CPointerArray* array, const CPointerArray* source, CCopyFunc copy, void* userData)
{
    CPointerArray* temporary;
    size_t         index;

    if (array == NULL || source == NULL || (copy == NULL && array->destroy != NULL)) {
        errno = EINVAL;
        return -1;
    }
    temporary = c_pointer_array_new (array->destroy);
    if (temporary == NULL) {
        return -1;
    }
    for (index = 0; index < source->size; ++index) {
        void* value = source->data[index];
        if (copy != NULL && value != NULL && copy (value, &value, userData) != 0) {
            c_pointer_array_free (temporary);
            return -1;
        }
        if (c_pointer_array_append (temporary, value) != 0) {
            if (copy != NULL && array->destroy != NULL) {
                array->destroy (value);
            }
            c_pointer_array_free (temporary);
            return -1;
        }
    }
    return c_pointer_array_extend_take (array, temporary);
}

CPointerArray* c_pointer_array_copy (const CPointerArray* array, CCopyFunc copy, void* userData, CDestroyNotify destroy)
{
    CPointerArray* result;
    if (array == NULL || (copy == NULL && destroy != NULL)) {
        errno = EINVAL;
        return NULL;
    }
    result = c_pointer_array_new (destroy);
    if (result == NULL) {
        return NULL;
    }
    if (c_pointer_array_extend (result, array, copy, userData) != 0) {
        c_pointer_array_free (result);
        return NULL;
    }
    return result;
}

int c_pointer_array_to_data (CPointerArray* array, void*** data, size_t* size)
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

void c_pointer_array_visit (CPointerArray* array, CVisitFunc visit, void* userData)
{
    size_t index;
    if (array == NULL || visit == NULL) {
        errno = EINVAL;
        return;
    }
    for (index = 0; index < array->size; ++index) {
        visit (array->data[index], userData);
    }
}

int c_pointer_array_sort (CPointerArray* array, CCompareFunc compare)
{
    size_t index;

    if (array == NULL || compare == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (index = 1; index < array->size; ++index) {
        void* value = array->data[index];
        size_t position = index;
        while (position != 0 && compare (array->data[position - 1], value) > 0) {
            array->data[position] = array->data[position - 1];
            --position;
        }
        array->data[position] = value;
    }
    return 0;
}

int c_pointer_array_sort_values (CPointerArray* array, CCompareFunc compare)
{
    return c_pointer_array_sort (array, compare);
}

void c_pointer_array_foreach (CPointerArray* array, CVisitFunc visit, void* userData)
{
    c_pointer_array_visit (array, visit, userData);
}
