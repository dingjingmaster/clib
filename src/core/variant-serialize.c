#include "variant-serialize.h"

#include "memory.h"
#include "string.h"

#include <clib/ascii.h>

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define C_VARIANT_SERIALIZE_MAX_DEPTH 64u
#define C_VARIANT_SERIALIZE_MAX_BYTES (64u * 1024u * 1024u)
#define C_VARIANT_SERIALIZE_MAX_CHILDREN (1024u * 1024u)

typedef struct
{
    unsigned char* data;
    size_t         size;
    size_t         capacity;
} CVariantSerializeBuffer;

typedef struct
{
    const unsigned char* data;
    size_t               size;
    size_t               offset;
    size_t               depth;
} CVariantParseState;

static unsigned char c_variant_type_tag (CVariantType type)
{
    switch (type) {
    case C_VARIANT_TYPE_BOOLEAN:
        return 'b';
    case C_VARIANT_TYPE_DOUBLE:
        return 'd';
    case C_VARIANT_TYPE_INT64:
        return 'i';
    case C_VARIANT_TYPE_UINT64:
        return 'u';
    case C_VARIANT_TYPE_STRING:
        return 's';
    case C_VARIANT_TYPE_BYTE:
        return 'y';
    case C_VARIANT_TYPE_INT16:
        return 'n';
    case C_VARIANT_TYPE_UINT16:
        return 'q';
    case C_VARIANT_TYPE_INT32:
        return 'j';
    case C_VARIANT_TYPE_UINT32:
        return 'k';
    case C_VARIANT_TYPE_HANDLE:
        return 'h';
    case C_VARIANT_TYPE_OBJECT_PATH:
        return 'o';
    case C_VARIANT_TYPE_SIGNATURE:
        return 'g';
    default:
        return 0;
    }
}

static CVariantType c_variant_type_from_tag (unsigned char tag)
{
    switch (tag) {
    case 'b':
        return C_VARIANT_TYPE_BOOLEAN;
    case 'd':
        return C_VARIANT_TYPE_DOUBLE;
    case 'i':
        return C_VARIANT_TYPE_INT64;
    case 'u':
        return C_VARIANT_TYPE_UINT64;
    case 's':
        return C_VARIANT_TYPE_STRING;
    case 'y':
        return C_VARIANT_TYPE_BYTE;
    case 'n':
        return C_VARIANT_TYPE_INT16;
    case 'q':
        return C_VARIANT_TYPE_UINT16;
    case 'j':
        return C_VARIANT_TYPE_INT32;
    case 'k':
        return C_VARIANT_TYPE_UINT32;
    case 'h':
        return C_VARIANT_TYPE_HANDLE;
    case 'o':
        return C_VARIANT_TYPE_OBJECT_PATH;
    case 'g':
        return C_VARIANT_TYPE_SIGNATURE;
    default:
        return C_VARIANT_TYPE_INVALID;
    }
}

static int c_variant_buffer_reserve (CVariantSerializeBuffer* buffer, size_t extra)
{
    unsigned char* data;
    size_t         required;
    size_t         capacity;

    if (extra > SIZE_MAX - buffer->size) {
        errno = EOVERFLOW;
        return -1;
    }
    required = buffer->size + extra;
    if (required > C_VARIANT_SERIALIZE_MAX_BYTES) {
        errno = EOVERFLOW;
        return -1;
    }
    if (required <= buffer->capacity)
        return 0;
    capacity = buffer->capacity == 0 ? 64 : buffer->capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
            capacity = required;
            break;
        }
        capacity *= 2;
    }
    data = c_realloc_array (buffer->data, capacity, sizeof (*data));
    if (data == NULL)
        return -1;
    buffer->data = data;
    buffer->capacity = capacity;
    return 0;
}

static int c_variant_buffer_append (CVariantSerializeBuffer* buffer, const void* data, size_t size)
{
    if (c_variant_buffer_reserve (buffer, size) != 0)
        return -1;
    if (size != 0)
        memcpy (buffer->data + buffer->size, data, size);
    buffer->size += size;
    return 0;
}

static int c_variant_buffer_append_byte (CVariantSerializeBuffer* buffer, unsigned char value)
{
    return c_variant_buffer_append (buffer, &value, sizeof (value));
}

static int c_variant_buffer_append_u64 (CVariantSerializeBuffer* buffer, uint64_t value)
{
    unsigned char data[8];
    size_t        index;
    for (index = 0; index < sizeof (data); ++index)
        data[index] = (unsigned char)(value >> (index * 8));
    return c_variant_buffer_append (buffer, data, sizeof (data));
}

static int c_variant_buffer_append_decimal (CVariantSerializeBuffer* buffer, uint64_t value)
{
    char   digits[20];
    size_t count = 0;
    while (value != 0) {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    }
    if (count == 0)
        digits[count++] = '0';
    while (count != 0) {
        --count;
        if (c_variant_buffer_append (buffer, &digits[count], 1) != 0)
            return -1;
    }
    return 0;
}

