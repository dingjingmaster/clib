#include <clib/random.h>

#include <assert.h>
#include <errno.h>

int main (void)
{
    CRandom* first = c_random_new (UINT64_C (12345));
    CRandom* second = c_random_new (UINT64_C (12345));
    CRandom* resetReference = c_random_new (UINT64_C (54321));
    CRandom* setSeedReference = c_random_new (UINT64_C (9876));
    CRandom* systemSeeded;
    CRandom* seedArrayFirst;
    CRandom* seedArraySecond;
    CRandom* autoSeeded;
    CRandom* copy;
    uint32_t firstValue;
    uint32_t secondValue;
    uint32_t rangeValue;
    uint64_t firstWide;
    uint64_t secondWide;
    int32_t  signedRangeValue;
    double   firstDouble;
    double   secondDouble;
    double   doubleRangeValue;
    bool     firstBoolean;
    bool     secondBoolean;
    size_t   index;

    assert (first != NULL && second != NULL && resetReference != NULL && setSeedReference != NULL);
    {
        CRandom*       mtReference = c_random_new (UINT64_C (5489));
        const uint32_t expected[] = {3499211612u, 581869302u, 3890346734u, 3586334585u, 545404204u};

        assert (mtReference != NULL);
        for (index = 0; index < sizeof (expected) / sizeof (expected[0]); ++index) {
            assert (c_random_next_uint32 (mtReference, &firstValue) == 0);
            assert (firstValue == expected[index]);
        }
        assert (c_random_global_set_seed (5489u) == 0);
        for (index = 0; index < sizeof (expected) / sizeof (expected[0]); ++index) {
            assert (c_random_global_next_uint32 (&firstValue) == 0);
            assert (firstValue == expected[index]);
        }
        c_random_free (mtReference);
    }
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
    assert (c_random_set_seed (first, 9876u) == 0);
    for (index = 0; index < 100; ++index) {
        assert (c_random_next_uint32 (first, &firstValue) == 0);
        assert (c_random_next_uint32 (setSeedReference, &secondValue) == 0);
        assert (firstValue == secondValue);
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
    assert (c_random_set_seed (NULL, 1u) == -1 && errno == EINVAL);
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
    systemSeeded = c_random_new_system_seeded ();
    assert (systemSeeded != NULL);
    c_random_free (systemSeeded);
    autoSeeded = c_random_new_auto_seeded ();
    assert (autoSeeded != NULL);
    assert (c_random_next_uint32 (autoSeeded, &firstValue) == 0);
    c_random_free (autoSeeded);
    {
        const uint32_t seeds[] = {1u, 2u, 3u, 4u};

        seedArrayFirst = c_random_new_seed_array (seeds, sizeof (seeds) / sizeof (seeds[0]));
        seedArraySecond = c_random_new_seed_array (seeds, sizeof (seeds) / sizeof (seeds[0]));
        assert (seedArrayFirst != NULL && seedArraySecond != NULL);
        for (index = 0; index < 100; ++index) {
            assert (c_random_next_uint64 (seedArrayFirst, &firstWide) == 0);
            assert (c_random_next_uint64 (seedArraySecond, &secondWide) == 0);
            assert (firstWide == secondWide);
        }
        assert (c_random_set_seed_array (seedArrayFirst, seeds, sizeof (seeds) / sizeof (seeds[0])) == 0);
        assert (c_random_set_seed_array (seedArraySecond, seeds, sizeof (seeds) / sizeof (seeds[0])) == 0);
        for (index = 0; index < 100; ++index) {
            assert (c_random_next_uint32 (seedArrayFirst, &firstValue) == 0);
            assert (c_random_next_uint32 (seedArraySecond, &secondValue) == 0);
            assert (firstValue == secondValue);
        }
        errno = 0;
        assert (c_random_new_seed_array (NULL, 1) == NULL && errno == EINVAL);
        errno = 0;
        assert (c_random_set_seed_array (seedArrayFirst, NULL, 1) == -1 && errno == EINVAL);
        c_random_free (seedArrayFirst);
        c_random_free (seedArraySecond);
    }
    for (index = 0; index < 100; ++index) {
        assert (c_random_int32_range (first, -10, 10, &signedRangeValue) == 0);
        assert (signedRangeValue >= -10 && signedRangeValue < 10);
        assert (c_random_double_range (first, -2.5, 7.25, &doubleRangeValue) == 0);
        assert (doubleRangeValue >= -2.5 && doubleRangeValue < 7.25);
    }
    errno = 0;
    assert (c_random_int32_range (first, 5, 5, &signedRangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_int32_range (first, 1, 2, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_double_range (first, 1.0, 1.0, &doubleRangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_double_range (first, 1.0, 2.0, NULL) == -1 && errno == EINVAL);
    assert (c_random_global_set_seed (123u) == 0);
    assert (c_random_global_next_uint32 (&firstValue) == 0);
    assert (c_random_global_set_seed (123u) == 0);
    assert (c_random_global_next_uint32 (&secondValue) == 0);
    assert (firstValue == secondValue);
    assert (c_random_global_int_range (100u, 120u, &rangeValue) == 0);
    assert (rangeValue >= 100u && rangeValue < 120u);
    assert (c_random_global_int32_range (-50, -10, &signedRangeValue) == 0);
    assert (signedRangeValue >= -50 && signedRangeValue < -10);
    assert (c_random_global_double_range (3.5, 4.5, &doubleRangeValue) == 0);
    assert (doubleRangeValue >= 3.5 && doubleRangeValue < 4.5);
    errno = 0;
    assert (c_random_global_next_uint32 (NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_global_int_range (1u, 1u, &rangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_global_int_range (1u, 2u, NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_global_int32_range (1, 1, &signedRangeValue) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_random_global_double_range (1.0, 1.0, &doubleRangeValue) == -1 && errno == EINVAL);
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
    c_random_free (setSeedReference);
    c_random_free (NULL);
    return 0;
}
