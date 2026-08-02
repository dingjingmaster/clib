#include "backtrace.h"

#include "../internal/portability/backtrace.h"

int c_backtrace_capture (void** frames, size_t capacity, size_t* count)
{
    return c_portability_backtrace_capture (frames, capacity, count);
}
