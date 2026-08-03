#include "tls.h"

#include "internal/portability/atomic.h"
#include "internal/portability/tls.h"

#include <errno.h>

#define C_TLS_KEY_COUNT 32u
#define C_TLS_DESTRUCTOR_ROUNDS 4u

static CInternalAtomicUint32         gsTlsKeys;
static CDestroyNotify                gsTlsDestructors[C_TLS_KEY_COUNT];
static C_INTERNAL_THREAD_LOCAL void* gsTlsValues[C_TLS_KEY_COUNT];

static bool c_tls_key_valid (CTlsKey key)
{
    return key < C_TLS_KEY_COUNT && (c_internal_atomic_uint32_load (&gsTlsKeys) & (UINT32_C (1) << key)) != 0;
}

bool c_tls_key_new (CTlsKey* key)
{
    return c_tls_key_new_full (key, NULL);
}

bool c_tls_key_new_full (CTlsKey* key, CDestroyNotify destroy)
{
    uint32_t current;
    uint32_t index;
    uint32_t mask;

    if (key == NULL) {
        errno = EINVAL;
        return false;
    }
    for (;;) {
        current = c_internal_atomic_uint32_load (&gsTlsKeys);
        for (index = 0; index < C_TLS_KEY_COUNT; ++index) {
            mask = UINT32_C (1) << index;
            if ((current & mask) != 0)
                continue;
            if (c_internal_atomic_uint32_compare_exchange (&gsTlsKeys, &current, current | mask)) {
                gsTlsDestructors[index] = destroy;
                *key = index;
                return true;
            }
            break;
        }
        if (index == C_TLS_KEY_COUNT)
            break;
    }
    errno = ENOSPC;
    return false;
}

bool c_tls_key_free (CTlsKey key)
{
    uint32_t current;
    uint32_t mask;

    if (!c_tls_key_valid (key)) {
        errno = EINVAL;
        return false;
    }
    mask = UINT32_C (1) << key;
    current = c_internal_atomic_uint32_load (&gsTlsKeys);
    for (;;) {
        if ((current & mask) == 0) {
            errno = EINVAL;
            return false;
        }
        if (c_internal_atomic_uint32_compare_exchange (&gsTlsKeys, &current, current & ~mask))
            break;
    }
    gsTlsValues[key] = NULL;
    gsTlsDestructors[key] = NULL;
    return true;
}

void* c_tls_get (CTlsKey key)
{
    if (!c_tls_key_valid (key)) {
        errno = EINVAL;
        return NULL;
    }
    return gsTlsValues[key];
}

bool c_tls_set (CTlsKey key, void* value)
{
    if (!c_tls_key_valid (key)) {
        errno = EINVAL;
        return false;
    }
    gsTlsValues[key] = value;
    return true;
}

void c_tls_thread_cleanup (void)
{
    uint32_t       round;
    uint32_t       key;
    bool           invoked;
    void*          value;
    CDestroyNotify destroy;

    for (round = 0; round < C_TLS_DESTRUCTOR_ROUNDS; ++round) {
        invoked = false;
        for (key = 0; key < C_TLS_KEY_COUNT; ++key) {
            if (!c_tls_key_valid (key) || gsTlsDestructors[key] == NULL || gsTlsValues[key] == NULL)
                continue;
            value = gsTlsValues[key];
            gsTlsValues[key] = NULL;
            destroy = gsTlsDestructors[key];
            destroy (value);
            invoked = true;
        }
        if (!invoked)
            break;
    }
    for (key = 0; key < C_TLS_KEY_COUNT; ++key)
        if (gsTlsDestructors[key] != NULL)
            gsTlsValues[key] = NULL;
}
