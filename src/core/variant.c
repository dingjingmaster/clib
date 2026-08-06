#include "variant.h"

#include "memory.h"
#include "utf8.h"
#include "variant-serialize.h"
#include "variant-type.h"

#include <clib/string-util.h>
#include <clib/string.h>

#include <errno.h>
#include <stdarg.h>
#include <string.h>

struct _CVariant
{
    uint32_t       references;
    CVariantType   type;
    char*          declaredArrayElementSignature;
    unsigned char* dataCache;
    size_t         dataCacheSize;
    unsigned char* byteStringCache;
    size_t         byteStringCacheSize;
    union
    {
        bool     booleanValue;
        uint8_t  byteValue;
        int16_t  int16Value;
        uint16_t uint16Value;
        int32_t  int32Value;
        uint32_t uint32Value;
        int32_t  handleValue;
        double   doubleValue;
        int64_t  int64Value;
        uint64_t uint64Value;
        char*    stringValue;
        struct
        {
            CVariant**   children;
            size_t       count;
            CVariantType elementType;
            CVariantType keyType;
            CVariantType valueType;
        } tuple;
        struct
        {
            CVariant*    child;
            CVariantType childType;
        } wrapper;
    } value;
};

static CVariant* c_variant_alloc (CVariantType type)
{
    CVariant* variant = c_malloc (sizeof (*variant));
    if (variant == NULL)
        return NULL;
    variant->references = 1;
    variant->type = type;
    variant->declaredArrayElementSignature = NULL;
    variant->dataCache = NULL;
    variant->dataCacheSize = 0;
    variant->byteStringCache = NULL;
    variant->byteStringCacheSize = 0;
    memset (&variant->value, 0, sizeof (variant->value));
    return variant;
}

static uint16_t c_variant_byteswap_u16 (uint16_t value)
{
    return (uint16_t)((value >> 8) | (value << 8));
}

static uint32_t c_variant_byteswap_u32 (uint32_t value)
{
    return ((value & UINT32_C (0x000000ff)) << 24) | ((value & UINT32_C (0x0000ff00)) << 8) |
           ((value & UINT32_C (0x00ff0000)) >> 8) | ((value & UINT32_C (0xff000000)) >> 24);
}

static uint64_t c_variant_byteswap_u64 (uint64_t value)
{
    return ((value & UINT64_C (0x00000000000000ff)) << 56) | ((value & UINT64_C (0x000000000000ff00)) << 40) |
           ((value & UINT64_C (0x0000000000ff0000)) << 24) | ((value & UINT64_C (0x00000000ff000000)) << 8) |
           ((value & UINT64_C (0x000000ff00000000)) >> 8) | ((value & UINT64_C (0x0000ff0000000000)) >> 24) |
           ((value & UINT64_C (0x00ff000000000000)) >> 40) | ((value & UINT64_C (0xff00000000000000)) >> 56);
}

static CVariant* c_variant_new_array_with_signature (CVariant* const* children, size_t count,
                                                     const char* elementSignature, size_t elementSignatureSize)
{
    CVariant* variant = c_variant_new_array (children, count);

    if (variant == NULL)
        return NULL;
    if (count == 0 && elementSignature != NULL) {
        variant->declaredArrayElementSignature = c_strndup (elementSignature, elementSignatureSize);
        if (variant->declaredArrayElementSignature == NULL) {
            c_variant_unref (variant);
            return NULL;
        }
    }
    return variant;
}

CVariant* c_variant_new_boolean (bool value)
{
    CVariant* variant = c_variant_alloc (C_VARIANT_TYPE_BOOLEAN);
    if (variant != NULL)
        variant->value.booleanValue = value;
    return variant;
}

CVariant* c_variant_new_double (double value)
{
    CVariant* variant = c_variant_alloc (C_VARIANT_TYPE_DOUBLE);
    if (variant != NULL)
        variant->value.doubleValue = value;
    return variant;
}

CVariant* c_variant_new_int64 (int64_t value)
{
    CVariant* variant = c_variant_alloc (C_VARIANT_TYPE_INT64);
    if (variant != NULL)
        variant->value.int64Value = value;
    return variant;
}

CVariant* c_variant_new_uint64 (uint64_t value)
{
    CVariant* variant = c_variant_alloc (C_VARIANT_TYPE_UINT64);
    if (variant != NULL)
        variant->value.uint64Value = value;
    return variant;
}

#define C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR(name, type, member, variantType)                                           \
    CVariant* c_variant_new_##name (type value)                                                                        \
    {                                                                                                                  \
        CVariant* variant = c_variant_alloc (variantType);                                                             \
        if (variant != NULL)                                                                                           \
            variant->value.member = value;                                                                             \
        return variant;                                                                                                \
    }

C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (byte, uint8_t, byteValue, C_VARIANT_TYPE_BYTE)
C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (int16, int16_t, int16Value, C_VARIANT_TYPE_INT16)
C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (uint16, uint16_t, uint16Value, C_VARIANT_TYPE_UINT16)
C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (int32, int32_t, int32Value, C_VARIANT_TYPE_INT32)
C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (uint32, uint32_t, uint32Value, C_VARIANT_TYPE_UINT32)
C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR (handle, int32_t, handleValue, C_VARIANT_TYPE_HANDLE)

#undef C_VARIANT_DEFINE_SCALAR_CONSTRUCTOR

