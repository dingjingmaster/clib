#include "charset.h"

#include "system-info.h"
#include "unicode.h"
#include "utf8.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>

#if !defined(_WIN32) && !defined(__ANDROID__)
#include <iconv.h>
#endif

struct _CCharsetConverter
{
#if !defined(_WIN32) && !defined(__ANDROID__)
    iconv_t handle;
#else
    int unsupported;
#endif
};

CQuark c_convert_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-convert-error-quark");
    return quark;
}

CConvertError c_convert_error_from_errno (int errorNumber)
{
    switch (errorNumber) {
    case EILSEQ:
        return C_CONVERT_ERROR_ILLEGAL_SEQUENCE;
    case EINVAL:
        return C_CONVERT_ERROR_INCOMPLETE_SEQUENCE;
    case ENOSYS:
    case ENOENT:
        return C_CONVERT_ERROR_NO_CONVERSION;
    default:
        return C_CONVERT_ERROR_FAILED;
    }
}

CCharsetConverter* c_charset_converter_new (const char* fromCodeset, const char* toCodeset)
{
    if (fromCodeset == NULL || toCodeset == NULL) {
        errno = EINVAL;
        return NULL;
    }
#if defined(_WIN32) || defined(__ANDROID__)
    (void)fromCodeset;
    (void)toCodeset;
    errno = ENOTSUP;
    return NULL;
#else
    CCharsetConverter* converter;

    converter = (CCharsetConverter*)c_malloc (sizeof (*converter));
    if (converter == NULL)
        return NULL;
    converter->handle = iconv_open (toCodeset, fromCodeset);
    if (converter->handle == (iconv_t)-1) {
        c_free (converter);
        return NULL;
    }
    return converter;
#endif
}

int c_charset_converter_convert (CCharsetConverter* converter, const char** input, size_t* inputBytes, char** output,
                                 size_t* outputBytes)
{
    if (converter == NULL || input == NULL || inputBytes == NULL || output == NULL || outputBytes == NULL ||
        (*input == NULL && *inputBytes != 0) || (*output == NULL && *outputBytes != 0)) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32) || defined(__ANDROID__)
    (void)converter;
    errno = ENOTSUP;
    return -1;
#else
    if (iconv (converter->handle, (char**)input, inputBytes, output, outputBytes) == (size_t)-1)
        return -1;
    return 0;
#endif
}

int c_charset_converter_reset (CCharsetConverter* converter)
{
    if (converter == NULL) {
        errno = EINVAL;
        return -1;
    }
#if defined(_WIN32) || defined(__ANDROID__)
    errno = ENOTSUP;
    return -1;
#else
    if (iconv (converter->handle, NULL, NULL, NULL, NULL) == (size_t)-1)
        return -1;
    return 0;
#endif
}

void c_charset_converter_free (CCharsetConverter* converter)
{
    if (converter == NULL)
        return;
#if !defined(_WIN32) && !defined(__ANDROID__)
    (void)iconv_close (converter->handle);
#endif
    c_free (converter);
}

static bool c_charset_valid (CCharsetEncoding encoding)
{
    return encoding <= C_CHARSET_ISO_8859_9;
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

static const uint16_t gsCharsetWindows1251[128] = {
    0x0402, 0x0403, 0x201a, 0x0453, 0x201e, 0x2026, 0x2020, 0x2021, 0x20ac, 0x2030, 0x0409, 0x2039, 0x040a,
    0x040c, 0x040b, 0x040f, 0x0452, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0,      0x2122,
    0x0459, 0x203a, 0x045a, 0x045c, 0x045b, 0x045f, 0x00a0, 0x040e, 0x045e, 0x0408, 0x00a4, 0x0490, 0x00a6,
    0x00a7, 0x0401, 0x00a9, 0x0404, 0x00ab, 0x00ac, 0x00ad, 0x00ae, 0x0407, 0x00b0, 0x00b1, 0x0406, 0x0456,
    0x0491, 0x00b5, 0x00b6, 0x00b7, 0x0451, 0x2116, 0x0454, 0x00bb, 0x0458, 0x0405, 0x0455, 0x0457, 0x0410,
    0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417, 0x0418, 0x0419, 0x041a, 0x041b, 0x041c, 0x041d,
    0x041e, 0x041f, 0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427, 0x0428, 0x0429, 0x042a,
    0x042b, 0x042c, 0x042d, 0x042e, 0x042f, 0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437,
    0x0438, 0x0439, 0x043a, 0x043b, 0x043c, 0x043d, 0x043e, 0x043f, 0x0440, 0x0441, 0x0442, 0x0443, 0x0444,
    0x0445, 0x0446, 0x0447, 0x0448, 0x0449, 0x044a, 0x044b, 0x044c, 0x044d, 0x044e, 0x044f};

static bool c_charset_windows1252 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_WINDOWS_1252;
}

