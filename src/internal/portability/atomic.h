#ifndef CLIB_INTERNAL_PORTABILITY_ATOMIC_H
#define CLIB_INTERNAL_PORTABILITY_ATOMIC_H

#include <stdbool.h>
#include <stdint.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CInternalAtomicUint32  CInternalAtomicUint32;
typedef struct _CInternalAtomicPointer CInternalAtomicPointer;
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CInternalAtomicUint32
{
    volatile uint32_t value;
};

struct _CInternalAtomicPointer
{
    void* volatile value;
};

void     c_internal_atomic_uint32_init (CInternalAtomicUint32* atomic, uint32_t value);
uint32_t c_internal_atomic_uint32_load (const CInternalAtomicUint32* atomic);
void     c_internal_atomic_uint32_store (CInternalAtomicUint32* atomic, uint32_t value);
bool c_internal_atomic_uint32_compare_exchange (CInternalAtomicUint32* atomic, uint32_t* expected, uint32_t desired);
uint32_t c_internal_atomic_uint32_fetch_add (CInternalAtomicUint32* atomic, uint32_t value);

void  c_internal_atomic_pointer_init (CInternalAtomicPointer* atomic, void* value);
void* c_internal_atomic_pointer_load (const CInternalAtomicPointer* atomic);
void  c_internal_atomic_pointer_store (CInternalAtomicPointer* atomic, void* value);
bool  c_internal_atomic_pointer_compare_exchange (CInternalAtomicPointer* atomic, void** expected, void* desired);

#endif
