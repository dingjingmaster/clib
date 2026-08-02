#include "spin-lock.h"

#include "internal/portability/atomic.h"
#include "internal/portability/cpu.h"

static CInternalAtomicUint32* c_spin_lock_storage (CSpinLock* lock)
{
    return (CInternalAtomicUint32*)lock;
}

void c_spin_lock_init (CSpinLock* lock)
{
    c_internal_atomic_uint32_init (c_spin_lock_storage (lock), 0);
}

void c_spin_lock_lock (CSpinLock* lock)
{
    CInternalAtomicUint32* storage = c_spin_lock_storage (lock);
    uint32_t               expected;

    for (;;) {
        expected = 0;
        if (c_internal_atomic_uint32_compare_exchange (storage, &expected, 1))
            return;
        c_internal_cpu_relax ();
    }
}

bool c_spin_lock_try_lock (CSpinLock* lock)
{
    uint32_t expected = 0;
    return c_internal_atomic_uint32_compare_exchange (c_spin_lock_storage (lock), &expected, 1);
}

void c_spin_lock_unlock (CSpinLock* lock)
{
    c_internal_atomic_uint32_store (c_spin_lock_storage (lock), 0);
}
