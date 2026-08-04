#include "random.h"

#include "../internal/portability/entropy.h"

#include <clib/memory.h>

#include <errno.h>

struct _CRandom
{
    uint64_t state;
};

static uint64_t c_random_seed_state (uint64_t seed)
{
    return seed == 0 ? UINT64_C (0x9e3779b97f4a7c15) : seed;
}

static uint64_t c_random_next (CRandom* random)
{
    random->state ^= random->state >> 12;
    random->state ^= random->state << 25;
    random->state ^= random->state >> 27;
    return random->state * UINT64_C (2685821657736338717);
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

int c_random_system_bytes (void* buffer, size_t size)
{
    return c_portability_random_bytes (buffer, size);
}