static bool c_variant_object_path_valid (CStringView value)
{
    size_t index;

    if (value.data == NULL || value.size == 0 || value.data[0] != '/')
        return false;
    if (value.size == 1)
        return true;
    for (index = 1; index < value.size; ++index) {
        unsigned char character = (unsigned char)value.data[index];

        if (character == '/') {
            if (index + 1 == value.size || value.data[index + 1] == '/')
                return false;
            continue;
        }
        if (!((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
              (character >= '0' && character <= '9') || character == '_'))
            return false;
    }
    return true;
}

static bool c_variant_signature_type (const char* signature, size_t size, size_t* offset, size_t depth)
{
    char value;

    if (depth > 64 || *offset >= size)
        return false;
    value = signature[(*offset)++];
    if (value == 'b' || value == 'y' || value == 'n' || value == 'q' || value == 'i' || value == 'u' || value == 'x' ||
        value == 't' || value == 'h' || value == 'd' || value == 's' || value == 'o' || value == 'g' || value == 'v')
        return true;
    if (value == 'a' || value == 'm')
        return c_variant_signature_type (signature, size, offset, depth + 1);
    if (value == '(') {
        while (*offset < size && signature[*offset] != ')') {
            if (!c_variant_signature_type (signature, size, offset, depth + 1))
                return false;
        }
        if (*offset >= size)
            return false;
        ++*offset;
        return true;
    }
    if (value == '{') {
        if (!c_variant_signature_type (signature, size, offset, depth + 1) ||
            !c_variant_signature_type (signature, size, offset, depth + 1) || *offset >= size ||
            signature[*offset] != '}')
            return false;
        ++*offset;
        return true;
    }
    return false;
}

static bool c_variant_signature_valid (CStringView value)
{
    size_t offset = 0;

    if (value.data == NULL || value.size == 0 || !c_variant_signature_type (value.data, value.size, &offset, 0))
        return false;
    while (offset < value.size) {
        if (!c_variant_signature_type (value.data, value.size, &offset, 0))
            return false;
    }
    return true;
}

static CVariant* c_variant_new_validated_string (CStringView value, CVariantType type, bool valid)
{
    CVariant* variant;

    if (!valid) {
        errno = EINVAL;
        return NULL;
    }
    variant = c_variant_alloc (type);
    if (variant == NULL)
        return NULL;
    variant->value.stringValue = c_malloc (value.size + 1);
    if (variant->value.stringValue == NULL) {
        c_free (variant);
        return NULL;
    }
    memcpy (variant->value.stringValue, value.data, value.size);
    variant->value.stringValue[value.size] = '\0';
    return variant;
}

CVariant* c_variant_new_object_path (CStringView value)
{
    return c_variant_new_validated_string (value, C_VARIANT_TYPE_OBJECT_PATH, c_variant_object_path_valid (value));
}

CVariant* c_variant_new_signature (CStringView value)
{
    return c_variant_new_validated_string (value, C_VARIANT_TYPE_SIGNATURE, c_variant_signature_valid (value));
}

static CVariant* c_variant_new_fixed_scalar_array (const CVariant* const* children, size_t count, CVariantType type)
{
    CVariant* result;
    size_t    index;

    result = c_variant_new_fixed_array ((CVariant* const*)children, count, type);
    if (result == NULL)
        return NULL;
    for (index = 0; index < count; ++index)
        c_variant_unref ((CVariant*)children[index]);
    return result;
}

CVariant* c_variant_new_bytestring (CStringView value)
{
    CVariant** children = NULL;
    CVariant*  result;
    size_t     index;

    if (value.data == NULL && value.size != 0) {
        errno = EINVAL;
        return NULL;
    }
    children = c_calloc_array (value.size, sizeof (*children));
    if (value.size != 0 && children == NULL)
        return NULL;
    for (index = 0; index < value.size; ++index) {
        children[index] = c_variant_new_byte ((uint8_t)(unsigned char)value.data[index]);
        if (children[index] == NULL) {
            while (index != 0)
                c_variant_unref (children[--index]);
            c_free (children);
            return NULL;
        }
    }
    result = c_variant_new_fixed_scalar_array ((const CVariant* const*)children, value.size, C_VARIANT_TYPE_BYTE);
    c_free (children);
    return result;
}

static CVariant* c_variant_new_string_like_array (const char* const* values, size_t count, CVariantType type)
{
    CVariant** children;
    CVariant*  result;
    size_t     index;

    if (count != 0 && values == NULL) {
        errno = EINVAL;
        return NULL;
    }
    children = c_calloc_array (count, sizeof (*children));
    if (count != 0 && children == NULL)
        return NULL;
    for (index = 0; index < count; ++index) {
        CStringView value = c_string_view_from_cstr (values[index]);

        if (type == C_VARIANT_TYPE_STRING)
            children[index] = c_variant_new_string (value);
        else if (type == C_VARIANT_TYPE_OBJECT_PATH)
            children[index] = c_variant_new_object_path (value);
        else
            children[index] = c_variant_new_signature (value);
        if (children[index] == NULL) {
            while (index != 0)
                c_variant_unref (children[--index]);
            c_free (children);
            return NULL;
        }
    }
    result = c_variant_new_fixed_scalar_array ((const CVariant* const*)children, count, type);
    c_free (children);
    return result;
}

CVariant* c_variant_new_string_array (const char* const* values, size_t count)
{
    return c_variant_new_string_like_array (values, count, C_VARIANT_TYPE_STRING);
}

CVariant* c_variant_new_object_path_array (const char* const* values, size_t count)
{
    return c_variant_new_string_like_array (values, count, C_VARIANT_TYPE_OBJECT_PATH);
}

CVariant* c_variant_new_signature_array (const char* const* values, size_t count)
{
    return c_variant_new_string_like_array (values, count, C_VARIANT_TYPE_SIGNATURE);
}

static bool c_variant_maybe_child_type_valid (CVariantType type)
{
    return type != C_VARIANT_TYPE_INVALID && type != C_VARIANT_TYPE_TUPLE && type != C_VARIANT_TYPE_ARRAY &&
           type != C_VARIANT_TYPE_MAYBE && type != C_VARIANT_TYPE_VARIANT;
}

static size_t c_variant_wrapper_depth (const CVariant* variant)
{
    if (variant == NULL || (variant->type != C_VARIANT_TYPE_MAYBE && variant->type != C_VARIANT_TYPE_VARIANT))
        return 0;
    return 1 + c_variant_wrapper_depth (variant->value.wrapper.child);
}

static CVariant* c_variant_new_wrapper (CVariantType type, CVariant* child, CVariantType childType)
{
    CVariant* variant;

    if (child == NULL || c_variant_wrapper_depth (child) >= 64) {
        errno = child == NULL ? EINVAL : EOVERFLOW;
        return NULL;
    }
    variant = c_variant_alloc (type);
    if (variant == NULL)
        return NULL;
    variant->value.wrapper.child = c_variant_ref (child);
    if (variant->value.wrapper.child == NULL) {
        c_free (variant);
        return NULL;
    }
    variant->value.wrapper.childType = childType;
    return variant;
}

CVariant* c_variant_new_maybe (CVariant* child)
{
    return c_variant_new_wrapper (C_VARIANT_TYPE_MAYBE, child, child == NULL ? C_VARIANT_TYPE_INVALID : child->type);
}

CVariant* c_variant_new_maybe_empty (CVariantType childType)
{
    CVariant* variant;

    if (!c_variant_maybe_child_type_valid (childType)) {
        errno = EINVAL;
        return NULL;
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_MAYBE);
    if (variant != NULL)
        variant->value.wrapper.childType = childType;
    return variant;
}

CVariant* c_variant_new_variant (CVariant* child)
{
    return c_variant_new_wrapper (C_VARIANT_TYPE_VARIANT, child, child == NULL ? C_VARIANT_TYPE_INVALID : child->type);
}

CVariant* c_variant_new_string (CStringView value)
{
    CVariant* variant;
    if ((value.data == NULL && value.size != 0) || !c_utf8_validate (value)) {
        errno = EILSEQ;
        return NULL;
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_STRING);
    if (variant == NULL)
        return NULL;
    variant->value.stringValue = c_malloc (value.size + 1);
    if (variant->value.stringValue == NULL) {
        c_free (variant);
        return NULL;
    }
    if (value.size != 0)
        memcpy (variant->value.stringValue, value.data, value.size);
    variant->value.stringValue[value.size] = '\0';
    return variant;
}

static bool c_variant_basic_type_valid (CVariantType type)
{
    return type == C_VARIANT_TYPE_BOOLEAN || type == C_VARIANT_TYPE_BYTE || type == C_VARIANT_TYPE_INT16 ||
           type == C_VARIANT_TYPE_UINT16 || type == C_VARIANT_TYPE_INT32 || type == C_VARIANT_TYPE_UINT32 ||
           type == C_VARIANT_TYPE_HANDLE || type == C_VARIANT_TYPE_INT64 || type == C_VARIANT_TYPE_UINT64 ||
           type == C_VARIANT_TYPE_DOUBLE || type == C_VARIANT_TYPE_STRING || type == C_VARIANT_TYPE_OBJECT_PATH ||
           type == C_VARIANT_TYPE_SIGNATURE;
}

static CVariantType c_variant_basic_type_from_format (const char* start, const char* end)
{
    char tag;

    if (start == NULL || end == NULL || end <= start)
        return C_VARIANT_TYPE_INVALID;
    if (*start == '&')
        ++start;
    if (start + 1 != end)
        return C_VARIANT_TYPE_INVALID;
    tag = *start;
    switch (tag) {
    case 'b':
        return C_VARIANT_TYPE_BOOLEAN;
    case 'y':
        return C_VARIANT_TYPE_BYTE;
    case 'n':
        return C_VARIANT_TYPE_INT16;
    case 'q':
        return C_VARIANT_TYPE_UINT16;
    case 'i':
        return C_VARIANT_TYPE_INT32;
    case 'u':
        return C_VARIANT_TYPE_UINT32;
    case 'h':
        return C_VARIANT_TYPE_HANDLE;
    case 'x':
        return C_VARIANT_TYPE_INT64;
    case 't':
        return C_VARIANT_TYPE_UINT64;
    case 'd':
        return C_VARIANT_TYPE_DOUBLE;
    case 's':
        return C_VARIANT_TYPE_STRING;
    case 'o':
        return C_VARIANT_TYPE_OBJECT_PATH;
    case 'g':
        return C_VARIANT_TYPE_SIGNATURE;
    default:
        return C_VARIANT_TYPE_INVALID;
    }
}

static bool c_variant_format_scan_one (const char** cursor, int depth)
{
    char tag;

    if (cursor == NULL || *cursor == NULL || depth > 64)
        return false;
    tag = *(*cursor)++;
    if (strchr ("bdynquxtihsog", tag) != NULL)
        return true;
    if (tag == 'v' || tag == '?')
        return true;
    if (tag == '@')
        return c_variant_format_scan_one (cursor, depth + 1);
    if (tag == '&') {
        tag = *(*cursor)++;
        return tag == 's' || tag == 'o' || tag == 'g';
    }
    if (tag == '^') {
        bool borrowedFirst = false;
        if (**cursor == '&') {
            borrowedFirst = true;
            ++*cursor;
        }
        if (**cursor != 'a')
            return false;
        ++*cursor;
        if (!borrowedFirst && **cursor == '&')
            ++*cursor;
        tag = *(*cursor)++;
        if (borrowedFirst)
            return tag == 'y';
        return tag == 's' || tag == 'o' || tag == 'g' || tag == 'y';
    }
    if (tag == 'a' || tag == 'm')
        return c_variant_format_scan_one (cursor, depth + 1);
    if (tag == '(') {
        while (**cursor != '\0' && **cursor != ')')
            if (!c_variant_format_scan_one (cursor, depth + 1))
                return false;
        if (**cursor != ')')
            return false;
        ++*cursor;
        return true;
    }
    if (tag == '{') {
        if (!c_variant_format_scan_one (cursor, depth + 1) || !c_variant_format_scan_one (cursor, depth + 1) ||
            **cursor != '}')
            return false;
        ++*cursor;
        return true;
    }
    return false;
}

static bool c_variant_format_valid (const char* format)
{
    const char* cursor = format;

    return format != NULL && c_variant_format_scan_one (&cursor, 0) && *cursor == '\0';
}

static bool c_variant_matches_format (const CVariant* variant, const char* start, const char* end)
{
    char*  signature;
    size_t length;
    bool   matches;

    if (variant == NULL || start == NULL || end == NULL || end < start)
        return false;
    length = (size_t)(end - start);
    signature = c_variant_dup_type_signature (variant);
    if (signature == NULL)
        return false;
    matches = strlen (signature) == length && memcmp (signature, start, length) == 0;
    c_free (signature);
    return matches;
}

static size_t c_variant_count_null_terminated (const char* const* values)
{
    size_t count = 0;

    if (values == NULL)
        return 0;
    while (values[count] != NULL)
        ++count;
    return count;
}

static int c_variant_get_bytestring (const CVariant* variant, const unsigned char** data, size_t* size);

static CVariant* c_variant_new_format_va (const char** cursor, va_list* arguments, int depth)
{
    char       tag;
    CVariant*  child;
    CVariant** children = NULL;
    size_t     count = 0;
    size_t     capacity = 0;
    CVariant*  result;

    if (cursor == NULL || *cursor == NULL || depth > 64 || **cursor == '\0') {
        errno = EINVAL;
        return NULL;
    }
    tag = *(*cursor)++;
    switch (tag) {
    case 'b':
        return c_variant_new_boolean (va_arg (*arguments, int) != 0);
    case 'd':
        return c_variant_new_double (va_arg (*arguments, double));
    case 'y':
        return c_variant_new_byte ((uint8_t)va_arg (*arguments, int));
    case 'n':
        return c_variant_new_int16 ((int16_t)va_arg (*arguments, int));
    case 'q':
        return c_variant_new_uint16 ((uint16_t)va_arg (*arguments, unsigned int));
    case 'i':
        return c_variant_new_int32 ((int32_t)va_arg (*arguments, int));
    case 'u':
        return c_variant_new_uint32 ((uint32_t)va_arg (*arguments, unsigned int));
    case 'h':
        return c_variant_new_handle ((int32_t)va_arg (*arguments, int));
    case 'x':
        return c_variant_new_int64 (va_arg (*arguments, int64_t));
    case 't':
        return c_variant_new_uint64 (va_arg (*arguments, uint64_t));
    case 's':
        return c_variant_new_string (c_string_view_from_cstr (va_arg (*arguments, const char*)));
    case 'o':
        return c_variant_new_object_path (c_string_view_from_cstr (va_arg (*arguments, const char*)));
    case 'g':
        return c_variant_new_signature (c_string_view_from_cstr (va_arg (*arguments, const char*)));
    case '&': {
        const char* text;

        tag = *(*cursor)++;
        text = va_arg (*arguments, const char*);
        if (tag == 's')
            return c_variant_new_string (c_string_view_from_cstr (text));
        if (tag == 'o')
            return c_variant_new_object_path (c_string_view_from_cstr (text));
        if (tag == 'g')
            return c_variant_new_signature (c_string_view_from_cstr (text));
        errno = EINVAL;
        return NULL;
    }
    case '^': {
        const char* const*   values;
        size_t               valueCount;
        const unsigned char* bytes;
        size_t               byteCount;
        bool                 borrowedFirst = false;

        if (**cursor == '&') {
            borrowedFirst = true;
            ++*cursor;
        }
        if (**cursor != 'a') {
            errno = EINVAL;
            return NULL;
        }
        ++*cursor;
        if (!borrowedFirst && **cursor == '&')
            ++*cursor;
        tag = *(*cursor)++;
        if (borrowedFirst && tag != 'y') {
            errno = EINVAL;
            return NULL;
        }
        if (tag == 'y') {
            bytes = va_arg (*arguments, const unsigned char*);
            byteCount = va_arg (*arguments, size_t);
            return c_variant_new_bytestring ((CStringView){(const char*)bytes, byteCount});
        }
        values = va_arg (*arguments, const char* const*);
        valueCount = c_variant_count_null_terminated (values);
        if (tag == 's')
            return c_variant_new_string_array (values, valueCount);
        if (tag == 'o')
            return c_variant_new_object_path_array (values, valueCount);
        if (tag == 'g')
            return c_variant_new_signature_array (values, valueCount);
        errno = EINVAL;
        return NULL;
    }
    case '@': {
        const char* valueStart = *cursor;
        const char* valueEnd;
        CVariant*   value;

        if (!c_variant_format_scan_one (cursor, depth + 1)) {
            errno = EINVAL;
            return NULL;
        }
        valueEnd = *cursor;
        value = va_arg (*arguments, CVariant*);
        if (!c_variant_matches_format (value, valueStart, valueEnd)) {
            errno = EINVAL;
            return NULL;
        }
        return c_variant_ref (value);
    }
    case '?':
        child = va_arg (*arguments, CVariant*);
        if (child == NULL || !c_variant_basic_type_valid (child->type)) {
            errno = EINVAL;
            return NULL;
        }
        return c_variant_ref (child);
    case 'v':
        child = va_arg (*arguments, CVariant*);
        return c_variant_new_variant (child);
    case 'm': {
        const char*  childStart = *cursor;
        const char*  childEnd;
        CVariantType childType;

        if (!c_variant_format_scan_one (cursor, depth + 1)) {
            errno = EINVAL;
            return NULL;
        }
        childEnd = *cursor;
        child = va_arg (*arguments, CVariant*);
        if (child == NULL) {
            childType = c_variant_basic_type_from_format (childStart, childEnd);
            if (childType == C_VARIANT_TYPE_INVALID) {
                errno = EINVAL;
                return NULL;
            }
            return c_variant_new_maybe_empty (childType);
        }
        if (!c_variant_matches_format (child, childStart, childEnd)) {
            errno = EINVAL;
            return NULL;
        }
        return c_variant_new_maybe (child);
    }
    case 'a': {
        const char* elementStart = *cursor;
        const char* elementEnd;
        size_t      index;
        count = va_arg (*arguments, size_t);
        children = va_arg (*arguments, CVariant**);
        if (!c_variant_format_scan_one (cursor, depth + 1) || (count != 0 && children == NULL)) {
            errno = EINVAL;
            return NULL;
        }
        elementEnd = *cursor;
        for (index = 0; index < count; ++index) {
            if (children[index] == NULL || !c_variant_matches_format (children[index], elementStart, elementEnd)) {
                errno = EINVAL;
                return NULL;
            }
        }
        return c_variant_new_array_with_signature (children, count, elementStart, (size_t)(elementEnd - elementStart));
    }
    case '(':
        while (**cursor != '\0' && **cursor != ')') {
            child = c_variant_new_format_va (cursor, arguments, depth + 1);
            if (child == NULL)
                goto fail;
            if (count == capacity) {
                size_t     nextCapacity = capacity == 0 ? 4 : capacity * 2;
                CVariant** next = (CVariant**)c_realloc (children, nextCapacity * sizeof (*children));
                if (next == NULL) {
                    c_variant_unref (child);
                    goto fail;
                }
                children = next;
                capacity = nextCapacity;
            }
            children[count++] = child;
        }
        if (**cursor != ')') {
            errno = EINVAL;
            goto fail;
        }
        ++*cursor;
        result = c_variant_new_tuple (children, count);
        while (count != 0)
            c_variant_unref (children[--count]);
        c_free (children);
        return result;
    case '{':
        child = c_variant_new_format_va (cursor, arguments, depth + 1);
        if (child == NULL)
            return NULL;
        result = c_variant_new_format_va (cursor, arguments, depth + 1);
        if (result == NULL) {
            c_variant_unref (child);
            return NULL;
        }
        if (**cursor != '}') {
            c_variant_unref (child);
            c_variant_unref (result);
            errno = EINVAL;
            return NULL;
        }
        ++*cursor;
        {
            CVariant* entry = c_variant_new_dict_entry (child, result);
            c_variant_unref (child);
            c_variant_unref (result);
            return entry;
        }
    default:
        errno = EINVAL;
        return NULL;
    }
fail:
    while (count != 0)
        c_variant_unref (children[--count]);
    c_free (children);
    return NULL;
}

CVariant* c_variant_new_format (const char* format, ...)
{
    va_list     arguments;
    const char* cursor;
    CVariant*   result;

    if (!c_variant_format_valid (format)) {
        errno = EINVAL;
        return NULL;
    }
    cursor = format;
    va_start (arguments, format);
    result = c_variant_new_format_va (&cursor, &arguments, 0);
    va_end (arguments);
    return result;
}

CVariant* c_variant_new_va (const char* format, va_list* arguments)
{
    const char* cursor;

    if (arguments == NULL || !c_variant_format_valid (format)) {
        errno = EINVAL;
        return NULL;
    }
    cursor = format;
    return c_variant_new_format_va (&cursor, arguments, 0);
}

CVariant* c_variant_new_tuple (CVariant* const* children, size_t count)
{
    CVariant* variant;
    size_t    index;
    if (count != 0 && children == NULL) {
        errno = EINVAL;
        return NULL;
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_TUPLE);
    if (variant == NULL)
        return NULL;
    variant->value.tuple.children = c_calloc_array (count, sizeof (*variant->value.tuple.children));
    if (count != 0 && variant->value.tuple.children == NULL) {
        c_free (variant);
        return NULL;
    }
    variant->value.tuple.count = count;
    for (index = 0; index < count; ++index) {
        if (children[index] == NULL || c_variant_ref (children[index]) == NULL) {
            while (index != 0)
                c_variant_unref (variant->value.tuple.children[--index]);
            c_free (variant->value.tuple.children);
            c_free (variant);
            errno = EINVAL;
            return NULL;
        }
        variant->value.tuple.children[index] = children[index];
    }
    return variant;
}

CVariant* c_variant_new_array (CVariant* const* children, size_t count)
{
    CVariant*    variant;
    CVariantType type = C_VARIANT_TYPE_INVALID;
    size_t       index;
    if (count != 0 && children == NULL) {
        errno = EINVAL;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        if (children[index] == NULL) {
            errno = EINVAL;
            return NULL;
        }
        if (index == 0)
            type = children[index]->type;
        else if (children[index]->type != type) {
            errno = EINVAL;
            return NULL;
        }
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_ARRAY);
    if (variant == NULL)
        return NULL;
    variant->value.tuple.children = c_calloc_array (count, sizeof (*variant->value.tuple.children));
    if (count != 0 && variant->value.tuple.children == NULL) {
        c_free (variant);
        return NULL;
    }
    variant->value.tuple.count = count;
    variant->value.tuple.elementType = type;
    for (index = 0; index < count; ++index) {
        variant->value.tuple.children[index] = c_variant_ref (children[index]);
        if (variant->value.tuple.children[index] == NULL) {
            while (index != 0)
                c_variant_unref (variant->value.tuple.children[--index]);
            c_free (variant->value.tuple.children);
            c_free (variant);
            return NULL;
        }
    }
    return variant;
}

static bool c_variant_key_type_valid (CVariantType type)
{
    return type == C_VARIANT_TYPE_BOOLEAN || type == C_VARIANT_TYPE_BYTE || type == C_VARIANT_TYPE_INT16 ||
           type == C_VARIANT_TYPE_UINT16 || type == C_VARIANT_TYPE_INT32 || type == C_VARIANT_TYPE_UINT32 ||
           type == C_VARIANT_TYPE_HANDLE || type == C_VARIANT_TYPE_INT64 || type == C_VARIANT_TYPE_UINT64 ||
           type == C_VARIANT_TYPE_STRING || type == C_VARIANT_TYPE_OBJECT_PATH || type == C_VARIANT_TYPE_SIGNATURE;
}

CVariant* c_variant_new_dict_entry (CVariant* key, CVariant* value)
{
    CVariant* children[2];
    CVariant* entry;

    if (key == NULL || value == NULL || !c_variant_key_type_valid (key->type)) {
        errno = EINVAL;
        return NULL;
    }
    children[0] = key;
    children[1] = value;
    entry = c_variant_new_tuple (children, 2);
    if (entry != NULL)
        entry->type = C_VARIANT_TYPE_DICT_ENTRY;
    return entry;
}

CVariant* c_variant_new_dictionary (CVariant* const* entries, size_t count)
{
    CVariant*    variant;
    size_t       index;
    CVariantType keyType = C_VARIANT_TYPE_INVALID;
    CVariantType valueType = C_VARIANT_TYPE_INVALID;

    if (count != 0 && entries == NULL) {
        errno = EINVAL;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        CVariant* key;
        CVariant* value;
        if (entries[index] == NULL || c_variant_get_dict_entry (entries[index], &key, &value) != 0)
            return NULL;
        if (index == 0) {
            keyType = key->type;
            valueType = value->type;
        } else if (key->type != keyType || value->type != valueType) {
            c_variant_unref (key);
            c_variant_unref (value);
            errno = EINVAL;
            return NULL;
        }
        c_variant_unref (key);
        c_variant_unref (value);
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_DICTIONARY);
    if (variant == NULL)
        return NULL;
    variant->value.tuple.children = c_calloc_array (count, sizeof (*variant->value.tuple.children));
    if (count != 0 && variant->value.tuple.children == NULL) {
        c_free (variant);
        return NULL;
    }
    variant->value.tuple.count = count;
    variant->value.tuple.keyType = keyType;
    variant->value.tuple.valueType = valueType;
    for (index = 0; index < count; ++index) {
        variant->value.tuple.children[index] = c_variant_ref (entries[index]);
        if (variant->value.tuple.children[index] == NULL) {
            while (index != 0)
                c_variant_unref (variant->value.tuple.children[--index]);
            c_free (variant->value.tuple.children);
            c_free (variant);
            return NULL;
        }
    }
    return variant;
}

CVariant* c_variant_new_empty_dictionary (CVariantType keyType, CVariantType valueType)
{
    CVariant* variant;
    if (!c_variant_key_type_valid (keyType) || valueType == C_VARIANT_TYPE_INVALID) {
        errno = EINVAL;
        return NULL;
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_DICTIONARY);
    if (variant != NULL) {
        variant->value.tuple.keyType = keyType;
        variant->value.tuple.valueType = valueType;
    }
    return variant;
}

CVariant* c_variant_new_fixed_array (CVariant* const* children, size_t count, CVariantType elementType)
{
    CVariant* variant;
    size_t    index;
    if (elementType == C_VARIANT_TYPE_INVALID || (count != 0 && children == NULL)) {
        errno = EINVAL;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        if (children[index] == NULL || children[index]->type != elementType) {
            errno = EINVAL;
            return NULL;
        }
    }
    variant = c_variant_alloc (C_VARIANT_TYPE_FIXED_ARRAY);
    if (variant == NULL)
        return NULL;
    variant->value.tuple.children = c_calloc_array (count, sizeof (*variant->value.tuple.children));
    if (count != 0 && variant->value.tuple.children == NULL) {
        c_free (variant);
        return NULL;
    }
    variant->value.tuple.count = count;
    variant->value.tuple.elementType = elementType;
    for (index = 0; index < count; ++index) {
        variant->value.tuple.children[index] = c_variant_ref (children[index]);
        if (variant->value.tuple.children[index] == NULL) {
            while (index != 0)
                c_variant_unref (variant->value.tuple.children[--index]);
            c_free (variant->value.tuple.children);
            c_free (variant);
            return NULL;
        }
    }
    return variant;
}

CVariant* c_variant_ref (CVariant* variant)
{
    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (variant->references == UINT32_MAX) {
        errno = EOVERFLOW;
        return NULL;
    }
    ++variant->references;
    return variant;
}

CVariant* c_variant_ref_sink (CVariant* variant)
{
    if (variant == NULL)
        errno = EINVAL;
    return variant;
}

CVariant* c_variant_take_ref (CVariant* variant)
{
    if (variant == NULL)
        errno = EINVAL;
    return variant;
}

void c_variant_unref (CVariant* variant)
{
    if (variant == NULL)
        return;
    if (--variant->references != 0)
        return;
    c_free (variant->declaredArrayElementSignature);
    c_free (variant->dataCache);
    c_free (variant->byteStringCache);
    if (variant->type == C_VARIANT_TYPE_STRING || variant->type == C_VARIANT_TYPE_OBJECT_PATH ||
        variant->type == C_VARIANT_TYPE_SIGNATURE)
        c_free (variant->value.stringValue);
    if (variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
        variant->type == C_VARIANT_TYPE_DICT_ENTRY || variant->type == C_VARIANT_TYPE_DICTIONARY ||
        variant->type == C_VARIANT_TYPE_FIXED_ARRAY) {
        size_t index;
        for (index = 0; index < variant->value.tuple.count; ++index)
            c_variant_unref (variant->value.tuple.children[index]);
        c_free (variant->value.tuple.children);
    }
    if ((variant->type == C_VARIANT_TYPE_MAYBE || variant->type == C_VARIANT_TYPE_VARIANT) &&
        variant->value.wrapper.child != NULL)
        c_variant_unref (variant->value.wrapper.child);
    c_free (variant);
}

CVariantType c_variant_type (const CVariant* variant)
{
    return variant == NULL ? C_VARIANT_TYPE_INVALID : variant->type;
}

CVariantClass c_variant_classify (const CVariant* variant)
{
    if (variant == NULL)
        return C_VARIANT_CLASS_INVALID;
    switch (variant->type) {
    case C_VARIANT_TYPE_BOOLEAN:
        return C_VARIANT_CLASS_BOOLEAN;
    case C_VARIANT_TYPE_BYTE:
        return C_VARIANT_CLASS_BYTE;
    case C_VARIANT_TYPE_INT16:
        return C_VARIANT_CLASS_INT16;
    case C_VARIANT_TYPE_UINT16:
        return C_VARIANT_CLASS_UINT16;
    case C_VARIANT_TYPE_INT32:
        return C_VARIANT_CLASS_INT32;
    case C_VARIANT_TYPE_UINT32:
        return C_VARIANT_CLASS_UINT32;
    case C_VARIANT_TYPE_INT64:
        return C_VARIANT_CLASS_INT64;
    case C_VARIANT_TYPE_UINT64:
        return C_VARIANT_CLASS_UINT64;
    case C_VARIANT_TYPE_HANDLE:
        return C_VARIANT_CLASS_HANDLE;
    case C_VARIANT_TYPE_DOUBLE:
        return C_VARIANT_CLASS_DOUBLE;
    case C_VARIANT_TYPE_STRING:
        return C_VARIANT_CLASS_STRING;
    case C_VARIANT_TYPE_OBJECT_PATH:
        return C_VARIANT_CLASS_OBJECT_PATH;
    case C_VARIANT_TYPE_SIGNATURE:
        return C_VARIANT_CLASS_SIGNATURE;
    case C_VARIANT_TYPE_VARIANT:
        return C_VARIANT_CLASS_VARIANT;
    case C_VARIANT_TYPE_MAYBE:
        return C_VARIANT_CLASS_MAYBE;
    case C_VARIANT_TYPE_ARRAY:
    case C_VARIANT_TYPE_DICTIONARY:
    case C_VARIANT_TYPE_FIXED_ARRAY:
        return C_VARIANT_CLASS_ARRAY;
    case C_VARIANT_TYPE_TUPLE:
        return C_VARIANT_CLASS_TUPLE;
    case C_VARIANT_TYPE_DICT_ENTRY:
        return C_VARIANT_CLASS_DICT_ENTRY;
    case C_VARIANT_TYPE_INVALID:
    default:
        return C_VARIANT_CLASS_INVALID;
    }
}

bool c_variant_is_container (const CVariant* variant)
{
    if (variant == NULL)
        return false;
    return variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
           variant->type == C_VARIANT_TYPE_DICT_ENTRY || variant->type == C_VARIANT_TYPE_DICTIONARY ||
           variant->type == C_VARIANT_TYPE_FIXED_ARRAY || variant->type == C_VARIANT_TYPE_MAYBE ||
           variant->type == C_VARIANT_TYPE_VARIANT;
}

bool c_variant_is_of_type (const CVariant* variant, const char* signature)
{
    CVariantTypeSpec* type;
    char*             actual;
    bool              result;

    if (variant == NULL || signature == NULL || (type = c_variant_type_spec_new (signature)) == NULL)
        return false;
    actual = c_variant_dup_type_signature (variant);
    result = actual != NULL && strcmp (actual, c_variant_type_spec_get_string (type)) == 0;
    c_free (actual);
    c_variant_type_spec_free (type);
    return result;
}

static bool c_variant_matches_decorated_format (const CVariant* variant, const char* start, const char* end)
{
    size_t length;

    if (variant == NULL || start == NULL || end == NULL || end < start)
        return false;
    length = (size_t)(end - start);
    if (length >= 1 && start[0] == '@')
        return c_variant_matches_format (variant, start + 1, end);
    if (length == 1 && start[0] == '?')
        return c_variant_basic_type_valid (variant->type);
    if (length == 2 && start[0] == '&')
        return c_variant_matches_format (variant, start + 1, end);
    if (length >= 3 && start[0] == '^') {
        bool        borrowedFirst = start[1] == '&';
        const char* element = start + (borrowedFirst ? 3 : 2);

        if (borrowedFirst) {
            if (length != 4 || start[2] != 'a' || *element != 'y')
                return false;
        } else if (start[1] != 'a') {
            return c_variant_matches_format (variant, start, end);
        } else if (*element == '&') {
            ++element;
        }
        if (element + 1 == end && (*element == 's' || *element == 'o' || *element == 'g' || *element == 'y')) {
            char signature[3];

            signature[0] = 'a';
            signature[1] = *element;
            signature[2] = '\0';
            return c_variant_is_of_type (variant, signature);
        }
    }
    return c_variant_matches_format (variant, start, end);
}

bool c_variant_check_format_string (const CVariant* variant, const char* format, bool copyOnly)
{
    const char* cursor = format;

    if (variant == NULL || format == NULL || !c_variant_format_scan_one (&cursor, 0) || *cursor != '\0')
        return false;
    if (copyOnly && strchr (format, '&') != NULL)
        return false;
    return c_variant_matches_decorated_format (variant, format, cursor);
}

static int c_variant_append_type_signature (const CVariant* variant, CString* signature)
{
    CVariantType type;
    size_t       index;
    size_t       count;
    char         tag;

    if (variant == NULL || signature == NULL) {
        errno = EINVAL;
        return -1;
    }
    type = variant->type;
    switch (type) {
    case C_VARIANT_TYPE_BOOLEAN:
        tag = 'b';
        break;
    case C_VARIANT_TYPE_DOUBLE:
        tag = 'd';
        break;
    case C_VARIANT_TYPE_INT64:
        tag = 'x';
        break;
    case C_VARIANT_TYPE_UINT64:
        tag = 't';
        break;
    case C_VARIANT_TYPE_STRING:
        tag = 's';
        break;
    case C_VARIANT_TYPE_BYTE:
        tag = 'y';
        break;
    case C_VARIANT_TYPE_INT16:
        tag = 'n';
        break;
    case C_VARIANT_TYPE_UINT16:
        tag = 'q';
        break;
    case C_VARIANT_TYPE_INT32:
        tag = 'i';
        break;
    case C_VARIANT_TYPE_UINT32:
        tag = 'u';
        break;
    case C_VARIANT_TYPE_HANDLE:
        tag = 'h';
        break;
    case C_VARIANT_TYPE_OBJECT_PATH:
        tag = 'o';
        break;
    case C_VARIANT_TYPE_SIGNATURE:
        tag = 'g';
        break;
    case C_VARIANT_TYPE_VARIANT:
        return c_string_append_char (signature, 'v');
    case C_VARIANT_TYPE_MAYBE:
        if (c_string_append_char (signature, 'm') != 0)
            return -1;
        if (variant->value.wrapper.child != NULL)
            return c_variant_append_type_signature (variant->value.wrapper.child, signature);
        return c_variant_append_type_signature ((const CVariant*)&(CVariant){.type = variant->value.wrapper.childType},
                                                signature);
    case C_VARIANT_TYPE_TUPLE:
        if (c_string_append_char (signature, '(') != 0 || c_variant_n_children (variant, &count) != 0)
            return -1;
        for (index = 0; index < count; ++index) {
            CVariant* child;
            if (c_variant_get_child (variant, index, &child) != 0)
                return -1;
            if (c_variant_append_type_signature (child, signature) != 0) {
                c_variant_unref (child);
                return -1;
            }
            c_variant_unref (child);
        }
        return c_string_append_char (signature, ')');
    case C_VARIANT_TYPE_ARRAY:
        if (c_string_append_char (signature, 'a') != 0 || c_variant_n_children (variant, &count) != 0)
            return -1;
        if (count == 0) {
            if (variant->declaredArrayElementSignature == NULL) {
                errno = EINVAL;
                return -1;
            }
            return c_string_append (signature, variant->declaredArrayElementSignature);
        }
        {
            CVariant* child;
            int       result;
            if (c_variant_get_child (variant, 0, &child) != 0)
                return -1;
            result = c_variant_append_type_signature (child, signature);
            c_variant_unref (child);
            return result;
        }
    case C_VARIANT_TYPE_FIXED_ARRAY:
        if (c_string_append_char (signature, 'a') != 0 || c_variant_n_children (variant, &count) != 0)
            return -1;
        if (count == 0)
            return c_variant_append_type_signature (
                (const CVariant*)&(CVariant){.type = variant->value.tuple.elementType}, signature);
        {
            CVariant* child;
            int       result;
            if (c_variant_get_child (variant, 0, &child) != 0)
                return -1;
            result = c_variant_append_type_signature (child, signature);
            c_variant_unref (child);
            return result;
        }
    case C_VARIANT_TYPE_DICT_ENTRY:
        if (c_string_append_char (signature, '{') != 0 || c_variant_n_children (variant, &count) != 0 || count != 2)
            return -1;
        for (index = 0; index < count; ++index) {
            CVariant* child;
            if (c_variant_get_child (variant, index, &child) != 0)
                return -1;
            if (c_variant_append_type_signature (child, signature) != 0) {
                c_variant_unref (child);
                return -1;
            }
            c_variant_unref (child);
        }
        return c_string_append_char (signature, '}');
    case C_VARIANT_TYPE_DICTIONARY:
        if (c_string_append_char (signature, 'a') != 0 || c_string_append_char (signature, '{') != 0)
            return -1;
        if (c_variant_append_type_signature ((const CVariant*)&(CVariant){.type = variant->value.tuple.keyType},
                                             signature) != 0 ||
            c_variant_append_type_signature ((const CVariant*)&(CVariant){.type = variant->value.tuple.valueType},
                                             signature) != 0)
            return -1;
        return c_string_append (signature, "}");
    default:
        errno = EINVAL;
        return -1;
    }
    return c_string_append_char (signature, tag);
}

char* c_variant_dup_type_signature (const CVariant* variant)
{
    CString* signature;
    char*    result;
    size_t   size;
    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    signature = c_string_new (NULL);
    if (signature == NULL || c_variant_append_type_signature (variant, signature) != 0) {
        c_string_free (signature);
        return NULL;
    }
    if (c_string_free_to_data (signature, &result, &size) != 0)
        return NULL;
    return result;
}

static int c_variant_check (const CVariant* variant, CVariantType type, void* output)
{
    if (variant == NULL || variant->type != type || output == NULL) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

static bool c_variant_key_equal (const CVariant* left, const CVariant* right);

int c_variant_get_boolean (const CVariant* variant, bool* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_BOOLEAN, value) != 0)
        return -1;
    *(bool*)value = variant->value.booleanValue;
    return 0;
}

