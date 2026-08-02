#include "once.h"

#include "internal/portability/atomic.h"

static CInternalAtomicUint32* c_once_storage (COnce* once)
{
    return (CInternalAtomicUint32*)once;
}

void c_once_init (COnce* once)
{
    c_internal_atomic_uint32_init (c_once_storage (once), 0);
}

void c_once_call (COnce* once, COnceFunc func, void* userData)
{
    CInternalAtomicUint32* storage = c_once_storage (once);
    uint32_t               expected = 0;

    if (c_internal_atomic_uint32_load (storage) == 2)
        return;
    if (c_internal_atomic_uint32_compare_exchange (storage, &expected, 1)) {
        func (userData);
        c_internal_atomic_uint32_store (storage, 2);
        return;
    }
    while (c_internal_atomic_uint32_load (storage) != 2) {
    }
}
