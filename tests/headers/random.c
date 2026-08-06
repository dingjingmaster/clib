#include <clib/random.h>

#include <assert.h>

int main (void)
{
    CRandom*       random = c_random_new (1);
    CRandom*       seeded;
    const uint32_t seeds[] = {7u, 11u};
    uint32_t       value;
    int32_t        signedValue;
    double         doubleValue;
    unsigned char  bytes[4];

    assert (random != NULL);
    seeded = c_random_new_seed_array (seeds, sizeof (seeds) / sizeof (seeds[0]));
    assert (seeded != NULL);
    assert (c_random_set_seed (random, 5u) == 0);
    assert (c_random_set_seed_array (seeded, seeds, sizeof (seeds) / sizeof (seeds[0])) == 0);
    assert (c_random_next_uint32 (random, &value) == 0);
    assert (c_random_int32_range (random, -4, 4, &signedValue) == 0);
    assert (c_random_double_range (random, 1.0, 2.0, &doubleValue) == 0);
    assert (c_random_global_set_seed (5u) == 0);
    assert (c_random_global_next_uint32 (&value) == 0);
    assert (c_random_global_int32_range (1, 3, &signedValue) == 0);
    assert (c_random_global_double_range (1.0, 3.0, &doubleValue) == 0);
    assert (c_random_system_bytes (bytes, sizeof (bytes)) == 0);
    c_random_free (seeded);
    c_random_free (random);
    return 0;
}