int c_variant_get_double (const CVariant* variant, double* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_DOUBLE, value) != 0)
        return -1;
    *(double*)value = variant->value.doubleValue;
    return 0;
}

int c_variant_get_int64 (const CVariant* variant, int64_t* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_INT64, value) != 0)
        return -1;
    *(int64_t*)value = variant->value.int64Value;
    return 0;
}

int c_variant_get_uint64 (const CVariant* variant, uint64_t* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_UINT64, value) != 0)
        return -1;
    *(uint64_t*)value = variant->value.uint64Value;
    return 0;
}

#define C_VARIANT_DEFINE_SCALAR_GETTER(name, type, member, variantType)                                                \
    int c_variant_get_##name (const CVariant* variant, type* value)                                                    \
    {                                                                                                                  \
        if (c_variant_check (variant, variantType, value) != 0)                                                        \
            return -1;                                                                                                 \
        *value = variant->value.member;                                                                                \
        return 0;                                                                                                      \
    }

C_VARIANT_DEFINE_SCALAR_GETTER (byte, uint8_t, byteValue, C_VARIANT_TYPE_BYTE)
C_VARIANT_DEFINE_SCALAR_GETTER (int16, int16_t, int16Value, C_VARIANT_TYPE_INT16)
C_VARIANT_DEFINE_SCALAR_GETTER (uint16, uint16_t, uint16Value, C_VARIANT_TYPE_UINT16)
C_VARIANT_DEFINE_SCALAR_GETTER (int32, int32_t, int32Value, C_VARIANT_TYPE_INT32)
C_VARIANT_DEFINE_SCALAR_GETTER (uint32, uint32_t, uint32Value, C_VARIANT_TYPE_UINT32)
C_VARIANT_DEFINE_SCALAR_GETTER (handle, int32_t, handleValue, C_VARIANT_TYPE_HANDLE)

