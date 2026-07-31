#include "locale.h"

#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

int c_portability_ascii_to_double (const char* text, double* value, size_t* consumed)
{
    _locale_t locale;
    char*     end;
    double    result;

    locale = _create_locale (LC_NUMERIC, "C");
    if (locale == NULL) {
        errno = ENOMEM;
        return -1;
    }
    errno = 0;
    result = _strtod_l (text, &end, locale);
    _free_locale (locale);
    if (end == text) {
        errno = EINVAL;
        return -1;
    }
    if (errno == ERANGE) {
        return -1;
    }
    *value = result;
    *consumed = (size_t)(end - text);
    return 0;
}

int c_portability_ascii_from_double (double value, char* buffer, size_t capacity, size_t* required)
{
    _locale_t locale;
    int       length;

    locale = _create_locale (LC_NUMERIC, "C");
    if (locale == NULL) {
        errno = ENOMEM;
        return -1;
    }
    length = _scprintf_l ("%.17g", locale, value);
    if (length >= 0 && capacity != 0) {
        _snprintf_l (buffer, capacity, "%.17g", locale, value);
        buffer[capacity - 1] = '\0';
    }
    _free_locale (locale);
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
