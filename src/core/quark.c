#include "quark.h"

#include <clib/checked-math.h>
#include <clib/memory.h>

#include "internal/portability/atomic.h"

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum
{
    C_QUARK_INITIAL_CAPACITY = 16
};

/* NOLINTBEGIN(bugprone-reserved-identifier): project-required C struct tag format. */
typedef struct _CQuarkEntry CQuarkEntry;
/* NOLINTEND(bugprone-reserved-identifier) */

struct _CQuarkEntry
{
    uint32_t    hash;
    CQuark      quark;
    const char* text;
};

static CInternalAtomicUint32 gsQuarkLock = {0};
static CQuarkEntry*          gsQuarkEntries = NULL;
static const char**          gsQuarkStrings = NULL;
static size_t                gsQuarkCapacity = 0;
static size_t                gsQuarkStringCapacity = 0;
static size_t                gsQuarkCount = 0;
static CQuark                gsNextQuark = 1;

static void c_quark_lock (void)
{
    uint32_t expected;

    for (;;) {
        expected = 0;
        if (c_internal_atomic_uint32_compare_exchange (&gsQuarkLock, &expected, 1)) {
            return;
        }
    }
}

static void c_quark_unlock (void)
{
    c_internal_atomic_uint32_store (&gsQuarkLock, 0);
}

static uint32_t c_quark_hash (const char* text)
{
    const unsigned char* current = (const unsigned char*)text;
    uint32_t             hash = UINT32_C (2166136261);

    while (*current != '\0') {
        hash ^= (uint32_t)*current;
        hash *= UINT32_C (16777619);
        ++current;
    }

    return hash;
}

static size_t c_quark_find_slot (const CQuarkEntry* entries, size_t capacity, uint32_t hash, const char* text,
                                 bool* found)
{
    size_t index = (size_t)hash & (capacity - 1);

    while (entries[index].quark != C_QUARK_INVALID) {
        if (entries[index].hash == hash && strcmp (entries[index].text, text) == 0) {
            *found = true;
            return index;
        }
        index = (index + 1) & (capacity - 1);
    }

    *found = false;
    return index;
}

static int c_quark_allocate_table (size_t capacity, CQuarkEntry** entries)
{
    size_t bytes = 0;

    if (c_size_multiply_checked (capacity, sizeof (CQuarkEntry), &bytes) != 0) {
        return -1;
    }

    *entries = (CQuarkEntry*)c_calloc (1, bytes);
    if (*entries == NULL) {
        errno = ENOMEM;
        return -1;
    }

    return 0;
}

static int c_quark_allocate_strings (size_t capacity, const char*** strings)
{
    size_t bytes = 0;

    if (c_size_multiply_checked (capacity, sizeof (const char*), &bytes) != 0) {
        return -1;
    }

    *strings = (const char**)c_calloc (1, bytes);
    if (*strings == NULL) {
        errno = ENOMEM;
        return -1;
    }

    return 0;
}

static void c_quark_rehash (const CQuarkEntry* oldEntries, size_t oldCapacity, CQuarkEntry* newEntries,
                            size_t newCapacity)
{
    size_t index = 0;

    for (index = 0; index < oldCapacity; ++index) {
        bool   found = false;
        size_t newIndex = 0;

        if (oldEntries[index].quark == C_QUARK_INVALID) {
            continue;
        }

        newIndex = c_quark_find_slot (newEntries, newCapacity, oldEntries[index].hash, oldEntries[index].text, &found);
        newEntries[newIndex] = oldEntries[index];
    }
}

