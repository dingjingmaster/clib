#ifndef CLIB_INTERNAL_PORTABILITY_ENTROPY_H
#define CLIB_INTERNAL_PORTABILITY_ENTROPY_H

#include <stddef.h>

int c_portability_random_bytes (void* buffer, size_t size);

#endif
