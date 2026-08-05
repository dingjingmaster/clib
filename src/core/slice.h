#ifndef CLIB_SLICE_H
#define CLIB_SLICE_H

#include <clib/macro.h>

#include <stddef.h>

C_BEGIN_EXTERN_C

typedef struct _CSliceAllocator CSliceAllocator;

C_API CSliceAllocator* c_slice_allocator_new (size_t elementSize);
C_API void*            c_slice_allocator_alloc (CSliceAllocator* allocator);
C_API void*            c_slice_allocator_alloc0 (CSliceAllocator* allocator);
C_API void             c_slice_allocator_free (CSliceAllocator* allocator, void* value);
C_API void             c_slice_allocator_free_chain (CSliceAllocator* allocator, void* const* values, size_t count);
C_API void             c_slice_allocator_free_object (CSliceAllocator* allocator);

C_END_EXTERN_C

#endif