static int c_quark_ensure_capacity (void)
{
    CQuarkEntry* newEntries = NULL;
    const char** newStrings = NULL;
    size_t       newCapacity = gsQuarkCapacity;
    size_t       newStringCapacity = gsQuarkStringCapacity;
    bool         growEntries = false;
    bool         growStrings = false;

    if (gsQuarkCapacity == 0) {
        newCapacity = C_QUARK_INITIAL_CAPACITY;
        growEntries = true;
    } else if (gsQuarkCount + 1 > gsQuarkCapacity - (gsQuarkCapacity / 4)) {
        if (gsQuarkCapacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        newCapacity = gsQuarkCapacity * 2;
        growEntries = true;
    }

    if (gsQuarkStringCapacity == 0) {
        newStringCapacity = C_QUARK_INITIAL_CAPACITY;
        growStrings = true;
    } else if ((size_t)gsNextQuark >= gsQuarkStringCapacity) {
        if (gsQuarkStringCapacity > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return -1;
        }
        newStringCapacity = gsQuarkStringCapacity * 2;
        growStrings = true;
    }

    if (growEntries && c_quark_allocate_table (newCapacity, &newEntries) != 0) {
        return -1;
    }
    if (growStrings && c_quark_allocate_strings (newStringCapacity, &newStrings) != 0) {
        c_free (newEntries);
        return -1;
    }

    if (growEntries && gsQuarkEntries != NULL) {
        c_quark_rehash (gsQuarkEntries, gsQuarkCapacity, newEntries, newCapacity);
    }
    if (growStrings && gsQuarkStrings != NULL) {
        memcpy ((void*)newStrings, (const void*)gsQuarkStrings, gsQuarkStringCapacity * sizeof (const char*));
    }

    if (growEntries) {
        c_free (gsQuarkEntries);
        gsQuarkEntries = newEntries;
        gsQuarkCapacity = newCapacity;
    }
    if (growStrings) {
        c_free ((void*)gsQuarkStrings);
        gsQuarkStrings = newStrings;
        gsQuarkStringCapacity = newStringCapacity;
    }

    return 0;
}

static CQuark c_quark_from_text (const char* text, bool copyText)
{
    char*       copiedText = NULL;
    const char* storedText = text;
    uint32_t    hash = 0;
    bool        found = false;
    size_t      index = 0;
    CQuark      quark = C_QUARK_INVALID;

    if (text == NULL) {
        errno = EINVAL;
        return C_QUARK_INVALID;
    }

    if (copyText) {
        size_t length = strlen (text);
        size_t allocationSize = 0;

        if (c_size_add_checked (length, 1, &allocationSize) != 0) {
            return C_QUARK_INVALID;
        }

        copiedText = (char*)c_malloc (allocationSize);
        if (copiedText == NULL) {
            errno = ENOMEM;
            return C_QUARK_INVALID;
        }
        memcpy (copiedText, text, allocationSize);
        storedText = copiedText;
    }

    hash = c_quark_hash (text);
    c_quark_lock ();

    if (gsQuarkCapacity != 0) {
        index = c_quark_find_slot (gsQuarkEntries, gsQuarkCapacity, hash, text, &found);
        if (found) {
            quark = gsQuarkEntries[index].quark;
            c_quark_unlock ();
            c_free (copiedText);
            return quark;
        }
    }

    if (gsNextQuark == UINT32_MAX) {
        c_quark_unlock ();
        c_free (copiedText);
        errno = EOVERFLOW;
        return C_QUARK_INVALID;
    }
    if (c_quark_ensure_capacity () != 0) {
        int savedError = errno;

        c_quark_unlock ();
        c_free (copiedText);
        errno = savedError;
        return C_QUARK_INVALID;
    }

    index = c_quark_find_slot (gsQuarkEntries, gsQuarkCapacity, hash, text, &found);
    quark = gsNextQuark;
    gsQuarkEntries[index].hash = hash;
    gsQuarkEntries[index].quark = quark;
    gsQuarkEntries[index].text = storedText;
    gsQuarkStrings[quark] = storedText;
    ++gsQuarkCount;
    ++gsNextQuark;

    c_quark_unlock ();
    return quark;
}

CQuark c_quark_try_string (const char* text)
{
    uint32_t hash = 0;
    bool     found = false;
    CQuark   quark = C_QUARK_INVALID;

    if (text == NULL) {
        errno = EINVAL;
        return C_QUARK_INVALID;
    }

    hash = c_quark_hash (text);
    c_quark_lock ();
    if (gsQuarkCapacity != 0) {
        size_t index = c_quark_find_slot (gsQuarkEntries, gsQuarkCapacity, hash, text, &found);

        if (found) {
            quark = gsQuarkEntries[index].quark;
        }
    }
    c_quark_unlock ();

    return quark;
}

CQuark c_quark_from_string (const char* text)
{
    return c_quark_from_text (text, true);
}

CQuark c_quark_from_static_string (const char* text)
{
    return c_quark_from_text (text, false);
}

const char* c_quark_to_string (CQuark quark)
{
    const char* text = NULL;

    if (quark == C_QUARK_INVALID) {
        return NULL;
    }

    c_quark_lock ();
    if (quark < gsNextQuark && (size_t)quark < gsQuarkStringCapacity) {
        text = gsQuarkStrings[quark];
    }
    c_quark_unlock ();

    return text;
}
