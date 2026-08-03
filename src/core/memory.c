#include "memory.h"

#include <clib/checked-math.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

void* c_malloc (size_t size)
{
    return malloc (size);
}

void* c_malloc0 (size_t size)
{
    return c_calloc (1, size);
}

void* c_calloc (size_t count, size_t size)
{
    return calloc (count, size);
}

void* c_realloc (void* ptr, size_t size)
{
    return realloc (ptr, size);
}

void* c_malloc_array (size_t count, size_t elementSize)
{
    size_t size = 0;

    if (c_size_multiply_checked (count, elementSize, &size) != 0) {
        return NULL;
    }

    return c_malloc (size);
}

void* c_calloc_array (size_t count, size_t elementSize)
{
    size_t size = 0;

    if (c_size_multiply_checked (count, elementSize, &size) != 0) {
        return NULL;
    }

    return c_calloc (count, elementSize);
}

void* c_realloc_array (void* ptr, size_t count, size_t elementSize)
{
    size_t size = 0;

    if (c_size_multiply_checked (count, elementSize, &size) != 0) {
        return NULL;
    }

    return c_realloc (ptr, size);
}

void* c_memdup (const void* data, size_t size)
{
    void* copy = NULL;

    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (size == 0) {
        return NULL;
    }

    copy = c_malloc (size);
    if (copy == NULL) {
        return copy;
    }

    memcpy (copy, data, size);
    return copy;
}

int c_memzero (void* data, size_t size)
{
    if (data == NULL && size != 0) {
        errno = EINVAL;
        return -1;
    }
    if (size != 0) {
        memset (data, 0, size);
    }
    return 0;
}

void c_free (void* ptr)
{
    free (ptr);
}

void c_clear_pointer (void* pointer, CDestroyNotify destroy)
{
    void* value = NULL;

    if (pointer == NULL) {
        return;
    }

    value = *(void**)pointer;
    *(void**)pointer = NULL;
    if (value != NULL && destroy != NULL) {
        destroy (value);
    }
}

void* c_steal_pointer (void* pointer)
{
    void* value = NULL;

    if (pointer == NULL) {
        return NULL;
    }

    value = *(void**)pointer;
    *(void**)pointer = NULL;
    return value;
}

void c_nullify_pointer (void* pointer)
{
    if (pointer != NULL)
        *(void**)pointer = NULL;
}