static int c_variant_serialize_text_value (const CVariant* variant, CVariantSerializeBuffer* buffer, size_t depth)
{
    CVariantType type;
    size_t       count;
    size_t       index;

    if (depth > C_VARIANT_SERIALIZE_MAX_DEPTH) {
        errno = EOVERFLOW;
        return -1;
    }
    type = c_variant_type (variant);
    if (type == C_VARIANT_TYPE_BOOLEAN) {
        bool value;
        if (c_variant_get_boolean (variant, &value) != 0)
            return -1;
        return c_variant_buffer_append (buffer, value ? "b1" : "b0", 2);
    }
    if (type == C_VARIANT_TYPE_DOUBLE) {
        char   text[64];
        double value;
        int    length;
        if (c_variant_get_double (variant, &value) != 0)
            return -1;
        length = snprintf (text, sizeof (text), "%.17g", value);
        if (length < 0 || (size_t)length >= sizeof (text) || c_variant_buffer_append_byte (buffer, 'd') != 0 ||
            c_variant_buffer_append_decimal (buffer, (size_t)length) != 0 ||
            c_variant_buffer_append_byte (buffer, ':') != 0)
            return -1;
        return c_variant_buffer_append (buffer, text, (size_t)length);
    }
    if (type == C_VARIANT_TYPE_INT64) {
        int64_t  value;
        uint64_t magnitude;
        if (c_variant_get_int64 (variant, &value) != 0)
            return -1;
        if (c_variant_buffer_append_byte (buffer, 'i') != 0)
            return -1;
        if (value < 0) {
            if (c_variant_buffer_append_byte (buffer, '-') != 0)
                return -1;
            magnitude = (uint64_t)(-(value + 1)) + 1;
        } else {
            magnitude = (uint64_t)value;
        }
        return c_variant_buffer_append_decimal (buffer, magnitude);
    }
    if (type == C_VARIANT_TYPE_UINT64) {
        uint64_t value;
        if (c_variant_get_uint64 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'u') != 0)
            return -1;
        return c_variant_buffer_append_decimal (buffer, value);
    }
    if (type == C_VARIANT_TYPE_BYTE || type == C_VARIANT_TYPE_UINT16 || type == C_VARIANT_TYPE_UINT32) {
        uint64_t value;
        char     tag;

        if (type == C_VARIANT_TYPE_BYTE) {
            uint8_t byteValue;
            if (c_variant_get_byte (variant, &byteValue) != 0)
                return -1;
            value = byteValue;
            tag = 'y';
        } else if (type == C_VARIANT_TYPE_UINT16) {
            uint16_t uint16Value;
            if (c_variant_get_uint16 (variant, &uint16Value) != 0)
                return -1;
            value = uint16Value;
            tag = 'q';
        } else {
            uint32_t uint32Value;
            if (c_variant_get_uint32 (variant, &uint32Value) != 0)
                return -1;
            value = uint32Value;
            tag = 'k';
        }
        if (c_variant_buffer_append_byte (buffer, (unsigned char)tag) != 0)
            return -1;
        return c_variant_buffer_append_decimal (buffer, value);
    }
    if (type == C_VARIANT_TYPE_INT16 || type == C_VARIANT_TYPE_INT32 || type == C_VARIANT_TYPE_HANDLE) {
        int64_t value;
        char    tag;

        if (type == C_VARIANT_TYPE_INT16) {
            int16_t int16Value;
            if (c_variant_get_int16 (variant, &int16Value) != 0)
                return -1;
            value = int16Value;
            tag = 'n';
        } else if (type == C_VARIANT_TYPE_INT32) {
            int32_t int32Value;
            if (c_variant_get_int32 (variant, &int32Value) != 0)
                return -1;
            value = int32Value;
            tag = 'j';
        } else {
            int32_t handleValue;
            if (c_variant_get_handle (variant, &handleValue) != 0)
                return -1;
            value = handleValue;
            tag = 'h';
        }
        if (c_variant_buffer_append_byte (buffer, (unsigned char)tag) != 0)
            return -1;
        if (value < 0) {
            if (c_variant_buffer_append_byte (buffer, '-') != 0)
                return -1;
            value = -(value + 1) + 1;
        }
        return c_variant_buffer_append_decimal (buffer, (uint64_t)value);
    }
    if (type == C_VARIANT_TYPE_STRING) {
        CStringView value;
        if (c_variant_get_string (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 's') != 0 ||
            c_variant_buffer_append_decimal (buffer, value.size) != 0 ||
            c_variant_buffer_append_byte (buffer, ':') != 0)
            return -1;
        return c_variant_buffer_append (buffer, value.data, value.size);
    }
    if (type == C_VARIANT_TYPE_OBJECT_PATH || type == C_VARIANT_TYPE_SIGNATURE) {
        CStringView value;
        char        tag = type == C_VARIANT_TYPE_OBJECT_PATH ? 'o' : 'g';

        if ((type == C_VARIANT_TYPE_OBJECT_PATH ? c_variant_get_object_path (variant, &value)
                                                : c_variant_get_signature (variant, &value)) != 0 ||
            c_variant_buffer_append_byte (buffer, (unsigned char)tag) != 0 ||
            c_variant_buffer_append_decimal (buffer, value.size) != 0 ||
            c_variant_buffer_append_byte (buffer, ':') != 0)
            return -1;
        return c_variant_buffer_append (buffer, value.data, value.size);
    }
    if (type == C_VARIANT_TYPE_MAYBE) {
        CVariant* child;
        if (c_variant_buffer_append (buffer, "m", 1) != 0 || c_variant_n_children (variant, &count) != 0)
            return -1;
        if (count == 0) {
            CVariantType  childType;
            unsigned char tag;
            if (c_variant_get_maybe_child_type (variant, &childType) != 0 ||
                (tag = c_variant_type_tag (childType)) == 0 || c_variant_buffer_append (buffer, "0", 1) != 0 ||
                c_variant_buffer_append_byte (buffer, tag) != 0)
                return -1;
            return 0;
        }
        if (c_variant_buffer_append (buffer, "1{", 2) != 0 || c_variant_get_child (variant, 0, &child) != 0)
            return -1;
        if (c_variant_serialize_text_value (child, buffer, depth + 1) != 0) {
            c_variant_unref (child);
            return -1;
        }
        c_variant_unref (child);
        return c_variant_buffer_append_byte (buffer, '}');
    }
    if (type == C_VARIANT_TYPE_VARIANT) {
        CVariant* child;
        if (c_variant_buffer_append (buffer, "v{", 2) != 0 || c_variant_get_variant (variant, &child) != 0)
            return -1;
        if (c_variant_serialize_text_value (child, buffer, depth + 1) != 0) {
            c_variant_unref (child);
            return -1;
        }
        c_variant_unref (child);
        return c_variant_buffer_append_byte (buffer, '}');
    }
    if (type == C_VARIANT_TYPE_DICT_ENTRY || type == C_VARIANT_TYPE_DICTIONARY || type == C_VARIANT_TYPE_FIXED_ARRAY) {
        char tag = type == C_VARIANT_TYPE_DICT_ENTRY ? 'e' : type == C_VARIANT_TYPE_DICTIONARY ? 'z' : 'f';
        if (c_variant_n_children (variant, &count) != 0 ||
            c_variant_buffer_append_byte (buffer, (unsigned char)tag) != 0 ||
            c_variant_buffer_append_decimal (buffer, count) != 0)
            return -1;
        if (count == 0) {
            CVariantType  firstType;
            CVariantType  secondType;
            unsigned char firstTag;
            unsigned char secondTag;
            if (type == C_VARIANT_TYPE_DICTIONARY) {
                if (c_variant_get_dictionary_types (variant, &firstType, &secondType) != 0)
                    return -1;
                firstTag = c_variant_type_tag (firstType);
                secondTag = c_variant_type_tag (secondType);
                if (firstTag == 0 || secondTag == 0 || c_variant_buffer_append_byte (buffer, firstTag) != 0)
                    return -1;
                return c_variant_buffer_append_byte (buffer, secondTag);
            }
            if (type == C_VARIANT_TYPE_FIXED_ARRAY) {
                if (c_variant_get_fixed_array_element_type (variant, &firstType) != 0 ||
                    (firstTag = c_variant_type_tag (firstType)) == 0)
                    return -1;
                return c_variant_buffer_append_byte (buffer, firstTag);
            }
        }
        if (c_variant_buffer_append_byte (buffer, '{') != 0)
            return -1;
        for (index = 0; index < count; ++index) {
            CVariant* child;
            if (c_variant_get_child (variant, index, &child) != 0)
                return -1;
            if (c_variant_serialize_text_value (child, buffer, depth + 1) != 0) {
                c_variant_unref (child);
                return -1;
            }
            c_variant_unref (child);
        }
        return c_variant_buffer_append_byte (buffer, '}');
    }
    if (type != C_VARIANT_TYPE_TUPLE && type != C_VARIANT_TYPE_ARRAY)
        goto invalid;
    if (c_variant_n_children (variant, &count) != 0)
        return -1;
    if (c_variant_buffer_append_byte (buffer, type == C_VARIANT_TYPE_TUPLE ? 't' : 'a') != 0 ||
        c_variant_buffer_append_decimal (buffer, count) != 0 || c_variant_buffer_append_byte (buffer, '{') != 0)
        return -1;
    for (index = 0; index < count; ++index) {
        CVariant* child;
        if (c_variant_get_child (variant, index, &child) != 0)
            return -1;
        if (c_variant_serialize_text_value (child, buffer, depth + 1) != 0) {
            c_variant_unref (child);
            return -1;
        }
        c_variant_unref (child);
    }
    return c_variant_buffer_append_byte (buffer, '}');

