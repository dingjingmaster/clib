#include "uri.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

static int c_uri_hex (unsigned char value)
{
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'A' && value <= 'F') {
        return value - 'A' + 10;
    }
    if (value >= 'a' && value <= 'f') {
        return value - 'a' + 10;
    }
    return -1;
}

static bool c_uri_scheme_char (unsigned char value, bool first)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
           (!first && ((value >= '0' && value <= '9') || value == '+' || value == '-' || value == '.'));
}

static bool c_uri_unreserved (unsigned char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9') ||
           value == '-' || value == '.' || value == '_' || value == '~';
}

static int c_uri_set_error (size_t offset, size_t* errorOffset)
{
    *errorOffset = offset;
    errno = EILSEQ;
    return -1;
}

static CStringView c_uri_slice (const char* data, size_t offset, size_t size)
{
    return c_string_view_from_data (data == NULL ? NULL : data + offset, size);
}

static int c_uri_validate_bytes (CStringView text, size_t* errorOffset)
{
    size_t offset;
    int    high;

    for (offset = 0; offset < text.size; ++offset) {
        unsigned char value = (unsigned char)text.data[offset];

        if (value == '%') {
            if (offset + 2 >= text.size) {
                return c_uri_set_error (offset, errorOffset);
            }
            high = c_uri_hex ((unsigned char)text.data[offset + 1]);
            if (high < 0 || c_uri_hex ((unsigned char)text.data[offset + 2]) < 0) {
                return c_uri_set_error (offset, errorOffset);
            }
            offset += 2;
        } else if (value <= 0x20 || value == 0x7f || value >= 0x80) {
            return c_uri_set_error (offset, errorOffset);
        }
    }
    return 0;
}

int c_uri_parse (CStringView text, CUri* uri, size_t* errorOffset)
{
    size_t offset = 0;
    size_t componentStart;
    size_t colon = SIZE_MAX;
    size_t authorityEnd;

    if ((text.data == NULL && text.size != 0) || uri == NULL || errorOffset == NULL) {
        errno = EINVAL;
        return -1;
    }
    memset (uri, 0, sizeof (*uri));
    *errorOffset = text.size;
    while (offset < text.size && text.data[offset] != '/' && text.data[offset] != '?' && text.data[offset] != '#') {
        if (text.data[offset] == ':') {
            colon = offset;
            break;
        }
        ++offset;
    }
    if (colon != SIZE_MAX) {
        if (colon == 0 || !c_uri_scheme_char ((unsigned char)text.data[0], true)) {
            return c_uri_set_error (colon, errorOffset);
        }
        for (offset = 1; offset < colon; ++offset) {
            if (!c_uri_scheme_char ((unsigned char)text.data[offset], false)) {
                return c_uri_set_error (offset, errorOffset);
            }
        }
        uri->scheme = c_uri_slice (text.data, 0, colon);
        uri->hasScheme = true;
        offset = colon + 1;
    } else {
        offset = 0;
    }
    if (offset + 1 < text.size && text.data[offset] == '/' && text.data[offset + 1] == '/') {
        componentStart = offset + 2;
        authorityEnd = componentStart;
        while (authorityEnd < text.size && text.data[authorityEnd] != '/' && text.data[authorityEnd] != '?' &&
               text.data[authorityEnd] != '#') {
            ++authorityEnd;
        }
        uri->authority = c_uri_slice (text.data, componentStart, authorityEnd - componentStart);
        uri->hasAuthority = true;
        offset = authorityEnd;
    }
    componentStart = offset;
    while (offset < text.size && text.data[offset] != '?' && text.data[offset] != '#') {
        ++offset;
    }
    uri->path = c_uri_slice (text.data, componentStart, offset - componentStart);
    if (offset < text.size && text.data[offset] == '?') {
        uri->hasQuery = true;
        componentStart = ++offset;
        while (offset < text.size && text.data[offset] != '#') {
            ++offset;
        }
        uri->query = c_uri_slice (text.data, componentStart, offset - componentStart);
    }
    if (offset < text.size && text.data[offset] == '#') {
        uri->hasFragment = true;
        componentStart = ++offset;
        uri->fragment = c_uri_slice (text.data, componentStart, text.size - componentStart);
    }
    if (c_uri_validate_bytes (text, errorOffset) != 0) {
        return -1;
    }
    return 0;
}

