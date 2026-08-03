#include "variant-type.h"

#include <clib/memory.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

struct _CVariantTypeSpec
{
    char* signature;
    char* nextSignature;
};

static bool c_variant_type_basic (char value)
{
    return value == 'b' || value == 'y' || value == 'n' || value == 'q' || value == 'i' || value == 'u' ||
           value == 'x' || value == 't' || value == 'h' || value == 'd' || value == 's' || value == 'o' || value == 'g';
}

static bool c_variant_type_parse (const char* signature, const char* limit, size_t* offset, size_t depth,
                                  bool allowIndefinite)
{
    char value;

    if (depth > 64 || signature == NULL || (limit != NULL && signature + *offset >= limit) ||
        (limit == NULL && signature[*offset] == '\0'))
        return false;
    value = signature[(*offset)++];
    if (c_variant_type_basic (value) || value == 'v' ||
        (allowIndefinite && (value == '*' || value == '?' || value == 'r')))
        return true;
    if (value == 'm')
        return c_variant_type_parse (signature, limit, offset, depth + 1, allowIndefinite);
    if (value == 'a') {
        return c_variant_type_parse (signature, limit, offset, depth + 1, allowIndefinite);
    }
    if (value == '(') {
        while ((limit != NULL && signature + *offset < limit) || (limit == NULL && signature[*offset] != '\0')) {
            if (signature[*offset] == ')') {
                ++*offset;
                return true;
            }
            if (!c_variant_type_parse (signature, limit, offset, depth + 1, allowIndefinite))
                return false;
        }
        return false;
    }
    if (value == '{') {
        if (!c_variant_type_parse (signature, limit, offset, depth + 1, false) ||
            !c_variant_type_parse (signature, limit, offset, depth + 1, allowIndefinite))
            return false;
        if ((limit != NULL && signature + *offset >= limit) || (limit == NULL && signature[*offset] != '}') ||
            signature[*offset] != '}')
            return false;
        ++*offset;
        return true;
    }
    return false;
}

static CVariantTypeSpec* c_variant_type_spec_new_range (const char* signature, size_t size)
{
    CVariantTypeSpec* type;

    type = (CVariantTypeSpec*)c_malloc (sizeof (*type));
    if (type == NULL) {
        return NULL;
    }
    type->signature = (char*)c_malloc (size + 1);
    if (type->signature == NULL) {
        c_free (type);
        return NULL;
    }
    memcpy (type->signature, signature, size);
    type->signature[size] = '\0';
    type->nextSignature = NULL;
    return type;
}

static CVariantTypeSpec* c_variant_type_spec_new_with_next (const char* signature, size_t size, const char* next,
                                                            size_t nextSize)
{
    CVariantTypeSpec* type = c_variant_type_spec_new_range (signature, size);
    if (type == NULL)
        return NULL;
    if (next != NULL) {
        type->nextSignature = (char*)c_malloc (nextSize + 1);
        if (type->nextSignature == NULL) {
            c_variant_type_spec_free (type);
            return NULL;
        }
        memcpy (type->nextSignature, next, nextSize);
        type->nextSignature[nextSize] = '\0';
    }
    return type;
}

