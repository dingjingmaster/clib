#include "checked-math.h"

#include <errno.h>
#include <stdint.h>

int c_uint32_add_checked (uint32_t left, uint32_t right, uint32_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (right > UINT32_MAX - left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left + right;
    return 0;
}

int c_uint32_multiply_checked (uint32_t left, uint32_t right, uint32_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (left != 0 && right > UINT32_MAX / left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left * right;
    return 0;
}

int c_uint64_add_checked (uint64_t left, uint64_t right, uint64_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (right > UINT64_MAX - left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left + right;
    return 0;
}

int c_uint64_multiply_checked (uint64_t left, uint64_t right, uint64_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (left != 0 && right > UINT64_MAX / left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left * right;
    return 0;
}

int c_size_add_checked (size_t left, size_t right, size_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (right > SIZE_MAX - left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left + right;
    return 0;
}

int c_size_multiply_checked (size_t left, size_t right, size_t* result)
{
    if (result == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (left != 0 && right > SIZE_MAX / left) {
        errno = EOVERFLOW;
        return -1;
    }

    *result = left * right;
    return 0;
}
