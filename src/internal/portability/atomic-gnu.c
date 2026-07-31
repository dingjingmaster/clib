#include "atomic.h"

void c_internal_atomic_uint32_init (CInternalAtomicUint32* atomic, uint32_t value)
{
    atomic->value = value;
}

uint32_t c_internal_atomic_uint32_load (const CInternalAtomicUint32* atomic)
{
    return __atomic_load_n (&atomic->value, __ATOMIC_SEQ_CST);
}

void c_internal_atomic_uint32_store (CInternalAtomicUint32* atomic, uint32_t value)
{
    __atomic_store_n (&atomic->value, value, __ATOMIC_SEQ_CST);
}

bool c_internal_atomic_uint32_compare_exchange (CInternalAtomicUint32* atomic, uint32_t* expected, uint32_t desired)
{
    return __atomic_compare_exchange_n (&atomic->value, expected, desired, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

uint32_t c_internal_atomic_uint32_fetch_add (CInternalAtomicUint32* atomic, uint32_t value)
{
    return __atomic_fetch_add (&atomic->value, value, __ATOMIC_SEQ_CST);
}

void c_internal_atomic_pointer_init (CInternalAtomicPointer* atomic, void* value)
{
    atomic->value = value;
}

void* c_internal_atomic_pointer_load (const CInternalAtomicPointer* atomic)
{
    return __atomic_load_n (&atomic->value, __ATOMIC_SEQ_CST);
}

void c_internal_atomic_pointer_store (CInternalAtomicPointer* atomic, void* value)
{
    __atomic_store_n (&atomic->value, value, __ATOMIC_SEQ_CST);
}

bool c_internal_atomic_pointer_compare_exchange (CInternalAtomicPointer* atomic, void** expected, void* desired)
{
    return __atomic_compare_exchange_n (&atomic->value, expected, desired, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}