static bool c_charset_windows1251 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_WINDOWS_1251;
}

static bool c_charset_iso885915 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_ISO_8859_15;
}

static uint32_t c_charset_iso885915_decode (unsigned char byte)
{
    switch (byte) {
    case 0xa4:
        return 0x20ac;
    case 0xa6:
        return 0x160;
    case 0xa8:
        return 0x161;
    case 0xb4:
        return 0x17d;
    case 0xb8:
        return 0x17e;
    case 0xbc:
        return 0x152;
    case 0xbd:
        return 0x153;
    case 0xbe:
        return 0x178;
    default:
        return byte;
    }
}

static bool c_charset_iso885915_encode (uint32_t codePoint, unsigned char* byte)
{
    switch (codePoint) {
    case 0x20ac:
        *byte = 0xa4;
        return true;
    case 0x160:
        *byte = 0xa6;
        return true;
    case 0x161:
        *byte = 0xa8;
        return true;
    case 0x17d:
        *byte = 0xb4;
        return true;
    case 0x17e:
        *byte = 0xb8;
        return true;
    case 0x152:
        *byte = 0xbc;
        return true;
    case 0x153:
        *byte = 0xbd;
        return true;
    case 0x178:
        *byte = 0xbe;
        return true;
    default:
        if (codePoint <= 0xff && codePoint != 0xa4 && codePoint != 0xa6 && codePoint != 0xa8 && codePoint != 0xb4 &&
            codePoint != 0xb8 && codePoint != 0xbc && codePoint != 0xbd && codePoint != 0xbe) {
            *byte = (unsigned char)codePoint;
            return true;
        }
        return false;
    }
}

static const uint16_t gsCharsetIso88592[128] = {
    0x80,  0x81,  0x82,  0x83,  0x84, 0x85,  0x86,  0x87,  0x88,  0x89,  0x8a,  0x8b,  0x8c,  0x8d,  0x8e,  0x8f,
    0x90,  0x91,  0x92,  0x93,  0x94, 0x95,  0x96,  0x97,  0x98,  0x99,  0x9a,  0x9b,  0x9c,  0x9d,  0x9e,  0x9f,
    0xa0,  0x104, 0x2d8, 0x141, 0xa4, 0x13d, 0x15a, 0xa7,  0xa8,  0x160, 0x15e, 0x164, 0x179, 0xad,  0x17d, 0x17b,
    0xb0,  0x105, 0x2db, 0x142, 0xb4, 0x13e, 0x15b, 0x2c7, 0xb8,  0x161, 0x15f, 0x165, 0x17a, 0x2dd, 0x17e, 0x17c,
    0x154, 0xc1,  0xc2,  0x102, 0xc4, 0x139, 0x106, 0xc7,  0x10c, 0xc9,  0x118, 0xcb,  0x11a, 0xcd,  0xce,  0x10e,
    0x110, 0x143, 0x147, 0xd3,  0xd4, 0x150, 0xd6,  0xd7,  0x158, 0x16e, 0xda,  0x170, 0xdc,  0xdd,  0x162, 0xdf,
    0x155, 0xe1,  0xe2,  0x103, 0xe4, 0x13a, 0x107, 0xe7,  0x10d, 0xe9,  0x119, 0xeb,  0x11b, 0xed,  0xee,  0x10f,
    0x111, 0x144, 0x148, 0xf3,  0xf4, 0x151, 0xf6,  0xf7,  0x159, 0x16f, 0xfa,  0x171, 0xfc,  0xfd,  0x163, 0x2d9};

static bool c_charset_iso88592 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_ISO_8859_2;
}

