#include "format.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include <errno.h>
#include <stdio.h>

static int c_format_measure (const char* format, va_list args)
{
    int     length;
    va_list copy;

    va_copy (copy, args);
#if defined(_MSC_VER) && !defined(__clang__)
    length = _vscprintf (format, copy);
#else
    length = vsnprintf (NULL, 0, format, copy);
#endif
    va_end (copy);
    return length;
}

char* c_strdup_vprintf (const char* format, va_list args)
{
    int     length;
    int     written;
    size_t  capacity;
    char*   result;
    va_list copy;

    if (format == NULL) {
        errno = EINVAL;
        return NULL;
    }
    length = c_format_measure (format, args);
    if (length < 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked ((size_t)length, 1, &capacity) != 0) {
        return NULL;
    }
    result = (char*)c_malloc (capacity);
    if (result == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    va_copy (copy, args);
    written = vsnprintf (result, capacity, format, copy);
    va_end (copy);
    if (written < 0 || written != length) {
        c_free (result);
        errno = EINVAL;
        return NULL;
    }
    return result;
}

char* c_strdup_printf (const char* format, ...)
{
    char*   result;
    va_list args;

    if (format == NULL) {
        errno = EINVAL;
        return NULL;
    }
    va_start (args, format);
    result = c_strdup_vprintf (format, args);
    va_end (args);
    return result;
}

int c_string_vprintf (CString* string, const char* format, va_list args)
{
    char* result;
    int   status;

    if (string == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_strdup_vprintf (format, args);
    if (result == NULL) {
        return -1;
    }
    status = c_string_assign (string, result);
    c_free (result);
    return status;
}

int c_string_printf (CString* string, const char* format, ...)
{
    int     status;
    va_list args;

    if (string == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    va_start (args, format);
    status = c_string_vprintf (string, format, args);
    va_end (args);
    return status;
}

int c_string_append_vprintf (CString* string, const char* format, va_list args)
{
    char* result;
    int   status;

    if (string == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_strdup_vprintf (format, args);
    if (result == NULL) {
        return -1;
    }
    status = c_string_append (string, result);
    c_free (result);
    return status;
}

int c_string_append_printf (CString* string, const char* format, ...)
{
    int     status;
    va_list args;

    if (string == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    va_start (args, format);
    status = c_string_append_vprintf (string, format, args);
    va_end (args);
    return status;
}

char* c_format_size (uint64_t size)
{
    return c_format_size_full (size, 0);
}

char* c_format_size_full (uint64_t size, unsigned int flags)
{
    static const char* decimalUnits[] = {"kB", "MB", "GB", "TB", "PB", "EB"};
    static const char* binaryUnits[] = {"KiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
    const char* const* units;
    uint64_t           factor = 1;
    uint64_t           quantity = size;
    uint64_t           base = (flags & C_FORMAT_SIZE_IEC_UNITS) != 0 ? 1024 : 1000;
    size_t             unit = 0;

    if ((flags & ~(unsigned int)(C_FORMAT_SIZE_IEC_UNITS | C_FORMAT_SIZE_BITS)) != 0) {
        errno = EINVAL;
        return NULL;
    }
    if ((flags & C_FORMAT_SIZE_BITS) != 0) {
        if (size > UINT64_MAX / 8) {
            errno = ERANGE;
            return NULL;
        }
        quantity = size * 8;
    }
    units = (flags & C_FORMAT_SIZE_IEC_UNITS) != 0 ? binaryUnits : decimalUnits;

    while (unit < sizeof (decimalUnits) / sizeof (decimalUnits[0]) && quantity >= factor * base) {
        factor *= base;
        ++unit;
    }
    if (unit == 0) {
        const char* singular = (flags & C_FORMAT_SIZE_BITS) != 0 ? "bit" : "byte";
        const char* plural = (flags & C_FORMAT_SIZE_BITS) != 0 ? "bits" : "bytes";
        return c_strdup_printf ("%llu %s", (unsigned long long)quantity, quantity == 1 ? singular : plural);
    }
    return c_strdup_printf ("%.1f\xC2\xA0%s", (double)quantity / (double)factor, units[unit - 1]);
}
