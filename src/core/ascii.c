#include "ascii.h"

#include <clib/memory.h>

#include "internal/portability/locale.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

bool c_ascii_isupper (int value)
{
    return value >= 'A' && value <= 'Z';
}

bool c_ascii_islower (int value)
{
    return value >= 'a' && value <= 'z';
}

bool c_ascii_isalpha (int value)
{
    return c_ascii_isupper (value) || c_ascii_islower (value);
}

bool c_ascii_isdigit (int value)
{
    return value >= '0' && value <= '9';
}

bool c_ascii_isalnum (int value)
{
    return c_ascii_isalpha (value) || c_ascii_isdigit (value);
}

bool c_ascii_isspace (int value)
{
    return value == ' ' || (value >= '\t' && value <= '\r');
}

bool c_ascii_iscntrl (int value)
{
    return (value >= 0 && value < 0x20) || value == 0x7f;
}

bool c_ascii_isprint (int value)
{
    return value >= 0x20 && value <= 0x7e;
}

bool c_ascii_isgraph (int value)
{
    return value >= 0x21 && value <= 0x7e;
}

bool c_ascii_ispunct (int value)
{
    return c_ascii_isgraph (value) && !c_ascii_isalnum (value);
}

bool c_ascii_isxdigit (int value)
{
    return c_ascii_isdigit (value) || (value >= 'a' && value <= 'f') || (value >= 'A' && value <= 'F');
}

int c_ascii_tolower (int value)
{
    return c_ascii_isupper (value) ? value - 'A' + 'a' : value;
}

int c_ascii_toupper (int value)
{
    return c_ascii_islower (value) ? value - 'a' + 'A' : value;
}

int c_ascii_digit_value (int value)
{
    return c_ascii_isdigit (value) ? value - '0' : -1;
}

int c_ascii_xdigit_value (int value)
{
    if (c_ascii_isdigit (value)) {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f') {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F') {
        return value - 'A' + 10;
    }
    return -1;
}

static bool c_ascii_space (char value)
{
    return c_ascii_isspace ((unsigned char)value);
}

static int c_ascii_digit (char value)
{
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'a' && value <= 'z') {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'Z') {
        return value - 'A' + 10;
    }
    return -1;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): public-style output order is intentional. */
static int c_ascii_parse_uint (CStringView text, int base, bool allowNegative, uint64_t limit, uint64_t* value,
                               size_t* consumed, bool* negative)
{
    size_t   index = 0;
    size_t   digitBegin;
    uint64_t result = 0;

    if ((text.data == NULL && text.size != 0) || value == NULL || negative == NULL ||
        (base != 0 && (base < 2 || base > 36))) {
        errno = EINVAL;
        return -1;
    }
    while (index < text.size && c_ascii_space (text.data[index])) {
        ++index;
    }
    *negative = false;
    if (index < text.size && (text.data[index] == '+' || text.data[index] == '-')) {
        *negative = text.data[index] == '-';
        if (*negative && !allowNegative) {
            errno = EINVAL;
            return -1;
        }
        ++index;
    }
    if ((base == 0 || base == 16) && index + 2 <= text.size && text.data[index] == '0' &&
        (text.data[index + 1] == 'x' || text.data[index + 1] == 'X')) {
        base = 16;
        index += 2;
    } else if (base == 0) {
        base = index < text.size && text.data[index] == '0' ? 8 : 10;
    }
    digitBegin = index;
    while (index < text.size) {
        int digit = c_ascii_digit (text.data[index]);

        if (digit < 0 || digit >= base) {
            break;
        }
        if (result > (limit - (uint64_t)digit) / (uint64_t)base) {
            errno = ERANGE;
            return -1;
        }
        result = result * (uint64_t)base + (uint64_t)digit;
        ++index;
    }
    if (index == digitBegin) {
        errno = EINVAL;
        return -1;
    }
    *value = result;
    if (consumed != NULL) {
        *consumed = index;
    }
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public API order. */
int c_ascii_to_uint64 (CStringView text, int base, uint64_t* value, size_t* consumed)
{
    uint64_t result;
    bool     negative;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_ascii_parse_uint (text, base, false, UINT64_MAX, &result, consumed, &negative) != 0) {
        return -1;
    }
    *value = result;
    return 0;
}

int c_ascii_to_int64 (CStringView text, int base, int64_t* value, size_t* consumed)
{
    uint64_t magnitude;
    uint64_t limit;
    bool     negative;

    if (value == NULL) {
        errno = EINVAL;
        return -1;
    }
    limit = (uint64_t)INT64_MAX + 1;
    if (c_ascii_parse_uint (text, base, true, limit, &magnitude, consumed, &negative) != 0) {
        return -1;
    }
    if (!negative && magnitude > (uint64_t)INT64_MAX) {
        errno = ERANGE;
        return -1;
    }
    *value = negative ? (magnitude == limit ? INT64_MIN : -(int64_t)magnitude) : (int64_t)magnitude;
    return 0;
}

int c_ascii_to_double (CStringView text, double* value, size_t* consumed)
{
    char*  copy;
    double result;
    size_t used;
    int    status;

    if (value == NULL || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    copy = c_string_view_to_cstr (text);
    if (copy == NULL) {
        return -1;
    }
    status = c_portability_ascii_to_double (copy, &result, &used);
    c_free (copy);
    if (status != 0) {
        return -1;
    }
    *value = result;
    if (consumed != NULL) {
        *consumed = used;
    }
    return 0;
}

static int c_ascii_copy_result (const char* result, size_t length, char* buffer, size_t capacity, size_t* required)
{
    size_t copySize;

    if (required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    *required = length;
    if (capacity == 0) {
        errno = ERANGE;
        return -1;
    }
    copySize = length < capacity - 1 ? length : capacity - 1;
    memcpy (buffer, result, copySize);
    buffer[copySize] = '\0';
    if (length >= capacity) {
        errno = ERANGE;
        return -1;
    }
    return 0;
}

int c_ascii_from_uint64 (uint64_t value, int base, char* buffer, size_t capacity, size_t* required)
{
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    char              reversed[65];
    char              result[65] = {0};
    size_t            length = 0;
    size_t            index;

    if (base < 2 || base > 36) {
        errno = EINVAL;
        return -1;
    }
    do {
        reversed[length++] = digits[value % (uint64_t)base];
        value /= (uint64_t)base;
    } while (value != 0);
    for (index = 0; index < length; ++index) {
        result[index] = reversed[length - index - 1];
    }
    return c_ascii_copy_result (result, length, buffer, capacity, required);
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): stable public API order. */
int c_ascii_from_int64 (int64_t value, int base, char* buffer, size_t capacity, size_t* required)
{
    char     magnitude[65];
    char     result[66];
    size_t   magnitudeSize;
    uint64_t unsignedValue;

    unsignedValue = value < 0 ? (uint64_t)(-(value + 1)) + 1 : (uint64_t)value;
    if (c_ascii_from_uint64 (unsignedValue, base, magnitude, sizeof (magnitude), &magnitudeSize) != 0) {
        return -1;
    }
    if (value < 0) {
        result[0] = '-';
        memcpy (result + 1, magnitude, magnitudeSize);
        return c_ascii_copy_result (result, magnitudeSize + 1, buffer, capacity, required);
    }
    return c_ascii_copy_result (magnitude, magnitudeSize, buffer, capacity, required);
}

int c_ascii_from_double (double value, char* buffer, size_t capacity, size_t* required)
{
    if (required == NULL || (buffer == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    return c_portability_ascii_from_double (value, buffer, capacity, required);
}
