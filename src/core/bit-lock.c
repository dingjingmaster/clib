#include "bit-lock.h"

#include "internal/portability/atomic.h"
#include "internal/portability/cpu.h"

static bool c_bit_valid (uint32_t lockBit)
{
    return lockBit < 32;
}

bool c_bit_try_lock (CAtomicUint* address, uint32_t lockBit)
{
    CInternalAtomicUint32* storage;
    uint32_t               expected;
    uint32_t               mask;

    if (address == NULL || !c_bit_valid (lockBit)) {
        return false;
    }

    storage = (CInternalAtomicUint32*)address;
    mask = (uint32_t)1u << lockBit;
    expected = c_internal_atomic_uint32_load (storage);
    for (;;) {
        if ((expected & mask) != 0) {
            return false;
        }
        {
            uint32_t candidate = expected;
            if (c_internal_atomic_uint32_compare_exchange (storage, &candidate, expected | mask)) {
                return true;
            }
            expected = candidate;
        }
    }
}

void c_bit_lock (CAtomicUint* address, uint32_t lockBit)
{
    if (address == NULL || !c_bit_valid (lockBit)) {
        return;
    }
    while (!c_bit_try_lock (address, lockBit)) {
        c_internal_cpu_relax ();
    }
}

void c_bit_unlock (CAtomicUint* address, uint32_t lockBit)
{
    CInternalAtomicUint32* storage;
    uint32_t               expected;
    uint32_t               mask;

    if (address == NULL || !c_bit_valid (lockBit)) {
        return;
    }

    storage = (CInternalAtomicUint32*)address;
    mask = (uint32_t)1u << lockBit;
    expected = c_internal_atomic_uint32_load (storage);
    for (;;) {
        uint32_t candidate = expected;
        if (c_internal_atomic_uint32_compare_exchange (storage, &candidate, expected & ~mask)) {
            return;
        }
        expected = candidate;
    }
}
