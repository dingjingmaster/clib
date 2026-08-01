#include "hostname.h"

#include <errno.h>

static bool c_hostname_alnum (unsigned char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9');
}

static int c_hostname_error (size_t offset, size_t* errorOffset)
{
    *errorOffset = offset;
    errno = EILSEQ;
    return -1;
}

int c_hostname_validate (CStringView hostname, bool allowTrailingDot, size_t* errorOffset)
{
    size_t offset = 0;
    size_t labelStart;
    size_t labelLength;
    size_t bodySize = hostname.size;

    if ((hostname.data == NULL && hostname.size != 0) || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    *errorOffset = hostname.size;
    if (bodySize != 0 && hostname.data[bodySize - 1] == '.') {
        if (!allowTrailingDot) {
            return c_hostname_error (bodySize - 1, errorOffset);
        }
        --bodySize;
    }
    if (bodySize == 0 || bodySize > 253) {
        return c_hostname_error (bodySize == 0 ? 0 : 253, errorOffset);
    }
    while (offset < bodySize) {
        labelStart = offset;
        while (offset < bodySize && hostname.data[offset] != '.') {
            ++offset;
        }
        labelLength = offset - labelStart;
        if (labelLength == 0 || labelLength > 63) {
            return c_hostname_error (labelStart + (labelLength > 63 ? 63 : 0), errorOffset);
        }
        if (!c_hostname_alnum ((unsigned char)hostname.data[labelStart]) ||
            !c_hostname_alnum ((unsigned char)hostname.data[offset - 1])) {
            return c_hostname_error (labelStart, errorOffset);
        }
        while (labelStart < offset) {
            unsigned char value = (unsigned char)hostname.data[labelStart];

            if (!c_hostname_alnum (value) && value != '-') {
                return c_hostname_error (labelStart, errorOffset);
            }
            ++labelStart;
        }
        if (offset < bodySize) {
            ++offset;
            if (offset == bodySize) {
                return c_hostname_error (offset, errorOffset);
            }
        }
    }
    return 0;
}
