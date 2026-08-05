#include <clib/random.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CRandom* first = c_random_new (UINT64_C (12345));
    CRandom* second = c_random_new (UINT64_C (12345));
    CRandom* resetReference = c_random_new (UINT64_C (54321));
    CRandom* copy;
    uint32_t firstValue;
    uint32_t secondValue;
    uint32_t rangeValue;
    uint64_t firstWide;
    uint64_t secondWide;
    double   firstDouble;
    double   secondDouble;
    bool     firstBoolean;
    bool     secondBoolean;
    size_t   index;

    assert (first != NULL && second != NULL && resetReference != NULL);
    for (index = 0; index < 100; ++index) {
        assert (c_random_next_uint32 (first, &firstValue) == 0);
        assert (c_random_next_uint32 (second, &secondValue) == 0);
        assert (firstValue == secondValue);
        assert (c_random_int_range (first, 10, 20, &rangeValue) == 0);
        assert (rangeValue >= 10 && rangeValue < 20);
        assert (c_random_int_range (second, 10, 20, &rangeValue) == 0);
        assert (rangeValue >= 10 && rangeValue < 20);
        assert (c_random_next_double (first, &firstDouble) == 0);
        assert (c_random_next_double (second, &secondDouble) == 0);
        assert (firstDouble == secondDouble);
        assert (firstDouble >= 0.0 && firstDouble < 1.0);
        assert (c_random_next_boolean (first, &firstBoolean) == 0);
        assert (c_random_next_boolean (second, &secondBoolean) == 0);
        assert (firstBoolean == secondBoolean);
    }
    copy = c_random_copy (first);
    assert (copy != NULL);
    for (index = 0; index < 100; ++index) {
        assert (c_random_next_uint64 (first, &firstWide) == 0);
        assert (c_random_next_uint64 (copy, &secondWide) == 0);
        assert (firstWide == secondWide);
    }
    c_random_free (copy);
    errno = 0;
    assert (c_random_copy (NULL) == NULL && errno == EINVAL);
    assert (c_random_reset (first, UINT64_C (54321)) == 0);
    for (index = 0; index < 100; ++index) {
        assert (c_random_next_uint64 (first, &firstWide) == 0);
        assert (c_random_next_uint64 (resetReference, &secondWide) == 0);
        assert (firstWide == secondWide);
    }
    errno = 0;
    assert (c_random_next_uint32 (first, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_uint64 (first, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_double (first, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_boolean (first, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_int_range (first, 1, 2, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_reset (NULL, 1) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_int_range (first, 1, 1, &rangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_uint64 (NULL, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_double (NULL, &firstDouble) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_next_boolean (NULL, &firstBoolean) == -1 && errno == EINVAL);
    {
        unsigned char bytes[32];
        unsigned char other[32];

        assert (c_random_system_bytes (NULL, 0) == 0);
        assert (c_random_system_bytes (bytes, sizeof (bytes)) == 0);
        assert (c_random_system_bytes (other, sizeof (other)) == 0);
        for (index = 0; index < sizeof (bytes); index++)
            if (bytes[index] != other[index])
                break;
        assert (index != sizeof (bytes));
        errno = 0;
        assert (c_random_system_bytes (NULL, 1) == -1 && errno == EINVAL);
    }
    c_random_free (first);
    c_random_free (second);
    c_random_free (resetReference);
    c_random_free (NULL);
    return 0;
}
