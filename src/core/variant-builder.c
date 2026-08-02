#include "variant-builder.h"

#include "memory.h"

#include <errno.h>

struct _CVariantBuilder
{
    CVariantBuilderType type;
    CVariant**          values;
    size_t              size;
    size_t              capacity;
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
    if (builder->type == C_VARIANT_BUILDER_ARRAY && builder->size != 0 &&
        c_variant_type (builder->values[0]) != c_variant_type (value)) {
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
    result = builder->type == C_VARIANT_BUILDER_TUPLE ? c_variant_new_tuple (builder->values, builder->size)
                                                      : c_variant_new_array (builder->values, builder->size);
    if (result == NULL)
        return NULL;
    c_variant_builder_clear (builder);
    return result;
}
