#ifndef CLIB_INTERNAL_PORTABILITY_LOCALE_H
#define CLIB_INTERNAL_PORTABILITY_LOCALE_H

#include <stddef.h>

int c_portability_ascii_to_double (const char* text, double* value, size_t* consumed);
int c_portability_ascii_from_double (double value, char* buffer, size_t capacity, size_t* required);

#endif
