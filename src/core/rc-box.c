#include "rc-box.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include <errno.h>
#include <stdint.h>
#include <string.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C tag format. */
typedef struct _CRcBoxFields CRcBoxFields;
typedef union _CRcBoxHeader  CRcBoxHeader;

struct _CRcBoxFields
{
    size_t    size;
    CRefCount refCount;
};

union _CRcBoxHeader
{
    CRcBoxFields fields;
    /* cppcheck-suppress unusedStructMember
     * This member gives the header C99 long double alignment. */
    long double longDoubleAlignment;
    /* cppcheck-suppress unusedStructMember
     * This member gives the header C99 pointer alignment. */
    void* pointerAlignment;
    /* cppcheck-suppress unusedStructMember
     * This member gives the header C99 uint64_t alignment. */
    uint64_t uint64Alignment;
};
/* NOLINTEND(bugprone-reserved-identifier) */

static CRcBoxHeader* c_rc_box_header (const void* box)
{
    return ((CRcBoxHeader*)box) - 1;
}

static void* c_rc_box_alloc_internal (size_t size, bool atomic, bool zero)
{
    CRcBoxHeader* header = NULL;
    size_t        allocationSize = 0;

    if (size == 0) {
        errno = EINVAL;
        return NULL;
    }
    if (c_size_add_checked (sizeof (*header), size, &allocationSize) != 0) {
        return NULL;
    }

    if (zero) {
        header = (CRcBoxHeader*)c_calloc (1, allocationSize);
    } else {
        header = (CRcBoxHeader*)c_malloc (allocationSize);
    }
    if (header == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    header->fields.size = size;
    if (atomic) {
        c_atomic_ref_count_init (&header->fields.refCount);
    } else {
        c_ref_count_init (&header->fields.refCount);
    }
    return header + 1;
}

static void* c_rc_box_duplicate_internal (const void* data, size_t size, bool atomic)
{
    void* box = NULL;

    if (data == NULL) {
        errno = EINVAL;
        return NULL;
    }

    box = c_rc_box_alloc_internal (size, atomic, false);
    if (box != NULL) {
        memcpy (box, data, size);
    }
    return box;
}

void* c_rc_box_alloc (size_t size)
{
    return c_rc_box_alloc_internal (size, false, false);
}

void* c_rc_box_alloc_zero (size_t size)
{
    return c_rc_box_alloc_internal (size, false, true);
}

void* c_rc_box_duplicate (const void* data, size_t size)
{
    return c_rc_box_duplicate_internal (data, size, false);
}

void* c_rc_box_ref (void* box)
{
    c_ref_count_inc (&c_rc_box_header (box)->fields.refCount);
    return box;
}

void c_rc_box_unref (void* box)
{
    c_rc_box_unref_full (box, NULL);
}

void c_rc_box_unref_full (void* box, CDestroyNotify destroy)
{
    CRcBoxHeader* header = c_rc_box_header (box);

    if (c_ref_count_dec (&header->fields.refCount)) {
        if (destroy != NULL) {
            destroy (box);
        }
        c_free (header);
    }
}

size_t c_rc_box_size (const void* box)
{
    return c_rc_box_header (box)->fields.size;
}

void* c_atomic_rc_box_alloc (size_t size)
{
    return c_rc_box_alloc_internal (size, true, false);
}

void* c_atomic_rc_box_alloc_zero (size_t size)
{
    return c_rc_box_alloc_internal (size, true, true);
}

void* c_atomic_rc_box_duplicate (const void* data, size_t size)
{
    return c_rc_box_duplicate_internal (data, size, true);
}

void* c_atomic_rc_box_ref (void* box)
{
    c_atomic_ref_count_inc (&c_rc_box_header (box)->fields.refCount);
    return box;
}

void c_atomic_rc_box_unref (void* box)
{
    c_atomic_rc_box_unref_full (box, NULL);
}

void c_atomic_rc_box_unref_full (void* box, CDestroyNotify destroy)
{
    CRcBoxHeader* header = c_rc_box_header (box);

    if (c_atomic_ref_count_dec (&header->fields.refCount)) {
        if (destroy != NULL) {
            destroy (box);
        }
        c_free (header);
    }
}

size_t c_atomic_rc_box_size (const void* box)
{
    return c_rc_box_header (box)->fields.size;
}
