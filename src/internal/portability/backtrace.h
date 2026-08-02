#ifndef CLIB_INTERNAL_PORTABILITY_BACKTRACE_H
#define CLIB_INTERNAL_PORTABILITY_BACKTRACE_H

#include <stddef.h>

int c_portability_backtrace_capture (void** frames, size_t capacity, size_t* count);

#endif