invalid:
    errno = EINVAL;
    return -1;
}

static int c_variant_parse_decimal (CVariantParseState* state, uint64_t* value)
{
    uint64_t result = 0;
    size_t   start = state->offset;

    if (start == state->size || state->data[start] < '0' || state->data[start] > '9') {
        errno = EINVAL;
        return -1;
    }
    while (state->offset < state->size && state->data[state->offset] >= '0' && state->data[state->offset] <= '9') {
        uint64_t digit = (uint64_t)state->data[state->offset++] - (uint64_t)'0';
        if (result > (UINT64_MAX - digit) / 10) {
            errno = EOVERFLOW;
            return -1;
        }
        result = result * 10 + digit;
    }
    *value = result;
    return 0;
}

static int c_variant_parse_size (CVariantParseState* state, size_t* value)
{
    uint64_t parsed;
    if (c_variant_parse_decimal (state, &parsed) != 0)
        return -1;
    if (parsed > SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    *value = (size_t)parsed;
    return 0;
}

static void c_variant_parse_skip_space (CVariantParseState* state)
{
    while (state->offset < state->size && c_ascii_isspace ((char)state->data[state->offset]))
        ++state->offset;
}

static CVariant* c_variant_parse_text_value (CVariantParseState* state)
{
    unsigned char tag;
    size_t        count;
    size_t        index;

    if (state->depth++ >= C_VARIANT_SERIALIZE_MAX_DEPTH) {
        errno = EOVERFLOW;
        return NULL;
    }
    if (state->offset == state->size) {
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    tag = state->data[state->offset++];
    if (tag == 'b') {
        if (state->offset == state->size || (state->data[state->offset] != '0' && state->data[state->offset] != '1')) {
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        {
            CVariant* result = c_variant_new_boolean (state->data[state->offset++] == '1');
            --state->depth;
            return result;
        }
    }
    if (tag == 'i' || tag == 'u' || tag == 'y' || tag == 'n' || tag == 'q' || tag == 'j' || tag == 'k' || tag == 'h') {
        bool     negative = false;
        uint64_t magnitude;
        if ((tag == 'i' || tag == 'n' || tag == 'j' || tag == 'h') && state->offset < state->size &&
            state->data[state->offset] == '-') {
            negative = true;
            ++state->offset;
        }
        if (c_variant_parse_decimal (state, &magnitude) != 0) {
            --state->depth;
            return NULL;
        }
        if (tag == 'u') {
            CVariant* result = c_variant_new_uint64 (magnitude);
            --state->depth;
            return result;
        }
        if (tag == 'y' || tag == 'q' || tag == 'k') {
            CVariant* result;
            if (negative || (tag == 'y' && magnitude > UINT8_MAX) || (tag == 'q' && magnitude > UINT16_MAX) ||
                (tag == 'k' && magnitude > UINT32_MAX)) {
                errno = EOVERFLOW;
                --state->depth;
                return NULL;
            }
            result = tag == 'y'   ? c_variant_new_byte ((uint8_t)magnitude)
                     : tag == 'q' ? c_variant_new_uint16 ((uint16_t)magnitude)
                                  : c_variant_new_uint32 ((uint32_t)magnitude);
            --state->depth;
            return result;
        }
        if ((!negative && magnitude > INT64_MAX) || (negative && magnitude > (uint64_t)INT64_MAX + 1)) {
            errno = EOVERFLOW;
            --state->depth;
            return NULL;
        }
        {
            int64_t   value = negative ? -(int64_t)(magnitude - 1) - 1 : (int64_t)magnitude;
            CVariant* result;
            if (tag == 'n' && (value < INT16_MIN || value > INT16_MAX)) {
                errno = EOVERFLOW;
                --state->depth;
                return NULL;
            }
            if ((tag == 'j' || tag == 'h') && (value < INT32_MIN || value > INT32_MAX)) {
                errno = EOVERFLOW;
                --state->depth;
                return NULL;
            }
            result = tag == 'n'   ? c_variant_new_int16 ((int16_t)value)
                     : tag == 'j' ? c_variant_new_int32 ((int32_t)value)
                     : tag == 'h' ? c_variant_new_handle ((int32_t)value)
                                  : c_variant_new_int64 (value);
            --state->depth;
            return result;
        }
    }
    if (tag == 'd') {
        CStringView text;
        double      value;
        size_t      length;
        size_t      consumed;
        if (c_variant_parse_size (state, &length) != 0 || state->offset == state->size ||
            state->data[state->offset] != ':' || length > state->size - state->offset - 1) {
            --state->depth;
            errno = EINVAL;
            return NULL;
        }
        ++state->offset;
        text.data = (const char*)state->data + state->offset;
        text.size = length;
        if (c_ascii_to_double (text, &value, &consumed) != 0 || consumed != length) {
            --state->depth;
            errno = EINVAL;
            return NULL;
        }
        state->offset += length;
        {
            CVariant* result = c_variant_new_double (value);
            --state->depth;
            return result;
        }
    }
    if (tag == 's' || tag == 'o' || tag == 'g') {
        CVariant*   result;
        CStringView value;
        size_t      length;
        if (c_variant_parse_size (state, &length) != 0 || state->offset == state->size ||
            state->data[state->offset] != ':') {
            --state->depth;
            errno = EINVAL;
            return NULL;
        }
        ++state->offset;
        if (length > state->size - state->offset) {
            --state->depth;
            errno = EINVAL;
            return NULL;
        }
        value.data = (const char*)state->data + state->offset;
        value.size = length;
        state->offset += length;
        result = tag == 's'   ? c_variant_new_string (value)
                 : tag == 'o' ? c_variant_new_object_path (value)
                              : c_variant_new_signature (value);
        --state->depth;
        return result;
    }
    if (tag == 'm' || tag == 'v') {
        CVariant* child;
        CVariant* result;
        if (state->offset == state->size) {
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        if (tag == 'm' && state->data[state->offset++] == '0') {
            CVariantType childType;
            if (state->offset == state->size ||
                (childType = c_variant_type_from_tag (state->data[state->offset++])) == C_VARIANT_TYPE_INVALID) {
                errno = EINVAL;
                --state->depth;
                return NULL;
            }
            result = c_variant_new_maybe_empty (childType);
            --state->depth;
            return result;
        }
        if (tag == 'm') {
            if (state->data[state->offset - 1] != '1' || state->offset == state->size ||
                state->data[state->offset++] != '{') {
                errno = EINVAL;
                --state->depth;
                return NULL;
            }
        } else if (state->data[state->offset++] != '{') {
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        child = c_variant_parse_text_value (state);
        if (child == NULL || state->offset == state->size || state->data[state->offset++] != '}') {
            if (child != NULL)
                c_variant_unref (child);
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        result = tag == 'm' ? c_variant_new_maybe (child) : c_variant_new_variant (child);
        c_variant_unref (child);
        --state->depth;
        return result;
    }
    if (tag == 'e' || tag == 'z' || tag == 'f') {
        CVariant** children;
        CVariant*  result;
        if (c_variant_parse_size (state, &count) != 0)
            goto collection_error;
        if (count > C_VARIANT_SERIALIZE_MAX_CHILDREN)
            goto collection_error;
        if (count == 0 && tag != 'e') {
            CVariantType firstType;
            CVariantType secondType = C_VARIANT_TYPE_INVALID;
            if (state->offset == state->size ||
                (firstType = c_variant_type_from_tag (state->data[state->offset++])) == C_VARIANT_TYPE_INVALID)
                goto collection_error;
            if (tag == 'z') {
                if (state->offset == state->size ||
                    (secondType = c_variant_type_from_tag (state->data[state->offset++])) == C_VARIANT_TYPE_INVALID)
                    goto collection_error;
                result = c_variant_new_empty_dictionary (firstType, secondType);
            } else {
                result = c_variant_new_fixed_array (NULL, 0, firstType);
            }
            --state->depth;
            return result;
        }
        if (state->offset == state->size || state->data[state->offset++] != '{' || (tag == 'e' && count != 2) ||
            count > state->size - state->offset)
            goto collection_error;
        children = count == 0 ? NULL : (CVariant**)c_calloc_array (count, sizeof (*children));
        if (count != 0 && children == NULL)
            goto collection_error;
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_parse_text_value (state);
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                c_free (children);
                goto collection_error;
            }
        }
        if (state->offset == state->size || state->data[state->offset++] != '}') {
            for (index = 0; index < count; ++index)
                c_variant_unref (children[index]);
            c_free (children);
            goto collection_error;
        }
        result = tag == 'e'   ? c_variant_new_dict_entry (children[0], children[1])
                 : tag == 'z' ? c_variant_new_dictionary (children, count)
                              : c_variant_new_fixed_array (children, count, c_variant_type (children[0]));
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        c_free (children);
        --state->depth;
        return result;

    collection_error:
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    if (tag != 't' && tag != 'a') {
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    if (c_variant_parse_size (state, &count) != 0 || state->offset == state->size ||
        state->data[state->offset] != '{') {
        --state->depth;
        errno = EINVAL;
        return NULL;
    }
    if (count > C_VARIANT_SERIALIZE_MAX_CHILDREN) {
        --state->depth;
        errno = EOVERFLOW;
        return NULL;
    }
    ++state->offset;
    if (count > state->size - state->offset) {
        --state->depth;
        errno = EINVAL;
        return NULL;
    }
    {
        CVariant** children = count == 0 ? NULL : (CVariant**)c_calloc_array (count, sizeof (*children));
        CVariant*  result;
        if (count != 0 && children == NULL) {
            --state->depth;
            return NULL;
        }
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_parse_text_value (state);
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                c_free ((void*)children);
                --state->depth;
                return NULL;
            }
        }
        if (state->offset == state->size || state->data[state->offset] != '}') {
            for (index = 0; index < count; ++index)
                c_variant_unref (children[index]);
            c_free ((void*)children);
            --state->depth;
            errno = EINVAL;
            return NULL;
        }
        ++state->offset;
        result = tag == 't' ? c_variant_new_tuple (children, count) : c_variant_new_array (children, count);
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        c_free ((void*)children);
        --state->depth;
        return result;
    }
}

static int c_variant_serialize_binary_value (const CVariant* variant, CVariantSerializeBuffer* buffer, size_t depth)
{
    CVariantType  type = c_variant_type (variant);
    size_t        count;
    size_t        index;
    unsigned char tag;

    if (depth > C_VARIANT_SERIALIZE_MAX_DEPTH) {
        errno = EOVERFLOW;
        return -1;
    }
    switch (type) {
    case C_VARIANT_TYPE_BOOLEAN: {
        bool value;
        if (c_variant_get_boolean (variant, &value) != 0)
            return -1;
        tag = value ? '1' : '0';
        return c_variant_buffer_append (buffer, "B", 1) != 0 || c_variant_buffer_append_byte (buffer, tag) != 0 ? -1
                                                                                                                : 0;
    }
    case C_VARIANT_TYPE_DOUBLE: {
        double   doubleValue;
        uint64_t bits;
        if (c_variant_get_double (variant, &doubleValue) != 0)
            return -1;
        memcpy (&bits, &doubleValue, sizeof (bits));
        return c_variant_buffer_append_byte (buffer, 'D') != 0 || c_variant_buffer_append_u64 (buffer, bits) != 0 ? -1
                                                                                                                  : 0;
    }
    case C_VARIANT_TYPE_INT64: {
        int64_t value;
        if (c_variant_get_int64 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'I') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, (uint64_t)value);
    }
    case C_VARIANT_TYPE_UINT64: {
        uint64_t value;
        if (c_variant_get_uint64 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'U') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, value);
    }
    case C_VARIANT_TYPE_BYTE: {
        uint8_t value;
        if (c_variant_get_byte (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'Y') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, value);
    }
    case C_VARIANT_TYPE_INT16: {
        int16_t value;
        if (c_variant_get_int16 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'N') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, (uint64_t)(int64_t)value);
    }
    case C_VARIANT_TYPE_UINT16: {
        uint16_t value;
        if (c_variant_get_uint16 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'Q') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, value);
    }
    case C_VARIANT_TYPE_INT32: {
        int32_t value;
        if (c_variant_get_int32 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'J') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, (uint64_t)(int64_t)value);
    }
    case C_VARIANT_TYPE_UINT32: {
        uint32_t value;
        if (c_variant_get_uint32 (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'K') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, value);
    }
    case C_VARIANT_TYPE_HANDLE: {
        int32_t value;
        if (c_variant_get_handle (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'H') != 0)
            return -1;
        return c_variant_buffer_append_u64 (buffer, (uint64_t)(int64_t)value);
    }
    case C_VARIANT_TYPE_STRING: {
        CStringView value;
        if (c_variant_get_string (variant, &value) != 0 || c_variant_buffer_append_byte (buffer, 'S') != 0 ||
            c_variant_buffer_append_u64 (buffer, value.size) != 0)
            return -1;
        return c_variant_buffer_append (buffer, value.data, value.size);
    }
    case C_VARIANT_TYPE_OBJECT_PATH:
    case C_VARIANT_TYPE_SIGNATURE: {
        CStringView value;
        if ((type == C_VARIANT_TYPE_OBJECT_PATH ? c_variant_get_object_path (variant, &value)
                                                : c_variant_get_signature (variant, &value)) != 0 ||
            c_variant_buffer_append_byte (buffer, type == C_VARIANT_TYPE_OBJECT_PATH ? 'O' : 'G') != 0 ||
            c_variant_buffer_append_u64 (buffer, value.size) != 0)
            return -1;
        return c_variant_buffer_append (buffer, value.data, value.size);
    }
    case C_VARIANT_TYPE_MAYBE: {
        CVariant* child;
        if (c_variant_buffer_append (buffer, "M", 1) != 0 || c_variant_n_children (variant, &count) != 0)
            return -1;
        if (count == 0) {
            CVariantType  childType;
            unsigned char typeTag;
            if (c_variant_get_maybe_child_type (variant, &childType) != 0 ||
                (typeTag = c_variant_type_tag (childType)) == 0 || c_variant_buffer_append_byte (buffer, '0') != 0 ||
                c_variant_buffer_append_byte (buffer, typeTag) != 0)
                return -1;
            return 0;
        }
        if (c_variant_buffer_append_byte (buffer, '1') != 0 || c_variant_get_child (variant, 0, &child) != 0)
            return -1;
        if (c_variant_serialize_binary_value (child, buffer, depth + 1) != 0) {
            c_variant_unref (child);
            return -1;
        }
        c_variant_unref (child);
        return 0;
    }
    case C_VARIANT_TYPE_VARIANT: {
        CVariant* child;
        if (c_variant_buffer_append_byte (buffer, 'V') != 0 || c_variant_get_variant (variant, &child) != 0)
            return -1;
        if (c_variant_serialize_binary_value (child, buffer, depth + 1) != 0) {
            c_variant_unref (child);
            return -1;
        }
        c_variant_unref (child);
        return 0;
    }
    case C_VARIANT_TYPE_DICT_ENTRY:
    case C_VARIANT_TYPE_DICTIONARY:
    case C_VARIANT_TYPE_FIXED_ARRAY: {
        CVariantType  firstType;
        CVariantType  secondType;
        unsigned char firstTag;
        unsigned char secondTag;
        unsigned char containerTag = type == C_VARIANT_TYPE_DICT_ENTRY   ? 'E'
                                     : type == C_VARIANT_TYPE_DICTIONARY ? 'Z'
                                                                         : 'F';
        if (c_variant_n_children (variant, &count) != 0 || c_variant_buffer_append_byte (buffer, containerTag) != 0 ||
            c_variant_buffer_append_u64 (buffer, count) != 0)
            return -1;
        if (count == 0) {
            if (type == C_VARIANT_TYPE_DICTIONARY) {
                if (c_variant_get_dictionary_types (variant, &firstType, &secondType) != 0)
                    return -1;
                firstTag = c_variant_type_tag (firstType);
                secondTag = c_variant_type_tag (secondType);
                if (firstTag == 0 || secondTag == 0 || c_variant_buffer_append_byte (buffer, firstTag) != 0)
                    return -1;
                return c_variant_buffer_append_byte (buffer, secondTag);
            }
            if (type == C_VARIANT_TYPE_FIXED_ARRAY) {
                if (c_variant_get_fixed_array_element_type (variant, &firstType) != 0 ||
                    (firstTag = c_variant_type_tag (firstType)) == 0)
                    return -1;
                return c_variant_buffer_append_byte (buffer, firstTag);
            }
        }
        for (index = 0; index < count; ++index) {
            CVariant* child;
            if (c_variant_get_child (variant, index, &child) != 0)
                return -1;
            if (c_variant_serialize_binary_value (child, buffer, depth + 1) != 0) {
                c_variant_unref (child);
                return -1;
            }
            c_variant_unref (child);
        }
        return 0;
    }
    case C_VARIANT_TYPE_TUPLE:
    case C_VARIANT_TYPE_ARRAY:
        if (c_variant_n_children (variant, &count) != 0 ||
            c_variant_buffer_append_byte (buffer, type == C_VARIANT_TYPE_TUPLE ? 'T' : 'A') != 0 ||
            c_variant_buffer_append_u64 (buffer, count) != 0)
            return -1;
        for (index = 0; index < count; ++index) {
            CVariant* child;
            if (c_variant_get_child (variant, index, &child) != 0)
                return -1;
            if (c_variant_serialize_binary_value (child, buffer, depth + 1) != 0) {
                c_variant_unref (child);
                return -1;
            }
            c_variant_unref (child);
        }
        return 0;
    default:
        errno = EINVAL;
        return -1;
    }
}

