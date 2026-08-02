#include "atomic.h"

#include "internal/portability/atomic.h"

static CInternalAtomicUint32* c_atomic_int_storage (CAtomicInt* atomic)
{
    return (CInternalAtomicUint32*)atomic;
}

static const CInternalAtomicUint32* c_atomic_int_const_storage (const CAtomicInt* atomic)
{
    return (const CInternalAtomicUint32*)atomic;
}

void c_atomic_int_init (CAtomicInt* atomic, int32_t value)
{
    c_internal_atomic_uint32_init (c_atomic_int_storage (atomic), (uint32_t)value);
}

int32_t c_atomic_int_get (const CAtomicInt* atomic)
{
    return (int32_t)c_internal_atomic_uint32_load (c_atomic_int_const_storage (atomic));
}

void c_atomic_int_set (CAtomicInt* atomic, int32_t value)
{
    c_internal_atomic_uint32_store (c_atomic_int_storage (atomic), (uint32_t)value);
}

void c_atomic_int_inc (CAtomicInt* atomic)
{
    (void)c_internal_atomic_uint32_fetch_add (c_atomic_int_storage (atomic), 1);
}

bool c_atomic_int_dec_and_test (CAtomicInt* atomic)
{
    uint32_t oldValue = c_internal_atomic_uint32_fetch_add (c_atomic_int_storage (atomic), UINT32_MAX);

    return oldValue == 1;
}

bool c_atomic_int_compare_exchange (CAtomicInt* atomic, int32_t oldValue, int32_t newValue)
{
    uint32_t expected = (uint32_t)oldValue;

    return c_internal_atomic_uint32_compare_exchange (c_atomic_int_storage (atomic), &expected, (uint32_t)newValue);
}

int32_t c_atomic_int_exchange (CAtomicInt* atomic, int32_t newValue)
{
    CInternalAtomicUint32* storage = c_atomic_int_storage (atomic);
    uint32_t               expected;

    expected = c_internal_atomic_uint32_load (storage);
    for (;;) {
        uint32_t candidate = expected;
        if (c_internal_atomic_uint32_compare_exchange (storage, &candidate, (uint32_t)newValue)) {
            return (int32_t)expected;
        }
        expected = candidate;
    }
}

int32_t c_atomic_int_add (CAtomicInt* atomic, int32_t value)
{
    CInternalAtomicUint32* storage = c_atomic_int_storage (atomic);
    uint32_t               expected;

    expected = c_internal_atomic_uint32_load (storage);
    for (;;) {
        uint32_t candidate = expected;
        uint32_t nextValue = expected + (uint32_t)value;
        if (c_internal_atomic_uint32_compare_exchange (storage, &candidate, nextValue)) {
            return (int32_t)expected;
        }
        expected = candidate;
    }
}

static uint32_t c_atomic_uint_update (CAtomicUint* atomic, uint32_t value, uint32_t operation)
{
    CInternalAtomicUint32* storage = c_atomic_int_storage (atomic);
    uint32_t               expected;

    expected = c_internal_atomic_uint32_load (storage);
    for (;;) {
        uint32_t nextValue;
        switch (operation) {
        case 0:
            nextValue = expected & value;
            break;
        case 1:
            nextValue = expected | value;
            break;
        default:
            nextValue = expected ^ value;
            break;
        }
        {
            uint32_t candidate = expected;
            if (c_internal_atomic_uint32_compare_exchange (storage, &candidate, nextValue)) {
                return expected;
            }
            expected = candidate;
        }
    }
}

uint32_t c_atomic_uint_and (CAtomicUint* atomic, uint32_t value)
{
    return c_atomic_uint_update (atomic, value, 0);
}

uint32_t c_atomic_uint_or (CAtomicUint* atomic, uint32_t value)
{
    return c_atomic_uint_update (atomic, value, 1);
}

uint32_t c_atomic_uint_xor (CAtomicUint* atomic, uint32_t value)
{
    return c_atomic_uint_update (atomic, value, 2);
}

void c_atomic_pointer_init (CAtomicPointer* atomic, void* value)
{
    c_internal_atomic_pointer_init ((CInternalAtomicPointer*)atomic, value);
}

void* c_atomic_pointer_get (const CAtomicPointer* atomic)
{
    return c_internal_atomic_pointer_load ((const CInternalAtomicPointer*)atomic);
}

void c_atomic_pointer_set (CAtomicPointer* atomic, void* value)
{
    c_internal_atomic_pointer_store ((CInternalAtomicPointer*)atomic, value);
}

bool c_atomic_pointer_compare_exchange (CAtomicPointer* atomic, void* oldValue, void* newValue)
{
    void* expected = oldValue;

    return c_internal_atomic_pointer_compare_exchange ((CInternalAtomicPointer*)atomic, &expected, newValue);
}

void* c_atomic_pointer_exchange (CAtomicPointer* atomic, void* newValue)
{
    CInternalAtomicPointer* storage = (CInternalAtomicPointer*)atomic;
    void*                   expected;

    expected = c_internal_atomic_pointer_load (storage);
    for (;;) {
        void* candidate = expected;
        if (c_internal_atomic_pointer_compare_exchange (storage, &candidate, newValue)) {
            return expected;
        }
        expected = candidate;
    }
}
