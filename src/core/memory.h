#ifndef CLIB_MEMORY_H
#define CLIB_MEMORY_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

C_API void *c_malloc(size_t size);
C_API void *c_calloc(size_t count, size_t size);
C_API void *c_realloc(void *ptr, size_t size);
C_API void c_free(void *ptr);

C_END_EXTERN_C

#endif
