#include "strv-builder.h"

#include <clib/memory.h>
#include <clib/ref-count.h>
#include <clib/string-util.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

struct _CStrvBuilder
{
    CAtomicRefCount references;
    char**          values;
    size_t          size;
    size_t          capacity;
};

static int c_strv_builder_reserve (CStrvBuilder* builder, size_t capacity)
{
    char** values;

    if (capacity <= builder->capacity) {
        return 0;
    }
    values = (char**)c_realloc_array (builder->values, capacity, sizeof (*values));
    if (values == NULL) {
        errno = ENOMEM;
        return -1;
    }
    builder->values = values;
    builder->capacity = capacity;
    return 0;
}

CStrvBuilder* c_strv_builder_new (void)
{
    CStrvBuilder* builder;

    builder = (CStrvBuilder*)c_calloc (1, sizeof (*builder));
    if (builder == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    c_atomic_ref_count_init (&builder->references);
    return builder;
}

CStrvBuilder* c_strv_builder_ref (CStrvBuilder* builder)
{
    if (builder == NULL) {
        errno = EINVAL;
        return NULL;
    }
    c_atomic_ref_count_inc (&builder->references);
    return builder;
}

void c_strv_builder_unref (CStrvBuilder* builder)
{
    size_t index;

    if (builder == NULL || !c_atomic_ref_count_dec (&builder->references)) {
        return;
    }
    for (index = 0; index < builder->size; ++index) {
        c_free (builder->values[index]);
    }
    c_free (builder->values);
    c_free (builder);
}

int c_strv_builder_add_take (CStrvBuilder* builder, char* value)
{
    if (builder == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (builder->size == SIZE_MAX || c_strv_builder_reserve (builder, builder->size + 1) != 0) {
        if (builder->size == SIZE_MAX) {
            errno = EOVERFLOW;
        }
        return -1;
    }
    builder->values[builder->size++] = value;
    return 0;
}

int c_strv_builder_add (CStrvBuilder* builder, const char* value)
{
    char* copy;

    if (builder == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }
    copy = c_strdup (value);
    if (copy == NULL) {
        return -1;
    }
    if (c_strv_builder_add_take (builder, copy) != 0) {
        c_free (copy);
        return -1;
    }
    return 0;
}

int c_strv_builder_add_many (CStrvBuilder* builder, const char* const* values, size_t count)
{
    char** copies;
    size_t index;

    if (builder == NULL || (values == NULL && count != 0)) {
        errno = EINVAL;
        return -1;
    }
    copies = c_strv_copy (values, count);
    if (copies == NULL && count != 0) {
        return -1;
    }
    if (count > SIZE_MAX - builder->size || c_strv_builder_reserve (builder, builder->size + count) != 0) {
        if (count > SIZE_MAX - builder->size) {
            errno = EOVERFLOW;
        }
        c_strv_free (copies, count);
        return -1;
    }
    for (index = 0; index < count; ++index) {
        builder->values[builder->size++] = copies[index];
    }
    c_free (copies);
    return 0;
}

int c_strv_builder_end (CStrvBuilder* builder, char*** values, size_t* count)
{
    char** result;

    if (builder == NULL || values == NULL || count == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (builder->size == SIZE_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    result = (char**)c_realloc_array (builder->values, builder->size + 1, sizeof (*result));
    if (result == NULL && builder->size != 0) {
        errno = ENOMEM;
        return -1;
    }
    if (result == NULL) {
        result = (char**)c_calloc (1, sizeof (*result));
        if (result == NULL) {
            errno = ENOMEM;
            return -1;
        }
    }
    result[builder->size] = NULL;
    *values = result;
    *count = builder->size;
    builder->values = NULL;
    builder->size = 0;
    builder->capacity = 0;
    return 0;
}
