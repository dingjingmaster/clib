#include "variant-iterator.h"

#include "memory.h"

#include <errno.h>
#include <stdarg.h>

struct _CVariantIterator
{
    CVariant* variant;
    size_t    index;
    size_t    count;
};

CVariantIterator* c_variant_iterator_new (const CVariant* variant)
{
    CVariantIterator* iterator;

    if (variant == NULL ||
        (c_variant_type (variant) != C_VARIANT_TYPE_TUPLE && c_variant_type (variant) != C_VARIANT_TYPE_ARRAY &&
         c_variant_type (variant) != C_VARIANT_TYPE_DICT_ENTRY &&
         c_variant_type (variant) != C_VARIANT_TYPE_DICTIONARY &&
         c_variant_type (variant) != C_VARIANT_TYPE_FIXED_ARRAY && c_variant_type (variant) != C_VARIANT_TYPE_MAYBE &&
         c_variant_type (variant) != C_VARIANT_TYPE_VARIANT)) {
        errno = EINVAL;
        return NULL;
    }
    iterator = c_calloc (1, sizeof (*iterator));
    if (iterator == NULL)
        return NULL;
    iterator->variant = c_variant_ref ((CVariant*)variant);
    if (iterator->variant == NULL) {
        c_free (iterator);
        return NULL;
    }
    if (c_variant_n_children (variant, &iterator->count) != 0) {
        c_variant_unref (iterator->variant);
        c_free (iterator);
        return NULL;
    }
    return iterator;
}

int c_variant_iterator_init (CVariantIterator** iterator, const CVariant* variant)
{
    CVariantIterator* result;

    if (iterator == NULL) {
        errno = EINVAL;
        return -1;
    }
    result = c_variant_iterator_new (variant);
    if (result == NULL)
        return -1;
    *iterator = result;
    return 0;
}

void c_variant_iterator_free (CVariantIterator* iterator)
{
    if (iterator == NULL)
        return;
    c_variant_unref (iterator->variant);
    c_free (iterator);
}

CVariantIterator* c_variant_iterator_copy (const CVariantIterator* iterator)
{
    CVariantIterator* copy;
    if (iterator == NULL || iterator->variant == NULL) {
        errno = EINVAL;
        return NULL;
    }
    copy = (CVariantIterator*)c_calloc (1, sizeof (*copy));
    if (copy == NULL)
        return NULL;
    copy->variant = c_variant_ref (iterator->variant);
    if (copy->variant == NULL) {
        c_free (copy);
        return NULL;
    }
    copy->index = iterator->index;
    copy->count = iterator->count;
    return copy;
}

size_t c_variant_iterator_n_children (const CVariantIterator* iterator)
{
    if (iterator == NULL) {
        errno = EINVAL;
        return 0;
    }
    return iterator->count;
}

int c_variant_iterator_next (CVariantIterator* iterator, CVariant** child, bool* hasChild)
{
    if (iterator == NULL || iterator->variant == NULL || hasChild == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (iterator->index == iterator->count) {
        *hasChild = false;
        return 0;
    }
    if (child != NULL && c_variant_get_child (iterator->variant, iterator->index, child) != 0)
        return -1;
    ++iterator->index;
    *hasChild = true;
    return 0;
}

CVariant* c_variant_iterator_next_value (CVariantIterator* iterator)
{
    CVariant* child = NULL;
    bool      hasChild = false;

    if (c_variant_iterator_next (iterator, &child, &hasChild) != 0)
        return NULL;
    return hasChild ? child : NULL;
}

static int c_variant_iterator_next_va (CVariantIterator* iterator, const char* format, bool* hasChild,
                                       va_list* arguments)
{
    CVariant* child = NULL;

    if (format == NULL || arguments == NULL || hasChild == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (c_variant_iterator_next (iterator, &child, hasChild) != 0)
        return -1;
    if (!*hasChild)
        return 0;
    if (c_variant_get_va (child, format, arguments) != 0) {
        c_variant_unref (child);
        return -1;
    }
    c_variant_unref (child);
    return 0;
}

int c_variant_iterator_next_format (CVariantIterator* iterator, const char* format, bool* hasChild, ...)
{
    va_list arguments;
    int     result;

    va_start (arguments, hasChild);
    result = c_variant_iterator_next_va (iterator, format, hasChild, &arguments);
    va_end (arguments);
    return result;
}

int c_variant_iterator_loop (CVariantIterator* iterator, const char* format, bool* hasChild, ...)
{
    va_list arguments;
    int     result;

    va_start (arguments, hasChild);
    result = c_variant_iterator_next_va (iterator, format, hasChild, &arguments);
    va_end (arguments);
    return result;
}
