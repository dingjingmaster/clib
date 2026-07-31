#include "ref-count.h"

#include "internal/portability/atomic.h"

#include <stdint.h>

static CInternalAtomicUint32* c_atomic_ref_count_storage (CAtomicRefCount* refCount)
{
    return (CInternalAtomicUint32*)refCount;
}

static const CInternalAtomicUint32* c_atomic_ref_count_const_storage (const CAtomicRefCount* refCount)
{
    return (const CInternalAtomicUint32*)refCount;
}

void c_ref_count_init (CRefCount* refCount)
{
    *refCount = 1;
}

void c_ref_count_inc (CRefCount* refCount)
{
    if (*refCount != UINT32_MAX) {
        ++(*refCount);
    }
}

bool c_ref_count_dec (CRefCount* refCount)
{
    if (*refCount == 0 || *refCount == UINT32_MAX) {
        return false;
    }

    --(*refCount);
    return *refCount == 0;
}

bool c_ref_count_compare (const CRefCount* refCount, uint32_t value)
{
    return *refCount == value;
}

void c_atomic_ref_count_init (CAtomicRefCount* refCount)
{
    c_internal_atomic_uint32_init (c_atomic_ref_count_storage (refCount), 1);
}

void c_atomic_ref_count_inc (CAtomicRefCount* refCount)
{
    CInternalAtomicUint32* storage = c_atomic_ref_count_storage (refCount);
    uint32_t               current = c_internal_atomic_uint32_load (storage);

    while (current != UINT32_MAX) {
        if (c_internal_atomic_uint32_compare_exchange (storage, &current, current + 1)) {
            return;
        }
    }
}

bool c_atomic_ref_count_dec (CAtomicRefCount* refCount)
{
    CInternalAtomicUint32* storage = c_atomic_ref_count_storage (refCount);
    uint32_t               current = c_internal_atomic_uint32_load (storage);

    while (current != 0 && current != UINT32_MAX) {
        uint32_t desired = current - 1;

        if (c_internal_atomic_uint32_compare_exchange (storage, &current, desired)) {
            return desired == 0;
        }
    }

    return false;
}

bool c_atomic_ref_count_compare (const CAtomicRefCount* refCount, uint32_t value)
{
    return c_internal_atomic_uint32_load (c_atomic_ref_count_const_storage (refCount)) == value;
}
