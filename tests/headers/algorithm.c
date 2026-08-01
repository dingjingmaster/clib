#include <clib/algorithm.h>

static int compare_int (const void* left, const void* right)
{
    const int leftValue = *(const int*)left;
    const int rightValue = *(const int*)right;
    return (leftValue > rightValue) - (leftValue < rightValue);
}

int main (void)
{
    int    values[] = {1, 2, 3};
    int    key = 2;
    size_t index = 0;

    c_sort (values, 3, sizeof (*values), compare_int);
    c_binary_search (values, 3, sizeof (*values), &key, compare_int, &index);
    return index == 1 ? 0 : 1;
}