#undef C_VARIANT_DEFINE_SCALAR_GETTER

int c_variant_get_string (const CVariant* variant, CStringView* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_STRING, value) != 0)
        return -1;
    *value = c_string_view_from_cstr (variant->value.stringValue);
    return 0;
}

static int c_variant_get_string_type (const CVariant* variant, CVariantType type, CStringView* value)
{
    if (c_variant_check (variant, type, value) != 0)
        return -1;
    *value = c_string_view_from_cstr (variant->value.stringValue);
    return 0;
}

int c_variant_get_object_path (const CVariant* variant, CStringView* value)
{
    return c_variant_get_string_type (variant, C_VARIANT_TYPE_OBJECT_PATH, value);
}

int c_variant_get_signature (const CVariant* variant, CStringView* value)
{
    return c_variant_get_string_type (variant, C_VARIANT_TYPE_SIGNATURE, value);
}

static int c_variant_dup_string_type (const CVariant* variant, CVariantType type, char** value, size_t* size)
{
    CStringView view;

    if (value == NULL || size == NULL || c_variant_get_string_type (variant, type, &view) != 0) {
        errno = EINVAL;
        return -1;
    }
    *value = c_strndup (view.data, view.size);
    if (*value == NULL)
        return -1;
    *size = view.size;
    return 0;
}