int c_uri_percent_decode (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    size_t offset;
    size_t length = 0;
    int    high;
    int    low;

    if ((text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0) || required == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (offset = 0; offset < text.size; ++offset) {
        if (text.data[offset] == '%') {
            if (offset + 2 >= text.size || c_uri_hex ((unsigned char)text.data[offset + 1]) < 0 ||
                c_uri_hex ((unsigned char)text.data[offset + 2]) < 0) {
                errno = EILSEQ;
                return -1;
            }
            offset += 2;
        }
        if (length == SIZE_MAX) {
            errno = EOVERFLOW;
            return -1;
        }
        ++length;
    }
    *required = length;
    if (capacity < length) {
        errno = ERANGE;
        return -1;
    }
    length = 0;
    for (offset = 0; offset < text.size; ++offset) {
        if (text.data[offset] == '%') {
            high = c_uri_hex ((unsigned char)text.data[offset + 1]);
            low = c_uri_hex ((unsigned char)text.data[offset + 2]);
            buffer[length++] = (char)((high << 4) | low);
            offset += 2;
        } else {
            buffer[length++] = text.data[offset];
        }
    }
    return 0;
}

int c_uri_percent_encode (CStringView text, char* buffer, size_t capacity, size_t* required)
{
    static const char digits[] = "0123456789ABCDEF";
    size_t            offset;
    size_t            length = 0;
    size_t            width;
    unsigned char     value;

    if ((text.data == NULL && text.size != 0) || (buffer == NULL && capacity != 0) || required == NULL) {
        errno = EINVAL;
        return -1;
    }
    for (offset = 0; offset < text.size; ++offset) {
        width = c_uri_unreserved ((unsigned char)text.data[offset]) ? 1 : 3;
        if (length > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return -1;
        }
        length += width;
    }
    *required = length;
    if (capacity < length) {
        errno = ERANGE;
        return -1;
    }
    length = 0;
    for (offset = 0; offset < text.size; ++offset) {
        value = (unsigned char)text.data[offset];
        if (c_uri_unreserved (value)) {
            buffer[length++] = (char)value;
        } else {
            buffer[length++] = '%';
            buffer[length++] = digits[value >> 4];
            buffer[length++] = digits[value & 0x0f];
        }
    }
    return 0;
}

int c_uri_to_string (const CUri* uri, char** result, size_t* size)
{
    CStringView components[5];
    bool        present[4];
    size_t      total = 0;
    size_t      offset = 0;
    char*       output;
    size_t      index;

    if (uri == NULL || result == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    components[0] = uri->scheme;
    components[1] = uri->authority;
    components[2] = uri->path;
    components[3] = uri->query;
    components[4] = uri->fragment;
    present[0] = uri->hasScheme;
    present[1] = uri->hasAuthority;
    present[2] = uri->hasQuery;
    present[3] = uri->hasFragment;
    if (uri->path.data == NULL && uri->path.size != 0) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < 5; ++index) {
        if (components[index].data == NULL && components[index].size != 0) {
            errno = EINVAL;
            return -1;
        }
    }
    if (present[0] && components[0].size > SIZE_MAX - 1)
        goto overflow;
    total = present[0] ? components[0].size + 1 : 0;
    if (present[1]) {
        if (total > SIZE_MAX - components[1].size - 2)
            goto overflow;
        total += components[1].size + 2;
    }
    if (total > SIZE_MAX - components[2].size)
        goto overflow;
    total += components[2].size;
    for (index = 3; index < 5; ++index) {
        if (present[index - 1]) {
            if (total > SIZE_MAX - components[index].size - 1)
                goto overflow;
            total += components[index].size + 1;
        }
    }
    if (total == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    output = (char*)c_malloc (total + 1);
    if (output == NULL)
        return -1;
    if (present[0]) {
        memcpy (output + offset, components[0].data, components[0].size);
        offset += components[0].size;
        output[offset++] = ':';
    }
    if (present[1]) {
        output[offset++] = '/';
        output[offset++] = '/';
        memcpy (output + offset, components[1].data, components[1].size);
        offset += components[1].size;
    }
    memcpy (output + offset, components[2].data, components[2].size);
    offset += components[2].size;
    for (index = 3; index < 5; ++index) {
        if (present[index - 1]) {
            output[offset++] = index == 3 ? '?' : '#';
            memcpy (output + offset, components[index].data, components[index].size);
            offset += components[index].size;
        }
    }
    output[offset] = '\0';
    *result = output;
    *size = total;
    return 0;

overflow:
    errno = EOVERFLOW;
    return -1;
}
