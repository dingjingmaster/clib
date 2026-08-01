#include "algorithm.h"

#include <clib/checked-math.h>

#include <errno.h>
#include <stdlib.h>

static bool c_algorithm_validate_array (const void* base, size_t count, size_t elementSize, CCompareFunc compare)
{
    size_t bytes = 0;

    if ((base == NULL && count != 0) || elementSize == 0 || compare == NULL) {
        errno = EINVAL;
        return false;
    }
    return c_size_multiply_checked (count, elementSize, &bytes) == 0;
}

int c_sort (void* base, size_t count, size_t elementSize, CCompareFunc compare)
{
    if (!c_algorithm_validate_array (base, count, elementSize, compare)) {
        return -1;
    }
    if (count == 0) {
        return 0;
    }
    qsort (base, count, elementSize, compare);
    return 0;
}

bool c_binary_search (const void* base, size_t count, size_t elementSize, const void* key, CCompareFunc compare,
                      size_t* index)
{
    size_t left = 0;
    size_t right = count;

    if (!c_algorithm_validate_array (base, count, elementSize, compare) || key == NULL || index == NULL) {
        if (key == NULL || index == NULL) {
            errno = EINVAL;
        }
        return false;
    }
    while (left < right) {
        size_t               mid = left + (right - left) / 2;
        const unsigned char* item = (const unsigned char*)base + mid * elementSize;
        int                  comparison = compare (item, key);

        if (comparison < 0) {
            left = mid + 1;
        } else if (comparison > 0) {
            right = mid;
        } else {
            *index = mid;
            return true;
        }
    }
    return false;
}