int c_variant_dup_string (const CVariant* variant, char** value, size_t* size)
{
    return c_variant_dup_string_type (variant, C_VARIANT_TYPE_STRING, value, size);
}

int c_variant_dup_object_path (const CVariant* variant, char** value, size_t* size)
{
    return c_variant_dup_string_type (variant, C_VARIANT_TYPE_OBJECT_PATH, value, size);
}

int c_variant_dup_signature (const CVariant* variant, char** value, size_t* size)
{
    return c_variant_dup_string_type (variant, C_VARIANT_TYPE_SIGNATURE, value, size);
}

static int c_variant_get_format_va (const CVariant* variant, const char** cursor, va_list* arguments, int depth)
{
    char       tag;
    size_t     index;
    size_t     count;
    CVariant** children;

    if (variant == NULL || cursor == NULL || *cursor == NULL || depth > 64 || **cursor == '\0') {
        errno = EINVAL;
        return -1;
    }
    tag = *(*cursor)++;
    switch (tag) {
    case 'b':
        return c_variant_get_boolean (variant, va_arg (*arguments, bool*));
    case 'd':
        return c_variant_get_double (variant, va_arg (*arguments, double*));
    case 'y':
        return c_variant_get_byte (variant, va_arg (*arguments, uint8_t*));
    case 'n':
        return c_variant_get_int16 (variant, va_arg (*arguments, int16_t*));
    case 'q':
        return c_variant_get_uint16 (variant, va_arg (*arguments, uint16_t*));
    case 'i':
        return c_variant_get_int32 (variant, va_arg (*arguments, int32_t*));
    case 'u':
        return c_variant_get_uint32 (variant, va_arg (*arguments, uint32_t*));
    case 'h':
        return c_variant_get_handle (variant, va_arg (*arguments, int32_t*));
    case 'x':
        return c_variant_get_int64 (variant, va_arg (*arguments, int64_t*));
    case 't':
        return c_variant_get_uint64 (variant, va_arg (*arguments, uint64_t*));
    case 's':
        return c_variant_get_string (variant, va_arg (*arguments, CStringView*));
    case 'o':
        return c_variant_get_object_path (variant, va_arg (*arguments, CStringView*));
    case 'g':
        return c_variant_get_signature (variant, va_arg (*arguments, CStringView*));
    case '&': {
        const char** output;
        CStringView  view;

        tag = *(*cursor)++;
        output = va_arg (*arguments, const char**);
        if (output == NULL) {
            errno = EINVAL;
            return -1;
        }
        if (tag == 's') {
            if (c_variant_get_string (variant, &view) != 0)
                return -1;
        } else if (tag == 'o') {
            if (c_variant_get_object_path (variant, &view) != 0)
                return -1;
        } else if (tag == 'g') {
            if (c_variant_get_signature (variant, &view) != 0)
                return -1;
        } else {
            errno = EINVAL;
            return -1;
        }
        *output = view.data;
        return 0;
    }
    case '^': {
        char***               values;
        unsigned char**       bytes;
        const unsigned char** borrowedBytes;
        size_t*               byteCount;
        size_t                valueCount = 0;
        bool                  borrowed = false;

        if (**cursor == '&') {
            borrowed = true;
            ++*cursor;
        }
        if (**cursor != 'a') {
            errno = EINVAL;
            return -1;
        }
        ++*cursor;
        if (!borrowed && **cursor == '&') {
            borrowed = true;
            ++*cursor;
        }
        tag = *(*cursor)++;
        if (borrowed && tag != 'y') {
            errno = EINVAL;
            return -1;
        }
        if (tag == 'y') {
            if (borrowed) {
                borrowedBytes = va_arg (*arguments, const unsigned char**);
                byteCount = va_arg (*arguments, size_t*);
                return c_variant_get_bytestring (variant, borrowedBytes, byteCount);
            }
            bytes = va_arg (*arguments, unsigned char**);
            byteCount = va_arg (*arguments, size_t*);
            return c_variant_dup_bytestring (variant, bytes, byteCount);
        }
        values = va_arg (*arguments, char***);
        if (values == NULL) {
            errno = EINVAL;
            return -1;
        }
        if (tag == 's')
            return c_variant_dup_string_array (variant, values, &valueCount);
        if (tag == 'o')
            return c_variant_dup_object_path_array (variant, values, &valueCount);
        if (tag == 'g')
            return c_variant_dup_signature_array (variant, values, &valueCount);
        errno = EINVAL;
        return -1;
    }
    case '@': {
        const char* valueStart = *cursor;
        const char* valueEnd;
        CVariant**  output;

        if (!c_variant_format_scan_one (cursor, depth + 1)) {
            errno = EINVAL;
            return -1;
        }
        valueEnd = *cursor;
        output = va_arg (*arguments, CVariant**);
        if (output == NULL || !c_variant_matches_format (variant, valueStart, valueEnd)) {
            errno = EINVAL;
            return -1;
        }
        *output = c_variant_ref ((CVariant*)variant);
        return *output == NULL ? -1 : 0;
    }
    case '?': {
        CVariant** output = va_arg (*arguments, CVariant**);

        if (output == NULL || !c_variant_basic_type_valid (variant->type)) {
            errno = EINVAL;
            return -1;
        }
        *output = c_variant_ref ((CVariant*)variant);
        return *output == NULL ? -1 : 0;
    }
    case 'v':
        return c_variant_get_variant (variant, va_arg (*arguments, CVariant**));
    case 'm': {
        const char*  childStart = *cursor;
        const char*  childEnd;
        CVariantType childType;
        CVariant**   output;

        if (!c_variant_format_scan_one (cursor, depth + 1) || variant->type != C_VARIANT_TYPE_MAYBE) {
            errno = EINVAL;
            return -1;
        }
        childEnd = *cursor;
        childType = c_variant_basic_type_from_format (childStart, childEnd);
        if (variant->value.wrapper.child == NULL) {
            if (childType == C_VARIANT_TYPE_INVALID || variant->value.wrapper.childType != childType) {
                errno = EINVAL;
                return -1;
            }
        } else if (!c_variant_matches_format (variant->value.wrapper.child, childStart, childEnd)) {
            errno = EINVAL;
            return -1;
        }
        output = va_arg (*arguments, CVariant**);
        if (output == NULL) {
            errno = EINVAL;
            return -1;
        }
        *output = variant->value.wrapper.child == NULL ? NULL : c_variant_ref (variant->value.wrapper.child);
        return variant->value.wrapper.child == NULL || *output != NULL ? 0 : -1;
    }
    case 'a': {
        const char* elementStart = *cursor;
        const char* elementEnd;
        size_t*     countOutput;
        CVariant*** childrenOutput;
        if (!c_variant_format_scan_one (cursor, depth + 1) ||
            (variant->type != C_VARIANT_TYPE_ARRAY && variant->type != C_VARIANT_TYPE_FIXED_ARRAY)) {
            errno = EINVAL;
            return -1;
        }
        elementEnd = *cursor;
        if (variant->value.tuple.count == 0) {
            char* signature = c_variant_dup_type_signature (variant);
            bool  matches = signature != NULL && strlen (signature) == (size_t)(elementEnd - elementStart) + 1 &&
                            signature[0] == 'a' &&
                            memcmp (signature + 1, elementStart, (size_t)(elementEnd - elementStart)) == 0;
            c_free (signature);
            if (!matches) {
                errno = EINVAL;
                return -1;
            }
        } else {
            for (index = 0; index < variant->value.tuple.count; ++index) {
                if (!c_variant_matches_format (variant->value.tuple.children[index], elementStart, elementEnd)) {
                    errno = EINVAL;
                    return -1;
                }
            }
        }
        countOutput = va_arg (*arguments, size_t*);
        childrenOutput = va_arg (*arguments, CVariant***);
        if (countOutput == NULL || childrenOutput == NULL) {
            errno = EINVAL;
            return -1;
        }
        count = variant->value.tuple.count;
        children = (CVariant**)c_calloc_array (count == 0 ? 1 : count, sizeof (*children));
        if (children == NULL)
            return -1;
        for (index = 0; index < count; ++index)
            children[index] = c_variant_ref (variant->value.tuple.children[index]);
        *countOutput = count;
        *childrenOutput = children;
        return 0;
    }
    case '(':
        if (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_DICT_ENTRY) {
            errno = EINVAL;
            return -1;
        }
        for (index = 0; **cursor != '\0' && **cursor != ')'; ++index) {
            if (index >= variant->value.tuple.count ||
                c_variant_get_format_va (variant->value.tuple.children[index], cursor, arguments, depth + 1) != 0)
                return -1;
        }
        if (**cursor != ')' || index != variant->value.tuple.count) {
            errno = EINVAL;
            return -1;
        }
        ++*cursor;
        return 0;
    case '{':
        if (variant->type != C_VARIANT_TYPE_DICT_ENTRY ||
            c_variant_get_format_va (variant->value.tuple.children[0], cursor, arguments, depth + 1) != 0 ||
            c_variant_get_format_va (variant->value.tuple.children[1], cursor, arguments, depth + 1) != 0 ||
            **cursor != '}') {
            errno = EINVAL;
            return -1;
        }
        ++*cursor;
        return 0;
    default:
        errno = EINVAL;
        return -1;
    }
}