CVariantTypeSpec* c_variant_type_spec_new (const char* signature)
{
    size_t offset = 0;
    if (!c_variant_type_parse (signature, NULL, &offset, 0, true) || signature[offset] != '\0') {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_new_range (signature, offset);
}

CVariantTypeSpec* c_variant_type_spec_copy (const CVariantTypeSpec* type)
{
    if (type == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_new_with_next (type->signature, strlen (type->signature), type->nextSignature,
                                              type->nextSignature == NULL ? 0 : strlen (type->nextSignature));
}

void c_variant_type_spec_free (CVariantTypeSpec* type)
{
    if (type != NULL) {
        c_free (type->signature);
        c_free (type->nextSignature);
        c_free (type);
    }
}

const char* c_variant_type_spec_get_string (const CVariantTypeSpec* type)
{
    return type == NULL ? NULL : type->signature;
}

char* c_variant_type_spec_dup_string (const CVariantTypeSpec* type)
{
    if (type == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_strdup (type->signature);
}

bool c_variant_type_string_is_valid (const char* signature)
{
    size_t offset = 0;
    return c_variant_type_parse (signature, NULL, &offset, 0, true) && signature[offset] == '\0';
}

bool c_variant_type_string_scan (const char* signature, const char* limit, const char** end)
{
    size_t offset = 0;
    if (signature == NULL || end == NULL || !c_variant_type_parse (signature, limit, &offset, 0, true)) {
        errno = EINVAL;
        return false;
    }
    *end = signature + offset;
    return true;
}

static char c_variant_type_first_char (const CVariantTypeSpec* type)
{
    return type == NULL || type->signature == NULL ? '\0' : type->signature[0];
}

bool c_variant_type_spec_is_definite (const CVariantTypeSpec* type)
{
    return type != NULL && strchr (type->signature, '*') == NULL && strchr (type->signature, '?') == NULL &&
           strchr (type->signature, 'r') == NULL;
}

bool c_variant_type_spec_is_basic (const CVariantTypeSpec* type)
{
    return c_variant_type_basic (c_variant_type_first_char (type));
}

bool c_variant_type_spec_is_maybe (const CVariantTypeSpec* type)
{
    return c_variant_type_first_char (type) == 'm';
}

bool c_variant_type_spec_is_array (const CVariantTypeSpec* type)
{
    return c_variant_type_first_char (type) == 'a';
}

bool c_variant_type_spec_is_tuple (const CVariantTypeSpec* type)
{
    return c_variant_type_first_char (type) == '(';
}

bool c_variant_type_spec_is_dict_entry (const CVariantTypeSpec* type)
{
    return c_variant_type_first_char (type) == '{';
}

bool c_variant_type_spec_is_variant (const CVariantTypeSpec* type)
{
    return c_variant_type_first_char (type) == 'v';
}

bool c_variant_type_spec_is_container (const CVariantTypeSpec* type)
{
    return type != NULL && (c_variant_type_spec_is_maybe (type) || c_variant_type_spec_is_array (type) ||
                            c_variant_type_spec_is_tuple (type) || c_variant_type_spec_is_dict_entry (type) ||
                            c_variant_type_spec_is_variant (type));
}

bool c_variant_type_spec_equal (const CVariantTypeSpec* left, const CVariantTypeSpec* right)
{
    return left != NULL && right != NULL && c_str_equal (left->signature, right->signature);
}

size_t c_variant_type_spec_hash (const CVariantTypeSpec* type)
{
    size_t               hash = 1469598103934665603ULL;
    const unsigned char* text;
    if (type == NULL)
        return 0;
    for (text = (const unsigned char*)type->signature; *text != '\0'; ++text)
        hash = (hash ^ *text) * 1099511628211ULL;
    return hash;
}

static bool c_variant_type_subtype (const char* type, const char* superType)
{
    size_t typeOffset = 0;
    size_t superOffset = 0;
    char   typeChar;
    char   superChar;
    if (!c_variant_type_parse (type, NULL, &typeOffset, 0, true) || type[typeOffset] != '\0' ||
        !c_variant_type_parse (superType, NULL, &superOffset, 0, true) || superType[superOffset] != '\0')
        return false;
    typeChar = type[0];
    superChar = superType[0];
    if (superChar == '*' || (superChar == '?' && c_variant_type_basic (typeChar)) ||
        (superChar == 'r' && (typeChar == '(' || typeChar == '{')))
        return true;
    if (typeChar != superChar)
        return false;
    if (typeChar == 'a' || typeChar == 'm')
        return c_variant_type_subtype (type + 1, superType + 1);
    if (typeChar == '(' || typeChar == '{') {
        size_t typeAt = 1;
        size_t superAt = 1;
        while (type[typeAt] != ')' && type[typeAt] != '}') {
            size_t typeEnd = typeAt;
            size_t superEnd = superAt;
            if (!c_variant_type_parse (type, NULL, &typeEnd, 0, true) ||
                !c_variant_type_parse (superType, NULL, &superEnd, 0, true) ||
                !c_variant_type_subtype (type + typeAt, superType + superAt))
                return false;
            typeAt = typeEnd;
            superAt = superEnd;
        }
        return type[typeAt] == superType[superAt];
    }
    return true;
}

bool c_variant_type_spec_is_subtype_of (const CVariantTypeSpec* type, const CVariantTypeSpec* superType)
{
    return type != NULL && superType != NULL && c_variant_type_subtype (type->signature, superType->signature);
}

static CVariantTypeSpec* c_variant_type_child (const CVariantTypeSpec* type, size_t start, size_t end, size_t next,
                                               size_t nextEnd)
{
    return c_variant_type_spec_new_with_next (type->signature + start, end - start,
                                              next == 0 ? NULL : type->signature + next,
                                              next == 0 ? 0 : nextEnd - next);
}

CVariantTypeSpec* c_variant_type_spec_element (const CVariantTypeSpec* type)
{
    size_t start = 1;
    size_t end = start;
    if (type == NULL || (type->signature[0] != 'a' && type->signature[0] != 'm') ||
        !c_variant_type_parse (type->signature, NULL, &end, 0, true)) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_child (type, start, end, 0, 0);
}

CVariantTypeSpec* c_variant_type_spec_first (const CVariantTypeSpec* type)
{
    size_t start = 1;
    size_t end = start;
    size_t next = start;
    size_t nextEnd;
    if (type == NULL || (type->signature[0] != '(' && type->signature[0] != '{') || type->signature[1] == ')' ||
        type->signature[1] == '}') {
        errno = EINVAL;
        return NULL;
    }
    if (!c_variant_type_parse (type->signature, NULL, &end, 0, true))
        return NULL;
    nextEnd = end;
    if (!c_variant_type_parse (type->signature, NULL, &nextEnd, 0, true))
        return NULL;
    next = end;
    if (type->signature[next] == ')' || type->signature[next] == '}')
        next = 0;
    return c_variant_type_child (type, start, end, next, next == 0 ? 0 : strlen (type->signature));
}

CVariantTypeSpec* c_variant_type_spec_next (const CVariantTypeSpec* type)
{
    size_t end = 0;
    if (type == NULL || type->nextSignature == NULL ||
        !c_variant_type_parse (type->nextSignature, NULL, &end, 0, true)) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_new_range (type->nextSignature, end);
}

size_t c_variant_type_spec_n_items (const CVariantTypeSpec* type)
{
    size_t offset = 1;
    size_t count = 0;
    if (type == NULL || (type->signature[0] != '(' && type->signature[0] != '{')) {
        errno = EINVAL;
        return 0;
    }
    while (type->signature[offset] != ')' && type->signature[offset] != '}') {
        if (!c_variant_type_parse (type->signature, NULL, &offset, 0, true)) {
            errno = EINVAL;
            return 0;
        }
        ++count;
    }
    return count;
}

CVariantTypeSpec* c_variant_type_spec_key (const CVariantTypeSpec* type)
{
    if (type == NULL || type->signature[0] != '{') {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_child (type, 1, 2, 0, 0);
}

CVariantTypeSpec* c_variant_type_spec_value (const CVariantTypeSpec* type)
{
    size_t keyEnd = 1;
    size_t valueEnd = 1;
    if (type == NULL || type->signature[0] != '{' || !c_variant_type_parse (type->signature, NULL, &keyEnd, 0, false)) {
        errno = EINVAL;
        return NULL;
    }
    valueEnd = keyEnd;
    if (!c_variant_type_parse (type->signature, NULL, &valueEnd, 0, true)) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_child (type, keyEnd, valueEnd, 0, 0);
}

static CVariantTypeSpec* c_variant_type_spec_concat (const char* prefix, const CVariantTypeSpec* first,
                                                     const CVariantTypeSpec* second)
{
    size_t            prefixSize = strlen (prefix);
    size_t            firstSize = first == NULL ? 0 : strlen (first->signature);
    size_t            secondSize = second == NULL ? 0 : strlen (second->signature);
    char*             signature = (char*)c_malloc (prefixSize + firstSize + secondSize + 2);
    CVariantTypeSpec* result;
    if (signature == NULL)
        return NULL;
    memcpy (signature, prefix, prefixSize);
    if (first != NULL)
        memcpy (signature + prefixSize, first->signature, firstSize);
    if (second != NULL)
        memcpy (signature + prefixSize + firstSize, second->signature, secondSize);
    signature[prefixSize + firstSize + secondSize] = prefix[0] == '(' ? ')' : (prefix[0] == '{' ? '}' : '\0');
    signature[prefixSize + firstSize + secondSize + (prefix[0] == 'a' || prefix[0] == 'm' ? 0 : 1)] = '\0';
    result = c_variant_type_spec_new (signature);
    c_free (signature);
    return result;
}

CVariantTypeSpec* c_variant_type_spec_new_array (const CVariantTypeSpec* element)
{
    if (element == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_concat ("a", element, NULL);
}

CVariantTypeSpec* c_variant_type_spec_new_maybe (const CVariantTypeSpec* element)
{
    if (element == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_concat ("m", element, NULL);
}

CVariantTypeSpec* c_variant_type_spec_new_tuple (const CVariantTypeSpec* const* items, size_t count)
{
    size_t            index;
    size_t            size = 3;
    char*             signature;
    size_t            offset = 1;
    CVariantTypeSpec* result;
    if (count != 0 && items == NULL) {
        errno = EINVAL;
        return NULL;
    }
    for (index = 0; index < count; ++index) {
        if (items[index] == NULL || strlen (items[index]->signature) > SIZE_MAX - size) {
            errno = EINVAL;
            return NULL;
        }
        size += strlen (items[index]->signature);
    }
    signature = (char*)c_malloc (size);
    if (signature == NULL)
        return NULL;
    signature[0] = '(';
    for (index = 0; index < count; ++index) {
        size_t itemSize = strlen (items[index]->signature);
        memcpy (signature + offset, items[index]->signature, itemSize);
        offset += itemSize;
    }
    signature[offset++] = ')';
    signature[offset] = '\0';
    result = c_variant_type_spec_new (signature);
    c_free (signature);
    return result;
}

CVariantTypeSpec* c_variant_type_spec_new_dict_entry (const CVariantTypeSpec* key, const CVariantTypeSpec* value)
{
    if (key == NULL || value == NULL || !c_variant_type_spec_is_basic (key)) {
        errno = EINVAL;
        return NULL;
    }
    return c_variant_type_spec_concat ("{", key, value);
}
