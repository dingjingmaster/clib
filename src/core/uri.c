#include "uri.h"

#include <clib/memory.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct _CUriObject
{
    char*    text;
    CUri     view;
    CUriFlags flags;
    uint32_t references;
};

struct _CUriQueryIterator
{
    const CUriObject* uri;
    size_t            offset;
};

CQuark c_uri_error_quark (void)
{
    static CQuark quark = C_QUARK_INVALID;

    if (quark == C_QUARK_INVALID)
        quark = c_quark_from_static_string ("clib-uri-error-quark");
    return quark;
}

static char* c_uri_dup_view (CStringView value)
{
    char* result;
    if (value.data == NULL && value.size != 0) {
        errno = EINVAL;
        return NULL;
    }
    result = (char*)c_malloc (value.size + 1);
    if (result == NULL)
        return NULL;
    if (value.size != 0)
        memcpy (result, value.data, value.size);
    result[value.size] = '\0';
    return result;
}

static bool c_uri_unreserved (unsigned char value);

static bool c_uri_component_safe (unsigned char value, bool preserveSlash, bool preserveQueryDelimiters)
{
    if (c_uri_unreserved (value))
        return true;
    if (preserveSlash && value == '/')
        return true;
    return preserveQueryDelimiters && (value == '?' || value == '=' || value == '&' || value == ';' || value == ':');
}

static bool c_uri_host_safe (unsigned char value)
{
    if (c_uri_unreserved (value))
        return true;
    return value == '!' || value == '$' || value == '&' || value == '\'' || value == '(' || value == ')' ||
           value == '*' || value == '+' || value == ',' || value == ';' || value == '=' || value == ':' ||
           value == '[' || value == ']';
}

