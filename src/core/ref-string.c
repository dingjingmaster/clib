#include "ref-string.h"

#include <clib/checked-math.h>
#include <clib/memory.h>
#include <clib/ref-count.h>

#include "internal/portability/atomic.h"

#include <errno.h>
#include <stdint.h>
#include <string.h>

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
struct _CRefString
{
    size_t          length;
    uint32_t        hash;
    CAtomicRefCount refCount;
    bool            interned;
    char            data[];
};
/* NOLINTEND(bugprone-reserved-identifier) */

static CInternalAtomicUint32 gsInternLock = 0;
static CRefString**          gsInternTable = NULL;
static size_t                gsInternCapacity = 0;
static size_t                gsInternSize = 0;

static void c_ref_string_lock (void)
{
    for (;;) {
        uint32_t expected = 0;

        if (c_internal_atomic_uint32_compare_exchange (&gsInternLock, &expected, 1)) {
            return;
        }
    }
}

static void c_ref_string_unlock (void)
{
    c_internal_atomic_uint32_store (&gsInternLock, 0);
}

static uint32_t c_ref_string_hash_data (const char* text, size_t length)
{
    const unsigned char* bytes = (const unsigned char*)text;
    uint32_t             hash = UINT32_C (2166136261);
    size_t               index = 0;

    for (index = 0; index < length; ++index) {
        hash ^= bytes[index];
        hash *= UINT32_C (16777619);
    }
    return hash;
}

static int c_ref_string_validate_size (size_t length, size_t* allocationSize)
{
    size_t dataSize = 0;

    if (c_size_add_checked (length, 1, &dataSize) != 0 ||
        c_size_add_checked (sizeof (CRefString), dataSize, allocationSize) != 0) {
        return -1;
    }
    return 0;
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters): length and its precomputed hash form one tuple. */
static CRefString* c_ref_string_new_internal (const char* text, size_t length, uint32_t hash)
{
    CRefString* string = NULL;
    size_t      allocationSize = 0;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_ref_string_validate_size (length, &allocationSize) != 0) {
        return NULL;
    }

    string = (CRefString*)c_malloc (allocationSize);
    if (string == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    string->length = length;
    string->hash = hash;
    string->interned = false;
    c_atomic_ref_count_init (&string->refCount);
    if (length != 0) {
        memcpy (string->data, text, length);
    }
    string->data[length] = '\0';
    return string;
}

static void c_ref_string_table_insert (CRefString* string)
{
    size_t index = (size_t)string->hash % gsInternCapacity;

    while (gsInternTable[index] != NULL) {
        index = (index + 1) % gsInternCapacity;
    }
    gsInternTable[index] = string;
    ++gsInternSize;
}

static int c_ref_string_table_resize (size_t capacity)
{
    CRefString** oldTable = gsInternTable;
    size_t       oldCapacity = gsInternCapacity;
    size_t       index = 0;

    gsInternTable = (CRefString**)c_calloc_array (capacity, sizeof (*gsInternTable));
    if (gsInternTable == NULL) {
        gsInternTable = oldTable;
        errno = ENOMEM;
        return -1;
    }

    gsInternCapacity = capacity;
    gsInternSize = 0;
    for (index = 0; index < oldCapacity; ++index) {
        if (oldTable[index] != NULL) {
            c_ref_string_table_insert (oldTable[index]);
        }
    }
    c_free ((void*)oldTable);
    return 0;
}

static int c_ref_string_table_reserve (void)
{
    size_t capacity = gsInternCapacity;

    if (capacity == 0) {
        return c_ref_string_table_resize (16);
    }
    if (gsInternSize + 1 <= capacity / 2) {
        return 0;
    }
    if (c_size_multiply_checked (capacity, 2, &capacity) != 0) {
        return -1;
    }
    return c_ref_string_table_resize (capacity);
}

static CRefString* c_ref_string_table_find (const char* text, size_t length, uint32_t hash)
{
    size_t index = (size_t)hash % gsInternCapacity;

    while (gsInternTable[index] != NULL) {
        CRefString* string = gsInternTable[index];

        if (string->hash == hash && string->length == length &&
            (length == 0 || memcmp (string->data, text, length) == 0)) {
            return string;
        }
        index = (index + 1) % gsInternCapacity;
    }
    return NULL;
}

static void c_ref_string_table_remove (const CRefString* string)
{
    size_t index = (size_t)string->hash % gsInternCapacity;

    while (gsInternTable[index] != string) {
        index = (index + 1) % gsInternCapacity;
    }

    gsInternTable[index] = NULL;
    --gsInternSize;
    index = (index + 1) % gsInternCapacity;
    while (gsInternTable[index] != NULL) {
        CRefString* displaced = gsInternTable[index];

        gsInternTable[index] = NULL;
        --gsInternSize;
        c_ref_string_table_insert (displaced);
        index = (index + 1) % gsInternCapacity;
    }
}

CRefString* c_ref_string_new (const char* text)
{
    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    return c_ref_string_new_length (text, strlen (text));
}

CRefString* c_ref_string_new_length (const char* text, size_t length)
{
    uint32_t hash = 0;
    size_t   allocationSize = 0;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_ref_string_validate_size (length, &allocationSize) != 0) {
        return NULL;
    }
    (void)allocationSize;

    hash = c_ref_string_hash_data (text, length);
    return c_ref_string_new_internal (text, length, hash);
}

CRefString* c_ref_string_intern (const char* text, size_t length)
{
    CRefString* string = NULL;
    uint32_t    hash = 0;
    size_t      allocationSize = 0;

    if (text == NULL) {
        errno = EINVAL;
        return NULL;
    }
    if (c_ref_string_validate_size (length, &allocationSize) != 0) {
        return NULL;
    }
    (void)allocationSize;
    hash = c_ref_string_hash_data (text, length);

    c_ref_string_lock ();
    if (gsInternCapacity != 0) {
        string = c_ref_string_table_find (text, length, hash);
        if (string != NULL) {
            c_ref_string_ref (string);
            c_ref_string_unlock ();
            return string;
        }
    }
    if (c_ref_string_table_reserve () != 0) {
        c_ref_string_unlock ();
        return NULL;
    }

    string = c_ref_string_new_internal (text, length, hash);
    if (string != NULL) {
        string->interned = true;
        c_ref_string_table_insert (string);
    }
    c_ref_string_unlock ();
    return string;
}

CRefString* c_ref_string_ref (CRefString* string)
{
    c_atomic_ref_count_inc (&string->refCount);
    return string;
}

void c_ref_string_unref (CRefString* string)
{
    if (!string->interned) {
        if (c_atomic_ref_count_dec (&string->refCount)) {
            c_free (string);
        }
        return;
    }

    c_ref_string_lock ();
    if (c_atomic_ref_count_dec (&string->refCount)) {
        c_ref_string_table_remove (string);
        if (gsInternSize == 0) {
            c_free ((void*)gsInternTable);
            gsInternTable = NULL;
            gsInternCapacity = 0;
        }
        c_ref_string_unlock ();
        c_free (string);
        return;
    }
    c_ref_string_unlock ();
}

const char* c_ref_string_data (const CRefString* string)
{
    return string->data;
}

size_t c_ref_string_length (const CRefString* string)
{
    return string->length;
}

bool c_ref_string_equal (const CRefString* left, const CRefString* right)
{
    return left->length == right->length && (left->length == 0 || memcmp (left->data, right->data, left->length) == 0);
}
