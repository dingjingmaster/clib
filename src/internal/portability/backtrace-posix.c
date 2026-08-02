#include "backtrace.h"

#include <errno.h>
#include <execinfo.h>
#include <limits.h>

int c_portability_backtrace_capture (void** frames, size_t capacity, size_t* count)
{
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
}
