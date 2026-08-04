#include "uuid.h"

#include <errno.h>
#include <string.h>

static int c_uuid_hex_value (unsigned char value)
{
    if (value >= '0' && value <= '9') {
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

int c_uuid_parse (CStringView text, CUuid* uuid)
{
    static const size_t hyphens[] = {8, 13, 18, 23};
    CUuid               parsed;
    size_t              textIndex = 0;
    size_t              byteIndex = 0;
    size_t              hyphenIndex = 0;

    if (text.data == NULL || text.size != C_UUID_STRING_SIZE - 1 || uuid == NULL) {
        errno = EINVAL;
        return -1;
    }
    while (textIndex < text.size) {
        int high;
        int low;

        if (hyphenIndex < sizeof (hyphens) / sizeof (hyphens[0]) && textIndex == hyphens[hyphenIndex]) {
            if (text.data[textIndex++] != '-') {
                errno = EINVAL;
                return -1;
            }
            ++hyphenIndex;
            continue;
        }
        high = c_uuid_hex_value ((unsigned char)text.data[textIndex++]);
        low = textIndex < text.size ? c_uuid_hex_value ((unsigned char)text.data[textIndex++]) : -1;
        if (high < 0 || low < 0 || byteIndex >= C_UUID_SIZE) {
            errno = EINVAL;
            return -1;
        }
        parsed.bytes[byteIndex++] = (unsigned char)((high << 4) | low);
    }
    if (byteIndex != C_UUID_SIZE || hyphenIndex != sizeof (hyphens) / sizeof (hyphens[0])) {
        errno = EINVAL;
        return -1;
    }
    *uuid = parsed;
    return 0;
}

int c_uuid_format (const CUuid* uuid, char* buffer, size_t capacity)
{
    static const char digits[] = "0123456789abcdef";
    size_t            outputIndex = 0;
    size_t            byteIndex;

    if (uuid == NULL || buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (capacity < C_UUID_STRING_SIZE) {
        errno = ERANGE;
        return -1;
    }
    for (byteIndex = 0; byteIndex < C_UUID_SIZE; ++byteIndex) {
        if (byteIndex == 4 || byteIndex == 6 || byteIndex == 8 || byteIndex == 10) {
            buffer[outputIndex++] = '-';
        }
        buffer[outputIndex++] = digits[uuid->bytes[byteIndex] >> 4];
        buffer[outputIndex++] = digits[uuid->bytes[byteIndex] & 0x0f];
    }
    buffer[outputIndex] = '\0';
    return 0;
}

int c_uuid_is_nil (const CUuid* uuid, bool* result)
{
    size_t index;

    if (uuid == NULL || result == NULL) {
        errno = EINVAL;
        return -1;
    }
    *result = true;
    for (index = 0; index < C_UUID_SIZE; ++index) {
        if (uuid->bytes[index] != 0) {
            *result = false;
            break;
        }
    }
    return 0;
}

bool c_uuid_equal (const CUuid* left, const CUuid* right)
{
    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return false;
    }
    return memcmp (left->bytes, right->bytes, C_UUID_SIZE) == 0;
}

int c_uuid_compare (const CUuid* left, const CUuid* right)
{
    int result;

    if (left == NULL || right == NULL) {
        errno = EINVAL;
        return 0;
    }
    result = memcmp (left->bytes, right->bytes, C_UUID_SIZE);
    return result < 0 ? -1 : result > 0 ? 1 : 0;
}

size_t c_uuid_hash (const CUuid* uuid)
{
    uint32_t hash = UINT32_C (2166136261);
    size_t   index;

    if (uuid == NULL) {
        errno = EINVAL;
        return 0;
    }
    for (index = 0; index < C_UUID_SIZE; ++index) {
        hash ^= uuid->bytes[index];
        hash *= UINT32_C (16777619);
    }
    return (size_t)hash;
}

int c_uuid_generate_v4 (CRandom* random, CUuid* uuid)
{
    uint64_t high;
    uint64_t low;
    size_t   index;

    if (random == NULL || uuid == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_random_next_uint64 (random, &high) != 0 || c_random_next_uint64 (random, &low) != 0) {
        return -1;
    }
    for (index = 0; index < 8; ++index) {
        uuid->bytes[index] = (unsigned char)(high >> (56 - index * 8));
        uuid->bytes[index + 8] = (unsigned char)(low >> (56 - index * 8));
    }
    uuid->bytes[6] = (unsigned char)((uuid->bytes[6] & 0x0f) | 0x40);
    uuid->bytes[8] = (unsigned char)((uuid->bytes[8] & 0x3f) | 0x80);
    return 0;
}
