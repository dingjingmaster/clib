#include "charset.h"

#include "utf8.h"

#include <errno.h>
#include <stdint.h>

static bool c_charset_valid (CCharsetEncoding encoding)
{
    return encoding <= C_CHARSET_UTF8;
}

static int c_charset_decode (CStringView text, CCharsetEncoding encoding, size_t offset, size_t* nextOffset,
                             uint32_t* codePoint)
{
    unsigned char byte;

    if (encoding == C_CHARSET_UTF8) {
        if (c_utf8_next (text, offset, nextOffset, codePoint) != 0) {
            errno = EILSEQ;
            return -1;
        }
        return 0;
    }
    if (offset >= text.size) {
        errno = EINVAL;
        return -1;
    }
    byte = (unsigned char)text.data[offset];
    if (encoding == C_CHARSET_ASCII && byte > 0x7f) {
        errno = EILSEQ;
        return -1;
    }
    *codePoint = byte;
    *nextOffset = offset + 1;
    return 0;
}

static int c_charset_width (uint32_t codePoint, CCharsetEncoding encoding, size_t* width)
{
    if (encoding == C_CHARSET_UTF8) {
        char encoded[4];

        return c_utf8_encode (codePoint, encoded, sizeof (encoded), width);
    }
    if ((encoding == C_CHARSET_ASCII && codePoint > 0x7f) || (encoding == C_CHARSET_ISO_8859_1 && codePoint > 0xff)) {
        errno = EILSEQ;
        return -1;
    }
    *width = 1;
    return 0;
}

static int c_charset_encode (uint32_t codePoint, CCharsetEncoding encoding, char* buffer, size_t capacity,
                             size_t* width)
{
    if (encoding == C_CHARSET_UTF8) {
        return c_utf8_encode (codePoint, buffer, capacity, width);
    }
    if (c_charset_width (codePoint, encoding, width) != 0) {
        return -1;
    }
    if (capacity < *width) {
        errno = ERANGE;
        return -1;
    }
    buffer[0] = (char)codePoint;
    return 0;
}

int c_charset_convert (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer, size_t capacity,
                       size_t* required)
{
    size_t inputOffset = 0;
    size_t outputSize = 0;
    size_t outputOffset = 0;

    if (required == NULL || (text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0) ||
        !c_charset_valid (from) || !c_charset_valid (to)) {
        errno = EINVAL;
        return -1;
    }
    while (inputOffset < text.size) {
        uint32_t codePoint;
        size_t   nextOffset;
        size_t   width;

        if (c_charset_decode (text, from, inputOffset, &nextOffset, &codePoint) != 0 ||
            c_charset_width (codePoint, to, &width) != 0) {
            return -1;
        }
        if (outputSize > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return -1;
        }
        outputSize += width;
        inputOffset = nextOffset;
    }
    *required = outputSize;
    if (capacity < outputSize) {
        errno = ERANGE;
        return -1;
    }
    if (outputSize != 0 && buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    inputOffset = 0;
    while (inputOffset < text.size) {
        uint32_t codePoint;
        size_t   nextOffset;
        size_t   width;

        (void)c_charset_decode (text, from, inputOffset, &nextOffset, &codePoint);
        (void)c_charset_encode (codePoint, to, buffer + outputOffset, capacity - outputOffset, &width);
        outputOffset += width;
        inputOffset = nextOffset;
    }
    return 0;
}
