#include <clib/checked-math.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

static void test_uint32_add (void)
{
    uint32_t result = 0;

    assert (c_uint32_add_checked (1, 2, &result) == 0);
    assert (result == 3);

    assert (c_uint32_add_checked (UINT32_MAX, 0, &result) == 0);
    assert (result == UINT32_MAX);

    result = 17;
    errno = 0;
    assert (c_uint32_add_checked (UINT32_MAX, 1, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_uint32_multiply (void)
{
    uint32_t result = 0;

    assert (c_uint32_multiply_checked (0, UINT32_MAX, &result) == 0);
    assert (result == 0);

    assert (c_uint32_multiply_checked (UINT32_MAX, 1, &result) == 0);
    assert (result == UINT32_MAX);

    result = 17;
    errno = 0;
    assert (c_uint32_multiply_checked (UINT32_MAX, 2, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_uint64_add (void)
{
    uint64_t result = 0;

    assert (c_uint64_add_checked (1, 2, &result) == 0);
    assert (result == 3);

    assert (c_uint64_add_checked (UINT64_MAX, 0, &result) == 0);
    assert (result == UINT64_MAX);

    result = 17;
    errno = 0;
    assert (c_uint64_add_checked (UINT64_MAX, 1, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_uint64_multiply (void)
{
    uint64_t result = 0;

    assert (c_uint64_multiply_checked (0, UINT64_MAX, &result) == 0);
    assert (result == 0);

    assert (c_uint64_multiply_checked (UINT64_MAX, 1, &result) == 0);
    assert (result == UINT64_MAX);

    result = 17;
    errno = 0;
    assert (c_uint64_multiply_checked (UINT64_MAX, 2, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_size_add (void)
{
    size_t result = 0;

    assert (c_size_add_checked (1, 2, &result) == 0);
    assert (result == 3);

    assert (c_size_add_checked (SIZE_MAX, 0, &result) == 0);
    assert (result == SIZE_MAX);

    result = 17;
    errno = 0;
    assert (c_size_add_checked (SIZE_MAX, 1, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_size_multiply (void)
{
    size_t result = 0;

    assert (c_size_multiply_checked (0, SIZE_MAX, &result) == 0);
    assert (result == 0);

    assert (c_size_multiply_checked (SIZE_MAX, 1, &result) == 0);
    assert (result == SIZE_MAX);

    result = 17;
    errno = 0;
    assert (c_size_multiply_checked (SIZE_MAX, 2, &result) == -1);
    assert (errno == EOVERFLOW);
    assert (result == 17);
}

static void test_null_result (void)
{
    errno = 0;
    assert (c_uint32_add_checked (1, 2, NULL) == -1);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_uint32_multiply_checked (1, 2, NULL) == -1);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_uint64_add_checked (1, 2, NULL) == -1);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_uint64_multiply_checked (1, 2, NULL) == -1);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_size_add_checked (1, 2, NULL) == -1);
    assert (errno == EINVAL);

    errno = 0;
    assert (c_size_multiply_checked (SIZE_MAX, 2, NULL) == -1);
    assert (errno == EINVAL);
}

int main (void)
{
    test_uint32_add ();
    test_uint32_multiply ();
    test_uint64_add ();
    test_uint64_multiply ();
    test_size_add ();
    test_size_multiply ();
    test_null_result ();

    return 0;
}
