#include <clib/random.h>

#include <assert.h>

int main (void)
{
    CRandom* random = c_random_new (1);
    uint32_t value;

    assert (random != NULL);
    assert (c_random_next_uint32 (random, &value) == 0);
    c_random_free (random);
    return 0;
}
