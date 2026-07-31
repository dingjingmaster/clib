#include "bytes.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
struct _CBytes
{
    void*               data;
    size_t              size;
    CAtomicRefCount     refCount;
    CBytesDestroyNotify destroy;
    void*               userData;
    CBytes*             root;
};
/* NOLINTEND(bugprone-reserved-identifier) */

static void c_bytes_free_data (void* data, size_t size, void* userData)
{
    (void)size;
    (void)userData;
    c_free (data);
}

static void c_bytes_unref_root (void* data, size_t size, void* userData)
{
    (void)data;
    (void)size;
    c_bytes_unref ((CBytes*)userData);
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
    bytes->root = NULL;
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

CBytes* c_bytes_slice (CBytes* bytes, size_t offset, size_t length)
{
    const unsigned char* base = (const unsigned char*)bytes->data;
    CBytes*              root = bytes->root == NULL ? bytes : bytes->root;
    CBytes*              slice = NULL;
    void*                data = NULL;

    if (offset > bytes->size || length > bytes->size - offset) {
        errno = ERANGE;
        return NULL;
    }
    if (offset == 0 && length == bytes->size) {
        return c_bytes_ref (bytes);
    }
    if (base != NULL) {
        data = (void*)(base + offset);
    }

    slice = c_bytes_new_internal (data, length, c_bytes_unref_root, root);
    if (slice != NULL) {
        slice->root = c_bytes_ref (root);
        slice->userData = slice->root;
    }
    return slice;
}

const void* c_bytes_region (const CBytes* bytes, size_t elementSize, size_t offset, size_t count)
{
    const unsigned char* base = (const unsigned char*)bytes->data;
    size_t               regionSize = 0;
    size_t               endOffset = 0;

    if (elementSize == 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_multiply_checked (elementSize, count, &regionSize) != 0 ||
        c_size_add_checked (offset, regionSize, &endOffset) != 0) {
        errno = ERANGE;
        return NULL;
    }
    if (endOffset > bytes->size) {
        errno = ERANGE;
        return NULL;
    }
    if (base == NULL) {
        return NULL;
    }
    return base + offset;
}

size_t c_bytes_hash (const CBytes* bytes)
{
    const unsigned char* data = (const unsigned char*)bytes->data;
    uint32_t             hash = UINT32_C (2166136261);
    size_t               index = 0;

    for (index = 0; index < bytes->size; ++index) {
        hash ^= data[index];
        hash *= UINT32_C (16777619);
    }
    return (size_t)hash;
}

bool c_bytes_equal (const CBytes* left, const CBytes* right)
{
    return left->size == right->size && (left->size == 0 || memcmp (left->data, right->data, left->size) == 0);
}

int c_bytes_compare (const CBytes* left, const CBytes* right)
{
    size_t commonSize = left->size < right->size ? left->size : right->size;
    int    result = 0;

    if (commonSize != 0) {
        result = memcmp (left->data, right->data, commonSize);
    }
    if (result != 0) {
        return result;
    }
    if (left->size < right->size) {
        return -1;
    }
    if (left->size > right->size) {
        return 1;
    }
    return 0;
}

int c_bytes_unref_to_data (CBytes* bytes, void** data, size_t* size)
{
    void*  result = NULL;
    size_t resultSize = 0;

    if (data == NULL || size == NULL) {
        errno = EINVAL;
        return -1;
    }

    resultSize = bytes->size;
    if (c_atomic_ref_count_compare (&bytes->refCount, 1) && bytes->destroy == c_bytes_free_data) {
        result = bytes->data;
        c_free (bytes);
    } else {
        result = c_memdup (bytes->data, bytes->size);
        if (result == NULL && bytes->size != 0) {
            return -1;
        }
        c_bytes_unref (bytes);
    }

    *data = result;
    *size = resultSize;
    return 0;
}
