#include "path.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stddef.h>
#include <string.h>

bool c_path_is_absolute (const char* path)
{
    if (path == NULL || path[0] == '\0') {
        return false;
    }
#if defined(_WIN32)
    return (path[0] >= 'A' && path[0] <= 'Z' && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) ||
           (path[0] >= 'a' && path[0] <= 'z' && path[1] == ':' && (path[2] == '\\' || path[2] == '/')) ||
           (path[0] == '\\' && path[1] == '\\');
#else
    return path[0] == '/';
#endif
}

char* c_path_join (const char* left, const char* right)
{
    size_t leftSize;
    size_t rightSize;
    size_t separatorSize;
    size_t rightOffset;
    size_t resultSize;
    char*  result;

    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return NULL;
    }
    leftSize = strlen (left);
    rightSize = strlen (right);
    if (leftSize == 0) {
        result = (char*)c_malloc (rightSize + 1);
        if (result == NULL) {
            return NULL;
        }
        memcpy (result, right, rightSize + 1);
        return result;
    }
    if (rightSize == 0) {
        result = (char*)c_malloc (leftSize + 1);
        if (result == NULL) {
            return NULL;
        }
        memcpy (result, left, leftSize + 1);
        return result;
    }
#if defined(_WIN32)
    separatorSize =
        ((left[leftSize - 1] == '\\' || left[leftSize - 1] == '/') || right[0] == '\\' || right[0] == '/') ? 0 : 1;
#else
    separatorSize = (left[leftSize - 1] == '/' || right[0] == '/') ? 0 : 1;
#endif
    rightOffset = separatorSize == 0 && (left[leftSize - 1] == '/' || left[leftSize - 1] == '\\') &&
                          (right[0] == '/' || right[0] == '\\')
                      ? 1
                      : 0;
    if (c_size_add_checked (leftSize, separatorSize, &resultSize) != 0 ||
        c_size_add_checked (resultSize, rightSize - rightOffset, &resultSize) != 0 ||
        c_size_add_checked (resultSize, 1, &resultSize) != 0) {
        return NULL;
    }
    result = (char*)c_malloc (resultSize);
    if (result == NULL) {
        return NULL;
    }
    memcpy (result, left, leftSize);
    if (separatorSize != 0) {
#if defined(_WIN32)
        result[leftSize] = '\\';
#else
        result[leftSize] = '/';
#endif
    }
    memcpy (result + leftSize + separatorSize, right + rightOffset, rightSize - rightOffset + 1);
    return result;
}