static bool c_charset_iso88592_encode (uint32_t codePoint, unsigned char* byte)
{
    size_t index;

    if (codePoint <= 0x7f) {
        *byte = (unsigned char)codePoint;
        return true;
    }
    for (index = 0; index < sizeof (gsCharsetIso88592) / sizeof (gsCharsetIso88592[0]); ++index) {
        if (gsCharsetIso88592[index] == codePoint) {
            *byte = (unsigned char)(0x80 + index);
            return true;
        }
    }
    return false;
}

static const uint16_t gsCharsetIso88595[128] = {
    0x80,   0x81,  0x82,  0x83,  0x84,  0x85,  0x86,  0x87,  0x88,  0x89,  0x8a,  0x8b,  0x8c,  0x8d,  0x8e,  0x8f,
    0x90,   0x91,  0x92,  0x93,  0x94,  0x95,  0x96,  0x97,  0x98,  0x99,  0x9a,  0x9b,  0x9c,  0x9d,  0x9e,  0x9f,
    0xa0,   0x401, 0x402, 0x403, 0x404, 0x405, 0x406, 0x407, 0x408, 0x409, 0x40a, 0x40b, 0x40c, 0xad,  0x40e, 0x40f,
    0x410,  0x411, 0x412, 0x413, 0x414, 0x415, 0x416, 0x417, 0x418, 0x419, 0x41a, 0x41b, 0x41c, 0x41d, 0x41e, 0x41f,
    0x420,  0x421, 0x422, 0x423, 0x424, 0x425, 0x426, 0x427, 0x428, 0x429, 0x42a, 0x42b, 0x42c, 0x42d, 0x42e, 0x42f,
    0x430,  0x431, 0x432, 0x433, 0x434, 0x435, 0x436, 0x437, 0x438, 0x439, 0x43a, 0x43b, 0x43c, 0x43d, 0x43e, 0x43f,
    0x440,  0x441, 0x442, 0x443, 0x444, 0x445, 0x446, 0x447, 0x448, 0x449, 0x44a, 0x44b, 0x44c, 0x44d, 0x44e, 0x44f,
    0x2116, 0x451, 0x452, 0x453, 0x454, 0x455, 0x456, 0x457, 0x458, 0x459, 0x45a, 0x45b, 0x45c, 0xa7,  0x45e, 0x45f};

static bool c_charset_iso88595 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_ISO_8859_5;
}

static bool c_charset_iso88595_encode (uint32_t codePoint, unsigned char* byte)
{
    size_t index;

    if (codePoint <= 0x7f) {
        *byte = (unsigned char)codePoint;
        return true;
    }
    for (index = 0; index < sizeof (gsCharsetIso88595) / sizeof (gsCharsetIso88595[0]); ++index) {
        if (gsCharsetIso88595[index] == codePoint) {
            *byte = (unsigned char)(0x80 + index);
            return true;
        }
    }
    return false;
}

static const uint16_t gsCharsetIso88597[128] = {
    0x80,  0x81,   0x82,   0x83,  0x84,   0x85,   0x86,  0x87,  0x88,  0x89,  0x8a,  0x8b,  0x8c,  0x8d,  0x8e,  0x8f,
    0x90,  0x91,   0x92,   0x93,  0x94,   0x95,   0x96,  0x97,  0x98,  0x99,  0x9a,  0x9b,  0x9c,  0x9d,  0x9e,  0x9f,
    0xa0,  0x2018, 0x2019, 0xa3,  0x20ac, 0x20af, 0xa6,  0xa7,  0xa8,  0xa9,  0x37a, 0xab,  0xac,  0xad,  0,     0x2015,
    0xb0,  0xb1,   0xb2,   0xb3,  0x384,  0x385,  0x386, 0xb7,  0x388, 0x389, 0x38a, 0xbb,  0x38c, 0xbd,  0x38e, 0x38f,
    0x390, 0x391,  0x392,  0x393, 0x394,  0x395,  0x396, 0x397, 0x398, 0x399, 0x39a, 0x39b, 0x39c, 0x39d, 0x39e, 0x39f,
    0x3a0, 0x3a1,  0,      0x3a3, 0x3a4,  0x3a5,  0x3a6, 0x3a7, 0x3a8, 0x3a9, 0x3aa, 0x3ab, 0x3ac, 0x3ad, 0x3ae, 0x3af,
    0x3b0, 0x3b1,  0x3b2,  0x3b3, 0x3b4,  0x3b5,  0x3b6, 0x3b7, 0x3b8, 0x3b9, 0x3ba, 0x3bb, 0x3bc, 0x3bd, 0x3be, 0x3bf,
    0x3c0, 0x3c1,  0x3c2,  0x3c3, 0x3c4,  0x3c5,  0x3c6, 0x3c7, 0x3c8, 0x3c9, 0x3ca, 0x3cb, 0x3cc, 0x3cd, 0x3ce, 0};