static int c_variant_parse_binary_byte (CVariantParseState* state, unsigned char* value)
{
    if (state->offset == state->size) {
        errno = EINVAL;
        return -1;
    }
    *value = state->data[state->offset++];
    return 0;
}

static int c_variant_parse_binary_u64 (CVariantParseState* state, uint64_t* value)
{
    uint64_t result = 0;
    size_t   index;
    if (state->size - state->offset < 8) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < 8; ++index)
        result |= (uint64_t)state->data[state->offset++] << (index * 8);
    *value = result;
    return 0;
}

static CVariant* c_variant_parse_binary_value (CVariantParseState* state)
{
    unsigned char tag;
    uint64_t      value;
    size_t        count;
    size_t        index;

    if (state->depth++ >= C_VARIANT_SERIALIZE_MAX_DEPTH) {
        errno = EOVERFLOW;
        return NULL;
    }
    if (c_variant_parse_binary_byte (state, &tag) != 0) {
        --state->depth;
        return NULL;
    }
    if (tag == 'B') {
        if (c_variant_parse_binary_byte (state, &tag) != 0 || (tag != '0' && tag != '1')) {
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        {
            CVariant* result = c_variant_new_boolean (tag == '1');
            --state->depth;
            return result;
        }
    }
    if (tag == 'I' || tag == 'U' || tag == 'Y' || tag == 'N' || tag == 'Q' || tag == 'J' || tag == 'K' || tag == 'H') {
        CVariant* result;
        if (c_variant_parse_binary_u64 (state, &value) != 0) {
            --state->depth;
            return NULL;
        }
        if (tag == 'I')
            result = c_variant_new_int64 ((int64_t)value);
        else if (tag == 'Y')
            result = value > UINT8_MAX ? NULL : c_variant_new_byte ((uint8_t)value);
        else if (tag == 'N')
            result =
                (int64_t)value < INT16_MIN || (int64_t)value > INT16_MAX ? NULL : c_variant_new_int16 ((int16_t)value);
        else if (tag == 'Q')
            result = value > UINT16_MAX ? NULL : c_variant_new_uint16 ((uint16_t)value);
        else if (tag == 'J')
            result =
                (int64_t)value < INT32_MIN || (int64_t)value > INT32_MAX ? NULL : c_variant_new_int32 ((int32_t)value);
        else if (tag == 'K')
            result = value > UINT32_MAX ? NULL : c_variant_new_uint32 ((uint32_t)value);
        else if (tag == 'H')
            result =
                (int64_t)value < INT32_MIN || (int64_t)value > INT32_MAX ? NULL : c_variant_new_handle ((int32_t)value);
        else
            result = c_variant_new_uint64 (value);
        if (result == NULL)
            errno = EOVERFLOW;
        --state->depth;
        return result;
    }
    if (tag == 'D') {
        CVariant* result;
        double    doubleValue;
        if (c_variant_parse_binary_u64 (state, &value) != 0) {
            --state->depth;
            return NULL;
        }
        memcpy (&doubleValue, &value, sizeof (doubleValue));
        result = c_variant_new_double (doubleValue);
        --state->depth;
        return result;
    }
    if (tag == 'S' || tag == 'O' || tag == 'G') {
        CStringView text;
        CVariant*   result;
        if (c_variant_parse_binary_u64 (state, &value) != 0 || value > SIZE_MAX ||
            value > state->size - state->offset) {
            errno = EINVAL;
            --state->depth;
            return NULL;
        }
        text.data = (const char*)state->data + state->offset;
        text.size = (size_t)value;
        state->offset += text.size;
        result = tag == 'S'   ? c_variant_new_string (text)
                 : tag == 'O' ? c_variant_new_object_path (text)
                              : c_variant_new_signature (text);
        --state->depth;
        return result;
    }
    if (tag == 'M' || tag == 'V') {
        CVariant* child;
        CVariant* result;
        if (tag == 'M') {
            if (c_variant_parse_binary_byte (state, &tag) != 0)
                goto binary_wrapper_error;
            if (tag == '0') {
                CVariantType childType;
                if (c_variant_parse_binary_byte (state, &tag) != 0 ||
                    (childType = c_variant_type_from_tag (tag)) == C_VARIANT_TYPE_INVALID)
                    goto binary_wrapper_error;
                result = c_variant_new_maybe_empty (childType);
                --state->depth;
                return result;
            }
            if (tag != '1')
                goto binary_wrapper_error;
        }
        child = c_variant_parse_binary_value (state);
        if (child == NULL)
            goto binary_wrapper_error;
        result = tag == '1' ? c_variant_new_maybe (child) : c_variant_new_variant (child);
        c_variant_unref (child);
        --state->depth;
        return result;

    binary_wrapper_error:
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    if (tag == 'E' || tag == 'Z' || tag == 'F') {
        CVariant**    children;
        CVariant*     result;
        unsigned char containerTag = tag;
        if (c_variant_parse_binary_u64 (state, &value) != 0 || value > SIZE_MAX)
            goto binary_collection_error;
        count = (size_t)value;
        if (count > C_VARIANT_SERIALIZE_MAX_CHILDREN)
            goto binary_collection_error;
        if (count == 0 && containerTag != 'E') {
            CVariantType firstType;
            CVariantType secondType = C_VARIANT_TYPE_INVALID;
            if (c_variant_parse_binary_byte (state, &tag) != 0 ||
                (firstType = c_variant_type_from_tag (tag)) == C_VARIANT_TYPE_INVALID)
                goto binary_collection_error;
            if (containerTag == 'Z') {
                if (c_variant_parse_binary_byte (state, &tag) != 0 ||
                    (secondType = c_variant_type_from_tag (tag)) == C_VARIANT_TYPE_INVALID)
                    goto binary_collection_error;
                result = c_variant_new_empty_dictionary (firstType, secondType);
            } else {
                result = c_variant_new_fixed_array (NULL, 0, firstType);
            }
            --state->depth;
            return result;
        }
        if (containerTag == 'E' && count != 2)
            goto binary_collection_error;
        children = count == 0 ? NULL : (CVariant**)c_calloc_array (count, sizeof (*children));
        if (count != 0 && children == NULL)
            goto binary_collection_error;
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_parse_binary_value (state);
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                c_free (children);
                goto binary_collection_error;
            }
        }
        result = containerTag == 'E'   ? c_variant_new_dict_entry (children[0], children[1])
                 : containerTag == 'Z' ? c_variant_new_dictionary (children, count)
                                       : c_variant_new_fixed_array (children, count, c_variant_type (children[0]));
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        c_free (children);
        --state->depth;
        return result;

    binary_collection_error:
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    if ((tag != 'T' && tag != 'A') || c_variant_parse_binary_u64 (state, &value) != 0 || value > SIZE_MAX ||
        value > state->size - state->offset) {
        errno = EINVAL;
        --state->depth;
        return NULL;
    }
    count = (size_t)value;
    if (count > C_VARIANT_SERIALIZE_MAX_CHILDREN) {
        --state->depth;
        errno = EOVERFLOW;
        return NULL;
    }
    {
        CVariant** children = count == 0 ? NULL : (CVariant**)c_calloc_array (count, sizeof (*children));
        CVariant*  result;
        if (count != 0 && children == NULL) {
            --state->depth;
            return NULL;
        }
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_parse_binary_value (state);
            if (children[index] == NULL) {
                while (index != 0)
                    c_variant_unref (children[--index]);
                c_free ((void*)children);
                --state->depth;
                return NULL;
            }
        }
        result = tag == 'T' ? c_variant_new_tuple (children, count) : c_variant_new_array (children, count);
        for (index = 0; index < count; ++index)
            c_variant_unref (children[index]);
        c_free ((void*)children);
        --state->depth;
        return result;
    }
}