static char* c_uri_encode_component (CStringView value, bool alreadyEncoded, bool preserveSlash,
                                     bool preserveQueryDelimiters, size_t* resultSize)
{
    static const char digits[] = "0123456789ABCDEF";
    char*          result;
    size_t         index;
    size_t         size = 0;
    size_t         offset = 0;
    unsigned char  byte;

    if (resultSize == NULL || (value.data == NULL && value.size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (alreadyEncoded) {
        result = c_uri_dup_view (value);
        if (result != NULL)
            *resultSize = value.size;
        return result;
    }
    for (index = 0; index < value.size; ++index) {
        size_t width = c_uri_component_safe ((unsigned char)value.data[index], preserveSlash,
                                             preserveQueryDelimiters) ? 1u : 3u;
        if (size > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return NULL;
        }
        size += width;
    }
    result = (char*)c_malloc (size + 1);
    if (result == NULL)
        return NULL;
    for (index = 0; index < value.size; ++index) {
        byte = (unsigned char)value.data[index];
        if (c_uri_component_safe (byte, preserveSlash, preserveQueryDelimiters)) {
            result[offset++] = (char)byte;
        } else {
            result[offset++] = '%';
            result[offset++] = digits[byte >> 4];
            result[offset++] = digits[byte & 0x0f];
        }
    }
    result[offset] = '\0';
    *resultSize = size;
    return result;
}

static char* c_uri_encode_host (CStringView value, bool alreadyEncoded, size_t* resultSize)
{
    static const char digits[] = "0123456789ABCDEF";
    char*             result;
    size_t            index;
    size_t            size = 0;
    size_t            offset = 0;
    unsigned char     byte;

    if (resultSize == NULL || (value.data == NULL && value.size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (alreadyEncoded) {
        result = c_uri_dup_view (value);
        if (result != NULL) {
            *resultSize = value.size;
        }
        return result;
    }
    for (index = 0; index < value.size; ++index) {
        size_t width = c_uri_host_safe ((unsigned char)value.data[index]) ? 1u : 3u;

        if (size > SIZE_MAX - width) {
            errno = EOVERFLOW;
            return NULL;
        }
        size += width;
    }
    result = (char*)c_malloc (size + 1);
    if (result == NULL) {
        return NULL;
    }
    for (index = 0; index < value.size; ++index) {
        byte = (unsigned char)value.data[index];
        if (c_uri_host_safe (byte)) {
            result[offset++] = (char)byte;
        } else {
            result[offset++] = '%';
            result[offset++] = digits[byte >> 4];
            result[offset++] = digits[byte & 0x0f];
        }
    }
    result[offset] = '\0';
    *resultSize = size;
    return result;
}

static char* c_uri_normalize_path (CStringView path)
{
    char*   result;
    size_t* stack;
    size_t  index;
    size_t  start = 0;
    size_t  output = 0;
    size_t  depth = 0;
    bool    absolute;
    bool    trailing;

    result = c_uri_dup_view (path);
    if (result == NULL)
        return NULL;
    stack = (size_t*)c_malloc ((path.size + 1) * sizeof (*stack));
    if (stack == NULL) {
        c_free (result);
        return NULL;
    }
    absolute = path.size != 0 && path.data[0] == '/';
    trailing = path.size != 0 && path.data[path.size - 1] == '/';
    if (absolute)
        result[output++] = '/';
    for (index = 0; index <= path.size; ++index) {
        if (index != path.size && path.data[index] != '/')
            continue;
        if (index > start) {
            size_t length = index - start;
            if (length == 1 && path.data[start] == '.') {
                /* skip dot segment */
            } else if (length == 2 && path.data[start] == '.' && path.data[start + 1] == '.') {
                if (depth != 0) {
                    output = stack[--depth];
                    result[output] = '\0';
                }
            } else {
                if (output != 0 && result[output - 1] != '/')
                    result[output++] = '/';
                stack[depth++] = output;
                memcpy (result + output, path.data + start, length);
                output += length;
            }
        }
        start = index + 1;
    }
    if (trailing && output != 0 && result[output - 1] != '/')
        result[output++] = '/';
    if (output == 0 && absolute)
        result[output++] = '/';
    result[output] = '\0';
    c_free (stack);
    return result;
}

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

CUriObject* c_uri_object_new (CStringView text, size_t* errorOffset)
{
    CUriObject* object;
    CUri        parsed;
    char*       owned;
    size_t      localOffset;

    if (errorOffset == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_uri_parse (text, &parsed, &localOffset) != 0) {
        *errorOffset = localOffset;
        return NULL;
    }
    owned = c_uri_dup_view (text);
    if (owned == NULL)
        return NULL;
    object = (CUriObject*)c_calloc (1, sizeof (*object));
    if (object == NULL) {
        c_free (owned);
        return NULL;
    }
    object->text = owned;
    object->flags = C_URI_FLAGS_NONE;
    object->references = 1;
    if (c_uri_parse ((CStringView){owned, text.size}, &object->view, &localOffset) != 0) {
        c_free (owned);
        c_free (object);
        *errorOffset = localOffset;
        return NULL;
    }
    *errorOffset = text.size;
    return object;
}

CUriObject* c_uri_object_copy (const CUriObject* uri)
{
    size_t errorOffset;
    if (uri == NULL) {
        errno = EINVAL;
        return NULL;
    }
    {
        CUriObject* copy = c_uri_object_new ((CStringView){uri->text, strlen (uri->text)}, &errorOffset);
        if (copy != NULL)
            copy->flags = uri->flags;
        return copy;
    }
}

CUriObject* c_uri_object_ref (CUriObject* uri)
{
    if (uri == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (uri->references == UINT32_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }
    ++uri->references;
    return uri;
}

void c_uri_object_unref (CUriObject* uri)
{
    if (uri == NULL)
        return;
    if (--uri->references != 0)
        return;
    c_free (uri->text);
    c_free (uri);
}

void c_uri_object_free (CUriObject* uri)
{
    c_uri_object_unref (uri);
}

int c_uri_object_get (const CUriObject* uri, CUriComponent component, CStringView* value, bool* present)
{
    if (uri == NULL || value == NULL || present == NULL || component > C_URI_COMPONENT_FRAGMENT) {
        errno = EINVAL;
        return -1;
    }
    switch (component) {
    case C_URI_COMPONENT_SCHEME:
        *value = uri->view.scheme;
        *present = uri->view.hasScheme;
        break;
    case C_URI_COMPONENT_AUTHORITY:
        *value = uri->view.authority;
        *present = uri->view.hasAuthority;
        break;
    case C_URI_COMPONENT_PATH:
        *value = uri->view.path;
        *present = true;
        break;
    case C_URI_COMPONENT_QUERY:
        *value = uri->view.query;
        *present = uri->view.hasQuery;
        break;
    default:
        *value = uri->view.fragment;
        *present = uri->view.hasFragment;
        break;
    }
    return 0;
}

CUriFlags c_uri_object_get_flags (const CUriObject* uri)
{
    if (uri == NULL) {
        errno = EINVAL;
        return C_URI_FLAGS_NONE;
    }
    return uri->flags;
}

int c_uri_object_get_view (const CUriObject* uri, const CUri** view)
{
    if (uri == NULL || view == NULL) {
        errno = EINVAL;
        return -1;
    }
    *view = &uri->view;
    return 0;
}

static int c_uri_dup_decoded_view (CStringView source, bool present, char** value, size_t* size)
{
    size_t      required;
    char*       result;

    if (value == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!present) {
        result = (char*)c_malloc (1);
        if (result == NULL)
            return -1;
        result[0] = '\0';
        *value = result;
        *size = 0;
        return 0;
    }
    if (c_uri_percent_decode (source, NULL, 0, &required) == 0)
        required = 0;
    else if (errno != ERANGE)
        return -1;
    result = (char*)c_malloc (required + 1);
    if (result == NULL)
        return -1;
    if (c_uri_percent_decode (source, result, required, &required) != 0) {
        c_free (result);
        return -1;
    }
    result[required] = '\0';
    *value = result;
    *size = required;
    return 0;
}

int c_uri_object_dup_component (const CUriObject* uri, CUriComponent component, char** value, size_t* size)
{
    CStringView source;
    bool        present;

    if (uri == NULL || value == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_object_get (uri, component, &source, &present) != 0)
        return -1;
    return c_uri_dup_decoded_view (source, present, value, size);
}

int c_uri_object_dup_host (const CUriObject* uri, char** host, size_t* size)
{
    CStringView source;
    bool        present;

    if (uri == NULL || host == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_object_get_host (uri, &source, &present) != 0) {
        return -1;
    }
    return c_uri_dup_decoded_view (source, present, host, size);
}

static int c_uri_object_dup_user_component (const CUriObject* uri, int kind, char** value, size_t* size)
{
    CStringView source;
    bool        present;
    int         status;

    if (kind == 0)
        status = c_uri_object_get_user (uri, &source, &present);
    else if (kind == 1)
        status = c_uri_object_get_password (uri, &source, &present);
    else
        status = c_uri_object_get_auth_params (uri, &source, &present);
    if (status != 0)
        return -1;
    return c_uri_dup_decoded_view (source, present, value, size);
}

int c_uri_object_dup_user (const CUriObject* uri, char** user, size_t* size)
{
    if (uri == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_uri_object_dup_user_component (uri, 0, user, size);
}

int c_uri_object_dup_password (const CUriObject* uri, char** password, size_t* size)
{
    if (uri == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_uri_object_dup_user_component (uri, 1, password, size);
}

int c_uri_object_dup_auth_params (const CUriObject* uri, char** params, size_t* size)
{
    if (uri == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_uri_object_dup_user_component (uri, 2, params, size);
}

int c_uri_object_get_authority (const CUriObject* uri, CUriAuthority* authority)
{
    CStringView source;
    size_t      userEnd = SIZE_MAX;
    size_t      hostStart;
    size_t      hostEnd;
    size_t      portStart = SIZE_MAX;
    size_t      index;
    uint64_t    port = 0;
    if (uri == NULL || authority == NULL) {
        errno = EINVAL;
        return -1;
    }
    memset (authority, 0, sizeof (*authority));
    if (!uri->view.hasAuthority) {
        authority->host = (CStringView){NULL, 0};
        return 0;
    }
    source = uri->view.authority;
    for (index = 0; index < source.size; ++index) {
        if (source.data[index] == '@')
            userEnd = index;
    }
    hostStart = userEnd == SIZE_MAX ? 0 : userEnd + 1;
    if (userEnd != SIZE_MAX) {
        authority->userInfo = c_string_view_from_data (source.data, userEnd);
        authority->hasUserInfo = true;
    }
    if (hostStart < source.size && source.data[hostStart] == '[') {
        hostEnd = hostStart + 1;
        while (hostEnd < source.size && source.data[hostEnd] != ']')
            ++hostEnd;
        if (hostEnd == source.size) {
            errno = EILSEQ;
            return -1;
        }
        ++hostEnd;
        if (hostEnd < source.size) {
            if (source.data[hostEnd] != ':') {
                errno = EILSEQ;
                return -1;
            }
            portStart = hostEnd + 1;
        }
    } else {
        hostEnd = source.size;
        for (index = hostStart; index < source.size; ++index) {
            if (source.data[index] == ':')
                portStart = index + 1;
        }
        if (portStart != SIZE_MAX)
            hostEnd = portStart - 1;
    }
    authority->host = c_string_view_from_data (source.data + hostStart, hostEnd - hostStart);
    if (portStart != SIZE_MAX) {
        if (portStart > source.size || portStart == source.size) {
            errno = EILSEQ;
            return -1;
        }
        for (index = portStart; index < source.size; ++index) {
            if (source.data[index] < '0' || source.data[index] > '9' || port > (UINT16_MAX / 10u)) {
                errno = EILSEQ;
                return -1;
            }
            port = port * 10u + (unsigned)(source.data[index] - '0');
            if (port > UINT16_MAX) {
                errno = ERANGE;
                return -1;
            }
        }
        authority->port = (uint16_t)port;
        authority->hasPort = true;
    }
    return 0;
}

int c_uri_object_get_scheme (const CUriObject* uri, CStringView* scheme, bool* present)
{
    return c_uri_object_get (uri, C_URI_COMPONENT_SCHEME, scheme, present);
}

int c_uri_object_get_host (const CUriObject* uri, CStringView* host, bool* present)
{
    CUriAuthority authority;

    if (uri == NULL || host == NULL || present == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_object_get_authority (uri, &authority) != 0) {
        return -1;
    }
    *host = authority.host;
    *present = uri->view.hasAuthority;
    return 0;
}

int c_uri_object_get_port (const CUriObject* uri, int defaultPort)
{
    CUriAuthority authority;

    if (uri == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_object_get_authority (uri, &authority) != 0) {
        return -1;
    }
    return authority.hasPort ? (int)authority.port : defaultPort;
}

int c_uri_object_get_path (const CUriObject* uri, CStringView* path, bool* present)
{
    return c_uri_object_get (uri, C_URI_COMPONENT_PATH, path, present);
}

int c_uri_object_get_query (const CUriObject* uri, CStringView* query, bool* present)
{
    return c_uri_object_get (uri, C_URI_COMPONENT_QUERY, query, present);
}

int c_uri_object_get_fragment (const CUriObject* uri, CStringView* fragment, bool* present)
{
    return c_uri_object_get (uri, C_URI_COMPONENT_FRAGMENT, fragment, present);
}

int c_uri_object_get_userinfo (const CUriObject* uri, CStringView* userInfo, bool* present)
{
    CUriAuthority authority;

    if (uri == NULL || userInfo == NULL || present == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_object_get_authority (uri, &authority) != 0)
        return -1;
    *userInfo = authority.userInfo;
    *present = authority.hasUserInfo;
    return 0;
}

static int c_uri_object_get_auth_part (const CUriObject* uri, size_t part, CStringView* value, bool* present)
{
    CStringView userInfo;
    size_t      start;
    size_t      end;
    size_t      colon = SIZE_MAX;
    size_t      semicolon = SIZE_MAX;
    size_t      index;

    if (c_uri_object_get_userinfo (uri, &userInfo, present) != 0 || value == NULL)
        return -1;
    if (!*present) {
        *value = (CStringView){NULL, 0};
        return 0;
    }
    for (index = 0; index < userInfo.size; ++index) {
        if (userInfo.data[index] == ':' && colon == SIZE_MAX)
            colon = index;
        else if (userInfo.data[index] == ';' && semicolon == SIZE_MAX)
            semicolon = index;
    }
    if (part == 2) {
        if (semicolon == SIZE_MAX) {
            *value = (CStringView){NULL, 0};
            *present = false;
        } else {
            *value = c_string_view_from_data (userInfo.data + semicolon + 1, userInfo.size - semicolon - 1);
        }
        return 0;
    }
    start = part == 0 ? 0 : (colon == SIZE_MAX ? userInfo.size : colon + 1);
    end = part == 0 ? (colon == SIZE_MAX ? (semicolon == SIZE_MAX ? userInfo.size : semicolon) : colon)
                    : (semicolon == SIZE_MAX ? userInfo.size : semicolon);
    if (start > end) {
        errno = EILSEQ;
        return -1;
    }
    if (part == 1 && colon == SIZE_MAX) {
        *value = (CStringView){NULL, 0};
        *present = false;
    } else {
        *value = c_string_view_from_data (userInfo.data + start, end - start);
    }
    return 0;
}

int c_uri_object_get_user (const CUriObject* uri, CStringView* user, bool* present)
{
    return c_uri_object_get_auth_part (uri, 0, user, present);
}

int c_uri_object_get_password (const CUriObject* uri, CStringView* password, bool* present)
{
    return c_uri_object_get_auth_part (uri, 1, password, present);
}

int c_uri_object_get_auth_params (const CUriObject* uri, CStringView* params, bool* present)
{
    return c_uri_object_get_auth_part (uri, 2, params, present);
}

CUriQueryIterator* c_uri_query_iterator_new (const CUriObject* uri)
{
    CUriQueryIterator* iterator;
    if (uri == NULL) {
        errno = EINVAL;
        return NULL;
    }
    iterator = (CUriQueryIterator*)c_calloc (1, sizeof (*iterator));
    if (iterator != NULL)
        iterator->uri = uri;
    return iterator;
}

void c_uri_query_iterator_free (CUriQueryIterator* iterator)
{
    c_free (iterator);
}

int c_uri_query_iterator_next (CUriQueryIterator* iterator, CStringView* key, CStringView* value, bool* hasValue,
                               bool* hasParameter)
{
    CStringView query;
    size_t      end;
    size_t      equals = SIZE_MAX;
    size_t      index;
    if (iterator == NULL || key == NULL || value == NULL || hasValue == NULL || hasParameter == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (!iterator->uri->view.hasQuery || iterator->offset >= iterator->uri->view.query.size) {
        *hasParameter = false;
        return 0;
    }
    query = iterator->uri->view.query;
    end = iterator->offset;
    while (end < query.size && query.data[end] != '&')
        ++end;
    for (index = iterator->offset; index < end; ++index) {
        if (query.data[index] == '=') {
            equals = index;
            break;
        }
    }
    *key =
        c_string_view_from_data (query.data + iterator->offset, (equals == SIZE_MAX ? end : equals) - iterator->offset);
    *value = equals == SIZE_MAX ? (CStringView){NULL, 0}
                                : c_string_view_from_data (query.data + equals + 1, end - equals - 1);
    *hasValue = equals != SIZE_MAX;
    *hasParameter = true;
    iterator->offset = end == query.size ? end : end + 1;
    return 0;
}

int c_uri_object_to_string (const CUriObject* uri, char** result, size_t* size)
{
    if (uri == NULL) {
        errno = EINVAL;
        return -1;
    }
    return c_uri_to_string (&uri->view, result, size);
}

CUriObject* c_uri_object_resolve (const CUriObject* base, CStringView reference, size_t* errorOffset)
{
    CUri        ref;
    CUri        combined;
    char*       path = NULL;
    char*       merged = NULL;
    char*       serialized = NULL;
    size_t      refOffset = 0;
    size_t      directorySize;
    size_t      mergedSize;
    CUriObject* result;

    if (base == NULL || errorOffset == NULL || c_uri_parse (reference, &ref, &refOffset) != 0) {
        if (errorOffset != NULL)
            *errorOffset = refOffset;
        errno = EINVAL;
        return NULL;
    }
    if (ref.hasScheme || ref.hasAuthority)
        return c_uri_object_new (reference, errorOffset);
    memset (&combined, 0, sizeof (combined));
    combined.scheme = base->view.scheme;
    combined.hasScheme = base->view.hasScheme;
    combined.authority = base->view.authority;
    combined.hasAuthority = base->view.hasAuthority;
    combined.hasQuery = ref.hasQuery;
    combined.query = ref.query;
    combined.hasFragment = ref.hasFragment;
    combined.fragment = ref.fragment;
    if (ref.path.size == 0) {
        combined.path = base->view.path;
        if (!ref.hasQuery) {
            combined.query = base->view.query;
            combined.hasQuery = base->view.hasQuery;
        }
    } else {
        if (ref.path.data[0] == '/') {
            path = c_uri_normalize_path (ref.path);
        } else {
            directorySize = base->view.path.size;
            while (directorySize != 0 && base->view.path.data[directorySize - 1] != '/')
                --directorySize;
            if (directorySize > SIZE_MAX - ref.path.size - 1) {
                errno = EOVERFLOW;
                return NULL;
            }
            mergedSize = directorySize + ref.path.size;
            merged = (char*)c_malloc (mergedSize + 1);
            if (merged == NULL)
                return NULL;
            memcpy (merged, base->view.path.data, directorySize);
            memcpy (merged + directorySize, ref.path.data, ref.path.size);
            merged[mergedSize] = '\0';
            path = c_uri_normalize_path ((CStringView){merged, mergedSize});
            c_free (merged);
        }
        if (path == NULL)
            return NULL;
        combined.path = (CStringView){path, strlen (path)};
    }
    if (c_uri_to_string (&combined, &serialized, &mergedSize) != 0) {
        c_free (path);
        return NULL;
    }
    result = c_uri_object_new ((CStringView){serialized, mergedSize}, errorOffset);
    c_free (serialized);
    c_free (path);
    return result;
}

CUriObject* c_uri_build (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                         CStringView path, CStringView query, CStringView fragment)
{
    size_t      size = 0;
    size_t      offset = 0;
    char*       text;
    char*       normalizedScheme = NULL;
    char*       encodedUserInfo = NULL;
    char*       encodedHost = NULL;
    char*       encodedPath = NULL;
    char*       encodedQuery = NULL;
    char*       encodedFragment = NULL;
    size_t      userInfoSize;
    size_t      hostSize;
    size_t      pathSize;
    size_t      querySize;
    size_t      fragmentSize;
    const char* schemeData = scheme.data;
    CUriObject* result;
    size_t      errorOffset;

    if (((uint32_t)flags & ~(uint32_t)(C_URI_FLAGS_ENCODED | C_URI_FLAGS_NON_DNS | C_URI_FLAGS_ENCODED_PATH |
                                       C_URI_FLAGS_ENCODED_QUERY | C_URI_FLAGS_SCHEME_NORMALIZE)) != 0 ||
        port < -1 || port > UINT16_MAX || (scheme.data == NULL && scheme.size != 0) ||
        (userInfo.data == NULL && userInfo.size != 0) || (host.data == NULL && host.size != 0) ||
        (path.data == NULL && path.size != 0) || (query.data == NULL && query.size != 0) ||
        (fragment.data == NULL && fragment.size != 0)) {
        errno = EINVAL;
        return NULL;
    }
    if (scheme.size != 0) {
        if ((flags & C_URI_FLAGS_SCHEME_NORMALIZE) != 0) {
            size_t index;
            normalizedScheme = c_uri_dup_view (scheme);
            if (normalizedScheme == NULL)
                return NULL;
            for (index = 0; index < scheme.size; ++index) {
                if (normalizedScheme[index] >= 'A' && normalizedScheme[index] <= 'Z') {
                    normalizedScheme[index] = (char)(normalizedScheme[index] - 'A' + 'a');
                }
            }
            schemeData = normalizedScheme;
        }
    }
    encodedUserInfo = c_uri_encode_component (userInfo, (flags & C_URI_FLAGS_ENCODED) != 0, false, true,
                                              &userInfoSize);
    encodedHost = c_uri_encode_host (host, (flags & C_URI_FLAGS_ENCODED) != 0, &hostSize);
    encodedPath = c_uri_encode_component (path, (flags & (C_URI_FLAGS_ENCODED | C_URI_FLAGS_ENCODED_PATH)) != 0,
                                          true, false, &pathSize);
    encodedQuery = c_uri_encode_component (query, (flags & (C_URI_FLAGS_ENCODED | C_URI_FLAGS_ENCODED_QUERY)) != 0,
                                           true, true, &querySize);
    encodedFragment = c_uri_encode_component (fragment, (flags & C_URI_FLAGS_ENCODED) != 0, true, true,
                                              &fragmentSize);
    if (encodedUserInfo == NULL || encodedHost == NULL || encodedPath == NULL || encodedQuery == NULL ||
        encodedFragment == NULL) {
        c_free (encodedUserInfo);
        c_free (encodedHost);
        c_free (encodedPath);
        c_free (encodedQuery);
        c_free (encodedFragment);
        c_free (normalizedScheme);
        return NULL;
    }
    if (scheme.size != 0)
        size += scheme.size + 1;
    if (host.size != 0 || userInfo.size != 0)
        size += 2 + userInfoSize + (userInfo.size != 0 ? 1 : 0) + hostSize + (port >= 0 ? 6 : 0);
    size += pathSize + (query.size != 0 ? querySize + 1 : 0) + (fragment.size != 0 ? fragmentSize + 1 : 0) + 1;
    text = (char*)c_malloc (size);
    if (text == NULL) {
        c_free (encodedUserInfo);
        c_free (encodedHost);
        c_free (encodedPath);
        c_free (encodedQuery);
        c_free (encodedFragment);
        c_free (normalizedScheme);
        return NULL;
    }
    if (scheme.size != 0) {
        memcpy (text + offset, schemeData, scheme.size);
        offset += scheme.size;
        text[offset++] = ':';
    }
    if (host.size != 0 || userInfo.size != 0) {
        memcpy (text + offset, "//", 2);
        offset += 2;
        if (userInfo.size != 0) {
            memcpy (text + offset, encodedUserInfo, userInfoSize);
            offset += userInfoSize;
            text[offset++] = '@';
        }
        memcpy (text + offset, encodedHost, hostSize);
        offset += hostSize;
        if (port >= 0)
            offset += (size_t)snprintf (text + offset, 7, ":%d", port);
    }
    memcpy (text + offset, encodedPath, pathSize);
    offset += pathSize;
    if (query.size != 0) {
        text[offset++] = '?';
        memcpy (text + offset, encodedQuery, querySize);
        offset += querySize;
    }
    if (fragment.size != 0) {
        text[offset++] = '#';
        memcpy (text + offset, encodedFragment, fragmentSize);
        offset += fragmentSize;
    }
    text[offset] = '\0';
    result = c_uri_object_new ((CStringView){text, offset}, &errorOffset);
    if (result != NULL)
        result->flags = flags;
    c_free (text);
    c_free (encodedUserInfo);
    c_free (encodedHost);
    c_free (encodedPath);
    c_free (encodedQuery);
    c_free (encodedFragment);
    c_free (normalizedScheme);
    return result;
}

CUriObject* c_uri_join (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                        CStringView path, CStringView query, CStringView fragment)
{
    return c_uri_build (flags, scheme, userInfo, host, port, path, query, fragment);
}

int c_uri_join_to_string (CUriFlags flags, CStringView scheme, CStringView userInfo, CStringView host, int port,
                          CStringView path, CStringView query, CStringView fragment, char** result, size_t* size)
{
    CUriObject* uri;
    int         status;

    if (result == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    uri = c_uri_join (flags, scheme, userInfo, host, port, path, query, fragment);
    if (uri == NULL)
        return -1;
    status = c_uri_object_to_string (uri, result, size);
    c_uri_object_free (uri);
    return status;
}

static int c_uri_dup_optional_view (CStringView value, bool present, char** result)
{
    if (result == NULL)
        return 0;
    if (!present) {
        *result = NULL;
        return 0;
    }
    *result = c_uri_dup_view (value);
    return *result == NULL ? -1 : 0;
}

int c_uri_split (CStringView text, CUriFlags flags, char** scheme, char** userInfo, char** host, int* port, char** path,
                 char** query, char** fragment, size_t* errorOffset)
{
    CUriObject*   uri;
    CStringView   component;
    CUriAuthority authority;
    bool          present;
    size_t        localOffset;
    char*         splitScheme = NULL;
    char*         splitUserInfo = NULL;
    char*         splitHost = NULL;
    char*         splitPath = NULL;
    char*         splitQuery = NULL;
    char*         splitFragment = NULL;

    if (((uint32_t)flags & ~(uint32_t)(C_URI_FLAGS_ENCODED | C_URI_FLAGS_NON_DNS | C_URI_FLAGS_ENCODED_PATH |
                                       C_URI_FLAGS_ENCODED_QUERY | C_URI_FLAGS_SCHEME_NORMALIZE)) != 0) {
        errno = EINVAL;
        return -1;
    }
    uri = c_uri_object_new (text, &localOffset);
    if (uri == NULL) {
        if (errorOffset != NULL)
            *errorOffset = localOffset;
        return -1;
    }
    uri->flags = flags;
    if (c_uri_object_get_scheme (uri, &component, &present) != 0 ||
        c_uri_dup_optional_view (component, present, &splitScheme) != 0 ||
        c_uri_object_get_authority (uri, &authority) != 0 ||
        c_uri_dup_optional_view (authority.userInfo, authority.hasUserInfo, &splitUserInfo) != 0 ||
        c_uri_dup_optional_view (authority.host, uri->view.hasAuthority, &splitHost) != 0 ||
        c_uri_object_get_path (uri, &component, &present) != 0 ||
        c_uri_dup_optional_view (component, present, &splitPath) != 0 ||
        c_uri_object_get_query (uri, &component, &present) != 0 ||
        c_uri_dup_optional_view (component, present, &splitQuery) != 0 ||
        c_uri_object_get_fragment (uri, &component, &present) != 0 ||
        c_uri_dup_optional_view (component, present, &splitFragment) != 0) {
        c_free (splitScheme);
        c_free (splitUserInfo);
        c_free (splitHost);
        c_free (splitPath);
        c_free (splitQuery);
        c_free (splitFragment);
        c_uri_object_free (uri);
        return -1;
    }
    if (scheme != NULL)
        *scheme = splitScheme;
    else
        c_free (splitScheme);
    if (userInfo != NULL)
        *userInfo = splitUserInfo;
    else
        c_free (splitUserInfo);
    if (host != NULL)
        *host = splitHost;
    else
        c_free (splitHost);
    if (path != NULL)
        *path = splitPath;
    else
        c_free (splitPath);
    if (query != NULL)
        *query = splitQuery;
    else
        c_free (splitQuery);
    if (fragment != NULL)
        *fragment = splitFragment;
    else
        c_free (splitFragment);
    if (port != NULL)
        *port = authority.hasPort ? (int)authority.port : -1;
    if (errorOffset != NULL)
        *errorOffset = text.size;
    c_uri_object_free (uri);
    return 0;
}

int c_uri_resolve_relative_to_string (CStringView base, CStringView reference, char** result, size_t* size,
                                      size_t* errorOffset)
{
    CUriObject* baseUri;
    CUriObject* resolved;
    size_t      localOffset;
    int         status;

    if (result == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    baseUri = c_uri_object_new (base, &localOffset);
    if (baseUri == NULL) {
        if (errorOffset != NULL)
            *errorOffset = localOffset;
        return -1;
    }
    resolved = c_uri_object_resolve (baseUri, reference, &localOffset);
    c_uri_object_free (baseUri);
    if (resolved == NULL) {
        if (errorOffset != NULL)
            *errorOffset = localOffset;
        return -1;
    }
    status = c_uri_object_to_string (resolved, result, size);
    if (status == 0 && errorOffset != NULL)
        *errorOffset = reference.size;
    c_uri_object_free (resolved);
    return status;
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

int c_uri_unescape_string (CStringView text, char** result, size_t* size)
{
    char*  output;
    size_t required;

    if (result == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_percent_decode (text, NULL, 0, &required) != 0 && errno != ERANGE)
        return -1;
    output = (char*)c_malloc (required + 1);
    if (output == NULL)
        return -1;
    if (c_uri_percent_decode (text, output, required, &required) != 0) {
        c_free (output);
        return -1;
    }
    output[required] = '\0';
    *result = output;
    *size = required;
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

int c_uri_escape_string (CStringView text, char** result, size_t* size)
{
    char*  output;
    size_t required;

    if (result == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_uri_percent_encode (text, NULL, 0, &required) != 0 && errno != ERANGE)
        return -1;
    output = (char*)c_malloc (required + 1);
    if (output == NULL)
        return -1;
    if (c_uri_percent_encode (text, output, required, &required) != 0) {
        c_free (output);
        return -1;
    }
    output[required] = '\0';
    *result = output;
    *size = required;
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
