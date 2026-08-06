#include "random.h"

#include "../internal/portability/entropy.h"
#include "../internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/once.h>

#include <errno.h>

struct _CRandom
{
    uint64_t state;
};

static COnce          gsGlobalRandomOnce = C_ONCE_INIT;
static CInternalMutex gsGlobalRandomMutex;
static CRandom        gsGlobalRandom = {UINT64_C (0x9e3779b97f4a7c15)};
static bool           gsGlobalRandomReady;

static uint64_t c_random_seed_state (uint64_t seed)
{
    return seed == 0 ? UINT64_C (0x9e3779b97f4a7c15) : seed;
}

static uint64_t c_random_seed_array_state (const uint32_t* seeds, size_t count)
{
    uint64_t state = UINT64_C (1469598103934665603);
    size_t   index;

    if (count == 0)
        return c_random_seed_state (0);
    for (index = 0; index < count; ++index) {
        state ^= (uint64_t)seeds[index] + UINT64_C (0x9e3779b97f4a7c15) + (state << 6) + (state >> 2);
        state *= UINT64_C (1099511628211);
    }
    return c_random_seed_state (state);
}

static uint64_t c_random_next (CRandom* random)
{
    random->state ^= random->state >> 12;
    random->state ^= random->state << 25;
    random->state ^= random->state >> 27;
    return random->state * UINT64_C (2685821657736338717);
}

static void c_random_global_init (void* userData)
{
    uint64_t seed;

    (void)userData;
    if (!c_internal_mutex_init (&gsGlobalRandomMutex))
        return;
    if (c_random_system_bytes (&seed, sizeof (seed)) == 0)
        gsGlobalRandom.state = c_random_seed_state (seed);
    gsGlobalRandomReady = true;
}

static int c_random_global_lock (void)
{
    c_once_call (&gsGlobalRandomOnce, c_random_global_init, NULL);
    if (!gsGlobalRandomReady) {
        errno = ENOMEM;
        return -1;
    }
    c_internal_mutex_lock (&gsGlobalRandomMutex);
    return 0;
}

CRandom* c_random_new (uint64_t seed)
{
    CRandom* random = (CRandom*)c_malloc (sizeof (*random));

    if (random == NULL) {
        return NULL;
    }
    random->state = c_random_seed_state (seed);
    return random;
}

CRandom* c_random_new_system_seeded (void)
{
    uint64_t seed;

    if (c_random_system_bytes (&seed, sizeof (seed)) != 0)
        return NULL;
    return c_random_new (seed);
}

CRandom* c_random_new_seed_array (const uint32_t* seeds, size_t count)
{
    CRandom* random;

    if (seeds == NULL && count != 0) {
        errno = EINVAL;
        return NULL;
    }
    random = (CRandom*)c_malloc (sizeof (*random));
    if (random == NULL)
        return NULL;
    random->state = c_random_seed_array_state (seeds, count);
    return random;
}

CRandom* c_random_copy (const CRandom* random)
{
    CRandom* copy;

    if (random == NULL) {
        errno = EINVAL;
        return NULL;
    }
    copy = (CRandom*)c_malloc (sizeof (*copy));
    if (copy == NULL) {
        return NULL;
    }
    copy->state = random->state;
    return copy;
}

int c_random_reset (CRandom* random, uint64_t seed)
{
    if (random == NULL) {
        errno = EINVAL;
        return -1;
    }
    random->state = c_random_seed_state (seed);
    return 0;
}

int c_random_set_seed_array (CRandom* random, const uint32_t* seeds, size_t count)
{
    if (random == NULL || (seeds == NULL && count != 0)) {
        errno = EINVAL;
        return -1;
    }
    random->state = c_random_seed_array_state (seeds, count);
    return 0;
}

void c_random_free (CRandom* random)
{
    c_free (random);
}

int c_random_next_uint32 (CRandom* random, uint32_t* value)
{
    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = (uint32_t)(c_random_next (random) >> 32);
    return 0;
}

int c_random_next_uint64 (CRandom* random, uint64_t* value)
{
    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = c_random_next (random);
    return 0;
}

int c_random_next_double (CRandom* random, double* value)
{
    uint64_t sample;

    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    sample = c_random_next (random) >> 11;
    *value = (double)sample / 9007199254740992.0;
    return 0;
}

int c_random_next_boolean (CRandom* random, bool* value)
{
    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = (c_random_next (random) & UINT64_C (1)) != 0;
    return 0;
}

int c_random_int_range (CRandom* random, uint32_t begin, uint32_t end, uint32_t* value)
{
    uint32_t span;
    uint32_t threshold;
    uint32_t sample;

    if (random == NULL || value == NULL || begin >= end) {
        errno = EINVAL;
        return -1;
    }
    span = end - begin;
    threshold = (uint32_t)(-span) % span;
    do {
        if (c_random_next_uint32 (random, &sample) != 0) {
            return -1;
        }
    } while (sample < threshold);
    *value = begin + sample % span;
    return 0;
}

int c_random_int32_range (CRandom* random, int32_t begin, int32_t end, int32_t* value)
{
    uint32_t sample;
    uint32_t span;
    uint32_t threshold;

    if (random == NULL || value == NULL || begin >= end) {
        errno = EINVAL;
        return -1;
    }
    span = (uint32_t)((int64_t)end - (int64_t)begin);
    threshold = (uint32_t)(-span) % span;
    do {
        if (c_random_next_uint32 (random, &sample) != 0)
            return -1;
    } while (sample < threshold);
    *value = (int32_t)((int64_t)begin + (int64_t)(sample % span));
    return 0;
}

int c_random_double_range (CRandom* random, double begin, double end, double* value)
{
    double sample;

    if (random == NULL || value == NULL || !(begin < end)) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_next_double (random, &sample) != 0)
        return -1;
    *value = begin + (end - begin) * sample;
    return 0;
}

int c_random_global_set_seed (uint32_t seed)
{
    if (c_random_global_lock () != 0)
        return -1;
    gsGlobalRandom.state = c_random_seed_state (seed);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return 0;
}

int c_random_global_next_uint32 (uint32_t* value)
{
    int result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_next_uint32 (&gsGlobalRandom, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_global_next_uint64 (uint64_t* value)
{
    int result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_next_uint64 (&gsGlobalRandom, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_global_next_boolean (bool* value)
{
    int result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_next_boolean (&gsGlobalRandom, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_global_next_double (double* value)
{
    int result;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_next_double (&gsGlobalRandom, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_global_int32_range (int32_t begin, int32_t end, int32_t* value)
{
    int result;

    if (value == NULL || begin >= end) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_int32_range (&gsGlobalRandom, begin, end, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_global_double_range (double begin, double end, double* value)
{
    int result;

    if (value == NULL || !(begin < end)) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_double_range (&gsGlobalRandom, begin, end, value);
    c_internal_mutex_unlock (&gsGlobalRandomMutex);
    return result;
}

int c_random_system_bytes (void* buffer, size_t size)
{
    return c_portability_random_bytes (buffer, size);
}
