#include "backtrace.h"

#include <errno.h>
#if !defined(__ANDROID__)
#include <execinfo.h>
#include <limits.h>
#endif

int c_portability_backtrace_capture (void** frames, size_t capacity, size_t* count)
{
#if defined(__ANDROID__)
    if (count == NULL || (frames == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (capacity == 0) {
        *count = 0;
        return 0;
    }
    errno = ENOTSUP;
    return -1;
#else
    int captured;

    if (count == NULL || (frames == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (capacity == 0) {
        *count = 0;
        return 0;
    }
    captured = backtrace (frames, capacity > (size_t)INT_MAX ? INT_MAX : (int)capacity);
    if (captured < 0) {
        errno = EIO;
        return -1;
    }
    *count = (size_t)captured;
    return 0;
#endif
}
