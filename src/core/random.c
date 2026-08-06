#include "random.h"

#include "../internal/portability/entropy.h"
#include "../internal/portability/wait.h"

#include <clib/memory.h>
#include <clib/once.h>

#include <errno.h>
#include <time.h>

#if defined(_WIN32)
#include <process.h>
#else
#include <unistd.h>
#endif

#define C_RANDOM_MT_N 624u
#define C_RANDOM_MT_M 397u
#define C_RANDOM_MATRIX_A UINT32_C (0x9908b0df)
#define C_RANDOM_UPPER_MASK UINT32_C (0x80000000)
#define C_RANDOM_LOWER_MASK UINT32_C (0x7fffffff)
#define C_RANDOM_DOUBLE_TRANSFORM (2.3283064365386962890625e-10)

struct _CRandom
{
    uint32_t mt[C_RANDOM_MT_N];
    uint32_t mti;
};

static COnce          gsGlobalRandomOnce = C_ONCE_INIT;
static CInternalMutex gsGlobalRandomMutex;
static CRandom        gsGlobalRandom;
static bool           gsGlobalRandomReady;

static void c_random_seed_uint32 (CRandom* random, uint32_t seed)
{
    uint32_t index;

    random->mt[0] = seed;
    for (index = 1; index < C_RANDOM_MT_N; ++index) {
        random->mt[index] = UINT32_C (1812433253) * (random->mt[index - 1] ^ (random->mt[index - 1] >> 30)) + index;
    }
    random->mti = C_RANDOM_MT_N;
}

static void c_random_seed_uint64 (CRandom* random, uint64_t seed)
{
    uint32_t seeds[2];

    if ((seed >> 32) == 0) {
        c_random_seed_uint32 (random, (uint32_t)seed);
        return;
    }
    seeds[0] = (uint32_t)seed;
    seeds[1] = (uint32_t)(seed >> 32);
    c_random_set_seed_array (random, seeds, sizeof (seeds) / sizeof (seeds[0]));
}

static void c_random_seed_array_internal (CRandom* random, const uint32_t* seeds, size_t count)
{
    size_t i = 1;
    size_t j = 0;
    size_t k;

    if (count == 0) {
        c_random_seed_uint32 (random, 0);
        return;
    }
    c_random_seed_uint32 (random, UINT32_C (19650218));
    for (k = C_RANDOM_MT_N > count ? C_RANDOM_MT_N : count; k != 0; --k) {
        random->mt[i] = (random->mt[i] ^ ((random->mt[i - 1] ^ (random->mt[i - 1] >> 30)) * UINT32_C (1664525))) +
                        seeds[j] + (uint32_t)j;
        ++i;
        ++j;
        if (i >= C_RANDOM_MT_N) {
            random->mt[0] = random->mt[C_RANDOM_MT_N - 1];
            i = 1;
        }
        if (j >= count)
            j = 0;
    }
    for (k = C_RANDOM_MT_N - 1; k != 0; --k) {
        random->mt[i] =
            (random->mt[i] ^ ((random->mt[i - 1] ^ (random->mt[i - 1] >> 30)) * UINT32_C (1566083941))) - (uint32_t)i;
        ++i;
        if (i >= C_RANDOM_MT_N) {
            random->mt[0] = random->mt[C_RANDOM_MT_N - 1];
            i = 1;
        }
    }
    random->mt[0] = UINT32_C (0x80000000);
}

