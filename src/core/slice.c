#include "slice.h"

#include <clib/memory.h>

#include <errno.h>

struct _CSliceAllocator
{
    size_t elementSize;
};

CSliceAllocator* c_slice_allocator_new (size_t elementSize)
{
    CSliceAllocator* allocator;

    if (elementSize == 0) {
        errno = EINVAL;
        return NULL;
    }
    allocator = (CSliceAllocator*)c_malloc (sizeof (*allocator));
    if (allocator == NULL)
        return NULL;
    allocator->elementSize = elementSize;
    return allocator;
}

void* c_slice_allocator_alloc (CSliceAllocator* allocator)
{
    if (allocator == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_malloc (allocator->elementSize);
}

void* c_slice_allocator_alloc0 (CSliceAllocator* allocator)
{
    if (allocator == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_calloc (1, allocator->elementSize);
}

void c_slice_allocator_free (CSliceAllocator* allocator, void* value)
{
    if (allocator == NULL) {
        errno = EINVAL;
        return;
    }
    c_free (value);
}

void c_slice_allocator_free_chain (CSliceAllocator* allocator, void* const* values, size_t count)
{
    size_t index;

    if (allocator == NULL || (count != 0 && values == NULL)) {
        errno = EINVAL;
        return;
    }
    for (index = 0; index < count; ++index)
        c_free (values[index]);
}

void c_slice_allocator_free_object (CSliceAllocator* allocator)
{
    c_free (allocator);
}
