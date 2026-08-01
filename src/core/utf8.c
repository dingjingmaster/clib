#include "utf8.h"

#include <errno.h>

static bool c_utf8_continuation (unsigned char value)
{
    return value >= 0x80 && value <= 0xbf;
}

static int c_utf8_decode_at (const unsigned char* data, size_t size, uint32_t* codePoint, size_t* width)
{
    unsigned char first;
    unsigned char second;

    if (size == 0) {
        return -1;
    }
    first = data[0];
    if (first <= 0x7f) {
        *codePoint = first;
        *width = 1;
        return 0;
    }
    if (first >= 0xc2 && first <= 0xdf) {
        if (size < 2 || !c_utf8_continuation (data[1])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x1f) << 6) | (uint32_t)(data[1] & 0x3f);
        *width = 2;
        return 0;
    }
    if (first >= 0xe0 && first <= 0xef) {
        if (size < 3) {
            return -1;
        }
        second = data[1];
        if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second > 0x9f) || !c_utf8_continuation (second) ||
            !c_utf8_continuation (data[2])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x0f) << 12) | ((uint32_t)(second & 0x3f) << 6) | (uint32_t)(data[2] & 0x3f);
        *width = 3;
        return 0;
    }
    if (first >= 0xf0 && first <= 0xf4) {
        if (size < 4) {
            return -1;
        }
        second = data[1];
        if ((first == 0xf0 && second < 0x90) || (first == 0xf4 && second > 0x8f) || !c_utf8_continuation (second) ||
            !c_utf8_continuation (data[2]) || !c_utf8_continuation (data[3])) {
            return -1;
        }
        *codePoint = ((uint32_t)(first & 0x07) << 18) | ((uint32_t)(second & 0x3f) << 12) |
                     ((uint32_t)(data[2] & 0x3f) << 6) | (uint32_t)(data[3] & 0x3f);
        *width = 4;
        return 0;
    }
    return -1;
}

bool c_utf8_validate (CStringView text)
{
    size_t   offset = 0;
    size_t   width;
    uint32_t codePoint;

    if (text.data == NULL && text.size != 0) {
        return false;
    }
    while (offset < text.size) {
        if (c_utf8_decode_at ((const unsigned char*)text.data + offset, text.size - offset, &codePoint, &width) != 0) {
            return false;
        }
        offset += width;
    }
    return true;
}

int c_utf8_decode (CStringView text, uint32_t* codePoint, size_t* width)
{
    if ((text.data == NULL && text.size != 0) || text.size == 0 || codePoint == NULL || width == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_utf8_decode_at ((const unsigned char*)text.data, text.size, codePoint, width) != 0) {
        errno = EILSEQ;
        return -1;
    }
    return 0;
}
