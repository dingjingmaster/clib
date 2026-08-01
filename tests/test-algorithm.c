#include <clib/algorithm.h>

#include <assert.h>
#include <errno.h>
#include <stdint.h>

static int compare_int (const void* left, const void* right)
{
    const int leftValue = *(const int*)left;
    const int rightValue = *(const int*)right;
    return (leftValue > rightValue) - (leftValue < rightValue);
}

static void test_sort_and_search (void)
{
    int    values[] = {4, 1, 3, 3, 0, 2};
    int    key = 3;
    int    missing = 8;
    size_t index = SIZE_MAX;

    assert (c_sort (values, 6, sizeof (*values), compare_int) == 0);
    assert (values[0] == 0 && values[5] == 4);
    assert (c_binary_search (values, 6, sizeof (*values), &key, compare_int, &index));
    assert (values[index] == key);
    index = SIZE_MAX;
    assert (!c_binary_search (values, 6, sizeof (*values), &missing, compare_int, &index));
    assert (index == SIZE_MAX);
    assert (c_sort (NULL, 0, sizeof (int), compare_int) == 0);
}

static void test_invalid_arguments (void)
{
    int    value = 0;
    int    key = 0;
    size_t index = 0;

    errno = 0;
    assert (c_sort (&value, 1, 0, compare_int) == -1 && errno == EINVAL);
    errno = 0;
    assert (c_sort (&value, 1, sizeof (value), NULL) == -1 && errno == EINVAL);
    errno = 0;
    assert (!c_binary_search (&value, 1, sizeof (value), &key, compare_int, NULL) && errno == EINVAL);
    errno = 0;
    assert (!c_binary_search (NULL, 1, sizeof (value), &key, compare_int, &index) && errno == EINVAL);
}

int main (void)
{
    test_sort_and_search ();
    test_invalid_arguments ();
    return 0;
}