static uint32_t c_random_next_uint32_internal (CRandom* random)
{
    uint32_t              y;
    size_t                kk;
    static const uint32_t mag01[2] = {UINT32_C (0), C_RANDOM_MATRIX_A};

    if (random->mti >= C_RANDOM_MT_N) {
        for (kk = 0; kk < C_RANDOM_MT_N - C_RANDOM_MT_M; ++kk) {
            y = (random->mt[kk] & C_RANDOM_UPPER_MASK) | (random->mt[kk + 1] & C_RANDOM_LOWER_MASK);
            random->mt[kk] = random->mt[kk + C_RANDOM_MT_M] ^ (y >> 1) ^ mag01[y & UINT32_C (1)];
        }
        for (; kk < C_RANDOM_MT_N - 1; ++kk) {
            y = (random->mt[kk] & C_RANDOM_UPPER_MASK) | (random->mt[kk + 1] & C_RANDOM_LOWER_MASK);
            random->mt[kk] = random->mt[kk - (C_RANDOM_MT_N - C_RANDOM_MT_M)] ^ (y >> 1) ^ mag01[y & UINT32_C (1)];
        }
        y = (random->mt[C_RANDOM_MT_N - 1] & C_RANDOM_UPPER_MASK) | (random->mt[0] & C_RANDOM_LOWER_MASK);
        random->mt[C_RANDOM_MT_N - 1] = random->mt[C_RANDOM_MT_M - 1] ^ (y >> 1) ^ mag01[y & UINT32_C (1)];
        random->mti = 0;
    }
    y = random->mt[random->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & UINT32_C (0x9d2c5680);
    y ^= (y << 15) & UINT32_C (0xefc60000);
    y ^= y >> 18;
    return y;
}

static void c_random_global_init (void* userData)
{
    uint64_t seed;

    (void)userData;
    if (!c_internal_mutex_init (&gsGlobalRandomMutex))
        return;
    if (c_random_system_bytes (&seed, sizeof (seed)) == 0)
        c_random_seed_uint64 (&gsGlobalRandom, seed);
    else
        c_random_seed_uint32 (&gsGlobalRandom, 0);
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
    c_random_seed_uint64 (random, seed);
    return random;
}

CRandom* c_random_new_system_seeded (void)
{
    uint64_t seed;

    if (c_random_system_bytes (&seed, sizeof (seed)) != 0)
        return NULL;
    return c_random_new (seed);
}

CRandom* c_random_new_auto_seeded (void)
{
    uint32_t  seeds[4];
    uintptr_t addressMix = (uintptr_t)&seeds;

    if (c_random_system_bytes (seeds, sizeof (seeds)) == 0)
        return c_random_new_seed_array (seeds, sizeof (seeds) / sizeof (seeds[0]));

    seeds[0] = (uint32_t)time (NULL);
    seeds[1] = (uint32_t)clock ();
#if defined(_WIN32)
    seeds[2] = (uint32_t)_getpid ();
#else
    seeds[2] = (uint32_t)getpid ();
#endif
    seeds[3] = (uint32_t)(addressMix ^ (addressMix >> 32));
    return c_random_new_seed_array (seeds, sizeof (seeds) / sizeof (seeds[0]));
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
    c_random_seed_array_internal (random, seeds, count);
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
    *copy = *random;
    return copy;
}

int c_random_reset (CRandom* random, uint64_t seed)
{
    if (random == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_random_seed_uint64 (random, seed);
    return 0;
}

int c_random_set_seed (CRandom* random, uint32_t seed)
{
    if (random == NULL) {
        errno = EINVAL;
        return -1;
    }
    c_random_seed_uint32 (random, seed);
    return 0;
}

int c_random_set_seed_array (CRandom* random, const uint32_t* seeds, size_t count)
{
    if (random == NULL || (seeds == NULL && count != 0)) {
        errno = EINVAL;
        return -1;
    }
    c_random_seed_array_internal (random, seeds, count);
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
    *value = c_random_next_uint32_internal (random);
    return 0;
}

int c_random_next_uint64 (CRandom* random, uint64_t* value)
{
    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = ((uint64_t)c_random_next_uint32_internal (random) << 32) | c_random_next_uint32_internal (random);
    return 0;
}

int c_random_next_double (CRandom* random, double* value)
{
    double sample;

    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    sample = (double)c_random_next_uint32_internal (random) * C_RANDOM_DOUBLE_TRANSFORM;
    sample = (sample + (double)c_random_next_uint32_internal (random)) * C_RANDOM_DOUBLE_TRANSFORM;
    if (sample >= 1.0)
        return c_random_next_double (random, value);
    *value = sample;
    return 0;
}

int c_random_next_boolean (CRandom* random, bool* value)
{
    if (random == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = (c_random_next_uint32_internal (random) & (UINT32_C (1) << 15)) != 0;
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
    c_random_seed_uint32 (&gsGlobalRandom, seed);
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

int c_random_global_int_range (uint32_t begin, uint32_t end, uint32_t* value)
{
    int result;

    if (value == NULL || begin >= end) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_global_lock () != 0)
        return -1;
    result = c_random_int_range (&gsGlobalRandom, begin, end, value);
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
