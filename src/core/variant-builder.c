#include "variant-builder.h"

#include "memory.h"

#include <errno.h>

struct _CVariantBuilder
{
    CVariantBuilderType type;
    CVariant**          values;
    size_t              size;
    size_t              capacity;
    CVariantType        elementType;
    CVariantType        keyType;
    CVariantType        valueType;
};

static void c_variant_builder_clear (CVariantBuilder* builder)
{
    size_t index;
    for (index = 0; index < builder->size; ++index)
        c_variant_unref (builder->values[index]);
    c_free (builder->values);
    builder->values = NULL;
    builder->size = 0;
    builder->capacity = 0;
}

CVariantBuilder* c_variant_builder_new (CVariantBuilderType type)
{
    CVariantBuilder* builder;
    if (type != C_VARIANT_BUILDER_TUPLE && type != C_VARIANT_BUILDER_ARRAY) {
        errno = EINVAL;
        return NULL;
    }
    builder = c_calloc (1, sizeof (*builder));
    if (builder != NULL)
        builder->type = type;
    return builder;
}

CVariantBuilder* c_variant_builder_new_typed (CVariantBuilderType type, CVariantType elementType)
{
    CVariantBuilder* builder;
    if ((type != C_VARIANT_BUILDER_DICT_ENTRY && type != C_VARIANT_BUILDER_FIXED_ARRAY) ||
        elementType == C_VARIANT_TYPE_INVALID) {
        errno = EINVAL;
        return NULL;
    }
    builder = c_calloc (1, sizeof (*builder));
    if (builder != NULL) {
        builder->type = type;
        builder->elementType = elementType;
    }
    return builder;
}

CVariantBuilder* c_variant_builder_new_dictionary (CVariantType keyType, CVariantType valueType)
{
    CVariantBuilder* builder = c_calloc (1, sizeof (*builder));
    if (builder == NULL)
        return NULL;
    builder->type = C_VARIANT_BUILDER_DICTIONARY;
    builder->keyType = keyType;
    builder->valueType = valueType;
    return builder;
}

void c_variant_builder_free (CVariantBuilder* builder)
{
    if (builder == NULL)
        return;
    c_variant_builder_clear (builder);
    c_free (builder);
}

int c_variant_builder_add (CVariantBuilder* builder, CVariant* value)
{
    CVariant** values;
    size_t     capacity;
    if (builder == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if ((builder->type == C_VARIANT_BUILDER_ARRAY && builder->size != 0 &&
         c_variant_type (builder->values[0]) != c_variant_type (value)) ||
        (builder->type == C_VARIANT_BUILDER_FIXED_ARRAY && c_variant_type (value) != builder->elementType) ||
        (builder->type == C_VARIANT_BUILDER_DICT_ENTRY && builder->size == 2) ||
        (builder->type == C_VARIANT_BUILDER_DICTIONARY &&
         (c_variant_type (value) != C_VARIANT_TYPE_DICT_ENTRY ||
          (builder->size != 0 && c_variant_type (value) != c_variant_type (builder->values[0]))))) {
        errno = EINVAL;
        return -1;
    }
    if (builder->size == builder->capacity) {
        capacity = builder->capacity == 0 ? 4 : builder->capacity * 2;
        if (capacity < builder->capacity) {
            errno = EOVERFLOW;
            return -1;
        }
        values = c_realloc_array (builder->values, capacity, sizeof (*values));
        if (values == NULL)
            return -1;
        builder->values = values;
        builder->capacity = capacity;
    }
    values = builder->values;
    values[builder->size] = c_variant_ref (value);
    if (values[builder->size] == NULL)
        return -1;
    ++builder->size;
    return 0;
}

CVariant* c_variant_builder_end (CVariantBuilder* builder)
{
    CVariant* result;
    if (builder == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (builder->type == C_VARIANT_BUILDER_TUPLE)
        result = c_variant_new_tuple (builder->values, builder->size);
    else if (builder->type == C_VARIANT_BUILDER_ARRAY)
        result = c_variant_new_array (builder->values, builder->size);
    else if (builder->type == C_VARIANT_BUILDER_DICT_ENTRY) {
        if (builder->size != 2) {
            errno = EINVAL;
            return NULL;
        }
        result = c_variant_new_dict_entry (builder->values[0], builder->values[1]);
    } else if (builder->type == C_VARIANT_BUILDER_DICTIONARY)
        result = c_variant_new_dictionary (builder->values, builder->size);
    else
        result = c_variant_new_fixed_array (builder->values, builder->size, builder->elementType);
    if (result == NULL)
        return NULL;
    c_variant_builder_clear (builder);
    return result;
}