static bool c_charset_iso88597 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_ISO_8859_7;
}

static bool c_charset_iso88597_encode (uint32_t codePoint, unsigned char* byte)
{
    size_t index;

    if (codePoint <= 0x7f) {
        *byte = (unsigned char)codePoint;
        return true;
    }
    for (index = 0; index < sizeof (gsCharsetIso88597) / sizeof (gsCharsetIso88597[0]); ++index) {
        if (gsCharsetIso88597[index] == codePoint) {
            *byte = (unsigned char)(0x80 + index);
            return true;
        }
    }
    return false;
}

static bool c_charset_iso88599 (CCharsetEncoding encoding)
{
    return encoding == C_CHARSET_ISO_8859_9;
}

static uint32_t c_charset_iso88599_decode (unsigned char byte)
{
    switch (byte) {
    case 0xd0:
        return 0x11e;
    case 0xdd:
        return 0x130;
    case 0xde:
        return 0x15e;
    case 0xf0:
        return 0x11f;
    case 0xfd:
        return 0x131;
    case 0xfe:
        return 0x15f;
    default:
        return byte;
    }
}

static bool c_charset_iso88599_encode (uint32_t codePoint, unsigned char* byte)
{
    switch (codePoint) {
    case 0x11e:
        *byte = 0xd0;
        return true;
    case 0x130:
        *byte = 0xdd;
        return true;
    case 0x15e:
        *byte = 0xde;
        return true;
    case 0x11f:
        *byte = 0xf0;
        return true;
    case 0x131:
        *byte = 0xfd;
        return true;
    case 0x15f:
        *byte = 0xfe;
        return true;
    default:
        if (codePoint <= 0xff && codePoint != 0xd0 && codePoint != 0xdd && codePoint != 0xde && codePoint != 0xf0 &&
            codePoint != 0xfd && codePoint != 0xfe) {
            *byte = (unsigned char)codePoint;
            return true;
        }
        return false;
    }
}

