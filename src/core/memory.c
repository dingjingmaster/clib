#include "memory.h"

#include <stdlib.h>

void* c_malloc (size_t size)
{
    return malloc (size);
}

void* c_calloc (size_t count, size_t size)
{
    return calloc (count, size);
}

void* c_realloc (void* ptr, size_t size)
{
    return realloc (ptr, size);
}

void c_free (void* ptr)
{
    free (ptr);
}
