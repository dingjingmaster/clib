/* NOLINTNEXTLINE(bugprone-reserved-identifier): libc feature-test macro. */
#define _GNU_SOURCE
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif

#include "locale.h"

#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

int c_portability_ascii_to_double (const char* text, double* value, size_t* consumed)
{
    locale_t locale;
    locale_t previous;
    char*    end;
    double   result;
    int      savedErrno;

    locale = newlocale (LC_NUMERIC_MASK, "C", (locale_t)0);
    if (locale == (locale_t)0) {
        return -1;
    }
    previous = uselocale (locale);
    if (previous == (locale_t)0) {
        freelocale (locale);
        return -1;
    }
    errno = 0;
    result = strtod (text, &end);
    savedErrno = errno;
    uselocale (previous);
    freelocale (locale);
    if (end == text) {
        errno = EINVAL;
        return -1;
    }
    if (savedErrno == ERANGE) {
        errno = ERANGE;
        return -1;
    }
    *value = result;
    *consumed = (size_t)(end - text);
    return 0;
}

int c_portability_ascii_from_double (double value, char* buffer, size_t capacity, size_t* required)
{
    locale_t locale;
    locale_t previous;
    int      length;

    locale = newlocale (LC_NUMERIC_MASK, "C", (locale_t)0);
    if (locale == (locale_t)0) {
        return -1;
    }
    previous = uselocale (locale);
    if (previous == (locale_t)0) {
        freelocale (locale);
        return -1;
    }
    length = snprintf (buffer, capacity, "%.17g", value);
    uselocale (previous);
    freelocale (locale);
    if (length < 0) {
        errno = EINVAL;
        return -1;
    }
    *required = (size_t)length;
    if ((size_t)length >= capacity) {
        errno = ERANGE;
        return -1;
    }
    return 0;
}
