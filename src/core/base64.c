#include "base64.h"

#include <clib/checked-math.h>

#include <errno.h>
#include <stdbool.h>
#include <string.h>

static const char gsBase64Alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int c_base64_value (unsigned char value)
{
    if (value >= 'A' && value <= 'Z') {
        return (int)(value - 'A');
    }
    if (value >= 'a' && value <= 'z') {
        return (int)(value - 'a') + 26;
    }
    if (value >= '0' && value <= '9') {
        return (int)(value - '0') + 52;
    }
    if (value == '+') {
        return 62;
    }
    if (value == '/') {
        return 63;
    }
    return -1;
}

static bool c_base64_group_valid (const char* text, size_t index, size_t size)
{
    int  first = c_base64_value ((unsigned char)text[index]);
    int  second = c_base64_value ((unsigned char)text[index + 1]);
    int  third = text[index + 2] == '=' ? -2 : c_base64_value ((unsigned char)text[index + 2]);
    int  fourth = text[index + 3] == '=' ? -2 : c_base64_value ((unsigned char)text[index + 3]);
    bool finalGroup = index + 4 == size;

    return first >= 0 && second >= 0 && third != -1 && fourth != -1 && (finalGroup || (third >= 0 && fourth >= 0)) &&
           !(third == -2 && fourth != -2) && !(third == -2 && (second & 0x0f) != 0) &&
           !(fourth == -2 && third >= 0 && (third & 0x03) != 0);
}

static int c_base64_encoded_size (size_t size, size_t* result)
{
    size_t groups;

    if (c_size_add_checked (size, 2, &groups) != 0) {
        return -1;
    }
    groups /= 3;
    return c_size_multiply_checked (groups, 4, result);
}

int c_base64_encode (const void* data, size_t size, char* buffer, size_t capacity, size_t* required)
{
    const unsigned char* source = (const unsigned char*)data;
    size_t               length;
    size_t               inputIndex;
    size_t               outputIndex = 0;

    if ((data == NULL && size != 0) || (buffer == NULL && capacity != 0) || required == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_base64_encoded_size (size, &length) != 0 || c_size_add_checked (length, 1, &outputIndex) != 0) {
        return -1;
    }
    *required = length;
    if (capacity < outputIndex) {
        errno = ERANGE;
        return -1;
    }
    if (buffer == NULL) {
        errno = EINVAL;
        return -1;
    }
    outputIndex = 0;
    for (inputIndex = 0; inputIndex < size; inputIndex += 3) {
        size_t       remaining = size - inputIndex;
        unsigned int first = source[inputIndex];
        unsigned int second = remaining > 1 ? source[inputIndex + 1] : 0;
        unsigned int third = remaining > 2 ? source[inputIndex + 2] : 0;

        buffer[outputIndex++] = gsBase64Alphabet[first >> 2];
        buffer[outputIndex++] = gsBase64Alphabet[((first & 0x03u) << 4) | (second >> 4)];
        buffer[outputIndex++] = remaining > 1 ? gsBase64Alphabet[((second & 0x0fu) << 2) | (third >> 6)] : '=';
        buffer[outputIndex++] = remaining > 2 ? gsBase64Alphabet[third & 0x3fu] : '=';
    }
    buffer[outputIndex] = '\0';
    return 0;
}

int c_base64_decode (const char* text, size_t size, void* buffer, size_t capacity, size_t* required)
{
    unsigned char* output = (unsigned char*)buffer;
    size_t         outputSize;
    size_t         inputIndex;
    size_t         outputIndex = 0;

    if ((text == NULL && size != 0) || (buffer == NULL && capacity != 0) || required == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (size % 4 != 0) {
        errno = EINVAL;
        return -1;
    }
    for (inputIndex = 0; inputIndex < size; inputIndex += 4) {
        if (!c_base64_group_valid (text, inputIndex, size)) {
            errno = EINVAL;
            return -1;
        }
    }
    outputSize = size / 4 * 3;
    if (size != 0 && text[size - 1] == '=') {
        --outputSize;
        if (size > 1 && text[size - 2] == '=') {
            --outputSize;
        }
    }
    *required = outputSize;
    if (capacity < outputSize) {
        errno = ERANGE;
        return -1;
    }
    if (outputSize != 0 && output == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (inputIndex = 0; inputIndex < size; inputIndex += 4) {
        int first = c_base64_value ((unsigned char)text[inputIndex]);
        int second = c_base64_value ((unsigned char)text[inputIndex + 1]);
        int third = text[inputIndex + 2] == '=' ? -2 : c_base64_value ((unsigned char)text[inputIndex + 2]);
        int fourth = text[inputIndex + 3] == '=' ? -2 : c_base64_value ((unsigned char)text[inputIndex + 3]);

        output[outputIndex++] = (unsigned char)((first << 2) | (second >> 4));
        if (third >= 0) {
            output[outputIndex++] = (unsigned char)((second << 4) | (third >> 2));
        }
        if (fourth >= 0) {
            output[outputIndex++] = (unsigned char)((third << 6) | fourth);
        }
    }
    return 0;
}