static bool c_charset_windows1251_encode (uint32_t codePoint, unsigned char* byte)
{
    size_t index;

    if (codePoint <= 0x7f) {
        *byte = (unsigned char)codePoint;
        return true;
    }
    for (index = 0; index < sizeof (gsCharsetWindows1251) / sizeof (gsCharsetWindows1251[0]); ++index) {
        if (gsCharsetWindows1251[index] == codePoint) {
            *byte = (unsigned char)(0x80 + index);
            return true;
        }
    }
    return false;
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
    return (uint16_t)(bigEndian ? (uint16_t)data[0] << 8 | data[1] : (uint16_t)data[1] << 8 | data[0]);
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
    if (c_charset_windows1251 (encoding)) {
        if (byte < 0x80) {
            *codePoint = byte;
        } else {
            *codePoint = gsCharsetWindows1251[byte - 0x80];
            if (*codePoint == 0) {
                errno = EILSEQ;
                return -1;
            }
        }
        *nextOffset = offset + 1;
        return 0;
    }
    if (c_charset_iso885915 (encoding)) {
        *codePoint = c_charset_iso885915_decode (byte);
        *nextOffset = offset + 1;
        return 0;
    }
    if (c_charset_iso88592 (encoding)) {
        if (byte >= 0x80) {
            *codePoint = gsCharsetIso88592[byte - 0x80];
            *nextOffset = offset + 1;
            return 0;
        }
    }
    if (c_charset_iso88595 (encoding)) {
        if (byte >= 0x80) {
            *codePoint = gsCharsetIso88595[byte - 0x80];
            *nextOffset = offset + 1;
            return 0;
        }
    }
    if (c_charset_iso88597 (encoding)) {
        if (byte >= 0x80) {
            *codePoint = gsCharsetIso88597[byte - 0x80];
            if (*codePoint == 0) {
                errno = EILSEQ;
                return -1;
            }
            *nextOffset = offset + 1;
            return 0;
        }
    }
    if (c_charset_iso88599 (encoding)) {
        if (byte >= 0x80) {
            *codePoint = c_charset_iso88599_decode (byte);
            *nextOffset = offset + 1;
            return 0;
        }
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
    if (c_charset_windows1251 (encoding)) {
        unsigned char byte;

        if (!c_charset_windows1251_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
    }
    if (c_charset_iso885915 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso885915_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
    }
    if (c_charset_iso88592 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88592_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
    }
    if (c_charset_iso88595 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88595_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
    }
    if (c_charset_iso88597 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88597_encode (codePoint, &byte)) {
            errno = EILSEQ;
            return -1;
        }
        *width = 1;
        return 0;
    }
    if (c_charset_iso88599 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88599_encode (codePoint, &byte)) {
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
    if (c_charset_windows1251 (encoding)) {
        unsigned char byte;

        if (!c_charset_windows1251_encode (codePoint, &byte)) {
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
    if (c_charset_iso885915 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso885915_encode (codePoint, &byte)) {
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
    if (c_charset_iso88592 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88592_encode (codePoint, &byte)) {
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
    if (c_charset_iso88595 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88595_encode (codePoint, &byte)) {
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
    if (c_charset_iso88597 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88597_encode (codePoint, &byte)) {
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
    if (c_charset_iso88599 (encoding)) {
        unsigned char byte;

        if (!c_charset_iso88599_encode (codePoint, &byte)) {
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

static int c_charset_convert_internal (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                                       size_t capacity, size_t* required, size_t* errorOffset)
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
            if (errorOffset != NULL && errno == EILSEQ)
                *errorOffset = inputOffset;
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

        if (buffer == NULL) {
            errno = EINVAL;
            return -1;
        }
        if (c_charset_decode (text, from, inputOffset, &nextOffset, &codePoint) != 0) {
            if (errorOffset != NULL && errno == EILSEQ)
                *errorOffset = inputOffset;
            return -1;
        }
        if (c_charset_encode (codePoint, to, buffer + outputOffset, capacity - outputOffset, &width) != 0) {
            if (errorOffset != NULL && errno == EILSEQ)
                *errorOffset = inputOffset;
            return -1;
        }
        outputOffset += width;
        inputOffset = nextOffset;
    }
    return 0;
}

int c_charset_convert (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer, size_t capacity,
                       size_t* required)
{
    return c_charset_convert_internal (text, from, to, buffer, capacity, required, NULL);
}

int c_charset_convert_with_error (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                                  size_t capacity, size_t* required, size_t* errorOffset)
{
    if (errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_charset_convert_internal (text, from, to, buffer, capacity, required, errorOffset);
}

int c_charset_convert_with_fallback (CStringView text, CCharsetEncoding from, CCharsetEncoding to, char* buffer,
                                     size_t capacity, size_t* required, uint32_t replacement)
{
    size_t inputOffset = 0;
    size_t outputSize = 0;
    size_t outputOffset = 0;
    size_t replacementWidth;

    if (required == NULL || (text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0) ||
        !c_charset_valid (from) || !c_charset_valid (to) || c_charset_width (replacement, to, &replacementWidth) != 0) {
        errno = EINVAL;
        return -1;
    }
    while (inputOffset < text.size) {
        uint32_t codePoint;
        size_t   nextOffset;
        size_t   width;
        int      decodeResult = c_charset_decode (text, from, inputOffset, &nextOffset, &codePoint);
        if (decodeResult != 0) {
            codePoint = replacement;
            nextOffset = inputOffset + 1;
            width = replacementWidth;
        } else if (c_charset_width (codePoint, to, &width) != 0) {
            if (errno != EILSEQ)
                return -1;
            codePoint = replacement;
            width = replacementWidth;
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
        if (c_charset_decode (text, from, inputOffset, &nextOffset, &codePoint) != 0) {
            codePoint = replacement;
            nextOffset = inputOffset + 1;
        }
        if (c_charset_encode (codePoint, to, buffer + outputOffset, capacity - outputOffset, &width) != 0) {
            if (errno != EILSEQ ||
                c_charset_encode (replacement, to, buffer + outputOffset, capacity - outputOffset, &width) != 0)
                return -1;
        }
        outputOffset += width;
        inputOffset = nextOffset;
    }
    return 0;
}

int c_charset_convert_named (CStringView text, const char* fromCodeset, const char* toCodeset, char** result,
                             size_t* bytesRead, size_t* bytesWritten)
{
#if defined(_WIN32) || defined(__ANDROID__)
    (void)text;
    (void)fromCodeset;
    (void)toCodeset;
    (void)bytesRead;
    (void)bytesWritten;
    if (result == NULL || fromCodeset == NULL || toCodeset == NULL) {
        errno = EINVAL;
        return -1;
    }
    errno = ENOTSUP;
    return -1;
#else
    iconv_t converter;
    char*   output;
    char*   outputCursor;
    char*   inputCursor;
    size_t  inputRemaining;
    size_t  outputCapacity;
    size_t  outputWritten;

    if (result == NULL || fromCodeset == NULL || toCodeset == NULL || (text.data == NULL && text.size != 0)) {
        errno = EINVAL;
        return -1;
    }
    converter = iconv_open (toCodeset, fromCodeset);
    if (converter == (iconv_t)-1)
        return -1;
    outputCapacity = text.size > (SIZE_MAX - 16) / 2 ? SIZE_MAX : text.size * 2 + 16;
    if (outputCapacity == SIZE_MAX) {
        iconv_close (converter);
        errno = EOVERFLOW;
        return -1;
    }
    output = (char*)c_malloc (outputCapacity);
    if (output == NULL) {
        iconv_close (converter);
        return -1;
    }
    inputCursor = (char*)text.data;
    inputRemaining = text.size;
    outputCursor = output;
    while (true) {
        size_t outputRemaining = outputCapacity - (size_t)(outputCursor - output) - 1;
        if (iconv (converter, &inputCursor, &inputRemaining, &outputCursor, &outputRemaining) != (size_t)-1)
            break;
        if (errno != E2BIG) {
            c_free (output);
            iconv_close (converter);
            return -1;
        }
        outputWritten = (size_t)(outputCursor - output);
        if (outputCapacity > SIZE_MAX / 2) {
            c_free (output);
            iconv_close (converter);
            errno = EOVERFLOW;
            return -1;
        }
        {
            char* expanded;
            outputCapacity *= 2;
            expanded = (char*)c_realloc (output, outputCapacity);
            if (expanded == NULL) {
                c_free (output);
                iconv_close (converter);
                return -1;
            }
            output = expanded;
        }
        outputCursor = output + outputWritten;
    }
    outputWritten = (size_t)(outputCursor - output);
    output[outputWritten] = '\0';
    iconv_close (converter);
    if (bytesRead != NULL)
        *bytesRead = text.size - inputRemaining;
    if (bytesWritten != NULL)
        *bytesWritten = outputWritten;
    *result = output;
    return 0;
#endif
}

static int c_charset_convert_current_locale (CStringView text, const char* target, const char* source, char** result,
                                             size_t* bytesRead, size_t* bytesWritten)
{
    char* codeset;
    int   status;

    if (c_system_get_codeset (&codeset) != 0)
        return -1;
    status = c_charset_convert_named (text, source == NULL ? codeset : source, target == NULL ? codeset : target,
                                      result, bytesRead, bytesWritten);
    c_free (codeset);
    return status;
}

int c_locale_to_utf8 (CStringView text, char** result, size_t* bytesRead, size_t* bytesWritten)
{
    return c_charset_convert_current_locale (text, "UTF-8", NULL, result, bytesRead, bytesWritten);
}

int c_locale_from_utf8 (CStringView text, char** result, size_t* bytesRead, size_t* bytesWritten)
{
    return c_charset_convert_current_locale (text, NULL, "UTF-8", result, bytesRead, bytesWritten);
}

int c_filename_to_utf8 (CStringView text, char** result, size_t* bytesRead, size_t* bytesWritten)
{
    return c_locale_to_utf8 (text, result, bytesRead, bytesWritten);
}

int c_filename_from_utf8 (CStringView text, char** result, size_t* bytesRead, size_t* bytesWritten)
{
    return c_locale_from_utf8 (text, result, bytesRead, bytesWritten);
}
