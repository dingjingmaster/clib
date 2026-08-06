#include "variant-builder.h"

#include "memory.h"
#include "variant-serialize.h"

#include <errno.h>
#include <stdarg.h>
#include <string.h>

struct _CVariantBuilder
{
    CVariantBuilderType type;
    CVariant**          values;
    size_t              size;
    size_t              capacity;
    CVariantType        elementType;
    CVariantType        keyType;
    CVariantType        valueType;
    CVariantTypeSpec*   signature;
    CVariantBuilder*    active;
};

static CVariantBuilder* c_variant_builder_active (CVariantBuilder* builder)
{
    while (builder != NULL && builder->active != NULL)
        builder = builder->active;
    return builder;
}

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
    c_variant_builder_free (builder->active);
    builder->active = NULL;
    c_variant_builder_clear (builder);
    c_variant_type_spec_free (builder->signature);
    c_free (builder);
}

int c_variant_builder_open (CVariantBuilder* builder, CVariantBuilderType type)
{
    CVariantBuilder* active;
    CVariantBuilder* child;
    if (builder == NULL || (type != C_VARIANT_BUILDER_TUPLE && type != C_VARIANT_BUILDER_ARRAY)) {
        errno = EINVAL;
        return -1;
    }
    active = c_variant_builder_active (builder);
    child = c_variant_builder_new (type);
    if (child == NULL)
        return -1;
    active->active = child;
    return 0;
}

int c_variant_builder_open_typed (CVariantBuilder* builder, CVariantBuilderType type, CVariantType elementType)
{
    CVariantBuilder* active;
    CVariantBuilder* child;
    if (builder == NULL || (type != C_VARIANT_BUILDER_DICT_ENTRY && type != C_VARIANT_BUILDER_FIXED_ARRAY) ||
        elementType == C_VARIANT_TYPE_INVALID) {
        errno = EINVAL;
        return -1;
    }
    active = c_variant_builder_active (builder);
    child = c_variant_builder_new_typed (type, elementType);
    if (child == NULL)
        return -1;
    active->active = child;
    return 0;
}

int c_variant_builder_close (CVariantBuilder* builder)
{
    CVariantBuilder* parent;
    CVariantBuilder* child;
    CVariant*        value;
    if (builder == NULL || builder->active == NULL) {
        errno = EINVAL;
        return -1;
    }
    parent = builder;
    while (parent->active != NULL && parent->active->active != NULL)
        parent = parent->active;
    child = parent->active;
    if (child->active != NULL) {
        errno = EBUSY;
        return -1;
    }
    value = c_variant_builder_end (child);
    if (value == NULL)
        return -1;
    parent->active = NULL;
    if (c_variant_builder_add (parent, value) != 0) {
        parent->active = child;
        c_variant_unref (value);
        return -1;
    }
    c_variant_unref (value);
    c_variant_builder_free (child);
    return 0;
}

CVariantBuilder* c_variant_builder_new_signature (const char* signature)
{
    CVariantBuilder*  builder;
    CVariantTypeSpec* type;
    CVariantTypeSpec* element;
    char              first;
    if (signature == NULL || (type = c_variant_type_spec_new (signature)) == NULL) {
        errno = EINVAL;
        return NULL;
    }
    first = c_variant_type_spec_get_string (type)[0];
    if (!c_variant_type_spec_is_definite (type) || (first != '(' && first != 'a' && first != '{')) {
        c_variant_type_spec_free (type);
        errno = EINVAL;
        return NULL;
    }
    builder = (CVariantBuilder*)c_calloc (1, sizeof (*builder));
    if (builder == NULL) {
        c_variant_type_spec_free (type);
        return NULL;
    }
    builder->signature = type;
    element = first == 'a' ? c_variant_type_spec_element (type) : NULL;
    builder->type = first == '(' ? C_VARIANT_BUILDER_TUPLE
                    : first == 'a' && element != NULL && c_variant_type_spec_is_dict_entry (element)
                        ? C_VARIANT_BUILDER_DICTIONARY
                    : first == '{' ? C_VARIANT_BUILDER_DICT_ENTRY
                                   : C_VARIANT_BUILDER_ARRAY;
    c_variant_type_spec_free (element);
    return builder;
}