int c_variant_get_format (const CVariant* variant, const char* format, ...)
{
    va_list     arguments;
    const char* cursor;
    int         result;

    if (variant == NULL || !c_variant_format_valid (format)) {
        errno = EINVAL;
        return -1;
    }
    cursor = format;
    va_start (arguments, format);
    result = c_variant_get_format_va (variant, &cursor, &arguments, 0);
    va_end (arguments);
    return result;
}

int c_variant_get_va (const CVariant* variant, const char* format, va_list* arguments)
{
    const char* cursor;

    if (variant == NULL || arguments == NULL || !c_variant_format_valid (format)) {
        errno = EINVAL;
        return -1;
    }
    cursor = format;
    return c_variant_get_format_va (variant, &cursor, arguments, 0);
}

int c_variant_dup_children (const CVariant* variant, CVariant*** children, size_t* count)
{
    CVariant** result;
    size_t     index;

    if (variant == NULL || children == NULL || count == NULL ||
        (variant->type != C_VARIANT_TYPE_ARRAY && variant->type != C_VARIANT_TYPE_FIXED_ARRAY &&
         variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_DICTIONARY &&
         variant->type != C_VARIANT_TYPE_DICT_ENTRY)) {
        errno = EINVAL;
        return -1;
    }
    result =
        (CVariant**)c_calloc_array (variant->value.tuple.count == 0 ? 1 : variant->value.tuple.count, sizeof (*result));
    if (result == NULL)
        return -1;
    for (index = 0; index < variant->value.tuple.count; ++index)
        result[index] = c_variant_ref (variant->value.tuple.children[index]);
    *children = result;
    *count = variant->value.tuple.count;
    return 0;
}

static int c_variant_dup_string_like_array (const CVariant* variant, CVariantType elementType, char*** values,
                                            size_t* count)
{
    char** result;
    size_t size;
    size_t index;

    if (variant == NULL || variant->type != C_VARIANT_TYPE_FIXED_ARRAY ||
        variant->value.tuple.elementType != elementType || values == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    size = variant->value.tuple.count;
    if (size > (SIZE_MAX / sizeof (*result)) - 1) {
        errno = EOVERFLOW;
        return -1;
    }
    result = c_calloc_array (size + 1, sizeof (*result));
    if (result == NULL)
        return -1;
    for (index = 0; index < size; ++index) {
        CStringView value;

        if (c_variant_get_string_type (variant->value.tuple.children[index], elementType, &value) != 0) {
            c_strv_free (result, index);
            return -1;
        }
        result[index] = c_strndup (value.data, value.size);
        if (result[index] == NULL) {
            c_strv_free (result, index);
            return -1;
        }
    }
    *values = result;
    *count = size;
    return 0;
}

int c_variant_dup_bytestring (const CVariant* variant, unsigned char** data, size_t* size)
{
    unsigned char* result;
    size_t         count;
    size_t         index;

    if (variant == NULL || variant->type != C_VARIANT_TYPE_FIXED_ARRAY ||
        variant->value.tuple.elementType != C_VARIANT_TYPE_BYTE || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    count = variant->value.tuple.count;
    result = c_malloc (count == 0 ? 1 : count);
    if (result == NULL)
        return -1;
    for (index = 0; index < count; ++index)
        result[index] = variant->value.tuple.children[index]->value.byteValue;
    *data = result;
    *size = count;
    return 0;
}

static int c_variant_get_bytestring (const CVariant* variant, const unsigned char** data, size_t* size)
{
    CVariant* mutableVariant = (CVariant*)variant;
    size_t    count;
    size_t    index;

    if (variant == NULL || variant->type != C_VARIANT_TYPE_FIXED_ARRAY ||
        variant->value.tuple.elementType != C_VARIANT_TYPE_BYTE || data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }
    count = variant->value.tuple.count;
    if (mutableVariant->byteStringCache == NULL) {
        mutableVariant->byteStringCache = c_malloc (count == 0 ? 1 : count);
        if (mutableVariant->byteStringCache == NULL)
            return -1;
        for (index = 0; index < count; ++index)
            mutableVariant->byteStringCache[index] = variant->value.tuple.children[index]->value.byteValue;
        mutableVariant->byteStringCacheSize = count;
    }
    *data = mutableVariant->byteStringCache;
    *size = mutableVariant->byteStringCacheSize;
    return 0;
}

int c_variant_dup_string_array (const CVariant* variant, char*** values, size_t* count)
{
    return c_variant_dup_string_like_array (variant, C_VARIANT_TYPE_STRING, values, count);
}

int c_variant_dup_object_path_array (const CVariant* variant, char*** values, size_t* count)
{
    return c_variant_dup_string_like_array (variant, C_VARIANT_TYPE_OBJECT_PATH, values, count);
}

int c_variant_dup_signature_array (const CVariant* variant, char*** values, size_t* count)
{
    return c_variant_dup_string_like_array (variant, C_VARIANT_TYPE_SIGNATURE, values, count);
}

int c_variant_get_maybe (const CVariant* variant, CVariant** child)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_MAYBE, child) != 0)
        return -1;
    if (variant->value.wrapper.child == NULL) {
        *child = NULL;
        return 0;
    }
    *child = c_variant_ref (variant->value.wrapper.child);
    return *child == NULL ? -1 : 0;
}

int c_variant_get_maybe_child_type (const CVariant* variant, CVariantType* childType)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_MAYBE, childType) != 0)
        return -1;
    *childType = variant->value.wrapper.childType;
    return 0;
}

int c_variant_get_variant (const CVariant* variant, CVariant** child)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_VARIANT, child) != 0 || variant->value.wrapper.child == NULL) {
        if (variant != NULL && variant->type == C_VARIANT_TYPE_VARIANT && child != NULL)
            errno = EINVAL;
        return -1;
    }
    *child = c_variant_ref (variant->value.wrapper.child);
    return *child == NULL ? -1 : 0;
}