static CVariant* c_variant_parse (CStringView data, bool binary, size_t* errorOffset)
{
    CVariantParseState state;
    CVariant*          result;

    if (data.data == NULL && data.size != 0) {
        errno = EINVAL;
        if (errorOffset != NULL)
            *errorOffset = 0;
        return NULL;
    }
    if (data.size > C_VARIANT_SERIALIZE_MAX_BYTES) {
        errno = EOVERFLOW;
        if (errorOffset != NULL)
            *errorOffset = 0;
        return NULL;
    }
    state.data = (const unsigned char*)data.data;
    state.size = data.size;
    state.offset = 0;
    state.depth = 0;
    if (binary) {
        if (state.size < 4 || memcmp (state.data, "CVB1", 4) != 0) {
            errno = EINVAL;
            if (errorOffset != NULL)
                *errorOffset = 0;
            return NULL;
        }
        state.offset = 4;
    }
    if (!binary)
        c_variant_parse_skip_space (&state);
    result = binary ? c_variant_parse_binary_value (&state) : c_variant_parse_text_value (&state);
    if (result != NULL && !binary)
        c_variant_parse_skip_space (&state);
    if (result != NULL && state.offset != state.size) {
        c_variant_unref (result);
        result = NULL;
        errno = EINVAL;
    }
    if (result == NULL && errorOffset != NULL)
        *errorOffset = state.offset;
    return result;
}

