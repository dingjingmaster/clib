#include "variant.h"

#include "memory.h"
#include "utf8.h"

#include <errno.h>
#include <string.h>

struct _CVariant
{
    uint32_t     references;
    CVariantType type;
    union
    {
        bool     booleanValue;
        double   doubleValue;
        int64_t  int64Value;
        uint64_t uint64Value;
        char*    stringValue;
        struct
        {
            CVariant** children;
            size_t     count;
        } tuple;
    } value;
};

static CVariant* c_variant_alloc (CVariantType type)
{
    CVariant* variant = c_malloc (sizeof (*variant));
    if (variant == NULL)
        return NULL;
    variant->references = 1;
    variant->type = type;
    memset (&variant->value, 0, sizeof (variant->value));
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

void c_variant_unref (CVariant* variant)
{
    if (variant == NULL)
        return;
    if (--variant->references != 0)
        return;
    if (variant->type == C_VARIANT_TYPE_STRING)
        c_free (variant->value.stringValue);
    if (variant->type == C_VARIANT_TYPE_TUPLE || variant->type == C_VARIANT_TYPE_ARRAY) {
        size_t index;
        for (index = 0; index < variant->value.tuple.count; ++index)
            c_variant_unref (variant->value.tuple.children[index]);
        c_free (variant->value.tuple.children);
    }
    c_free (variant);
}

CVariantType c_variant_type (const CVariant* variant)
{
    return variant == NULL ? C_VARIANT_TYPE_INVALID : variant->type;
}

static int c_variant_check (const CVariant* variant, CVariantType type, void* output)
{
    if (variant == NULL || variant->type != type || output == NULL) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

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

int c_variant_get_string (const CVariant* variant, CStringView* value)
{
    if (c_variant_check (variant, C_VARIANT_TYPE_STRING, value) != 0)
        return -1;
    *value = c_string_view_from_cstr (variant->value.stringValue);
    return 0;
}

int c_variant_n_children (const CVariant* variant, size_t* count)
{
    if (variant == NULL || (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_ARRAY) ||
        count == NULL) {
        errno = EINVAL;
        return -1;
    }
    *count = variant->value.tuple.count;
    return 0;
}

int c_variant_get_child (const CVariant* variant, size_t index, CVariant** child)
{
    if (variant == NULL || (variant->type != C_VARIANT_TYPE_TUPLE && variant->type != C_VARIANT_TYPE_ARRAY) ||
        child == NULL || index >= variant->value.tuple.count) {
        errno = EINVAL;
        return -1;
    }
    *child = c_variant_ref (variant->value.tuple.children[index]);
    return *child == NULL ? -1 : 0;
}