static CVariantTypeSpec* c_variant_builder_expected_spec (const CVariantBuilder* builder)
{
    CVariantTypeSpec* expected;
    size_t            index;
    if (builder->signature == NULL)
        return NULL;
    if (builder->type == C_VARIANT_BUILDER_TUPLE) {
        expected = c_variant_type_spec_first (builder->signature);
        for (index = 0; expected != NULL && index < builder->size; ++index) {
            CVariantTypeSpec* next = c_variant_type_spec_next (expected);
            c_variant_type_spec_free (expected);
            expected = next;
        }
        return expected;
    }
    if (builder->type == C_VARIANT_BUILDER_ARRAY || builder->type == C_VARIANT_BUILDER_DICTIONARY)
        return c_variant_type_spec_element (builder->signature);
    if (builder->type == C_VARIANT_BUILDER_DICT_ENTRY) {
        if (builder->size == 0)
            return c_variant_type_spec_key (builder->signature);
        if (builder->size == 1)
            return c_variant_type_spec_value (builder->signature);
    }
    errno = EINVAL;
    return NULL;
}

static bool c_variant_builder_signature_matches (const CVariantBuilder* builder, CVariant* value)
{
    CVariantTypeSpec* expected;
    char*             actual;
    bool              match;
    if (builder->signature == NULL)
        return true;
    expected = c_variant_builder_expected_spec (builder);
    if (expected == NULL)
        return false;
    actual = c_variant_dup_type_signature (value);
    match = actual != NULL && strcmp (actual, c_variant_type_spec_get_string (expected)) == 0;
    c_free (actual);
    c_variant_type_spec_free (expected);
    return match;
}

int c_variant_builder_add (CVariantBuilder* builder, CVariant* value)
{
    CVariant** values;
    size_t     capacity;
    if (builder == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (builder->active != NULL)
        return c_variant_builder_add (builder->active, value);
    if (builder->signature != NULL && !c_variant_builder_signature_matches (builder, value)) {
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

int c_variant_builder_add_value (CVariantBuilder* builder, CVariant* value)
{
    return c_variant_builder_add (builder, value);
}

int c_variant_builder_add_format (CVariantBuilder* builder, const char* format, ...)
{
    va_list   arguments;
    CVariant* value;
    int       result;

    if (builder == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    va_start (arguments, format);
    value = c_variant_new_va (format, &arguments);
    va_end (arguments);
    if (value == NULL)
        return -1;
    result = c_variant_builder_add (builder, value);
    c_variant_unref (value);
    return result;
}

int c_variant_builder_add_parsed (CVariantBuilder* builder, const char* format, ...)
{
    va_list   arguments;
    CVariant* value;
    int       result;

    if (builder == NULL || format == NULL) {
        errno = EINVAL;
        return -1;
    }
    va_start (arguments, format);
    value = c_variant_new_parsed_va (format, &arguments);
    va_end (arguments);
    if (value == NULL)
        return -1;
    result = c_variant_builder_add (builder, value);
    c_variant_unref (value);
    return result;
}

CVariant* c_variant_builder_end (CVariantBuilder* builder)
{
    CVariant* result;
    if (builder == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (builder->active != NULL) {
        errno = EBUSY;
        return NULL;
    }
    if (builder->signature != NULL &&
        ((builder->type == C_VARIANT_BUILDER_TUPLE &&
          builder->size != c_variant_type_spec_n_items (builder->signature)) ||
         (builder->type == C_VARIANT_BUILDER_DICT_ENTRY && builder->size != 2) ||
         ((builder->type == C_VARIANT_BUILDER_ARRAY || builder->type == C_VARIANT_BUILDER_DICTIONARY) &&
          builder->size == 0))) {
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