static int c_variant_to_buffer (const CVariant* variant, bool binary, unsigned char** data, size_t* size)
{
    CVariantSerializeBuffer buffer = {NULL, 0, 0};
    int                     result;

    if (variant == NULL || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (binary && c_variant_buffer_append (&buffer, "CVB1", 4) != 0)
        result = -1;
    else if (binary)
        result = c_variant_serialize_binary_value (variant, &buffer, 0);
    else
        result = c_variant_serialize_text_value (variant, &buffer, 0);
    if (result != 0) {
        c_free (buffer.data);
        return -1;
    }
    if (!binary && c_variant_buffer_append_byte (&buffer, 0) != 0) {
        c_free (buffer.data);
        return -1;
    }
    *data = buffer.data;
    *size = binary ? buffer.size : buffer.size - 1;
    return 0;
}

int c_variant_to_text (const CVariant* variant, char** data, size_t* size)
{
    return c_variant_to_buffer (variant, false, (unsigned char**)data, size);
}

int c_variant_print (const CVariant* variant, char** data, size_t* size)
{
    return c_variant_to_text (variant, data, size);
}

CString* c_variant_print_string (const CVariant* variant, CString* string)
{
    char*    data;
    size_t   size;
    CString* result;

    if (c_variant_print (variant, &data, &size) != 0)
        return NULL;
    if (string == NULL) {
        result = c_string_new_length (data, size);
        c_free (data);
        return result;
    }
    if (c_string_append_length (string, data, size) != 0) {
        c_free (data);
        return NULL;
    }
    c_free (data);
    return string;
}

CVariant* c_variant_new_parsed_va (const char* format, va_list* arguments)
{
    va_list   copy;
    int       length;
    char*     text;
    CVariant* result;
    size_t    errorOffset;

    if (format == NULL || arguments == NULL) {
        errno = EINVAL;
        return NULL;
    }
    va_copy (copy, *arguments);
    length = vsnprintf (NULL, 0, format, copy);
    va_end (copy);
    if (length < 0) {
        errno = EINVAL;
        return NULL;
    }
    text = (char*)c_malloc ((size_t)length + 1u);
    if (text == NULL) {
        return NULL;
    }
    va_copy (copy, *arguments);
    if (vsnprintf (text, (size_t)length + 1u, format, copy) != length) {
        va_end (copy);
        c_free (text);
        errno = EINVAL;
        return NULL;
    }
    va_end (copy);
    result = c_variant_parse_text (c_string_view_from_data (text, (size_t)length), &errorOffset);
    c_free (text);
    return result;
}

CVariant* c_variant_new_parsed (const char* format, ...)
{
    va_list   arguments;
    CVariant* result;

    va_start (arguments, format);
    result = c_variant_new_parsed_va (format, &arguments);
    va_end (arguments);
    return result;
}

CVariant* c_variant_from_text (CStringView data, size_t* errorOffset)
{
    return c_variant_parse (data, false, errorOffset);
}

CVariant* c_variant_parse_text (CStringView data, size_t* errorOffset)
{
    return c_variant_from_text (data, errorOffset);
}

CVariant* c_variant_parse_text_typed (CVariantType expectedType, CStringView data, size_t* errorOffset)
{
    CVariant* result;

    result = c_variant_from_text (data, errorOffset);
    if (result == NULL)
        return NULL;
    if (expectedType != C_VARIANT_TYPE_INVALID && c_variant_type (result) != expectedType) {
        c_variant_unref (result);
        errno = EINVAL;
        if (errorOffset != NULL)
            *errorOffset = 0;
        return NULL;
    }
    return result;
}

int c_variant_to_binary (const CVariant* variant, unsigned char** data, size_t* size)
{
    return c_variant_to_buffer (variant, true, data, size);
}

CVariant* c_variant_from_binary (CStringView data, size_t* errorOffset)
{
    return c_variant_parse (data, true, errorOffset);
}

CVariant* c_variant_new_from_data (CStringView data, size_t* errorOffset)
{
    return c_variant_from_binary (data, errorOffset);
}

int c_variant_dup_data (const CVariant* variant, unsigned char** data, size_t* size)
{
    return c_variant_to_binary (variant, data, size);
}

int c_variant_get_size (const CVariant* variant, size_t* size)
{
    unsigned char* data;
    size_t         dataSize;
    if (variant == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_variant_to_binary (variant, &data, &dataSize) != 0)
        return -1;
    c_free (data);
    *size = dataSize;
    return 0;
}