int c_variant_get_dict_entry (const CVariant* variant, CVariant** key, CVariant** value)
{
    if (variant == NULL || variant->type != C_VARIANT_TYPE_DICT_ENTRY || key == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *key = c_variant_ref (variant->value.tuple.children[0]);
    if (*key == NULL)
        return -1;
    *value = c_variant_ref (variant->value.tuple.children[1]);
    if (*value == NULL) {
        c_variant_unref (*key);
        return -1;
    }
    return 0;
}

int c_variant_get_dictionary_types (const CVariant* variant, CVariantType* keyType, CVariantType* valueType)
{
    if (variant == NULL || variant->type != C_VARIANT_TYPE_DICTIONARY || keyType == NULL || valueType == NULL) {
        errno = EINVAL;
        return -1;
    }
    *keyType = variant->value.tuple.keyType;
    *valueType = variant->value.tuple.valueType;
    return 0;
}

int c_variant_get_fixed_array_element_type (const CVariant* variant, CVariantType* elementType)
{
    if (variant == NULL || variant->type != C_VARIANT_TYPE_FIXED_ARRAY || elementType == NULL) {
        errno = EINVAL;
        return -1;
    }
    *elementType = variant->value.tuple.elementType;
    return 0;
}

int c_variant_get_array_element_type (const CVariant* variant, CVariantType* elementType)
{
    if (variant == NULL || variant->type != C_VARIANT_TYPE_ARRAY || elementType == NULL) {
        errno = EINVAL;
        return -1;
    }
    *elementType = variant->value.tuple.elementType;
    return 0;
}

static bool c_variant_key_equal (const CVariant* left, const CVariant* right)
{
    if (left == NULL || right == NULL || left->type != right->type)
        return false;
    switch (left->type) {
    case C_VARIANT_TYPE_BOOLEAN:
        return left->value.booleanValue == right->value.booleanValue;
    case C_VARIANT_TYPE_BYTE:
        return left->value.byteValue == right->value.byteValue;
    case C_VARIANT_TYPE_INT16:
        return left->value.int16Value == right->value.int16Value;
    case C_VARIANT_TYPE_UINT16:
        return left->value.uint16Value == right->value.uint16Value;
    case C_VARIANT_TYPE_INT32:
    case C_VARIANT_TYPE_HANDLE:
        return left->value.int32Value == right->value.int32Value;
    case C_VARIANT_TYPE_UINT32:
        return left->value.uint32Value == right->value.uint32Value;
    case C_VARIANT_TYPE_INT64:
        return left->value.int64Value == right->value.int64Value;
    case C_VARIANT_TYPE_UINT64:
        return left->value.uint64Value == right->value.uint64Value;
    case C_VARIANT_TYPE_STRING:
    case C_VARIANT_TYPE_OBJECT_PATH:
    case C_VARIANT_TYPE_SIGNATURE:
        return strcmp (left->value.stringValue, right->value.stringValue) == 0;
    default:
        return false;
    }
}

int c_variant_dictionary_lookup (const CVariant* variant, const CVariant* key, CVariant** value)
{
    size_t index;

    if (variant == NULL || variant->type != C_VARIANT_TYPE_DICTIONARY || key == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    *value = NULL;
    if (key->type != variant->value.tuple.keyType) {
        errno = EINVAL;
        return -1;
    }
    for (index = 0; index < variant->value.tuple.count; ++index) {
        CVariant* entryKey;
        CVariant* entryValue;
        if (c_variant_get_dict_entry (variant->value.tuple.children[index], &entryKey, &entryValue) != 0)
            return -1;
        if (c_variant_key_equal (entryKey, key)) {
            *value = entryValue;
            c_variant_unref (entryKey);
            return 0;
        }
        c_variant_unref (entryKey);
        c_variant_unref (entryValue);
    }
    errno = ENOENT;
    return -1;
}

CVariant* c_variant_lookup_value (const CVariant* variant, CStringView key, const char* expectedType)
{
    CVariant* keyVariant;
    CVariant* value = NULL;
    CVariant* unwrapped = NULL;

    if (variant == NULL || variant->type != C_VARIANT_TYPE_DICTIONARY || key.data == NULL ||
        memchr (key.data, '\0', key.size) != NULL) {
        errno = EINVAL;
        return NULL;
    }
    keyVariant = c_variant_new_string (key);
    if (keyVariant == NULL)
        return NULL;
    if (c_variant_dictionary_lookup (variant, keyVariant, &value) != 0) {
        c_variant_unref (keyVariant);
        return NULL;
    }
    c_variant_unref (keyVariant);
    if (c_variant_type (value) == C_VARIANT_TYPE_VARIANT) {
        if (c_variant_get_variant (value, &unwrapped) != 0) {
            c_variant_unref (value);
            return NULL;
        }
        c_variant_unref (value);
        value = unwrapped;
    }
    if (expectedType != NULL && !c_variant_is_of_type (value, expectedType)) {
        c_variant_unref (value);
        errno = EINVAL;
        return NULL;
    }
    return value;
}

int c_variant_lookup_va (const CVariant* variant, CStringView key, const char* format, va_list* arguments)
{
    CVariant* value;
    int       result;

    if (format == NULL || arguments == NULL) {
        errno = EINVAL;
        return -1;
    }
    value = c_variant_lookup_value (variant, key, format);
    if (value == NULL)
        return -1;
    result = c_variant_get_va (value, format, arguments);
    c_variant_unref (value);
    return result;
}

bool c_variant_lookup (const CVariant* variant, CStringView key, const char* format, ...)
{
    va_list arguments;
    int     result;

    va_start (arguments, format);
    result = c_variant_lookup_va (variant, key, format, &arguments);
    va_end (arguments);
    return result == 0;
}

bool c_variant_is_normal_form (const CVariant* variant)
{
    size_t index;
    if (variant == NULL)
        return false;
    if (variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
        variant->type == C_VARIANT_TYPE_FIXED_ARRAY || variant->type == C_VARIANT_TYPE_DICT_ENTRY ||
        variant->type == C_VARIANT_TYPE_DICTIONARY) {
        for (index = 0; index < variant->value.tuple.count; ++index)
            if (!c_variant_is_normal_form (variant->value.tuple.children[index]))
                return false;
    }
    if ((variant->type == C_VARIANT_TYPE_MAYBE || variant->type == C_VARIANT_TYPE_VARIANT) &&
        variant->value.wrapper.child != NULL && !c_variant_is_normal_form (variant->value.wrapper.child))
        return false;
    if (variant->type == C_VARIANT_TYPE_DICTIONARY) {
        for (index = 0; index < variant->value.tuple.count; ++index) {
            size_t    next;
            CVariant* key = NULL;
            CVariant* ignored = NULL;
            if (c_variant_get_dict_entry (variant->value.tuple.children[index], &key, &ignored) != 0)
                return false;
            c_variant_unref (ignored);
            for (next = 0; next < index; ++next) {
                CVariant* previousKey = NULL;
                CVariant* previousValue = NULL;
                bool      equal;
                if (c_variant_get_dict_entry (variant->value.tuple.children[next], &previousKey, &previousValue) != 0) {
                    c_variant_unref (key);
                    return false;
                }
                equal = c_variant_key_equal (key, previousKey);
                c_variant_unref (previousKey);
                c_variant_unref (previousValue);
                if (equal) {
                    c_variant_unref (key);
                    return false;
                }
            }
            c_variant_unref (key);
        }
    }
    return true;
}

static CVariant* c_variant_normal_form_copy (const CVariant* variant)
{
    CVariant** children = NULL;
    CVariant*  result = NULL;
    size_t     count = 0;
    size_t     index;

    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (variant->type == C_VARIANT_TYPE_MAYBE) {
        if (variant->value.wrapper.child == NULL)
            return c_variant_new_maybe_empty (variant->value.wrapper.childType);
        result = c_variant_normal_form_copy (variant->value.wrapper.child);
        if (result == NULL)
            return NULL;
        {
            CVariant* wrapped = c_variant_new_maybe (result);
            c_variant_unref (result);
            return wrapped;
        }
    }
    if (variant->type == C_VARIANT_TYPE_VARIANT) {
        result = c_variant_normal_form_copy (variant->value.wrapper.child);
        if (result == NULL)
            return NULL;
        {
            CVariant* wrapped = c_variant_new_variant (result);
            c_variant_unref (result);
            return wrapped;
        }
    }
    if (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_ARRAY &&
        variant->type != C_VARIANT_TYPE_FIXED_ARRAY && variant->type != C_VARIANT_TYPE_DICT_ENTRY &&
        variant->type != C_VARIANT_TYPE_DICTIONARY)
        return c_variant_ref ((CVariant*)variant);
    count = variant->value.tuple.count;
    children = (CVariant**)c_calloc_array (count == 0 ? 1 : count, sizeof (*children));
    if (children == NULL)
        return NULL;
    if (variant->type == C_VARIANT_TYPE_DICTIONARY) {
        for (index = 0; index < count; ++index) {
            CVariant* entry = c_variant_normal_form_copy (variant->value.tuple.children[index]);
            CVariant* key = NULL;
            CVariant* ignoredValue = NULL;
            size_t    previous;
            bool      duplicate = false;

            if (entry == NULL || c_variant_get_dict_entry (entry, &key, &ignoredValue) != 0) {
                c_variant_unref (ignoredValue);
                c_variant_unref (entry);
                goto fail;
            }
            c_variant_unref (ignoredValue);
            for (previous = 0; previous < index; ++previous) {
                CVariant* previousKey = NULL;
                CVariant* previousValue = NULL;
                if (children[previous] != NULL &&
                    c_variant_get_dict_entry (children[previous], &previousKey, &previousValue) == 0) {
                    duplicate = c_variant_key_equal (key, previousKey);
                    c_variant_unref (previousKey);
                    c_variant_unref (previousValue);
                    if (duplicate)
                        break;
                }
            }
            c_variant_unref (key);
            if (duplicate) {
                c_variant_unref (entry);
                continue;
            }
            children[index] = entry;
        }
        {
            size_t     uniqueCount = 0;
            CVariant** compact = (CVariant**)c_calloc_array (count == 0 ? 1 : count, sizeof (*compact));
            if (compact == NULL)
                goto fail;
            for (index = 0; index < count; ++index)
                if (children[index] != NULL)
                    compact[uniqueCount++] = children[index];
            result = c_variant_new_dictionary (compact, uniqueCount);
            c_free (compact);
        }
    } else {
        for (index = 0; index < count; ++index) {
            children[index] = c_variant_normal_form_copy (variant->value.tuple.children[index]);
            if (children[index] == NULL)
                goto fail;
        }
        if (variant->type == C_VARIANT_TYPE_TUPLE)
            result = c_variant_new_tuple (children, count);
        else if (variant->type == C_VARIANT_TYPE_DICT_ENTRY)
            result = c_variant_new_dict_entry (children[0], children[1]);
        else if (variant->type == C_VARIANT_TYPE_FIXED_ARRAY)
            result = c_variant_new_fixed_array (children, count, variant->value.tuple.elementType);
        else {
            char* signature = c_variant_dup_type_signature (variant);
            result = signature == NULL
                         ? NULL
                         : c_variant_new_array_with_signature (children, count, signature + 1, strlen (signature) - 1);
            c_free (signature);
        }
    }
    for (index = 0; index < count; ++index)
        c_variant_unref (children[index]);
    c_free (children);
    return result;

fail:
    for (index = 0; index < count; ++index)
        c_variant_unref (children[index]);
    c_free (children);
    return NULL;
}

CVariant* c_variant_get_normal_form (const CVariant* variant)
{
    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_variant_is_normal_form (variant))
        return c_variant_ref ((CVariant*)variant);
    return c_variant_normal_form_copy (variant);
}

bool c_variant_equal (const CVariant* left, const CVariant* right)
{
    size_t index;
    size_t count;
    if (left == right)
        return true;
    if (left == NULL || right == NULL || left->type != right->type)
        return false;
    switch (left->type) {
    case C_VARIANT_TYPE_BOOLEAN:
        return left->value.booleanValue == right->value.booleanValue;
    case C_VARIANT_TYPE_BYTE:
        return left->value.byteValue == right->value.byteValue;
    case C_VARIANT_TYPE_INT16:
        return left->value.int16Value == right->value.int16Value;
    case C_VARIANT_TYPE_UINT16:
        return left->value.uint16Value == right->value.uint16Value;
    case C_VARIANT_TYPE_INT32:
    case C_VARIANT_TYPE_HANDLE:
        return left->value.int32Value == right->value.int32Value;
    case C_VARIANT_TYPE_UINT32:
        return left->value.uint32Value == right->value.uint32Value;
    case C_VARIANT_TYPE_INT64:
        return left->value.int64Value == right->value.int64Value;
    case C_VARIANT_TYPE_UINT64:
        return left->value.uint64Value == right->value.uint64Value;
    case C_VARIANT_TYPE_DOUBLE:
        return left->value.doubleValue == right->value.doubleValue;
    case C_VARIANT_TYPE_STRING:
    case C_VARIANT_TYPE_OBJECT_PATH:
    case C_VARIANT_TYPE_SIGNATURE:
        return strcmp (left->value.stringValue, right->value.stringValue) == 0;
    default:
        break;
    }
    if (left->type == C_VARIANT_TYPE_MAYBE || left->type == C_VARIANT_TYPE_VARIANT)
        return c_variant_equal (left->value.wrapper.child, right->value.wrapper.child) &&
               left->value.wrapper.childType == right->value.wrapper.childType;
    if (left->type == C_VARIANT_TYPE_DICT_ENTRY || left->type == C_VARIANT_TYPE_TUPLE ||
        left->type == C_VARIANT_TYPE_ARRAY || left->type == C_VARIANT_TYPE_FIXED_ARRAY) {
        if (left->value.tuple.count != right->value.tuple.count)
            return false;
        for (index = 0; index < left->value.tuple.count; ++index)
            if (!c_variant_equal (left->value.tuple.children[index], right->value.tuple.children[index]))
                return false;
        return true;
    }
    if (left->type == C_VARIANT_TYPE_DICTIONARY) {
        if (left->value.tuple.count != right->value.tuple.count ||
            left->value.tuple.keyType != right->value.tuple.keyType ||
            left->value.tuple.valueType != right->value.tuple.valueType)
            return false;
        for (index = 0; index < left->value.tuple.count; ++index) {
            CVariant *key = NULL, *value = NULL, *other = NULL;
            if (c_variant_get_dict_entry (left->value.tuple.children[index], &key, &value) != 0 ||
                c_variant_dictionary_lookup (right, key, &other) != 0 || other == NULL ||
                !c_variant_equal (value, other)) {
                if (key != NULL)
                    c_variant_unref (key);
                if (value != NULL)
                    c_variant_unref (value);
                if (other != NULL)
                    c_variant_unref (other);
                return false;
            }
            c_variant_unref (key);
            c_variant_unref (value);
            c_variant_unref (other);
        }
        return true;
    }
    if (c_variant_n_children (left, &count) != 0)
        return false;
    return count == 0;
}

uint64_t c_variant_hash (const CVariant* variant)
{
    uint64_t hash = 1469598103934665603ULL;
    size_t   index;
    if (variant == NULL)
        return 0;
    hash ^= variant->type;
    hash *= 1099511628211ULL;
    if (variant->type == C_VARIANT_TYPE_STRING || variant->type == C_VARIANT_TYPE_OBJECT_PATH ||
        variant->type == C_VARIANT_TYPE_SIGNATURE) {
        for (index = 0; variant->value.stringValue[index] != '\0'; ++index) {
            hash ^= (unsigned char)variant->value.stringValue[index];
            hash *= 1099511628211ULL;
        }
    } else if (variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
               variant->type == C_VARIANT_TYPE_FIXED_ARRAY || variant->type == C_VARIANT_TYPE_DICT_ENTRY ||
               variant->type == C_VARIANT_TYPE_DICTIONARY) {
        if (variant->type == C_VARIANT_TYPE_DICTIONARY) {
            for (index = 0; index < variant->value.tuple.count; ++index)
                hash ^= c_variant_hash (variant->value.tuple.children[index]);
        } else {
            for (index = 0; index < variant->value.tuple.count; ++index) {
                hash ^= c_variant_hash (variant->value.tuple.children[index]);
                hash *= 1099511628211ULL;
            }
        }
    } else if (variant->type == C_VARIANT_TYPE_MAYBE || variant->type == C_VARIANT_TYPE_VARIANT) {
        hash ^= c_variant_hash (variant->value.wrapper.child);
        hash *= 1099511628211ULL;
    } else {
        hash ^= variant->value.uint64Value;
        hash *= 1099511628211ULL;
    }
    return hash;
}

int c_variant_compare (const CVariant* left, const CVariant* right, int* result)
{
    if (left == NULL || right == NULL || result == NULL || left->type != right->type) {
        errno = EINVAL;
        return -1;
    }
    if (left->type == C_VARIANT_TYPE_STRING || left->type == C_VARIANT_TYPE_OBJECT_PATH ||
        left->type == C_VARIANT_TYPE_SIGNATURE)
        *result = strcmp (left->value.stringValue, right->value.stringValue);
    else if (left->type == C_VARIANT_TYPE_BOOLEAN)
        *result = (int)left->value.booleanValue - (int)right->value.booleanValue;
    else if (left->type == C_VARIANT_TYPE_DOUBLE)
        *result = left->value.doubleValue < right->value.doubleValue
                      ? -1
                      : left->value.doubleValue > right->value.doubleValue;
    else if (left->type == C_VARIANT_TYPE_INT64)
        *result =
            left->value.int64Value < right->value.int64Value ? -1 : left->value.int64Value > right->value.int64Value;
    else if (left->type == C_VARIANT_TYPE_UINT64)
        *result = left->value.uint64Value < right->value.uint64Value
                      ? -1
                      : left->value.uint64Value > right->value.uint64Value;
    else {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

int c_variant_n_children (const CVariant* variant, size_t* count)
{
    if (variant == NULL ||
        (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_ARRAY &&
         variant->type != C_VARIANT_TYPE_DICT_ENTRY && variant->type != C_VARIANT_TYPE_DICTIONARY &&
         variant->type != C_VARIANT_TYPE_FIXED_ARRAY && variant->type != C_VARIANT_TYPE_MAYBE &&
         variant->type != C_VARIANT_TYPE_VARIANT) ||
        count == NULL) {
        errno = EINVAL;
        return -1;
    }
    *count = variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
                     variant->type == C_VARIANT_TYPE_DICT_ENTRY || variant->type == C_VARIANT_TYPE_DICTIONARY ||
                     variant->type == C_VARIANT_TYPE_FIXED_ARRAY
                 ? variant->value.tuple.count
             : variant->value.wrapper.child == NULL ? 0
                                                    : 1;
    return 0;
}

int c_variant_get_child (const CVariant* variant, size_t index, CVariant** child)
{
    size_t count;

    if (variant == NULL ||
        (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_ARRAY &&
         variant->type != C_VARIANT_TYPE_DICT_ENTRY && variant->type != C_VARIANT_TYPE_DICTIONARY &&
         variant->type != C_VARIANT_TYPE_FIXED_ARRAY && variant->type != C_VARIANT_TYPE_MAYBE &&
         variant->type != C_VARIANT_TYPE_VARIANT) ||
        child == NULL) {
        errno = EINVAL;
        return -1;
    }
    count = variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY ||
                    variant->type == C_VARIANT_TYPE_DICT_ENTRY || variant->type == C_VARIANT_TYPE_DICTIONARY ||
                    variant->type == C_VARIANT_TYPE_FIXED_ARRAY
                ? variant->value.tuple.count
            : variant->value.wrapper.child == NULL ? 0
                                                   : 1;
    if (index >= count) {
        errno = EINVAL;
        return -1;
    }
    if (variant->type == C_VARIANT_TYPE_MAYBE || variant->type == C_VARIANT_TYPE_VARIANT) {
        if (variant->value.wrapper.child == NULL || index != 0) {
            errno = EINVAL;
            return -1;
        }
        *child = c_variant_ref (variant->value.wrapper.child);
    } else {
        *child = c_variant_ref (variant->value.tuple.children[index]);
    }
    return *child == NULL ? -1 : 0;
}

int c_variant_get_child_type (const CVariant* variant, size_t index, CVariantType* childType)
{
    size_t count;
    if (variant == NULL || childType == NULL || c_variant_n_children (variant, &count) != 0 || index >= count) {
        errno = EINVAL;
        return -1;
    }
    if (variant->type == C_VARIANT_TYPE_MAYBE || variant->type == C_VARIANT_TYPE_VARIANT)
        *childType = variant->value.wrapper.child == NULL ? variant->value.wrapper.childType
                                                          : variant->value.wrapper.child->type;
    else
        *childType = variant->value.tuple.children[index]->type;
    return 0;
}

const void* c_variant_get_data (CVariant* variant)
{
    unsigned char* data;
    size_t         size;

    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (variant->dataCache == NULL) {
        if (c_variant_to_binary (variant, &data, &size) != 0) {
            return NULL;
        }
        variant->dataCache = data;
        variant->dataCacheSize = size;
    }
    return variant->dataCache;
}

int c_variant_store (CVariant* variant, void* data, size_t capacity)
{
    const void* source;

    if (variant == NULL || (data == NULL && capacity != 0)) {
        errno = EINVAL;
        return -1;
    }
    source = c_variant_get_data (variant);
    if (source == NULL) {
        return -1;
    }
    if (capacity < variant->dataCacheSize) {
        errno = ENOSPC;
        return -1;
    }
    if (variant->dataCacheSize != 0) {
        memcpy (data, source, variant->dataCacheSize);
    }
    return 0;
}

int c_variant_get_data_as_bytes (CVariant* variant, CBytes** bytes)
{
    const void* data;

    if (variant == NULL || bytes == NULL) {
        errno = EINVAL;
        return -1;
    }
    data = c_variant_get_data (variant);
    if (data == NULL) {
        return -1;
    }
    *bytes = c_bytes_new (data, variant->dataCacheSize);
    return *bytes == NULL ? -1 : 0;
}

CVariant* c_variant_new_from_bytes (CBytes* bytes, size_t* errorOffset)
{
    if (bytes == NULL) {
        errno = EINVAL;
        if (errorOffset != NULL) {
            *errorOffset = 0;
        }
        return NULL;
    }
    return c_variant_new_from_data (c_string_view_from_data ((const char*)c_bytes_data (bytes), c_bytes_size (bytes)),
                                    errorOffset);
}

static CVariant* c_variant_byteswap_children (const CVariant* variant, CVariantType resultType)
{
    CVariant** children;
    CVariant*  result = NULL;
    size_t     index;
    size_t     count;

    count = variant->value.tuple.count;
    children = c_calloc_array (count, sizeof (*children));
    if (count != 0 && children == NULL) {
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        children[index] = c_variant_byteswap (variant->value.tuple.children[index]);
        if (children[index] == NULL) {
            while (index != 0) {
                c_variant_unref (children[--index]);
            }
            c_free (children);
            return NULL;
        }
    }
    if (resultType == C_VARIANT_TYPE_TUPLE) {
        result = c_variant_new_tuple (children, count);
    } else if (resultType == C_VARIANT_TYPE_ARRAY) {
        if (count == 0 && variant->declaredArrayElementSignature != NULL) {
            result = c_variant_new_array_with_signature (children, count, variant->declaredArrayElementSignature,
                                                         strlen (variant->declaredArrayElementSignature));
        } else {
            result = c_variant_new_array (children, count);
        }
    } else if (resultType == C_VARIANT_TYPE_DICT_ENTRY) {
        result = count == 2 ? c_variant_new_dict_entry (children[0], children[1]) : NULL;
    } else if (resultType == C_VARIANT_TYPE_DICTIONARY) {
        if (count == 0) {
            result = c_variant_new_empty_dictionary (variant->value.tuple.keyType, variant->value.tuple.valueType);
        } else {
            result = c_variant_new_dictionary (children, count);
        }
    } else if (resultType == C_VARIANT_TYPE_FIXED_ARRAY) {
        result = c_variant_new_fixed_array (children, count, variant->value.tuple.elementType);
    }
    for (index = 0; index < count; ++index) {
        c_variant_unref (children[index]);
    }
    c_free (children);
    return result;
}

CVariant* c_variant_byteswap (const CVariant* variant)
{
    CStringView stringValue;
    CVariant*   child;
    CVariant*   swappedChild;
    uint64_t    bits;
    double      doubleValue;

    if (variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    switch (variant->type) {
    case C_VARIANT_TYPE_BOOLEAN:
        return c_variant_new_boolean (variant->value.booleanValue);
    case C_VARIANT_TYPE_BYTE:
        return c_variant_new_byte (variant->value.byteValue);
    case C_VARIANT_TYPE_INT16:
        return c_variant_new_int16 ((int16_t)c_variant_byteswap_u16 ((uint16_t)variant->value.int16Value));
    case C_VARIANT_TYPE_UINT16:
        return c_variant_new_uint16 (c_variant_byteswap_u16 (variant->value.uint16Value));
    case C_VARIANT_TYPE_INT32:
        return c_variant_new_int32 ((int32_t)c_variant_byteswap_u32 ((uint32_t)variant->value.int32Value));
    case C_VARIANT_TYPE_UINT32:
        return c_variant_new_uint32 (c_variant_byteswap_u32 (variant->value.uint32Value));
    case C_VARIANT_TYPE_HANDLE:
        return c_variant_new_handle ((int32_t)c_variant_byteswap_u32 ((uint32_t)variant->value.handleValue));
    case C_VARIANT_TYPE_INT64:
        return c_variant_new_int64 ((int64_t)c_variant_byteswap_u64 ((uint64_t)variant->value.int64Value));
    case C_VARIANT_TYPE_UINT64:
        return c_variant_new_uint64 (c_variant_byteswap_u64 (variant->value.uint64Value));
    case C_VARIANT_TYPE_DOUBLE:
        memcpy (&bits, &variant->value.doubleValue, sizeof (bits));
        bits = c_variant_byteswap_u64 (bits);
        memcpy (&doubleValue, &bits, sizeof (doubleValue));
        return c_variant_new_double (doubleValue);
    case C_VARIANT_TYPE_STRING:
        stringValue = c_string_view_from_cstr (variant->value.stringValue);
        return c_variant_new_string (stringValue);
    case C_VARIANT_TYPE_OBJECT_PATH:
        stringValue = c_string_view_from_cstr (variant->value.stringValue);
        return c_variant_new_object_path (stringValue);
    case C_VARIANT_TYPE_SIGNATURE:
        stringValue = c_string_view_from_cstr (variant->value.stringValue);
        return c_variant_new_signature (stringValue);
    case C_VARIANT_TYPE_MAYBE:
        if (variant->value.wrapper.child == NULL) {
            return c_variant_new_maybe_empty (variant->value.wrapper.childType);
        }
        swappedChild = c_variant_byteswap (variant->value.wrapper.child);
        if (swappedChild == NULL) {
            return NULL;
        }
        child = c_variant_new_maybe (swappedChild);
        c_variant_unref (swappedChild);
        return child;
    case C_VARIANT_TYPE_VARIANT:
        swappedChild = c_variant_byteswap (variant->value.wrapper.child);
        if (swappedChild == NULL) {
            return NULL;
        }
        child = c_variant_new_variant (swappedChild);
        c_variant_unref (swappedChild);
        return child;
    case C_VARIANT_TYPE_TUPLE:
    case C_VARIANT_TYPE_ARRAY:
    case C_VARIANT_TYPE_DICT_ENTRY:
    case C_VARIANT_TYPE_DICTIONARY:
    case C_VARIANT_TYPE_FIXED_ARRAY:
        return c_variant_byteswap_children (variant, variant->type);
    default:
        errno = EINVAL;
        return NULL;
    }
}
