#include "backtrace.h"

#include <windows.h>

#include <errno.h>
#include <stdint.h>

int c_portability_backtrace_capture (void** frames, size_t capacity, size_t* count)
{
    USHORT captured;

    if (count == NULL || (frames == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (capacity == 0) {
        *count = 0;
        return 0;
    }
    captured = CaptureStackBackTrace (0, capacity > UINT16_MAX ? UINT16_MAX : (ULONG)capacity, frames, NULL);
    *count = (size_t)captured;
    return 0;
}
