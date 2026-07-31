#include "bytes.h"

#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stddef.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
struct _CBytes
{
    void*               data;
    size_t              size;
    CAtomicRefCount     refCount;
    CBytesDestroyNotify destroy;
    void*               userData;
};
/* NOLINTEND(bugprone-reserved-identifier) */

static void c_bytes_free_data (void* data, size_t size, void* userData)
{
    (void)size;
    (void)userData;
    c_free (data);
}

static CBytes* c_bytes_new_internal (void* data, size_t size, CBytesDestroyNotify destroy, void* userData)
{
    CBytes* bytes = NULL;

    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }

    bytes = (CBytes*)c_malloc (sizeof (*bytes));
    if (bytes == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    bytes->data = data;
    bytes->size = size;
    bytes->destroy = destroy;
    bytes->userData = userData;
    c_atomic_ref_count_init (&bytes->refCount);
    return bytes;
}

CBytes* c_bytes_new (const void* data, size_t size)
{
    void*   copy = NULL;
    CBytes* bytes = NULL;

    if (data == NULL && size != 0) {
        errno = EINVAL;
        return NULL;
    }
    if (size != 0) {
        copy = c_memdup (data, size);
        if (copy == NULL) {
            return NULL;
        }
    }

    bytes = c_bytes_new_internal (copy, size, c_bytes_free_data, NULL);
    if (bytes == NULL) {
        c_free (copy);
    }
    return bytes;
}

CBytes* c_bytes_new_take (void* data, size_t size)
{
    return c_bytes_new_internal (data, size, c_bytes_free_data, NULL);
}

CBytes* c_bytes_new_static (const void* data, size_t size)
{
    return c_bytes_new_internal ((void*)data, size, NULL, NULL);
}

CBytes* c_bytes_new_with_destroy (void* data, size_t size, CBytesDestroyNotify destroy, void* userData)
{
    return c_bytes_new_internal (data, size, destroy, userData);
}

CBytes* c_bytes_ref (CBytes* bytes)
{
    c_atomic_ref_count_inc (&bytes->refCount);
    return bytes;
}

void c_bytes_unref (CBytes* bytes)
{
    if (c_atomic_ref_count_dec (&bytes->refCount)) {
        if (bytes->destroy != NULL) {
            bytes->destroy (bytes->data, bytes->size, bytes->userData);
        }
        c_free (bytes);
    }
}

const void* c_bytes_data (const CBytes* bytes)
{
    return bytes->data;
}

size_t c_bytes_size (const CBytes* bytes)
{
    return bytes->size;
}
