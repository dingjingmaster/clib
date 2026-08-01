#include "charset.h"

#include "unicode.h"
#include "utf8.h"

#include <errno.h>
#include <stdint.h>

static bool c_charset_valid (CCharsetEncoding encoding)
{
    return encoding <= C_CHARSET_WINDOWS_1252;
}

static bool c_charset_utf16 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_UTF16LE || encoding == C_CHARSET_UTF16BE;
}

static bool c_charset_utf32 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_UTF32LE || encoding == C_CHARSET_UTF32BE;
}

static const uint16_t gsCharsetWindows1252[32] = {0x20ac, 0,      0x201a, 0x192,  0x201e, 0x2026, 0x2020, 0x2021,
                                                  0x2c6,  0x2030, 0x160,  0x2039, 0x152,  0,      0x17d,  0,
                                                  0,      0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
                                                  0x2dc,  0x2122, 0x161,  0x203a, 0x153,  0,      0x17e,  0x178};

static bool c_charset_windows1252 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_WINDOWS_1252;
}

static bool c_charset_windows1252_encode (uint32_t codePoint, unsigned char* byte)
{
    size_t index;

    if (codePoint <= 0x7f || (codePoint >= 0xa0 && codePoint <= 0xff)) {
        *byte = (unsigned char)codePoint;
        return true;
    }
    for (index = 0; index < sizeof (gsCharsetWindows1252) / sizeof (gsCharsetWindows1252[0]); ++index) {
        if (gsCharsetWindows1252[index] == codePoint) {
            *byte = (unsigned char)(0x80 + index);
            return true;
        }
    }
    return false;
}

static uint16_t c_charset_read16 (const unsigned char* data, bool bigEndian)
{
    return bigEndian ? (uint16_t)data[0] << 8 | data[1] : (uint16_t)data[1] << 8 | data[0];
}

static uint32_t c_charset_read32 (const unsigned char* data, bool bigEndian)
{
    if (bigEndian) {
        return (uint32_t)data[0] << 24 | (uint32_t)data[1] << 16 | (uint32_t)data[2] << 8 | data[3];
    }
    return (uint32_t)data[3] << 24 | (uint32_t)data[2] << 16 | (uint32_t)data[1] << 8 | data[0];
}

static void c_charset_write16 (char* buffer, uint16_t value, bool bigEndian)
{
    if (bigEndian) {
        buffer[0] = (char)(value >> 8);
        buffer[1] = (char)value;
    } else {
        buffer[0] = (char)value;
        buffer[1] = (char)(value >> 8);
    }
}

static void c_charset_write32 (char* buffer, uint32_t value, bool bigEndian)
{
    if (bigEndian) {
        buffer[0] = (char)(value >> 24);
        buffer[1] = (char)(value >> 16);
        buffer[2] = (char)(value >> 8);
        buffer[3] = (char)value;
    } else {
        buffer[0] = (char)value;
        buffer[1] = (char)(value >> 8);
        buffer[2] = (char)(value >> 16);
        buffer[3] = (char)(value >> 24);
    }
}

static int c_charset_decode (CStringView text, CCharsetEncoding encoding, size_t offset, size_t* nextOffset,
                             uint32_t* codePoint)
{
    unsigned char byte;
    bool          bigEndian;
    uint16_t      first;

    if (encoding == C_CHARSET_UTF8) {
        if (c_utf8_next (text, offset, nextOffset, codePoint) != 0) {
            errno = EILSEQ;
            return -1;
        }
        return 0;
    }
    if (c_charset_utf32 (encoding)) {
        if (text.size - offset < 4) {
            errno = EILSEQ;
            return -1;
        }
        bigEndian = encoding == C_CHARSET_UTF32BE;
        *codePoint = c_charset_read32 ((const unsigned char*)text.data + offset, bigEndian);
        if (!c_unicode_is_scalar (*codePoint)) {
            errno = EILSEQ;
            return -1;
        }
        *nextOffset = offset + 4;
        return 0;
    }
    if (c_charset_utf16 (encoding)) {
        if (text.size - offset < 2) {
            errno = EILSEQ;
            return -1;
        }
        bigEndian = encoding == C_CHARSET_UTF16BE;
        first = c_charset_read16 ((const unsigned char*)text.data + offset, bigEndian);
        if (first >= 0xdc00 && first <= 0xdfff) {
            errno = EILSEQ;
            return -1;
        }
        if (first >= 0xd800 && first <= 0xdbff) {
            uint16_t second;

            if (text.size - offset < 4) {
                errno = EILSEQ;
                return -1;
            }
            second = c_charset_read16 ((const unsigned char*)text.data + offset + 2, bigEndian);
            if (second < 0xdc00 || second > 0xdfff) {
                errno = EILSEQ;
                return -1;
            }
            *codePoint = 0x10000 + ((uint32_t)first - 0xd800) * 0x400 + second - 0xdc00;
            *nextOffset = offset + 4;
            return 0;
        }
        *codePoint = first;
        *nextOffset = offset + 2;
        return 0;
    }
    if (offset >= text.size) {
        errno = EINVAL;
        return -1;
    }
    byte = (unsigned char)text.data[offset];
    if (c_charset_windows1252 (encoding)) {
        if (byte >= 0x80 && byte <= 0x9f) {
            *codePoint = gsCharsetWindows1252[byte - 0x80];
            if (*codePoint == 0) {
                errno = EILSEQ;
                return -1;
            }
        } else {
            *codePoint = byte;
        }
        *nextOffset = offset + 1;
        return 0;
    }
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
    if (c_charset_utf16 (encoding)) {
        *width = codePoint > 0xffff ? 4 : 2;
        return 0;
    }
    if (c_charset_utf32 (encoding)) {
        *width = 4;
        return 0;
    }
    if (c_charset_windows1252 (encoding)) {
        unsigned char byte;

        if (!c_charset_windows1252_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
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
    if (c_charset_utf16 (encoding)) {
        bool     bigEndian = encoding == C_CHARSET_UTF16BE;
        uint32_t adjusted;

        if (c_charset_width (codePoint, encoding, width) != 0 || capacity < *width) {
            errno = ERANGE;
            return -1;
        }
        if (*width == 2) {
            c_charset_write16 (buffer, (uint16_t)codePoint, bigEndian);
        } else {
            adjusted = codePoint - 0x10000;
            c_charset_write16 (buffer, (uint16_t)(0xd800 + (adjusted >> 10)), bigEndian);
            c_charset_write16 (buffer + 2, (uint16_t)(0xdc00 + (adjusted & 0x3ff)), bigEndian);
        }
        return 0;
    }
    if (c_charset_utf32 (encoding)) {
        if (capacity < 4) {
            errno = ERANGE;
            return -1;
        }
        c_charset_write32 (buffer, codePoint, encoding == C_CHARSET_UTF32BE);
        *width = 4;
        return 0;
    }
    if (c_charset_windows1252 (encoding)) {
        unsigned char byte;

        if (!c_charset_windows1252_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        if (capacity < 1) {
            errno = ERANGE;
            return -1;
        }
        buffer[0] = (char)byte;
        *width = 1;
        return 0;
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
