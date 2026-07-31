#include "atomic.h"

#include <windows.h>

void c_internal_atomic_uint32_init (CInternalAtomicUint32* atomic, uint32_t value)
{
    atomic->value = value;
}

uint32_t c_internal_atomic_uint32_load (const CInternalAtomicUint32* atomic)
{
    LONG value = InterlockedCompareExchange ((volatile LONG*)&atomic->value, 0, 0);

    return (uint32_t)value;
}

void c_internal_atomic_uint32_store (CInternalAtomicUint32* atomic, uint32_t value)
{
    InterlockedExchange ((volatile LONG*)&atomic->value, (LONG)value);
}

bool c_internal_atomic_uint32_compare_exchange (CInternalAtomicUint32* atomic, uint32_t* expected, uint32_t desired)
{
    LONG previous = InterlockedCompareExchange ((volatile LONG*)&atomic->value, (LONG)desired, (LONG)*expected);

    if ((uint32_t)previous == *expected) {
        return true;
    }

    *expected = (uint32_t)previous;
    return false;
}

uint32_t c_internal_atomic_uint32_fetch_add (CInternalAtomicUint32* atomic, uint32_t value)
{
    LONG previous = InterlockedExchangeAdd ((volatile LONG*)&atomic->value, (LONG)value);

    return (uint32_t)previous;
}

void c_internal_atomic_pointer_init (CInternalAtomicPointer* atomic, void* value)
{
    atomic->value = value;
}

void* c_internal_atomic_pointer_load (const CInternalAtomicPointer* atomic)
{
    return InterlockedCompareExchangePointer ((void* volatile*)&atomic->value, NULL, NULL);
}

void c_internal_atomic_pointer_store (CInternalAtomicPointer* atomic, void* value)
{
    InterlockedExchangePointer ((void* volatile*)&atomic->value, value);
}

bool c_internal_atomic_pointer_compare_exchange (CInternalAtomicPointer* atomic, void** expected, void* desired)
{
    void* previous = InterlockedCompareExchangePointer ((void* volatile*)&atomic->value, desired, *expected);

    if (previous == *expected) {
        return true;
    }

    *expected = previous;
    return false;
}
