#include <clib/random.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CRandom* first = c_random_new (UINT64_C (12345));
    CRandom* second = c_random_new (UINT64_C (12345));
    uint32_t firstValue;
    uint32_t secondValue;
    uint32_t rangeValue;
    size_t   index;

    assert (first != NULL && second != NULL);
    for (index = 0; index < 100; ++index) {
        assert (c_random_next_uint32 (first, &firstValue) == 0);
        assert (c_random_next_uint32 (second, &secondValue) == 0);
        assert (firstValue == secondValue);
        assert (c_random_int_range (first, 10, 20, &rangeValue) == 0);
        assert (rangeValue >= 10 && rangeValue < 20);
        assert (c_random_int_range (second, 10, 20, &rangeValue) == 0);
        assert (rangeValue >= 10 && rangeValue < 20);
    }
    errno = 0;
    assert (c_random_int_range (first, 1, 1, &rangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_uint64 (NULL, NULL) == -1 && errno == EINVAL);
    c_random_free (first);
    c_random_free (second);
    c_random_free (NULL);
    return 0;
}
